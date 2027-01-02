/*
 * project-igi-reversed — the VM Runtime command-line surface (igi1vm).
 * See runtime/include/runtime_cli.h for the command shapes.
 *
 * The lifecycle half is a small instance manager: `start` launches the runtime
 * as its own detached process and records it under $TMPDIR/igi1vm-runtime/
 * <name>.json (pid, state, options), so `ps`, `stop`, `restart`, `pause` and
 * `resume` from another shell act on that record.  The runtime's log goes to
 * <name>.log and `--logs` follows it to stdout until the runtime exits.
 *
 * The viewer half sets the run's section, frame budget and capture path for
 * runtime/src/viewer.c, which reads them through runtime_cli_*() and the
 * resolved ini block through runtime_vm.h.
 */
#include "runtime_cli.h"
#include "runtime_vm.h"
#include "runtime_shadow.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#if defined(_WIN32)
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <sys/locking.h>

/* The Win32 calls this file needs are declared here rather than through the
 * Windows SDK header, which tools/verify_sources.py forbids; runtime/src/memory.c
 * declares VirtualAlloc the same way. */
typedef void *CliHandle;
__declspec(dllimport) CliHandle __stdcall OpenProcess(uint32_t access, int inherit, uint32_t pid);
__declspec(dllimport) uint32_t __stdcall GetProcessId(CliHandle process);
__declspec(dllimport) int __stdcall CloseHandle(CliHandle handle);
__declspec(dllimport) int __stdcall GetExitCodeProcess(CliHandle process, uint32_t *code);
__declspec(dllimport) int __stdcall TerminateProcess(CliHandle process, uint32_t code);
__declspec(dllimport) CliHandle __stdcall GetModuleHandleA(const char *name);
__declspec(dllimport) void *__stdcall GetProcAddress(CliHandle module, const char *name);
__declspec(dllimport) uint32_t __stdcall GetModuleFileNameA(CliHandle module, char *buffer, uint32_t size);
__declspec(dllimport) void __stdcall Sleep(uint32_t milliseconds);
#else
#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#endif

#ifndef IGI_PORT_VERSION
#define IGI_PORT_VERSION "unknown"
#endif

#define CLI_NAME_MAX 64
#define CLI_MODE_MAX 32
#define CLI_STATE_MAX 16
#define CLI_PATH_MAX 1024

/* ---- resolved VM Runtime state, read by the viewer -------------------- */

static char g_cli_program[CLI_PATH_MAX];
static char g_cli_section[CLI_NAME_MAX];
static int g_cli_section_given;
static char g_cli_capture[CLI_PATH_MAX];
static char g_cli_game_dir[CLI_PATH_MAX];
static char g_cli_ini_path[CLI_PATH_MAX];
static char g_cli_shadow[CLI_PATH_MAX];
static char g_cli_script[CLI_PATH_MAX];
static int g_cli_frames;
static int g_cli_level;
static int g_cli_logs;
static int g_cli_console_mode;
static int g_cli_mode_given;   /* the command line named the mode */
static int g_cli_requested;
/* The instance record this process owns (the detached child of `start`);
 * updated to "exited" when the runtime returns on its own. */
static char g_cli_instance_name[CLI_NAME_MAX];

int runtime_cli_requested(void) { return g_cli_requested; }
const char *runtime_cli_section(void) { return g_cli_section; }
const char *runtime_cli_capture(void) { return g_cli_capture; }
int runtime_cli_frames(void) { return g_cli_frames; }
int runtime_cli_logs(void) { return g_cli_logs; }
int runtime_cli_console_mode(void) { return g_cli_console_mode; }
const char *runtime_cli_game_dir(void) { return g_cli_game_dir; }
const char *runtime_cli_shadow_dir(void) { return g_cli_shadow; }
const char *runtime_cli_script(void) { return g_cli_script; }

static void cli_copy(char *out, size_t size, const char *value)
{
    if (!out || size == 0)
        return;
    snprintf(out, size, "%s", value ? value : "");
}

static void cli_trim(char *text)
{
    char *start = text;
    while (*start && isspace((unsigned char)*start))
        start++;
    size_t length = strlen(start);
    while (length > 0 && isspace((unsigned char)start[length - 1]))
        length--;
    memmove(text, start, length);
    text[length] = '\0';
}

static int cli_is_directory(const char *path)
{
#if defined(_WIN32)
    struct _stat info;
    return path && *path && _stat(path, &info) == 0 && (info.st_mode & _S_IFDIR) != 0;
#else
    struct stat info;
    return path && *path && stat(path, &info) == 0 && S_ISDIR(info.st_mode);
#endif
}

static int cli_file_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    fclose(file);
    return 1;
}

static int cli_ensure_dir(const char *path)
{
#if defined(_WIN32)
    (void)_mkdir(path);
    return 0;
#else
    if (mkdir(path, 0700) == 0)
        return 0;
    return errno == EEXIST ? 0 : -1;
#endif
}

/* $IGI1VM_STATE_DIR overrides the instance directory (tests, isolated runs);
 * otherwise $TMPDIR/igi1vm-runtime.  It holds the instance records and logs, so
 * on POSIX it must be a real directory owned by this user and not writable by
 * others: a pre-created entry in a shared temporary directory must not be able
 * to shadow it.  Returns 0 on success, -1 after printing the reason. */
