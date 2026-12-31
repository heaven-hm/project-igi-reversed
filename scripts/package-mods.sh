#!/usr/bin/env bash
# Package the reversed-mods build for release: one macOS arm64 zip and one
# Windows x86_64 zip, each holding the runtime binary/app, igi-mods.ini,
# igi-mods-commands.txt and a short README of keys and console commands.
#
# Usage:
#   scripts/package-mods.sh \
#     --macos-binary build-macos/igi1 \
#     --windows-binary build-windows/igi1.exe \
#     --sdl2-dll /path/to/SDL2.dll \
#     [--out ~/Downloads/IGI]
#
# The Windows directory also needs libwinpthread-1.dll from the mingw-w64
# toolchain; pass --pthread-dll to override the default lookup.
set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(tr -d '[:space:]' < "$ROOT/VERSION")"

MACOS_BINARY="${MACOS_BINARY:-$ROOT/build-macos/igi1}"
WINDOWS_BINARY="${WINDOWS_BINARY:-$ROOT/build-windows/igi1.exe}"
SDL2_DLL="${SDL2_DLL:-}"
PTHREAD_DLL="${PTHREAD_DLL:-}"
OUT_DIR="${OUT_DIR:-$HOME/Downloads/IGI}"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --macos-binary) MACOS_BINARY="$2"; shift 2 ;;
        --windows-binary) WINDOWS_BINARY="$2"; shift 2 ;;
        --sdl2-dll) SDL2_DLL="$2"; shift 2 ;;
        --pthread-dll) PTHREAD_DLL="$2"; shift 2 ;;
        --out) OUT_DIR="$2"; shift 2 ;;
        -h|--help) sed -n '2,17p' "$0"; exit 0 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
done

for required in "$MACOS_BINARY" "$WINDOWS_BINARY"; do
    if [[ ! -f "$required" ]]; then
        echo "missing binary: $required" >&2
        exit 1
    fi
done

if [[ -z "$SDL2_DLL" ]]; then
    for candidate in "$ROOT/build-windows/SDL2.dll" "$HOME/Downloads/IGI/SDL2.dll"; do
        if [[ -f "$candidate" ]]; then SDL2_DLL="$candidate"; break; fi
    done
fi
if [[ -z "$PTHREAD_DLL" ]]; then
    for candidate in \
        /opt/homebrew/x86_64-w64-mingw32/bin/libwinpthread-1.dll \
        /opt/homebrew/x86_64-w64-mingw32/lib/libwinpthread-1.dll \
        /usr/local/x86_64-w64-mingw32/bin/libwinpthread-1.dll \
        "$(dirname "$(command -v x86_64-w64-mingw32-gcc || true)")/libwinpthread-1.dll" \
        "$HOME/Downloads/IGI/libwinpthread-1.dll"; do
        if [[ -n "$candidate" && -f "$candidate" ]]; then PTHREAD_DLL="$candidate"; break; fi
    done
fi
for required in "$SDL2_DLL" "$PTHREAD_DLL"; do
    if [[ -z "$required" || ! -f "$required" ]]; then
        echo "missing Windows runtime DLL: ${required:-SDL2.dll/libwinpthread-1.dll}" >&2
        exit 1
    fi
done

STAGE="$(mktemp -d "${TMPDIR:-/tmp}/igi-mods-package.XXXXXX")"
trap 'rm -rf "$STAGE"' EXIT

write_mod_config() {
    local target="$1"
    cat > "$target" <<'EOF'
[execution]
mode = hybrid

[logging]
enabled = true
level = trace

; Log every executed recovered C11 native.
native_methods = true

; Keep unrelated call-trace channels disabled.
native_calls = true
guest_calls = false
dispatch = false

rendering = true
resources = false
memory = false
audio = false

player = true
movement = true
physics = true
collision = false
animation = false

inventory = true
log_delay = 0.1

[toolkit]
enabled = true
; Start in a window instead of borderless fullscreen (also IGI_WINDOWED=1).
windowed = false
menu_key = F8
overlay = true
overlay_key = F9
console = true
console_key = F10
console_file = igi-mods-commands.txt
capture = true
capture_key = F12
capture_dir = screenshots
state = false
state_file = savedstate.dat
EOF
}

