"""Guest-memory pointer stores must convert host pointers with igi_guest_addr.

The 4 GiB-aligned guest arena makes a bare ``(uint32_t)host_pointer`` cast land on the
correct guest address by accident. The bodies below store a host pointer through an
out-parameter or into a 32-bit guest slot, so each store must go through the explicit
conversion (same class as Lzss_Decompress and GFXCapsViewer_GetCaps).
"""
from __future__ import annotations

import sys

import pytest

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

CASES = [
    ("src/misc/BitStream_ReadBit.c",
     "*baseValue = ((uint8_t *)igi_ptr((uintptr_t)(*baseValue))) + 1;",
     "igi_guest_addr"),
    ("src/misc/BitStream_ReadBits.c",
     "*baseValue = ((uint8_t *)igi_ptr((uintptr_t)(*baseValue))) + 1;",
     "igi_guest_addr"),
    ("src/script/ParamVarString_Paste.c", "*vector = (int32_t)alloc;", "igi_guest_addr"),
    ("src/render/RenderQueue_Add.c", "*uintPtr1 = node;", "igi_guest_addr"),
    ("src/render/RenderQueue_Init.c", "quat[3] = quat;", "igi_guest_addr"),
    ("src/sound/Sound_InitLists.c", "uintPtr1[-1] = uintPtr1;", "igi_guest_addr"),
    ("src/qtask/QvmLex_Init.c", "lex[4] = lex + 2;", "igi_guest_addr"),
    ("src/qtask/QvmLex_InitRules.c", "rules[2] = rules;", "igi_guest_addr"),
    ("src/ai/AIDetector_Init.c", "data[6] = data + 7;", "igi_guest_addr"),
    ("src/ai/GuardTemplate_New.c", "alloc[2] = alloc + 3;", "igi_guest_addr"),
    ("src/script/ParamTable_New.c", "alloc[2] = alloc + 3;", "igi_guest_addr"),
    ("src/config/Config_GetAction.c",
     "*name = (int32_t)(string_MoveLeft_00536558 + index * 0x24);", "igi_guest_addr"),
    ("src/config/Config_GetKey.c",
     "*name = (int32_t)(string_KEY_ANGLE_00536998 + index * 0x24);", "igi_guest_addr"),
    ("src/anim/AnimCam_GetInputInfo.c",
     "message[1] = (int32_t)(&globalPointer_string_SetMode_0054f1a0 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/anim/AnimObj_GetInputInfo.c",
     "message[1] = (int32_t)(&globalPointer_globalData_0054f4a0 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/human/HumanPlayer_InputChannelHandler.c",
     "quat[1] = (int32_t)(&globalPointer_string_Analog_X_00538720 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/vehicle/Car_GetControlInfo.c",
     "arg[1] = (int32_t)(&globalPointer_string_dGamma_0053bdb0 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/vehicle/Heli_GetControlInfo.c",
     "arg[1] = (int32_t)(&globalPointer_string_dAlpha_0053be60 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/vehicle/Plane_GetInputInfo.c",
     "message[1] = (int32_t)(&globalPointer_string_dAlpha_0053bef0 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/vehicle/Train_InputChannelHandler.c",
     "message[1] = (int32_t)(&globalPointer_string_Thrust_0053bce8 + intValue1 * 4);",
     "igi_guest_addr"),
    ("src/core/File_Init.c", "globalData_00943970 = &globalData_00943974;", "igi_guest_addr"),
    ("src/mem/Mem_Init.c", "globalData_00a960f0 = &globalData_00a960f4;", "igi_guest_addr"),
    ("src/model/Model_Init.c", "globalData_00a4ec60 = &globalData_00a4ec64;", "igi_guest_addr"),
    ("src/misc/Frame_Reset.c", "globalData_006e5b98 = &globalData_00684118;", "igi_guest_addr"),
    ("src/script/Script_InitSymbols.c",
     "globalData_00a43ea0 = &globalData_00a43ea4;", "igi_guest_addr"),
    ("src/ai/AIDetection_Init.c", "globalData_005c8ac0 = QTaskList_New((int)(0xc0));",
     "igi_guest_addr"),
    ("src/camera/Camera_Open.c", "globalData_00a54690 = QTaskList_New((int)(0x100));",
     "igi_guest_addr"),
    ("src/fx/Sky_Init.c", "_globalData_00a84570 = VirModel_Add(", "igi_guest_addr"),
    ("src/transparencylist/TransparencyList_Render.c",
     "_globalData_00a8462c = ((uint32_t *)igi_ptr((uintptr_t)((list_address + 0x70))));",
     "igi_guest_addr"),
]


@pytest.mark.parametrize("relative,raw,conversion", CASES)
def test_pointer_store_uses_explicit_guest_conversion(
    relative: str, raw: str, conversion: str
) -> None:
    text = (ROOT / relative).read_text()
    assert conversion in text, f"{relative} does not convert the stored host pointer"
    assert raw not in text, f"{relative} stores a raw host pointer: {raw}"


LINK_INITIALISERS = (
    "src/core/File_Init.c",
    "src/mem/Mem_Init.c",
    "src/model/Model_Init.c",
    "src/misc/Frame_Reset.c",
    "src/script/Script_InitSymbols.c",
)


@pytest.mark.parametrize("relative", LINK_INITIALISERS)
def test_global_link_initialisers_pass_the_bridge_safety_check(relative: str) -> None:
    """These bodies must stay in the active set after the pointer-store conversion.

    Wrapping ``&globalData_X`` directly in ``igi_guest_addr`` trips the bridge's
    untyped-global-arith rule and silently drops the native from the dispatch table
    (active count 2,862 -> 2,857). The link target is bound to a local first so the
    conversion sees a plain value.
    """
    sys.path.insert(0, str(ROOT / "tools"))
    try:
        import gen_src_bridge
    except Exception as exc:  # pragma: no cover - dependency gap, not a regression
        pytest.skip(f"gen_src_bridge dependencies unavailable: {exc}")
    parsed = gen_src_bridge.parse_src_signature(ROOT / relative)
    assert parsed and parsed[0] is not None, f"{relative} could not be parsed"
    _, _, _, return_type, _name, params, body = parsed
    ok, reason = gen_src_bridge.src_body_is_safe(
        {"gate": "PASS", "verification": "callgraph"},
        return_type,
        params,
        body,
        evidence={"gate_value": "PASS"},
        relaxed_verified=False,
    )
    assert ok, f"{relative} would drop out of the active set: {reason}"