static int cli_state_dir(char *out, size_t size)
{
    const char *override = getenv("IGI1VM_STATE_DIR");
    if (override && *override) {
        cli_copy(out, size, override);
    } else {
        const char *base = getenv("TMPDIR");
        if (!base || !*base)
            base = "/tmp";
        size_t length = strlen(base);
        while (length > 1 && base[length - 1] == '/')
            length--;
        snprintf(out, size, "%.*s/igi1vm-runtime", (int)length, base);
    }
    if (cli_ensure_dir(out) != 0) {
        fprintf(stderr, "igi1vm: cannot create the state directory %s: %s\n", out, strerror(errno));
        return -1;
    }
#if !defined(_WIN32)
    struct stat info;
    if (lstat(out, &info) != 0 || !S_ISDIR(info.st_mode) || info.st_uid != getuid() ||
        (info.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
        fprintf(stderr, "igi1vm: the state directory %s must be a private directory owned by you\n", out);
        return -1;
    }
#endif
    return 0;
}

static int cli_instance_path(const char *name, const char *extension, char *out, size_t size)
{
    char state_dir[CLI_PATH_MAX];
    if (cli_state_dir(state_dir, sizeof(state_dir)) != 0)
        return -1;
    snprintf(out, size, "%s/%s.%s", state_dir, name, extension);
    return 0;
}

/* Reads a whole file path as an absolute path: realpath() when it exists,
 * otherwise the resolved parent directory plus the file name (a capture file
 * does not exist until the run writes it).  Safe when `path` and `out` alias. */
static void cli_absolute_path(const char *path, char *out, size_t size)
{
    char original[CLI_PATH_MAX];
    char result[CLI_PATH_MAX];
    cli_copy(original, sizeof(original), path);
    if (!original[0]) {
        if (out && size)
            out[0] = '\0';
        return;
    }
#if defined(_WIN32)
    if (!_fullpath(result, original, sizeof(result)))
        cli_copy(result, sizeof(result), original);
#else
    char resolved[CLI_PATH_MAX];
    if (realpath(original, resolved)) {
        cli_copy(result, sizeof(result), resolved);
    } else {
        char directory[CLI_PATH_MAX];
        cli_copy(directory, sizeof(directory), original);
        char *slash = strrchr(directory, '/');
        if (slash) {
            *slash = '\0';
            const char *base = original + (slash - directory) + 1;
            if (realpath(directory[0] ? directory : "/", resolved))
                snprintf(result, sizeof(result), "%s/%s", resolved, base);
            else
                cli_copy(result, sizeof(result), original);
        } else {
            cli_copy(result, sizeof(result), original);
        }
    }
#endif
    cli_copy(out, size, result);
}

/* ---- instance identity: the lock the running runtime holds -------------- */

static int cli_lock_fd(int descriptor, int acquire)
{
#if defined(_WIN32)
    return _locking(descriptor, acquire ? _LK_NBLCK : _LK_UNLCK, 1) == 0;
#else
    return flock(descriptor, acquire ? (LOCK_EX | LOCK_NB) : LOCK_UN) == 0;
#endif
}

static void cli_close_fd(int descriptor)
{
#if defined(_WIN32)
    _close(descriptor);
#else
    close(descriptor);
#endif
}

/* The running instance holds an exclusive lock on <name>.lock for its lifetime.
 * The lock is its identity: a pid the OS later hands to an unrelated process is
 * not holding it, so it is never signalled.  Returns the descriptor to keep. */
static int cli_lock_acquire(const char *name)
{
    char path[CLI_PATH_MAX];
    if (cli_instance_path(name, "lock", path, sizeof(path)) != 0)
        return -1;
#if defined(_WIN32)
    int descriptor = _open(path, _O_RDWR | _O_CREAT, _S_IREAD | _S_IWRITE);
#else
    int descriptor = open(path, O_RDWR | O_CREAT, 0600);
#endif
    if (descriptor < 0)
        return -1;
    if (!cli_lock_fd(descriptor, 1)) {
        cli_close_fd(descriptor);
        return -1;
    }
    return descriptor;
}

/* 1 when some process holds the instance lock. */
static int cli_lock_held(const char *name)
{
    char path[CLI_PATH_MAX];
    if (cli_instance_path(name, "lock", path, sizeof(path)) != 0)
        return 0;
#if defined(_WIN32)
    int descriptor = _open(path, _O_RDWR, 0);
#else
    int descriptor = open(path, O_RDWR);
#endif
    if (descriptor < 0)
        return 0;
    int held = !cli_lock_fd(descriptor, 1);
    if (!held)
        cli_lock_fd(descriptor, 0);
    cli_close_fd(descriptor);
    return held;
}

static int cli_name_valid(const char *name)
{
    if (!name || !*name || strlen(name) >= CLI_NAME_MAX)
        return 0;
    if (!isalnum((unsigned char)name[0]))
        return 0;
    for (const char *character = name; *character; character++) {
        if (isalnum((unsigned char)*character) || *character == '-' ||
            *character == '_' || *character == '.')
            continue;
        return 0;
    }
    return 1;
}

/* ---- instance records --------------------------------------------------- */

/* The CLI options collected by the command parser. */
typedef struct RuntimeCliOptions {
    char name[CLI_NAME_MAX];
    char mode[CLI_MODE_MAX];
    char capture[CLI_PATH_MAX];
    char game_dir[CLI_PATH_MAX];
    char ini_path[CLI_PATH_MAX];
    char shadow[CLI_PATH_MAX];
    char script[CLI_PATH_MAX];
    int frames;
    int level;        /* --level N: the playable section's mission override */
    int console_mode; /* 1 = console (headless, logs only), 0 = game (window) */
    int mode_given;   /* game / console was named explicitly */
} RuntimeCliOptions;

/* The two VM Runtime modes: `game` runs with the runtime's window, `console`
 * runs the same thing with no UI window, logs only. */
static const char *cli_mode_name(int console_mode)
{
    return console_mode ? "console" : "game";
}

/* Reads a mode name (`game` / `console`); returns 0 on success, -1 when the
 * name is not a mode. */
static int cli_mode_parse(const char *value, int *console_mode)
{
    if (!value)
        return -1;
    if (strcmp(value, "game") == 0) {
        *console_mode = 0;
        return 0;
    }
    if (strcmp(value, "console") == 0) {
        *console_mode = 1;
        return 0;
    }
    return -1;
}

typedef struct RuntimeInstance {
    char name[CLI_NAME_MAX];
    char mode[CLI_MODE_MAX];
    char state[CLI_STATE_MAX];
    long pid;
    int frames;
    char capture[CLI_PATH_MAX];
    char game_dir[CLI_PATH_MAX];
    char ini_path[CLI_PATH_MAX];
    char shadow[CLI_PATH_MAX];
    long started;
} RuntimeInstance;

static void cli_json_string(FILE *file, const char *value)
{
    fputc('"', file);
    for (const char *text = value ? value : ""; *text; text++) {
        switch (*text) {
        case '"': fputs("\\\"", file); break;
        case '\\': fputs("\\\\", file); break;
        case '\n': fputs("\\n", file); break;
        default: fputc(*text, file); break;
        }
    }
    fputc('"', file);
}

static int instance_save(const RuntimeInstance *instance)
{
    char path[CLI_PATH_MAX];
    char temporary[CLI_PATH_MAX + 8];
    if (cli_instance_path(instance->name, "json", path, sizeof(path)) != 0)
        return -1;
    snprintf(temporary, sizeof(temporary), "%s.tmp", path);
    FILE *file = fopen(temporary, "w");
    if (!file)
        return -1;
    fprintf(file, "{\n");
    fprintf(file, "  \"name\": ");
    cli_json_string(file, instance->name);
    fprintf(file, ",\n");
    fprintf(file, "  \"mode\": ");
    cli_json_string(file, instance->mode);
    fprintf(file, ",\n");
    fprintf(file, "  \"state\": ");
    cli_json_string(file, instance->state);
    fprintf(file, ",\n");
    fprintf(file, "  \"pid\": %ld,\n", instance->pid);
    fprintf(file, "  \"frames\": %d,\n", instance->frames);
    fprintf(file, "  \"capture\": ");
    cli_json_string(file, instance->capture);
    fprintf(file, ",\n");
    fprintf(file, "  \"game_dir\": ");
    cli_json_string(file, instance->game_dir);
    fprintf(file, ",\n");
    fprintf(file, "  \"ini_path\": ");
    cli_json_string(file, instance->ini_path);
    fprintf(file, ",\n");
    fprintf(file, "  \"shadow\": ");
    cli_json_string(file, instance->shadow);
    fprintf(file, ",\n");
    fprintf(file, "  \"started\": %ld\n", instance->started);
    fprintf(file, "}\n");
    fclose(file);
#if defined(_WIN32)
    remove(path);   /* rename() does not replace an existing file on Windows */
#endif
    rename(temporary, path);
    return 0;
}

/* Reads one `"key": value` line of the instance record. */
static void instance_read_field(RuntimeInstance *instance, char *line)
{
    char *colon = strchr(line, ':');
    if (!colon)
        return;
    *colon = '\0';
    char *key = line;
    cli_trim(key);
    size_t key_length = strlen(key);
    if (key_length >= 2 && key[0] == '"' && key[key_length - 1] == '"') {
        key[key_length - 1] = '\0';
        key++;
    }
    char *value = colon + 1;
    cli_trim(value);
    size_t value_length = strlen(value);
    if (value_length > 0 && value[value_length - 1] == ',')
        value[--value_length] = '\0';
    if (value[0] == '"') {
        char *out = value;
        char *source = value + 1;
        while (*source && *source != '"') {
            if (*source == '\\' && source[1]) {
                source++;
                *out++ = *source == 'n' ? '\n' : *source;
                source++;
            } else {
                *out++ = *source++;
            }
        }
        *out = '\0';
    }
    if (strcmp(key, "name") == 0)
        cli_copy(instance->name, sizeof(instance->name), value);
    else if (strcmp(key, "mode") == 0)
        cli_copy(instance->mode, sizeof(instance->mode), value);
    else if (strcmp(key, "state") == 0)
        cli_copy(instance->state, sizeof(instance->state), value);
    else if (strcmp(key, "pid") == 0)
        instance->pid = strtol(value, NULL, 10);
    else if (strcmp(key, "frames") == 0)
        instance->frames = (int)strtol(value, NULL, 10);
    else if (strcmp(key, "capture") == 0)
        cli_copy(instance->capture, sizeof(instance->capture), value);
    else if (strcmp(key, "game_dir") == 0)
        cli_copy(instance->game_dir, sizeof(instance->game_dir), value);
    else if (strcmp(key, "ini_path") == 0)
        cli_copy(instance->ini_path, sizeof(instance->ini_path), value);
    else if (strcmp(key, "shadow") == 0)
        cli_copy(instance->shadow, sizeof(instance->shadow), value);
    else if (strcmp(key, "started") == 0)
        instance->started = strtol(value, NULL, 10);
}

static int instance_load(const char *name, RuntimeInstance *instance)
{
    char path[CLI_PATH_MAX];
    if (cli_instance_path(name, "json", path, sizeof(path)) != 0)
        return 0;
    FILE *file = fopen(path, "r");
    if (!file)
        return 0;
    memset(instance, 0, sizeof(*instance));
    cli_copy(instance->name, sizeof(instance->name), name);
    char line[2048];
    while (fgets(line, sizeof(line), file))
        instance_read_field(instance, line);
    fclose(file);
    return 1;
}

/* ---- processes ---------------------------------------------------------- */

static int process_alive(long pid)
{
    if (pid <= 0)
        return 0;
#if defined(_WIN32)
    CliHandle handle = OpenProcess(0x1000u /* PROCESS_QUERY_LIMITED_INFORMATION */, 0, (uint32_t)pid);
    if (!handle)
        return 0;
    uint32_t code = 0;
    int alive = GetExitCodeProcess(handle, &code) && code == 259u /* STILL_ACTIVE */;
    CloseHandle(handle);
    return alive;
#else
    if (kill((pid_t)pid, 0) == 0)
        return 1;
    return errno == EPERM;
#endif
}

enum {
    CLI_PROCESS_STOP = 0,
    CLI_PROCESS_KILL,
    CLI_PROCESS_PAUSE,
    CLI_PROCESS_RESUME
};

#if defined(_WIN32)
typedef long (__stdcall *NtProcessCall)(void *);
#define CLI_PROCESS_TERMINATE 0x0001u
#define CLI_PROCESS_SUSPEND_RESUME 0x0800u
#endif

static int process_signal(long pid, int action)
{
#if defined(_WIN32)
    if (action == CLI_PROCESS_STOP || action == CLI_PROCESS_KILL) {
        CliHandle handle = OpenProcess(CLI_PROCESS_TERMINATE, 0, (uint32_t)pid);
        if (!handle)
            return -1;
        int result = TerminateProcess(handle, action == CLI_PROCESS_KILL ? 9u : 0u) ? 0 : -1;
        CloseHandle(handle);
        return result;
    }
    CliHandle handle = OpenProcess(CLI_PROCESS_SUSPEND_RESUME, 0, (uint32_t)pid);
    if (!handle)
        return -1;
    CliHandle ntdll = GetModuleHandleA("ntdll.dll");
    NtProcessCall call = ntdll
        ? (NtProcessCall)(void *)GetProcAddress(ntdll, action == CLI_PROCESS_PAUSE ? "NtSuspendProcess" : "NtResumeProcess")
        : NULL;
    int result = call ? (int)call(handle) : -1;
    CloseHandle(handle);
    return result;
#else
    int number = SIGTERM;
    if (action == CLI_PROCESS_KILL)
        number = SIGKILL;
    else if (action == CLI_PROCESS_PAUSE)
        number = SIGSTOP;
    else if (action == CLI_PROCESS_RESUME)
        number = SIGCONT;
    return kill((pid_t)pid, number);
#endif
}

static void cli_sleep_ms(int milliseconds)
{
#if defined(_WIN32)
    Sleep((uint32_t)milliseconds);
#else
    usleep((useconds_t)milliseconds * 1000u);
#endif
}

/* A record whose process is gone is no longer running: state becomes exited.
 * The pid alone is not enough -- it may have been reused by an unrelated
 * process -- so the runtime must also still hold its instance lock. */
static void instance_refresh(RuntimeInstance *instance)
{
    if (strcmp(instance->state, "stopped") == 0 || strcmp(instance->state, "exited") == 0)
        return;
    if (process_alive(instance->pid) && cli_lock_held(instance->name))
        return;
    /* The child takes its lock a moment after the spawn; a record that is
     * seconds old and still has a live process is still starting. */
    if (process_alive(instance->pid) && time(NULL) - instance->started < 5)
        return;
    cli_copy(instance->state, sizeof(instance->state), "exited");
    instance->pid = 0;
    instance_save(instance);
}

static void cli_child_atexit(void)
{
    if (!g_cli_instance_name[0])
        return;
    RuntimeInstance instance;
    if (!instance_load(g_cli_instance_name, &instance))
        return;
#if defined(_WIN32)
    long self = (long)_getpid();
#else
    long self = (long)getpid();
#endif
    if (instance.pid != self)
        return;
    cli_copy(instance.state, sizeof(instance.state), "exited");
    instance.pid = 0;
    instance_save(&instance);
}

void runtime_cli_child_finished(int exit_code)
{
    (void)exit_code;
    cli_child_atexit();
    g_cli_instance_name[0] = '\0';
}

/* ---- ini lookup and resolution ------------------------------------------ */

static int cli_find_ini(const char *game_dir, const char *explicit_path, char *out, size_t size)
{
    if (explicit_path && *explicit_path) {
        if (!cli_file_exists(explicit_path))
            return 0;
        cli_copy(out, size, explicit_path);
        return 1;
    }
    const char *env = getenv("IGI1VM_INI");
    if (env && *env) {
        if (!cli_file_exists(env))
            return 0;
        cli_copy(out, size, env);
        return 1;
    }
    if (game_dir && *game_dir) {
        char candidate[CLI_PATH_MAX];
        snprintf(candidate, sizeof(candidate), "%s/igi1vm.ini", game_dir);
        if (cli_file_exists(candidate)) {
            cli_copy(out, size, candidate);
            return 1;
        }
    }
    if (cli_file_exists("igi1vm.ini")) {
        cli_copy(out, size, "igi1vm.ini");
        return 1;
    }
    return 0;
}

static void cli_game_dir_default(char *out, size_t size)
{
    static const char *names[] = { "IGI_PATH", "IGI_DIR", "IGI_GAME_PATH" };
    const char *value = NULL;
    for (int index = 0; index < 3 && !value; index++)
        value = getenv(names[index]);
    cli_copy(out, size, value && *value ? value : ".");
}

/* Configures the script shadow directory for this run.  The sources are the
 * --shadow option (already absolute), the selected ini block's `shadow` key
 * (relative to the game folder), IGI_SCRIPT_SHADOW or IGI_SHADOW.  Returns 0 on
 * success; a named directory that does not exist is a configuration error. */
int runtime_cli_apply_shadow(const char *game_dir)
{
    const RtVmSection *section = rt_vm_section();
    const char *shadow = NULL;
    if (g_cli_shadow[0])
        shadow = g_cli_shadow;
    else if (section && section->shadow[0])
        shadow = section->shadow;
    else if (getenv("IGI_SCRIPT_SHADOW") && *getenv("IGI_SCRIPT_SHADOW"))
        shadow = getenv("IGI_SCRIPT_SHADOW");
    else if (getenv("IGI_SHADOW") && *getenv("IGI_SHADOW"))
        shadow = getenv("IGI_SHADOW");
    if (!shadow || !*shadow) {
        rt_shadow_set_dir("");
        return 0;
    }
    char resolved[CLI_PATH_MAX];
    int absolute = shadow[0] == '/' || shadow[0] == '\\' ||
                   (isalpha((unsigned char)shadow[0]) && shadow[1] == ':');
    if (absolute)
        cli_copy(resolved, sizeof(resolved), shadow);
    else
        snprintf(resolved, sizeof(resolved), "%s/%s", game_dir, shadow);
    if (!cli_is_directory(resolved)) {
        fprintf(stderr, "[runtime] ERROR: shadow directory not found: %s\n", resolved);
        return -1;
    }
    if (rt_shadow_set_dir(resolved) != 0) {
        fprintf(stderr, "[runtime] ERROR: shadow directory path is too long: %s\n", resolved);
        return -1;
    }
    fprintf(stderr, "[runtime] shadow directory: %s\n", resolved);
    return 0;
}

/* Resolves the [<name>] block the run asked for into runtime_vm's selected
 * section (runtime_cli_apply_section is called from the runtime start). */

int runtime_cli_apply_section(const char *resolved_game_dir)
{
    char ini_path[CLI_PATH_MAX];
    char game_dir[CLI_PATH_MAX];
    if (resolved_game_dir && *resolved_game_dir)
        cli_copy(game_dir, sizeof(game_dir), resolved_game_dir);
    else if (g_cli_game_dir[0])
        cli_copy(game_dir, sizeof(game_dir), g_cli_game_dir);
    else
        cli_game_dir_default(game_dir, sizeof(game_dir));

    if (g_cli_ini_path[0]) {
        /* An explicitly named ini must be the one that is read. */
        if (!cli_file_exists(g_cli_ini_path)) {
            fprintf(stderr, "[runtime] ERROR: ini file not found: %s\n", g_cli_ini_path);
            return -1;
        }
        cli_copy(ini_path, sizeof(ini_path), g_cli_ini_path);
    } else if (!cli_find_ini(game_dir, NULL, ini_path, sizeof(ini_path))) {
        snprintf(ini_path, sizeof(ini_path), "%s/igi1vm.ini", game_dir);
    }

    const char *section = g_cli_section_given ? g_cli_section : NULL;
    if (rt_vm_load_file(ini_path, section) != 0) {
        /* The direct `--viewer <name>` form names the asset itself when the
         * ini has no block for it (or is absent). */
        if (g_cli_section_given && cli_name_valid(g_cli_section)) {
            fprintf(stderr, "[runtime] warning: %s; using model '%s'\n",
                    rt_vm_error(), g_cli_section);
            rt_vm_select(g_cli_section, "model", g_cli_section);
        } else {
            fprintf(stderr, "[runtime] ERROR: %s\n", rt_vm_error());
            return -1;
        }
    }
    if (g_cli_capture[0])
        rt_vm_set_capture(g_cli_capture);
    if (g_cli_frames > 0)
        rt_vm_set_frames(g_cli_frames);
    if (g_cli_script[0])
        rt_vm_set_script(g_cli_script);
    if (g_cli_level > 0)
        rt_vm_set_level(g_cli_level);
    /* The run's mode: the command line's --mode wins, else the section's own
     * `mode = game | console` key.  Console is the same run with no UI window,
     * logs only. */
    if (!g_cli_mode_given) {
        const RtVmSection *resolved = rt_vm_section();
        if (resolved && strcmp(resolved->mode, "console") == 0)
            g_cli_console_mode = 1;
        else if (resolved && strcmp(resolved->mode, "game") == 0)
            g_cli_console_mode = 0;
    }
    return 0;
}

/* ---- instance listing --------------------------------------------------- */

static int instance_list(RuntimeInstance *instances, int max_instances)
{
    char state_dir[CLI_PATH_MAX];
    if (cli_state_dir(state_dir, sizeof(state_dir)) != 0)
        return 0;
    int count = 0;
#if defined(_WIN32)
    char pattern[CLI_PATH_MAX];
    snprintf(pattern, sizeof(pattern), "%s\\*.json", state_dir);
    struct _finddata_t entry;
    intptr_t search = _findfirst(pattern, &entry);
    if (search == -1)
        return 0;
    do {
        char name[CLI_NAME_MAX];
        cli_copy(name, sizeof(name), entry.name);
        size_t length = strlen(name);
        if (length <= 5 || strcmp(name + length - 5, ".json") != 0)
            continue;
        name[length - 5] = '\0';
        if (count < max_instances && instance_load(name, &instances[count]))
            count++;
    } while (_findnext(search, &entry) == 0);
    _findclose(search);
#else
    DIR *directory = opendir(state_dir);
    if (!directory)
        return 0;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        size_t length = strlen(entry->d_name);
        if (length <= 5 || strcmp(entry->d_name + length - 5, ".json") != 0)
            continue;
        char name[CLI_NAME_MAX];
        if (length - 5 >= sizeof(name))
            continue;
        memcpy(name, entry->d_name, length - 5);
        name[length - 5] = '\0';
        if (count < max_instances && instance_load(name, &instances[count]))
            count++;
    }
    closedir(directory);
#endif
    return count;
}