write_mod_commands() {
    local target="$1"
    cat > "$target" <<'EOF'
health on
ammo on
slow off
EOF
}

write_mod_readme() {
    local target="$1"
    local platform="$2"
    cat > "$target" <<EOF
# Reversed Mods — Project IGI v1.0

Hybrid-mode runtime for the original US retail \`IGI.EXE\` with in-game mods,
a debug overlay, a command console and screenshot capture.

## Install

Extract this archive into the original IGI game folder, next to \`IGI.EXE\`.

- macOS arm64: double-click \`igi1-mods.app\`, or run
  \`igi1-mods.app/Contents/MacOS/igi1 [window] [level<N>] [game folder]\`.
  Starts fullscreen by default; \`window\` starts windowed and \`level5\` selects
  level 5, exactly like the retail command line.  \`igi-mods.ini\` and
  \`igi-mods-commands.txt\` sit next to the app.
- Windows x86_64: run \`igi1-mods.bat\` (sets \`IGI_CONFIG\` to \`igi-mods.ini\`).
  Keep \`SDL2.dll\` and \`libwinpthread-1.dll\` next to \`igi1.exe\`.

## Keys

| Key | Action |
| --- | --- |
| F8 | Open/close the Reversed Mods menu: Health, Ammo, Magz, Alarm, Camera, Slow Motion, Teleport, Add Weapon, Debug Overlay, Console, Resume |
| F9 | Toggle the debug overlay |
| F10 | Re-run \`igi-mods-commands.txt\` |
| F12 | Save a screenshot to \`screenshots/\` (the folder is created on demand) |
| \`~\` | Interactive console prompt: Enter runs the line, Esc closes, Up/Down walk history, Backspace edits |

## Console commands

| Command | Effect |
| --- | --- |
| \`help\` | List the commands |
| \`health on\|off\` | Health (health mode) |
| \`ammo on\|off\` | Unlimited ammo |
| \`magz on\|off\` | Unlimited magazines |
| \`alarm on\|off\` | Alarm system on/off (bare \`alarm\` reports the state) |
| \`camera on\|off\` | Security cameras on/off (bare \`camera\` reports the state) |
| \`slow <1..100>\|off\` | Slow motion percentage (off = 100%) |
| \`status\` | Show the current mod state |
| \`reset\` | Reset every mod to stock |
| \`teleport <x> <y> <z>\` | Teleport the player to world coordinates |
| \`add weapon <name> [amount]\` / \`weapon <id\|name> [amount]\` | Grant a real weapon by name (case-insensitive) or numeric id |
| \`warn <text>\` | Show a warning message box through the game's \`Warning_Show\` |
| \`error <text>\` | Show an error message box through the game's \`Error_Show\` |
| \`set <name> <value>\` / \`get <name>\` | Console variables |
| \`mem.read <address> [length]\` | Hex dump of guest memory (default 16 bytes, max 64) |
| \`mem.write <address> <value> [width]\` | Little-endian write, width 1, 2 or 4 (default 4) |
| \`call <native> [arg ...]\` | Call a registered C11 native by name or address |
| \`spawn\` | Not implemented yet |

Addresses are hex (with or without \`0x\`). \`igi-mods.ini\` controls the
toolkit switches and key names under \`[toolkit]\`; the commands in
\`igi-mods-commands.txt\` run once at startup and again when F10 is pressed.

Build ${platform} — version ${VERSION}-mods.
EOF
}

MAC_STAGE="$STAGE/macos"
WIN_STAGE="$STAGE/windows"
mkdir -p "$MAC_STAGE/igi1-mods.app/Contents/MacOS" "$WIN_STAGE"

cp "$MACOS_BINARY" "$MAC_STAGE/igi1-mods.app/Contents/MacOS/igi1-bin"
chmod 755 "$MAC_STAGE/igi1-mods.app/Contents/MacOS/igi1-bin"
cat > "$MAC_STAGE/igi1-mods.app/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleExecutable</key>
	<string>igi1</string>
	<key>CFBundleIdentifier</key>
	<string>org.igi.reversed.mods</string>
	<key>CFBundleName</key>
	<string>IGI Reversed Mods</string>
	<key>CFBundlePackageType</key>
	<string>APPL</string>
	<key>CFBundleShortVersionString</key>
	<string>${VERSION}-mods</string>
	<key>NSHighResolutionCapable</key>
	<true/>
</dict>
</plist>
EOF
cat > "$MAC_STAGE/igi1-mods.app/Contents/MacOS/igi1" <<'EOF'
#!/bin/bash
# Launcher for the reversed-mods build: ignores LaunchServices -psn args,
# finds the game folder, runs the runtime in hybrid mode with the mods ini.
# Every other argument (the retail "window" and "level<N>" tokens) is passed
# through unchanged for the game's own command-line parser.
HERE="$(cd "$(dirname "$0")/../../.." && pwd)"
GAME_DIR="${IGI_GAME_PATH:-$HERE}"
TOKENS=()
for arg in "$@"; do
  case "$arg" in
    -psn_*) ;;
    *) if [ -d "$arg" ]; then GAME_DIR="$arg"; else TOKENS+=("$arg"); fi ;;
  esac
done
export IGI_CONFIG="$GAME_DIR/igi-mods.ini"
LOG="$GAME_DIR/igi1-mods.log"
cd "$GAME_DIR" || exit 1
echo "=== $(date) launching $GAME_DIR ${TOKENS[*]}" >> "$LOG"
if [ -t 1 ]; then
  exec "$(dirname "$0")/igi1-bin" "$GAME_DIR" "${TOKENS[@]}" 2>&1 | tee -a "$LOG"
else
  exec "$(dirname "$0")/igi1-bin" "$GAME_DIR" "${TOKENS[@]}" >> "$LOG" 2>&1
fi
EOF
chmod 755 "$MAC_STAGE/igi1-mods.app/Contents/MacOS/igi1"
write_mod_config "$MAC_STAGE/igi-mods.ini"
write_mod_commands "$MAC_STAGE/igi-mods-commands.txt"
write_mod_readme "$MAC_STAGE/README.md" "macOS arm64"

cp "$WINDOWS_BINARY" "$WIN_STAGE/igi1.exe"
cp "$SDL2_DLL" "$WIN_STAGE/SDL2.dll"
cp "$PTHREAD_DLL" "$WIN_STAGE/libwinpthread-1.dll"
cat > "$WIN_STAGE/igi1-mods.bat" <<'EOF'
@echo off
setlocal
cd /d "%~dp0"
set "IGI_CONFIG=%~dp0igi-mods.ini"
start "" "%~dp0igi1.exe" "%~dp0" %*
EOF
write_mod_config "$WIN_STAGE/igi-mods.ini"
write_mod_commands "$WIN_STAGE/igi-mods-commands.txt"
write_mod_readme "$WIN_STAGE/README.md" "Windows x86_64"

mkdir -p "$OUT_DIR"
MAC_ZIP="$OUT_DIR/igi1-mods-macos-arm64.zip"
WIN_ZIP="$OUT_DIR/igi1-mods-windows-x86_64.zip"
rm -f "$MAC_ZIP" "$WIN_ZIP"
( cd "$MAC_STAGE" && zip -q -r -X "$MAC_ZIP" . )
( cd "$WIN_STAGE" && zip -q -r -X "$WIN_ZIP" . )

for zip_path in "$MAC_ZIP" "$WIN_ZIP"; do
    size="$(stat -f%z "$zip_path" 2>/dev/null || stat -c%s "$zip_path")"
    sha="$(shasum -a 256 "$zip_path" | awk '{print $1}')"
    echo "$(basename "$zip_path") $size bytes sha256=$sha"
done
