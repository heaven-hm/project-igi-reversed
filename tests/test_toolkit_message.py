"""Tests for the toolkit message box UI hook (runtime/src/toolkit_message.c).

The recovered App_MessageBox calls toolkit_message_box_show, which returns 0
while the toolkit is off (so the retail MessageBoxA path stays unchanged) and
forwards the formatted text to the host platform dialog when it is on.  The
test compiles the module with a stub platform message box and asserts both
states, the warning/error classification, and the log marker.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "toolkit.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;
RuntimeConfig g_rt_config;

/* A small fake guest heap so the status feedback can place its text. */
static unsigned char fake_heap[8192];
static uint32_t fake_heap_used;
static uint32_t fake_guest_base = 0x00300000u;

int Guest_MemoryAvailable(void) { return 1; }
uint32_t Guest_GameRoot(void) { return 0x00500000u; }
int Guest_MemoryWriteString(uint32_t address, uint32_t size, const char *text)
{
    if (address < fake_guest_base)
        return 0;
    uint32_t offset = address - fake_guest_base;
    if (offset >= sizeof(fake_heap))
        return 0;
    snprintf((char *)(fake_heap + offset), size > sizeof(fake_heap) - offset ? sizeof(fake_heap) - offset : size,
             "%s", text ? text : "");
    return 1;
}
uint32_t scratch_alloc_permanent(uint32_t size, uint32_t align)
{
    (void)align;
    uint32_t address = fake_guest_base + fake_heap_used;
    fake_heap_used += (size + 15u) & ~15u;
    if (fake_heap_used > sizeof(fake_heap))
        return 0;
    return address;
}

static char log_output[4096];
static size_t log_used;

void rt_log_cat_now(RtLogCat cat, RtLogSev sev, const char *fmt, ...)
{
    (void)cat; (void)sev;
    va_list arguments;
    va_start(arguments, fmt);
    int written = vsnprintf(log_output + log_used, sizeof(log_output) - log_used, fmt, arguments);
    va_end(arguments);
    if (written > 0) {
        size_t room = sizeof(log_output) - log_used;
        log_used += (size_t)written < room ? (size_t)written : room - 1u;
        if (log_used + 1u < sizeof(log_output))
            log_output[log_used++] = '\n';
    }
}

static int dialog_calls;
static int last_warning;
static char last_title[64];
static char last_text[512];

static uint32_t status_call_address;
static int status_call_arguments;
static uint32_t status_call_argument0;
static char last_guest_text[256];

static Ctx fake_context;
Ctx *rt_current_ctx(void) { return &fake_context; }
uint32_t guest_call(Ctx *context, uint32_t function_address, int argument_count,
                    const uint32_t *arguments)
{
    (void)context;
    status_call_address = function_address;
    status_call_arguments = argument_count;
    status_call_argument0 = (arguments && argument_count > 0) ? arguments[0] : 0;
    if (arguments && argument_count > 1 && arguments[1] >= fake_guest_base) {
        uint32_t offset = arguments[1] - fake_guest_base;
        if (offset < sizeof(fake_heap))
            snprintf(last_guest_text, sizeof(last_guest_text), "%s",
                     (const char *)(fake_heap + offset));
    }
    if (function_address == 0x004F0EE0u)
        return 0x00500000u;   /* Level_GetDynamic hands back the status owner */
    return 0;
}
uint32_t scratch_strdup_permanent(const char *text)
{
    snprintf(last_guest_text, sizeof(last_guest_text), "%s", text ? text : "");
    return 0x00100000u;
}
uint32_t src_symbol_address(const char *function_name)
{
    if (function_name && strcmp(function_name, "StatusMessageShow") == 0)
        return 0x00485970u;
    if (function_name && strcmp(function_name, "Level_GetDynamic") == 0)
        return 0x004F0EE0u;
    return 0;
}

int platform_message_box(const char *title, const char *text, int warning)
{
    dialog_calls++;
    last_warning = warning;
    snprintf(last_title, sizeof(last_title), "%s", title ? title : "");
    snprintf(last_text, sizeof(last_text), "%s", text ? text : "");
    return 1;
}

int main(void)
{
    int failures = 0;
    g_rt_config.toolkit_enabled = 0;
    if (toolkit_message_box_show("Fatal error:\n\nboom", "Innerloop", 0x10) != 0) {
        printf("FAIL: disabled toolkit must leave the retail path\n");
        failures++;
    }
    if (dialog_calls != 0) {
        printf("FAIL: disabled toolkit must not open a dialog\n");
        failures++;
    }

    g_rt_config.toolkit_enabled = 1;
    if (toolkit_message_box_show("Fatal error:\n\nboom", "Innerloop", 0x10) != 1) {
        printf("FAIL: enabled toolkit handles the message\n");
        failures++;
    }
    if (dialog_calls != 1 || last_warning != 0 || strcmp(last_title, "Innerloop") != 0 ||
        strcmp(last_text, "Fatal error:\n\nboom") != 0) {
        printf("FAIL: error dialog did not receive the text and title\n");
        failures++;
    }
    if (toolkit_message_box_show("Warning:\n\ndisk full", NULL, 0x10) != 1) {
        printf("FAIL: warning handled\n");
        failures++;
    }
    if (dialog_calls != 2 || last_warning != 1 || strcmp(last_title, "Project IGI") != 0) {
        printf("FAIL: warning classification and default title\n");
        failures++;
    }
    if (!strstr(log_output, "toolkit-message: warning box") ||
        !strstr(log_output, "toolkit-message: error box")) {
        printf("FAIL: log markers missing\n--- log ---\n%s\n", log_output);
        failures++;
    }
    g_rt_config.toolkit_enabled = 1;
    status_call_address = 0;
    status_call_arguments = 0;
    status_call_argument0 = 0;
    last_guest_text[0] = '\0';
    toolkit_status_message("God Mode: ON");
    if (status_call_address != 0x00485970u || status_call_arguments != 4 ||
        status_call_argument0 != 0x00500000u || strcmp(last_guest_text, "God Mode: ON") != 0) {
        printf("FAIL: status feedback did not call the recovered StatusMessageShow native\n");
        failures++;
    }
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("toolkit message checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_message_box_hook_is_gated_and_forwards_text(tmp_path: Path) -> None:
    source = tmp_path / "toolkit_message_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "toolkit_message_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-O1", "-o", str(binary), str(source),
            str(ROOT / "runtime" / "src" / "toolkit_message.c"),
            f"-I{ROOT / 'runtime' / 'include'}",
            f"-I{ROOT / 'shim' / 'include'}",
        ],
        check=True,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "toolkit message checks passed" in proc.stdout