static int runtime_cli_ps(void)
{
    RuntimeInstance instances[64];
    int count = instance_list(instances, 64);
    printf("%-12s %-12s %-8s %-8s %-6s %s\n", "NAME", "MODE", "STATE", "PID", "FRAMES", "CAPTURE");
    for (int index = 0; index < count; index++) {
        instance_refresh(&instances[index]);
        printf("%-12s %-12s %-8s %-8ld %-6d %s\n",
               instances[index].name, instances[index].mode, instances[index].state,
               instances[index].pid, instances[index].frames,
               instances[index].capture[0] ? instances[index].capture : "-");
    }
    if (count == 0) {
        char state_dir[CLI_PATH_MAX];
        if (cli_state_dir(state_dir, sizeof(state_dir)) == 0)
            printf("no runtime instances (state dir: %s)\n", state_dir);
    }
    return 0;
}

static int runtime_cli_list(const char *game_dir, const char *ini_path)
{
    char directory[CLI_PATH_MAX];
    char found[CLI_PATH_MAX];
    cli_game_dir_default(directory, sizeof(directory));
    if (game_dir && *game_dir)
        cli_copy(directory, sizeof(directory), game_dir);
    if (ini_path && *ini_path && !cli_file_exists(ini_path)) {
        fprintf(stderr, "runtime list: ini file not found: %s\n", ini_path);
        return 1;
    }
    if (!cli_find_ini(directory, ini_path, found, sizeof(found))) {
        fprintf(stderr, "runtime list: no igi1vm.ini found (looked in %s and the working directory)\n", directory);
        return 1;
    }
    RtVmSection sections[RT_VM_MAX_SECTIONS];
    char active[CLI_NAME_MAX] = "";
    int count = rt_vm_scan(found, sections, RT_VM_MAX_SECTIONS, active, sizeof(active));
    if (count < 0) {
        fprintf(stderr, "runtime list: %s\n", rt_vm_error());
        return 1;
    }
    if (active[0])
        printf("igi1vm.ini: %s (active: %s)\n", found, active);
    else
        printf("igi1vm.ini: %s\n", found);
    if (count == 0)
        printf("  (no runtime sections)\n");
    for (int index = 0; index < count; index++) {
        const RtVmSection *section = &sections[index];
        RuntimeInstance instance;
        const char *state = "stopped";
        if (instance_load(section->name, &instance)) {
            instance_refresh(&instance);
            state = instance.state;
        }
        char script_extra[RT_VM_CAPTURE_MAX + 24];
        script_extra[0] = '\0';
        if (section->script[0])
            snprintf(script_extra, sizeof(script_extra), " script=%s", section->script);
        char level_extra[48];
        level_extra[0] = '\0';
        if (section->level > 0)
            snprintf(level_extra, sizeof(level_extra), " level=%d", section->level);
        if (section->mode[0])
            snprintf(level_extra + strlen(level_extra), sizeof(level_extra) - strlen(level_extra),
                     " mode=%s", section->mode);
        printf("  %-12s kind=%-8s asset=%-16s capture=%-18s %dx%d frames=%-4d seconds=%-4d%s%s %s%s\n",
               section->name,
               section->kind[0] ? section->kind : "-",
               section->asset[0] ? section->asset : "-",
               section->capture[0] ? section->capture : "-",
               section->width, section->height, section->frames, section->seconds,
               script_extra, level_extra, state, strcmp(active, section->name) == 0 ? " (default)" : "");
    }
    return 0;
}

