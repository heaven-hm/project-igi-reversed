"""Dedicated differential test for AppMain_ParseCmdLineArgs (US retail VA 0x0048F360).

Retail:
```
0x0048F360  sub esp, 0x208               512-byte command-line copy
0x0048F369  call 0x0048F080              AppContext_GetCmdLine
0x0048F39B  call 0x004A5A0C              Crt_StringToken (delimiters " \\t" at 0x00541D6C)
0x0048F3D7  cmp edx, ecx; jb 0x0048F458  skip a token shorter than the prefix
0x0048F401  add al, 0xe0                 fold 'a'..'z' to upper case on both sides
0x0048F44E  call dword ptr [esp+0x224]   call the callback with token + prefix_len
```

All seven retail call sites push a constant callback address. The fixture uses
Game_ParseLevelArg (0x00415B10): it parses the suffix with Crt_AsciiToInt into
0x00539560 and sets AppContext_SetPlayIntro(0), so the watched globals prove both
the callback ran and that the argument was the part of the token after the prefix.
"""
from __future__ import annotations

import struct

CMD_LINE = 0x00B00000
PREFIX = 0x00B00100
CALLBACK = 0x00415B10  # Game_ParseLevelArg
CMD_LINE_SLOT = 0x005C8BC8
PARSED_LEVEL = 0x00539560
PLAY_INTRO = 0x005C8C08
SENTINEL = 0xA5A5A5A5


def _run(h, command_line: str, prefix: str):
    h.check(
        "AppMain_ParseCmdLineArgs",
        args=(PREFIX, CALLBACK),
        mem={
            CMD_LINE: command_line.encode() + b"\0",
            PREFIX: prefix.encode() + b"\0",
            CMD_LINE_SLOT: struct.pack("<I", CMD_LINE),
            PARSED_LEVEL: struct.pack("<I", SENTINEL),
            PLAY_INTRO: struct.pack("<I", 1),
        },
        watch={CMD_LINE_SLOT: 4, PARSED_LEVEL: 4, PLAY_INTRO: 4},
    )
    return (struct.unpack("<I", h.emu.read(PARSED_LEVEL, 4))[0],
            struct.unpack("<I", h.emu.read(PLAY_INTRO, 4))[0])


def test_AppMain_ParseCmdLineArgs(h) -> None:
    level, play_intro = _run(h, "level:5 extra", "level:")
    assert level == 5, f"callback received the suffix as '5' parsed to {level}"
    assert play_intro == 0, "the callback ran and cleared play-intro"

    level, play_intro = _run(h, "LEVEL:7 extra", "level:")
    assert level == 7 and play_intro == 0, "prefix comparison folds case"

    level, play_intro = _run(h, "attack:9", "level:")
    assert level == SENTINEL and play_intro == 1, "a non-matching token must not call the callback"

    level, play_intro = _run(h, "lev", "level:")
    assert level == SENTINEL and play_intro == 1, "a token shorter than the prefix is skipped"

    level, play_intro = _run(h, "foo level:8 bar level:9", "level:")
    assert level == 9 and play_intro == 0, "every matching token calls the callback"

    level, play_intro = _run(h, "7", "")
    assert level == 7 and play_intro == 0, "an empty prefix matches the token itself"
