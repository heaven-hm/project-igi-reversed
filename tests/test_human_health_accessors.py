"""Portable tests for the first-party Human health accessors.

Human_GetHealth / Human_SetHealth are plain C11 helpers in src/human/human.h,
not recovered retail natives: the retail executable has no standalone health
getter or setter, the fields are owned by HumanPlayer_CheckDeath (read),
Human_ResetDamage (zero) and Human_InitDamage (max) (all active, verified
differentially).  The harness compiles the real header against a fake guest
arena and checks the field access, byte width, and the max-preserving rule the
old toolkit accessor used.
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

HARNESS_SOURCE = r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "human/human.h"

uint8_t *g_mem;
uint32_t g_guest_mem_size;

static int failures;

static void check(int condition, const char *message)
{
    if (!condition) {
        printf("FAIL: %s\n", message);
        failures++;
    }
}

int main(void)
{
    g_mem = (uint8_t *)calloc(1, 0x10000);
    if (!g_mem)
        return 2;
    g_guest_mem_size = 0x10000;
    uint32_t human_address = 0x1000u;
    Human *human = (Human *)(uintptr_t)human_address;

    float damage = 123.5f;
    float max_damage = 1.0f;
    check(Human_SetHealth(human, damage, max_damage), "setter accepts a valid human");
    check(memcmp(g_mem + human_address + 0x254u, &damage, 4u) == 0,
          "setter writes the 4-byte damage accumulator at +0x254");
    check(memcmp(g_mem + human_address + 0x258u, &max_damage, 4u) == 0,
          "setter writes the 4-byte maximum at +0x258");
    check(memcmp(g_mem + human_address + 0x250u, "\0\0\0\0", 4u) == 0 &&
              memcmp(g_mem + human_address + 0x25cu, "\0\0\0\0", 4u) == 0,
          "setter leaves the neighbouring fields untouched");

    damage = 0.0f;
    max_damage = 0.0f;
    check(Human_GetHealth(human, &damage, &max_damage) &&
              damage == 123.5f && max_damage == 1.0f,
          "getter returns the damage accumulator and the maximum");

    float stored_maximum = 1.0f;
    check(Human_SetHealth(human, 0.25f, 0.0f), "setter accepts a zero maximum");
    check(memcmp(g_mem + human_address + 0x258u, &stored_maximum, 4u) == 0,
          "the previous maximum is still stored after a zero maximum write");
    damage = 0.0f;
    max_damage = 0.0f;
    check(Human_GetHealth(human, &damage, &max_damage) && damage == 0.25f &&
              max_damage == 1.0f,
          "zero maximum keeps the stored maximum");

    check(!Human_GetHealth((Human *)(uintptr_t)0u, &damage, &max_damage),
          "getter rejects the null human");
    check(!Human_SetHealth((Human *)(uintptr_t)0u, 0.0f, 1.0f),
          "setter rejects the null human");
    check(!Human_GetHealth(human, NULL, &max_damage), "getter rejects a null output");
    check(!Human_GetHealth(human, &damage, NULL), "getter rejects a null maximum output");

    free(g_mem);
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("human health accessor checks passed\n");
    return 0;
}
"""


@pytest.mark.skipif(shutil.which("cc") is None, reason="no host C compiler")
def test_human_health_accessors_round_trip(tmp_path: Path) -> None:
    source = tmp_path / "human_health_accessor_harness.c"
    source.write_text(HARNESS_SOURCE)
    binary = tmp_path / "human_health_accessor_harness"
    subprocess.run(
        [
            "cc", "-std=c11", "-O1", "-o", str(binary), str(source),
            f"-I{ROOT / 'src'}",
        ],
        check=True,
        cwd=tmp_path,
    )
    proc = subprocess.run([str(binary)], capture_output=True, text=True, cwd=tmp_path)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "human health accessor checks passed" in proc.stdout