static int cli_take_value(char **argv, int argc, int *index, const char *name, const char **value);

/* `runtime list [--ini PATH] [--game-dir DIR]` and `--list-viewer`. */
static int cli_list_command(int argc, char **argv)
{
    char ini_path[CLI_PATH_MAX] = "";
    char game_dir[CLI_PATH_MAX] = "";
    for (int index = 2; index < argc; index++) {
        const char *value = NULL;
        if (cli_take_value(argv, argc, &index, "--ini", &value)) {
            cli_copy(ini_path, sizeof(ini_path), value);
        } else if (cli_take_value(argv, argc, &index, "--game-dir", &value)) {
            cli_copy(game_dir, sizeof(game_dir), value);
        } else if (cli_take_value(argv, argc, &index, "--dir", &value)) {
            cli_copy(game_dir, sizeof(game_dir), value);
        } else if (argv[index][0] == '-' && argv[index][1]) {
            fprintf(stderr, "igi1vm: unknown option '%s'\n", argv[index]);
            return 2;
        }
    }
    return runtime_cli_list(game_dir[0] ? game_dir : NULL, ini_path[0] ? ini_path : NULL);
}

/* ---- start / stop / pause / resume / restart ---------------------------- */

static void cli_self_path(char *out, size_t size)
{
    /* Test/remote seam: point the launcher at another executable that speaks
     * the `__runtime-run` child options. */
    const char *runner = getenv("IGI1VM_RUNNER");
    if (runner && *runner) {
        cli_copy(out, size, runner);
        return;
    }
#if defined(_WIN32)
    if (GetModuleFileNameA(NULL, out, (uint32_t)size) > 0)
        return;
#elif defined(__APPLE__)
    uint32_t length = (uint32_t)size;
    if (_NSGetExecutablePath(out, &length) == 0)
        return;
#else
    ssize_t length = readlink("/proc/self/exe", out, size - 1);
    if (length > 0) {
        out[length] = '\0';
        return;
    }
#endif
    cli_copy(out, size, g_cli_program);
}

