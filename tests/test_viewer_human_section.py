"""The `kind = human` viewer section and the human-model wiring (portable checks).

No retail executable and no built viewer here: these pin what the portable CI leg
can see -- the shipped `igi1vm.ini` carries the section, the section's keys reach
the viewer configuration, and the human module loads the model and draws it with
the game's own loader, bone-object and animation natives rather than a host
stand-in or a raw guest-memory poke.  The picture itself is verified against the
retail game by `tests/test_viewer_human.py`.
"""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

HUMAN_KEYS = ("kind", "asset", "model_dir", "model_file", "view", "anim")
HUMAN_NATIVES = (
    "Model_SetDir",
    "Model_SetAnimDir",
    "VirModel_Add",
    "ModelFile_Load",
    "VirModel_Find",
    "BoneDynCubeObj_GetType",
    "BoneDynCubeObj_Init_004D9620",
    "BoneDynCubeObj_SetModel",
    "Human_PlayAnim",
    "BoneObj_Update",
    "DynCube_ListAdd",
    "Human_GetEyePos",
)


def _ini_section(text: str, name: str) -> dict[str, str]:
    values: dict[str, str] = {}
    inside = False
    for raw_line in text.splitlines():
        line = raw_line.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith("["):
            inside = line.strip("[]").strip() == name
            continue
        if inside and "=" in line:
            key, value = line.split("=", 1)
            values[key.strip()] = value.strip()
    return values


def test_the_shipped_ini_has_a_human_section_with_no_demo_values() -> None:
    section = _ini_section((ROOT / "igi1vm.ini").read_text(), "human")
    assert section.get("kind") == "human", f"igi1vm.ini has no kind = human section: {section}"
    for key in HUMAN_KEYS[1:]:
        assert key not in section, (
            f"the shipped [human] section carries a demo value '{key} = {section.get(key)}': "
            "a section that names no value must resolve it from the game or the file being run"
        )


def test_the_section_values_reach_the_viewer_configuration() -> None:
    section_header = (ROOT / "runtime/include/runtime_vm.h").read_text()
    for field in ("human_view", "human_anim"):
        assert field in section_header, f"RtVmSection does not carry {field}"
    parser = (ROOT / "runtime/src/runtime_vm.c").read_text()
    for key in ("view", "anim"):
        assert f'strcmp(key, "{key}")' in parser, f"the ini parser does not read '{key}'"
    viewer_header = (ROOT / "runtime/include/viewer.h").read_text()
    for field in ("human", "human_view_third", "human_anim"):
        assert field in viewer_header, f"ViewerConfig does not carry {field}"
    viewer = (ROOT / "runtime/src/viewer.c").read_text()
    assert "VIEWER_KIND_HUMAN" in viewer, "the viewer does not select the human presentation"
    for field in ("section->asset", "section->human_view", "section->human_anim"):
        assert field in viewer, f"the viewer drops {field}"
    presentations = (ROOT / "runtime/src/viewer_presentation.c").read_text()
    assert '.kind = "human"' in presentations and "VIEWER_KIND_HUMAN" in presentations, (
        "the presentation table has no human row"
    )


def test_the_human_module_uses_the_game_model_and_animation_natives() -> None:
    source = (ROOT / "runtime/src/viewer_human.c").read_text()
    for native in HUMAN_NATIVES:
        assert native in source, f"the human module does not call the game's {native}"
    for value in ("config->human_view_third", "config->human_anim", "config->model"):
        assert value in source, f"the human view ignores {value}"


def test_the_human_module_has_no_raw_guest_memory_pokes() -> None:
    source = (ROOT / "runtime/src/viewer_human.c").read_text()
    for banned in ("memcpy(g_mem", "_guest_u32", "WR32(", "WR64(", "RD32(", "RD64("):
        assert banned not in source, f"raw guest-memory poke in the human module: {banned}"
    assert "igi_ptr((uintptr_t)0x" not in source, "hard-coded guest address in the human module"
