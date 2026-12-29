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
int Guest_MemoryAvailable(void) { return 1; }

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

static uint32_t call_addresses[16];
static int call_arguments[16];
static uint32_t call_argument0[16];
static uint32_t call_argument1[16];
static uint32_t call_argument2[16];
static uint32_t call_argument3[16];
static int call_count;
static uint8_t guest_text_buffer[256];
static uint32_t guest_next_alloc = 0x00100000u;

static Ctx fake_context;
Ctx *rt_current_ctx(void) { return &fake_context; }
uint32_t guest_call(Ctx *context, uint32_t function_address, int argument_count,
                    const uint32_t *arguments)
{
    (void)context;
    if (call_count < 16) {
        call_addresses[call_count] = function_address;
        call_arguments[call_count] = argument_count;
        call_argument0[call_count] = arguments && argument_count > 0 ? arguments[0] : 0u;
        call_argument1[call_count] = arguments && argument_count > 1 ? arguments[1] : 0u;
        call_argument2[call_count] = arguments && argument_count > 2 ? arguments[2] : 0u;
        call_argument3[call_count] = arguments && argument_count > 3 ? arguments[3] : 0u;
        call_count++;
    }
    if (function_address == 0x00490000u)
        return 0x00200000u;
    if (function_address == 0x00490010u)
        return 0x00300000u;
    return 0u;
}
uint32_t scratch_strdup_permanent(const char *text)
{
    (void)text;
    uint32_t address = guest_next_alloc;
    guest_next_alloc += 0x1000u;
    return address;
}
uint32_t scratch_alloc_permanent(uint32_t size, uint32_t align)
{
    (void)size;
    (void)align;
    uint32_t address = guest_next_alloc;
    guest_next_alloc += 0x1000u;
    return address;
}
uint32_t Guest_GameRoot(void) { return 0x00400000u; }
int Guest_MemoryWriteU8(uint32_t address, uint8_t value)
{
    uint32_t offset = address - 0x00100000u;
    if (offset < sizeof(guest_text_buffer))
        guest_text_buffer[offset] = value;
    return 1;
}
int Guest_MemoryWriteString(uint32_t address, uint32_t size, const char *text)
{
    (void)size;
    uint32_t offset = address - 0x00100000u;
    if (offset >= sizeof(guest_text_buffer))
        return 0;
    size_t length = strlen(text ? text : "");
    if (offset + length >= sizeof(guest_text_buffer))
        length = sizeof(guest_text_buffer) - offset - 1u;
    memcpy(guest_text_buffer + offset, text ? text : "", length);
    guest_text_buffer[offset + length] = '\0';
    return 1;
}
int Guest_MemoryReadU32(uint32_t address, uint32_t *out)
{
    if (!out)
        return 0;
    *out = address == 0x003004e4u ? 0x00310000u : 0u;
    return 1;
}
uint32_t src_symbol_address(const char *function_name)
{
    if (function_name && strcmp(function_name, "StatusMessageShow") == 0)
        return 0x00490020u;
    if (function_name && strcmp(function_name, "Level_GetDynamic") == 0)
        return 0x00490000u;
    if (function_name && strcmp(function_name, "StatusScreen_Get") == 0)
        return 0x00490010u;
    if (function_name && strcmp(function_name, "StatusMessageScreen_Clear") == 0)
        return 0x00490030u;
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
    call_count = 0;
    memset(guest_text_buffer, 0, sizeof(guest_text_buffer));
    guest_next_alloc = 0x00100000u;
    toolkit_status_message("God Mode: ON");
    if (call_count < 4 || call_addresses[0] != 0x00490000u ||
        call_addresses[1] != 0x00490010u || call_addresses[2] != 0x00490030u ||
        call_addresses[3] != 0x00490020u) {
        printf("FAIL: status feedback did not query and clear the status screen before showing\n");
        failures++;
    } else if (call_arguments[3] != 4 || call_argument0[3] != 0x00200000u ||
               call_argument1[3] != 0x00100000u || call_argument2[3] != 0x00101000u ||
               call_argument3[3] != 0x00102000u ||
               strcmp((const char *)guest_text_buffer, "God Mode: ON") != 0) {
        printf("FAIL: status feedback did not call StatusMessageShow with the live owner and text\n");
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