#if defined(_WIN32)
static int cli_spawn_runtime(char **child_args, const char *log_path, long *pid_out)
{
    /* The child inherits the parent's standard handles, so the log is opened
     * over stdout/stderr for the spawn only. */
    int saved_out = _dup(_fileno(stdout));
    int saved_err = _dup(_fileno(stderr));
    FILE *log_file = fopen(log_path, "w");
    int log_descriptor = log_file ? _fileno(log_file) : -1;
    if (log_descriptor >= 0) {
        _dup2(log_descriptor, _fileno(stdout));
        _dup2(log_descriptor, _fileno(stderr));
    }
    intptr_t child = _spawnv(_P_NOWAIT, child_args[0], (const char * const *)child_args);
    fflush(stdout);
    if (saved_out >= 0) {
        _dup2(saved_out, _fileno(stdout));
        _close(saved_out);
    }
    if (saved_err >= 0) {
        _dup2(saved_err, _fileno(stderr));
        _close(saved_err);
    }
    if (log_file)
        fclose(log_file);
    if (child < 0)
        return -1;
    CliHandle handle = (CliHandle)child;
    *pid_out = (long)GetProcessId(handle);
    CloseHandle(handle);
    return 0;
}

static int cli_follow_log(const char *log_path, long pid)
{
    FILE *log_file = NULL;
    for (int attempts = 0; attempts < 200 && !log_file; attempts++) {
        log_file = fopen(log_path, "rb");
        if (!log_file) {
            if (!process_alive(pid))
                return 0;
            cli_sleep_ms(20);
        }
    }
    if (!log_file)
        return 0;
    char buffer[4096];
    for (;;) {
        clearerr(log_file);
        size_t got = fread(buffer, 1, sizeof(buffer), log_file);
        if (got > 0) {
            fwrite(buffer, 1, got, stdout);
            fflush(stdout);
        }
        if (!process_alive(pid)) {
            for (;;) {
                clearerr(log_file);
                got = fread(buffer, 1, sizeof(buffer), log_file);
                if (got == 0)
                    break;
                fwrite(buffer, 1, got, stdout);
            }
            fflush(stdout);
            fclose(log_file);
            return 0;
        }
        cli_sleep_ms(50);
    }
}
#else
static int cli_spawn_runtime(char **child_args, const char *log_path, long *pid_out)
{
    pid_t child = fork();
    if (child < 0)
        return -1;
    if (child == 0) {
        setsid();
        int log_descriptor = open(log_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        int null_descriptor = open("/dev/null", O_RDONLY);
        if (null_descriptor >= 0) {
            dup2(null_descriptor, STDIN_FILENO);
            close(null_descriptor);
        }
        if (log_descriptor >= 0) {
            dup2(log_descriptor, STDOUT_FILENO);
            dup2(log_descriptor, STDERR_FILENO);
            close(log_descriptor);
        }
        execv(child_args[0], child_args);
        fprintf(stderr, "igi1vm: cannot launch %s: %s\n", child_args[0], strerror(errno));
        _exit(127);
    }
    *pid_out = (long)child;
    return 0;
}

static int cli_follow_log(const char *log_path, long pid)
{
    int descriptor = -1;
    for (int attempts = 0; attempts < 200 && descriptor < 0; attempts++) {
        descriptor = open(log_path, O_RDONLY);
        if (descriptor >= 0)
            break;
        int status = 0;
        if (waitpid((pid_t)pid, &status, WNOHANG) == (pid_t)pid)
            return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        if (!process_alive(pid))
            return 0;
        cli_sleep_ms(20);
    }
    if (descriptor < 0)
        return 0;
    char buffer[4096];
    for (;;) {
        ssize_t got = read(descriptor, buffer, sizeof(buffer));
        if (got > 0) {
            fwrite(buffer, 1, (size_t)got, stdout);
            fflush(stdout);
            continue;
        }
        int status = 0;
        int finished = 0;
        pid_t waited = waitpid((pid_t)pid, &status, WNOHANG);
        if (waited == (pid_t)pid)
            finished = 1;
        else if (waited < 0 && !process_alive(pid))
            finished = 1;
        if (finished) {
            for (;;) {
                got = read(descriptor, buffer, sizeof(buffer));
                if (got <= 0)
                    break;
                fwrite(buffer, 1, (size_t)got, stdout);
            }
            fflush(stdout);
            close(descriptor);
            return (waited == (pid_t)pid && WIFEXITED(status)) ? WEXITSTATUS(status) : 0;
        }
        cli_sleep_ms(50);
    }
}
#endif

static int runtime_cli_start(const RuntimeCliOptions *options, int follow_logs)
{
    if (!cli_name_valid(options->name)) {
        fprintf(stderr, "igi1vm: invalid runtime name '%s' (use letters, digits, '.', '-' or '_')\n",
                options->name);
        return 2;
    }
    RuntimeInstance existing;
    if (instance_load(options->name, &existing)) {
        int starting = strcmp(existing.state, "starting") == 0 &&
                       time(NULL) - existing.started < 10;
        instance_refresh(&existing);
        if (starting || strcmp(existing.state, "running") == 0 || strcmp(existing.state, "paused") == 0) {
            fprintf(stderr, "igi1vm: runtime '%s' is already running (pid %ld)\n",
                    options->name, existing.pid);
            return 1;
        }
    }

    char game_dir[CLI_PATH_MAX];
    if (options->game_dir[0])
        cli_copy(game_dir, sizeof(game_dir), options->game_dir);
    else
        cli_game_dir_default(game_dir, sizeof(game_dir));
    cli_absolute_path(game_dir, game_dir, sizeof(game_dir));

    char ini_path[CLI_PATH_MAX];
    if (options->ini_path[0]) {
        if (!cli_file_exists(options->ini_path)) {
            fprintf(stderr, "igi1vm: ini file not found: %s\n", options->ini_path);
            return 2;
        }
        cli_copy(ini_path, sizeof(ini_path), options->ini_path);
    } else if (!cli_find_ini(game_dir, NULL, ini_path, sizeof(ini_path))) {
        fprintf(stderr, "igi1vm: no igi1vm.ini in %s (or the working directory)\n", game_dir);
        return 2;
    }
    cli_absolute_path(ini_path, ini_path, sizeof(ini_path));

    char capture_path[CLI_PATH_MAX];
    cli_absolute_path(options->capture, capture_path, sizeof(capture_path));

    char shadow_path[CLI_PATH_MAX];
    cli_absolute_path(options->shadow, shadow_path, sizeof(shadow_path));
    if (shadow_path[0] && !cli_is_directory(shadow_path)) {
        fprintf(stderr, "igi1vm: shadow directory not found: %s\n", shadow_path);
        return 2;
    }

    RtVmSection sections[RT_VM_MAX_SECTIONS];
    char active[CLI_NAME_MAX] = "";
    int section_count = rt_vm_scan(ini_path, sections, RT_VM_MAX_SECTIONS, active, sizeof(active));
    if (section_count < 0) {
        fprintf(stderr, "igi1vm: %s\n", rt_vm_error());
        return 2;
    }
    int section_found = 0;
    for (int index = 0; index < section_count; index++)
        if (strcmp(sections[index].name, options->name) == 0)
            section_found = 1;
    if (!section_found) {
        fprintf(stderr, "igi1vm: runtime '%s' is not in %s; available:", options->name, ini_path);
        for (int index = 0; index < section_count; index++)
            fprintf(stderr, " %s", sections[index].name);
        fprintf(stderr, "\n");
        return 2;
    }

    RuntimeInstance instance;
    memset(&instance, 0, sizeof(instance));
    cli_copy(instance.name, sizeof(instance.name), options->name);
    cli_copy(instance.mode, sizeof(instance.mode), cli_mode_name(options->console_mode));
    cli_copy(instance.state, sizeof(instance.state), "starting");
    cli_copy(instance.capture, sizeof(instance.capture), capture_path);
    cli_copy(instance.game_dir, sizeof(instance.game_dir), game_dir);
    cli_copy(instance.ini_path, sizeof(instance.ini_path), ini_path);
    cli_copy(instance.shadow, sizeof(instance.shadow), shadow_path);
    instance.frames = options->frames;
    instance.started = (long)time(NULL);
    if (instance_save(&instance) != 0) {
        fprintf(stderr, "igi1vm: cannot write the instance record for '%s'\n", options->name);
        return 1;
    }

    char log_path[CLI_PATH_MAX];
    if (cli_instance_path(options->name, "log", log_path, sizeof(log_path)) != 0) {
        fprintf(stderr, "igi1vm: cannot resolve the state directory\n");
        return 1;
    }

    char self[CLI_PATH_MAX];
    cli_self_path(self, sizeof(self));
    char frames_text[32];
    const char *child_args[24];
    int child_count = 0;
    child_args[child_count++] = self;
    child_args[child_count++] = "__runtime-run";
    child_args[child_count++] = options->name;
    child_args[child_count++] = "--mode";
    child_args[child_count++] = cli_mode_name(options->console_mode);
    child_args[child_count++] = "--game-dir";
    child_args[child_count++] = game_dir;
    child_args[child_count++] = "--ini";
    child_args[child_count++] = ini_path;
    if (options->frames > 0) {
        snprintf(frames_text, sizeof(frames_text), "%d", options->frames);
        child_args[child_count++] = "--frames";
        child_args[child_count++] = frames_text;
    }
    if (capture_path[0]) {
        child_args[child_count++] = "--capture";
        child_args[child_count++] = capture_path;
    }
    if (shadow_path[0]) {
        child_args[child_count++] = "--shadow";
        child_args[child_count++] = shadow_path;
    }
    if (options->script[0]) {
        child_args[child_count++] = "--script";
        child_args[child_count++] = options->script;
    }
    if (options->level > 0) {
        snprintf(frames_text, sizeof(frames_text), "%d", options->level);
        child_args[child_count++] = "--level";
        child_args[child_count++] = frames_text;
    }
    child_args[child_count++] = "--logs";
    child_args[child_count] = NULL;

    long child_pid = 0;
    if (cli_spawn_runtime((char **)child_args, log_path, &child_pid) != 0) {
        fprintf(stderr, "igi1vm: cannot launch the runtime for '%s'\n", options->name);
        cli_copy(instance.state, sizeof(instance.state), "exited");
        instance_save(&instance);
        return 1;
    }
    instance.pid = child_pid;
    cli_copy(instance.state, sizeof(instance.state), "running");
    if (instance_save(&instance) != 0) {
        /* Ownership could not be recorded: the child would be unreachable. */
        process_signal(child_pid, CLI_PROCESS_STOP);
        fprintf(stderr, "igi1vm: cannot record the running instance for '%s'\n", options->name);
        return 1;
    }

    printf("runtime '%s' started (pid %ld, mode %s, section '%s', frames %d)\n",
           options->name, child_pid, instance.mode, options->name, options->frames);
    if (capture_path[0])
        printf("  capture: %s\n", capture_path);
    if (shadow_path[0])
        printf("  shadow: %s\n", shadow_path);
    printf("  log: %s\n", log_path);
    fflush(stdout);
    if (!follow_logs)
        return 0;
    return cli_follow_log(log_path, child_pid);
}

static int runtime_cli_stop(const char *name)
{
    RuntimeInstance instance;
    if (!instance_load(name, &instance)) {
        printf("runtime '%s' is not running\n", name);
        return 0;
    }
    instance_refresh(&instance);
    if (instance.pid == 0 || !process_alive(instance.pid)) {
        printf("runtime '%s' is not running (last state: %s)\n", name, instance.state);
        return 0;
    }
    long pid = instance.pid;
    process_signal(pid, CLI_PROCESS_STOP);
    for (int attempt = 0; attempt < 60 && process_alive(pid); attempt++)
        cli_sleep_ms(50);
    if (process_alive(pid)) {
        process_signal(pid, CLI_PROCESS_KILL);
        for (int attempt = 0; attempt < 20 && process_alive(pid); attempt++)
            cli_sleep_ms(50);
    }
    cli_copy(instance.state, sizeof(instance.state), "stopped");
    instance.pid = 0;
    instance_save(&instance);
    printf("runtime '%s' stopped (pid %ld)\n", name, pid);
    return 0;
}

static int runtime_cli_pause(const char *name, int resume)
{
    RuntimeInstance instance;
    if (!instance_load(name, &instance)) {
        fprintf(stderr, "igi1vm: runtime '%s' is not running\n", name);
        return 1;
    }
    instance_refresh(&instance);
    if (instance.pid == 0 || !process_alive(instance.pid)) {
        fprintf(stderr, "igi1vm: runtime '%s' is not running\n", name);
        return 1;
    }
    if (strcmp(instance.state, "paused") == 0 && !resume) {
        printf("runtime '%s' is already paused (pid %ld)\n", name, instance.pid);
        return 0;
    }
    if (process_signal(instance.pid, resume ? CLI_PROCESS_RESUME : CLI_PROCESS_PAUSE) != 0) {
        fprintf(stderr, "igi1vm: cannot %s runtime '%s' (pid %ld)\n",
                resume ? "resume" : "pause", name, instance.pid);
        return 1;
    }
    cli_copy(instance.state, sizeof(instance.state), resume ? "running" : "paused");
    instance_save(&instance);
    printf("runtime '%s' %s (pid %ld)\n", name, resume ? "resumed" : "paused", instance.pid);
    return 0;
}

static int runtime_cli_restart(RuntimeCliOptions *options, int follow_logs)
{
    RuntimeInstance previous;
    int have_previous = instance_load(options->name, &previous);
    if (have_previous) {
        instance_refresh(&previous);
        if (!options->mode_given && previous.mode[0])
            options->console_mode = strcmp(previous.mode, "console") == 0;
        if (options->frames == 0)
            options->frames = previous.frames;
        if (!options->capture[0])
            cli_copy(options->capture, sizeof(options->capture), previous.capture);
        if (!options->game_dir[0])
            cli_copy(options->game_dir, sizeof(options->game_dir), previous.game_dir);
        if (!options->ini_path[0])
            cli_copy(options->ini_path, sizeof(options->ini_path), previous.ini_path);
        if (!options->shadow[0])
            cli_copy(options->shadow, sizeof(options->shadow), previous.shadow);
        runtime_cli_stop(options->name);
    }
    return runtime_cli_start(options, follow_logs);
}

/* ---- help / version / inspect ------------------------------------------- */

static void runtime_cli_usage(FILE *stream)
{
    fprintf(stream,
        "igi1vm %s — Project I.G.I. VM Runtime host and toolchain\n"
        "\n"
        "The VM Runtime has two modes:\n"
        "  console  the same run with no UI window, logs only (default)\n"
        "  game     the real game running with the edited files from the shadow directory\n"
        "\n"
        "Runtime lifecycle:\n"
        "  igi1vm start runtime <name> [--mode console|game] [--frames N] [--logs]\n"
        "                              [--capture out.png]\n"
        "  igi1vm ps                        instances with their state, mode and pid\n"
        "  igi1vm stop runtime <name>\n"
        "  igi1vm restart runtime <name>\n"
        "  igi1vm pause runtime <name>\n"
        "  igi1vm resume runtime <name>\n"
        "  igi1vm runtime list              what the ini offers (alias --list-viewer)\n"
        "  runtime-game / runtime-console are aliases for --mode game / --mode console\n"
        "\n"
        "Viewer (single process, foreground):\n"
        "  igi1 <game path> --viewer <name> [--capture out.png] [--frames N] [--logs]\n"
        "\n"
        "Section kinds (the runtime picks the view from the section's kind):\n"
        "  model   3D view of the model, free camera, no HUD\n"
        "  hud     the game's health bar and weapon/ammo, no 3D view\n"
        "  human   the player model, shown as a model view\n"
        "  sound   play the sound, nothing drawn\n"
        "  status  the status message\n"
        "  script  run the section's script, then show its asset\n"
        "  game    the playable game: level, input, the game's own 30 fps loop\n"
        "\n"
        "Options:\n"
        "  --frames N        frame budget; the runtime exits on its own after N frames\n"
        "  --capture FILE    save the last presented frame (PNG; .png is implied)\n"
        "  --logs            follow the runtime log on stdout (--logs--info / --info)\n"
        "  --game-dir DIR    game folder (default: IGI_PATH / IGI_DIR)\n"
        "  --ini FILE        the igi1vm.ini to read the runtime sections from\n"
        "  --shadow DIR      script shadow directory: an edited copy of a game file\n"
        "                    at the same relative path wins over the install's copy\n"
        "  --script FILE     compiled script the viewer runs before its frame loop\n"
        "  --level N         kind = game: the mission to play (overrides the section's level)\n"
        "  --mode game|console  VM Runtime mode (default console: no UI window,\n"
        "                      logs only; game opens the runtime's window)\n"
        "  --game            alias for --mode game\n"
        "  --console         alias for --mode console\n"
        "\n"
        "Other commands:\n"
        "  igi1vm inspect <file.qvm>        print a QVM image's header and tables\n"
        "  igi1vm version                   print the version\n"
        "  igi1vm help                      this message\n",
        IGI_PORT_VERSION);
}

static uint32_t cli_read_u32(const uint8_t *bytes, size_t offset)
{
    return (uint32_t)bytes[offset] | ((uint32_t)bytes[offset + 1] << 8) |
           ((uint32_t)bytes[offset + 2] << 16) | ((uint32_t)bytes[offset + 3] << 24);
}

static uint32_t cli_instruction_length(const uint8_t *code, uint32_t pc, uint32_t code_size)
{
    if (pc >= code_size)
        return 0;
    uint8_t opcode = code[pc];
    switch (opcode) {
    case 0x02: case 0x05: case 0x06: case 0x08: case 0x0b: case 0x0c:
    case 0x14: case 0x15: case 0x16: case 0x2f:
        return pc + 5 <= code_size ? 5 : 0;
    case 0x03: case 0x09: case 0x0d:
        return pc + 2 <= code_size ? 2 : 0;
    case 0x04: case 0x0a: case 0x0e:
        return pc + 3 <= code_size ? 3 : 0;
    case 0x07: {
        uint32_t cursor = pc + 1;
        while (cursor < code_size && code[cursor] != '\0')
            cursor++;
        return cursor < code_size ? cursor - pc + 1 : 0;
    }
    case 0x18: {
        if (pc + 5 > code_size)
            return 0;
        uint32_t count = cli_read_u32(code, (size_t)pc + 1);
        if (count > (code_size - pc - 5) / 4)
            return 0;
        return 5 + 4 * count;
    }
    default:
        return 1;
    }
}

/* igi1vm inspect <file.qvm>: the QVM (LOOP) image header, string and identifier
 * tables and the instruction count, read without booting the game. */
static int runtime_cli_inspect(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "igi1vm: cannot open %s\n", path);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (file_size < 60) {
        fclose(file);
        fprintf(stderr, "igi1vm: '%s' is not a QVM image (expected LOOP header)\n", path);
        return 1;
    }
    uint8_t *bytes = malloc((size_t)file_size);
    if (!bytes) {
        fclose(file);
        fprintf(stderr, "igi1vm: out of memory reading %s\n", path);
        return 1;
    }
    if (fread(bytes, 1, (size_t)file_size, file) != (size_t)file_size) {
        free(bytes);
        fclose(file);
        fprintf(stderr, "igi1vm: cannot read %s\n", path);
        return 1;
    }
    fclose(file);
    if (memcmp(bytes, "LOOP", 4) != 0) {
        free(bytes);
        fprintf(stderr, "igi1vm: '%s' is not a QVM image (expected LOOP header)\n", path);
        return 1;
    }
    uint32_t major = cli_read_u32(bytes, 4);
    uint32_t minor = cli_read_u32(bytes, 8);
    uint32_t size_itable = cli_read_u32(bytes, 0x14);
    uint32_t size_ivalue = cli_read_u32(bytes, 0x18);
    uint32_t size_stable = cli_read_u32(bytes, 0x24);
    uint32_t size_svalue = cli_read_u32(bytes, 0x28);
    uint32_t code_offset = cli_read_u32(bytes, 0x2c);
    uint32_t code_size = cli_read_u32(bytes, 0x30);

    printf("QVM image: %s\n", path);
    printf("  file size: %ld bytes\n", file_size);
    printf("  header: LOOP version %u.%u\n", major, minor);
    printf("  code: offset=%u size=%u\n", code_offset, code_size);
    printf("  identifier data: offsets=%u bytes, text=%u bytes\n", size_itable, size_ivalue);
    printf("  string data: offsets=%u bytes, text=%u bytes\n", size_stable, size_svalue);
    if ((size_t)code_offset + code_size <= (size_t)file_size) {
        const uint8_t *code = bytes + code_offset;
        uint32_t pc = 0, instructions = 0;
        while (pc < code_size) {
            uint32_t step = cli_instruction_length(code, pc, code_size);
            if (step == 0 || pc + step > code_size)
                break;
            instructions++;
            pc += step;
        }
        printf("  instructions: %u (decoded %u of %u bytes)\n", instructions, pc, code_size);
    }
    free(bytes);
    return 0;
}

/* ---- command-line parsing ----------------------------------------------- */

static int cli_flag_is_logs(const char *argument)
{
    return strcmp(argument, "--logs") == 0 || strcmp(argument, "--logs--info") == 0 ||
           strcmp(argument, "--info") == 0;
}

static int cli_flag_is_mode_word(const char *argument)
{
    return strcmp(argument, "runtime") == 0 || strcmp(argument, "runtime-game") == 0 ||
           strcmp(argument, "runtime-console") == 0;
}

/* Reads the value of `--name VALUE` or `--name=VALUE`; returns 1 and advances
 * *index when the token was that option. */
static int cli_take_value(char **argv, int argc, int *index, const char *name, const char **value)
{
    const char *argument = argv[*index];
    size_t length = strlen(name);
    if (strcmp(argument, name) == 0) {
        if (*index + 1 < argc) {
            *value = argv[++(*index)];
            return 1;
        }
        *value = "";
        return 1;
    }
    if (strncmp(argument, name, length) == 0 && argument[length] == '=') {
        *value = argument + length + 1;
        return 1;
    }
    return 0;
}

/* One lifecycle command (start/stop/restart/pause/resume). */
static int cli_lifecycle(int argc, char **argv, const char *command)
{
    RuntimeCliOptions options;
    memset(&options, 0, sizeof(options));
    options.console_mode = 1;   /* console is the default VM Runtime mode */
    int follow_logs = 0;
    int index = 2;
    if (index < argc && cli_flag_is_mode_word(argv[index])) {
        if (strcmp(argv[index], "runtime-game") == 0) {
            options.console_mode = 0;
            options.mode_given = 1;
        } else if (strcmp(argv[index], "runtime-console") == 0) {
            options.console_mode = 1;
            options.mode_given = 1;
        }
        index++;
    }
    while (index < argc) {
        const char *argument = argv[index];
        const char *value = NULL;
        if (cli_take_value(argv, argc, &index, "--frames", &value)) {
            options.frames = atoi(value);
        } else if (cli_take_value(argv, argc, &index, "--capture", &value)) {
            cli_copy(options.capture, sizeof(options.capture), value);
        } else if (cli_take_value(argv, argc, &index, "--game-dir", &value)) {
            cli_copy(options.game_dir, sizeof(options.game_dir), value);
        } else if (cli_take_value(argv, argc, &index, "--dir", &value)) {
            cli_copy(options.game_dir, sizeof(options.game_dir), value);
        } else if (cli_take_value(argv, argc, &index, "--ini", &value)) {
            cli_copy(options.ini_path, sizeof(options.ini_path), value);
        } else if (cli_take_value(argv, argc, &index, "--shadow", &value)) {
            cli_copy(options.shadow, sizeof(options.shadow), value);
        } else if (cli_take_value(argv, argc, &index, "--script", &value)) {
            cli_copy(options.script, sizeof(options.script), value);
        } else if (cli_take_value(argv, argc, &index, "--level", &value)) {
            options.level = atoi(value);
        } else if (cli_take_value(argv, argc, &index, "--mode", &value)) {
            if (cli_mode_parse(value, &options.console_mode) != 0) {
                fprintf(stderr, "igi1vm: unknown mode '%s' (game or console)\n", value);
                return 2;
            }
            options.mode_given = 1;
        } else if (cli_flag_is_logs(argument)) {
            follow_logs = 1;
        } else if (strcmp(argument, "--game") == 0) {
            options.console_mode = 0;
            options.mode_given = 1;
        } else if (strcmp(argument, "--console") == 0) {
            options.console_mode = 1;
            options.mode_given = 1;
        } else if (argument[0] == '-' && argument[1]) {
            fprintf(stderr, "igi1vm: unknown option '%s'\n", argument);
            return 2;
        } else if (!options.name[0]) {
            cli_copy(options.name, sizeof(options.name), argument);
        } else if (!options.game_dir[0]) {
            cli_copy(options.game_dir, sizeof(options.game_dir), argument);
        } else {
            fprintf(stderr, "igi1vm: unexpected argument '%s'\n", argument);
            return 2;
        }
        index++;
    }

    /* A restart inherits the recorded game directory, so only name the
     * default here when the ini has to be read to resolve the instance name. */
    char lookup_dir[CLI_PATH_MAX];
    if (options.game_dir[0])
        cli_copy(lookup_dir, sizeof(lookup_dir), options.game_dir);
    else
        cli_game_dir_default(lookup_dir, sizeof(lookup_dir));

    /* The name may be omitted when the ini has a [runtime] active default. */
    if (!options.name[0]) {
        char ini_path[CLI_PATH_MAX];
        if (cli_find_ini(lookup_dir, options.ini_path, ini_path, sizeof(ini_path))) {
            RtVmSection sections[RT_VM_MAX_SECTIONS];
            char active[CLI_NAME_MAX] = "";
            if (rt_vm_scan(ini_path, sections, RT_VM_MAX_SECTIONS, active, sizeof(active)) > 0)
                cli_copy(options.name, sizeof(options.name), active);
        }
        if (!options.name[0]) {
            fprintf(stderr, "igi1vm: %s requires a runtime name (e.g. 'igi1vm %s runtime human')\n",
                    command, command);
            return 2;
        }
    }

    if (strcmp(command, "start") == 0)
        return runtime_cli_start(&options, follow_logs);
    if (strcmp(command, "restart") == 0)
        return runtime_cli_restart(&options, follow_logs);
    if (strcmp(command, "stop") == 0)
        return runtime_cli_stop(options.name);
    if (strcmp(command, "pause") == 0)
        return runtime_cli_pause(options.name, 0);
    if (strcmp(command, "resume") == 0)
        return runtime_cli_pause(options.name, 1);
    return 2;
}

/* Consumes the viewer options out of argv, leaving the ordinary boot tokens
 * (the game folder, --config, --trace-native, guest arguments) in order. */
static void cli_parse_viewer(int *argc_io, char ***argv_io)
{
    int argc = *argc_io;
    char **argv = *argv_io;
    char **kept = argv;
    int kept_count = 1;
    int have_dir = 0;
    for (int index = 1; index < argc; index++) {
        const char *argument = argv[index];
        const char *value = NULL;
        if (strcmp(argument, "--viewer") == 0) {
            g_cli_requested = 1;
            if (index + 1 < argc && argv[index + 1][0] != '-' &&
                !(cli_is_directory(argv[index + 1]) && !have_dir)) {
                cli_copy(g_cli_section, sizeof(g_cli_section), argv[++index]);
                g_cli_section_given = 1;
            }
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--viewer", &value)) {
            g_cli_requested = 1;
            if (value && *value) {
                cli_copy(g_cli_section, sizeof(g_cli_section), value);
                g_cli_section_given = 1;
            }
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--runtime", &value)) {
            g_cli_requested = 1;
            if (value && *value) {
                cli_copy(g_cli_section, sizeof(g_cli_section), value);
                g_cli_section_given = 1;
            }
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--capture", &value)) {
            cli_copy(g_cli_capture, sizeof(g_cli_capture), value);
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--frames", &value)) {
            g_cli_frames = atoi(value);
            if (g_cli_frames < 0)
                g_cli_frames = 0;
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--game-dir", &value)) {
            cli_copy(g_cli_game_dir, sizeof(g_cli_game_dir), value);
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--dir", &value)) {
            cli_copy(g_cli_game_dir, sizeof(g_cli_game_dir), value);
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--ini", &value)) {
            cli_copy(g_cli_ini_path, sizeof(g_cli_ini_path), value);
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--shadow", &value)) {
            cli_absolute_path(value, g_cli_shadow, sizeof(g_cli_shadow));
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--script", &value)) {
            cli_copy(g_cli_script, sizeof(g_cli_script), value);
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--level", &value)) {
            g_cli_level = atoi(value);
            if (g_cli_level < 0)
                g_cli_level = 0;
            continue;
        }
        if (cli_take_value(argv, argc, &index, "--mode", &value)) {
            if (cli_mode_parse(value, &g_cli_console_mode) != 0) {
                fprintf(stderr, "igi1vm: unknown mode '%s' (game or console)\n", value);
                return;
            }
            g_cli_mode_given = 1;
            continue;
        }
        if (cli_flag_is_logs(argument)) {
            g_cli_logs = 1;
            continue;
        }
        if (strcmp(argument, "--game") == 0) {
            g_cli_console_mode = 0;
            g_cli_mode_given = 1;
            continue;
        }
        if (strcmp(argument, "--console") == 0) {
            g_cli_console_mode = 1;
            g_cli_mode_given = 1;
            continue;
        }
        if (argument[0] != '-' && kept_count == 1)
            have_dir = 1;
        kept[kept_count++] = argv[index];
    }
    kept[kept_count] = NULL;
    *argc_io = kept_count;
    *argv_io = kept;
}

int runtime_cli_main(int *argc_io, char ***argv_io)
{
    int argc = argc_io ? *argc_io : 0;
    char **argv = argv_io ? *argv_io : NULL;
    if (argc <= 0 || !argv)
        return -1;
    cli_copy(g_cli_program, sizeof(g_cli_program), argv[0]);

    if (argc >= 2) {
        const char *command = argv[1];
        if (strcmp(command, "help") == 0 || strcmp(command, "--help") == 0 || strcmp(command, "-h") == 0) {
            runtime_cli_usage(stdout);
            return 0;
        }
        if (strcmp(command, "version") == 0 || strcmp(command, "-V") == 0) {
            printf("igi1vm %s\n", IGI_PORT_VERSION);
            return 0;
        }
        if (strcmp(command, "ps") == 0 || strcmp(command, "status") == 0)
            return runtime_cli_ps();
        if (strcmp(command, "start") == 0 || strcmp(command, "stop") == 0 ||
            strcmp(command, "restart") == 0 || strcmp(command, "pause") == 0 ||
            strcmp(command, "resume") == 0)
            return cli_lifecycle(argc, argv, command);
        if (strcmp(command, "--list-viewer") == 0 || strcmp(command, "list-viewer") == 0)
            return cli_list_command(argc, argv);
        if (strcmp(command, "runtime") == 0) {
            if (argc >= 3 && strcmp(argv[2], "list") == 0)
                return cli_list_command(argc, argv);
            fprintf(stderr, "igi1vm: unknown command 'runtime %s' (did you mean 'runtime list' or "
                            "'start runtime <name>'?)\n", argc >= 3 ? argv[2] : "");
            return 2;
        }
        if (strcmp(command, "inspect") == 0) {
            if (argc < 3) {
                fprintf(stderr, "igi1vm: inspect requires a .qvm file\n");
                return 2;
            }
            return runtime_cli_inspect(argv[2]);
        }
        if (strcmp(command, "compile") == 0 || strcmp(command, "decompile") == 0 ||
            strcmp(command, "run") == 0) {
            fprintf(stderr, "igi1vm: '%s' belongs to the stand-alone QVM toolchain "
                            "(heaven-hm/project-igi-vm); this binary hosts the VM Runtime\n", command);
            return 2;
        }
        if (strcmp(command, "__runtime-run") == 0) {
            g_cli_requested = 1;
            cli_copy(g_cli_instance_name, sizeof(g_cli_instance_name), argc >= 3 ? argv[2] : "");
            if (g_cli_instance_name[0]) {
                /* Held until the process exits: the instance's identity. */
                static int lock_descriptor = -1;
                lock_descriptor = cli_lock_acquire(g_cli_instance_name);
                (void)lock_descriptor;
            }
            atexit(cli_child_atexit);
            /* Drop the internal marker and section name, then parse the rest as
             * the viewer's own options. */
            char **kept = argv;
            int kept_count = 1;
            int start_index = 3;
            if (argc >= 3 && argv[2][0] != '-') {
                cli_copy(g_cli_section, sizeof(g_cli_section), argv[2]);
                g_cli_section_given = 1;
            } else {
                start_index = 2;
            }
            for (int index = start_index; index < argc; index++)
                kept[kept_count++] = argv[index];
            kept[kept_count] = NULL;
            int child_argc = kept_count;
            char **child_argv = kept;
            cli_parse_viewer(&child_argc, &child_argv);
            *argc_io = child_argc;
            *argv_io = child_argv;
            return -1;
        }
    }

    cli_parse_viewer(argc_io, argv_io);
    return -1;
}
