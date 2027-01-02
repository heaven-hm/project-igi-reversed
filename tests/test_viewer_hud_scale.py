"""The HUD viewer's display-mode scale (portable check).

The HUD is laid out in the game's 640x480 design space.  At a larger display
mode the sprites and font keep their pixel size, so the viewer scales every
element by the mode's ratio to that design space.  The scale decision is the
function under test: it is compiled out of runtime/src/viewer_hud.c and run on
the display modes the viewer can be configured with (IGI_DISPLAY_MODE).
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "runtime" / "src" / "viewer_hud.c"


def _extract_scale_function() -> str:
    text = SOURCE.read_text()
    start = text.index("static float viewer_hud_mode_scale")
    depth = 0
    for index in range(text.index("{", start), len(text)):
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return text[start:index + 1]
    raise AssertionError("viewer_hud_mode_scale has no closing brace")


def _scale_for(width: float, height: float, tmp_path: Path) -> float:
    compiler = shutil.which("cc")
    if compiler is None:
        pytest.skip("no system C compiler to evaluate the scale function")
    driver = tmp_path / "scale.c"
    driver.write_text(
        "#define HUD_DESIGN_WIDTH 640.0f\n"
        "#define HUD_DESIGN_HEIGHT 480.0f\n"
        + _extract_scale_function()
        + "\n#include <stdio.h>\n"
        + "int main(void) { printf(\"%.6f\\n\", viewer_hud_mode_scale("
        + f"{width}f, {height}f)); return 0; }}\n"
    )
    binary = tmp_path / "scale"
    built = subprocess.run([compiler, "-O0", "-o", str(binary), str(driver)],
                           capture_output=True, text=True)
    assert built.returncode == 0, built.stderr
    ran = subprocess.run([str(binary)], capture_output=True, text=True)
    assert ran.returncode == 0, ran.stderr
    return float(ran.stdout)


def test_the_design_mode_is_unscaled(tmp_path: Path) -> None:
    assert _scale_for(640.0, 480.0, tmp_path) == pytest.approx(1.0)
    # A smaller mode never shrinks the HUD below its design size.
    assert _scale_for(320.0, 240.0, tmp_path) == pytest.approx(1.0)


def test_a_larger_mode_scales_by_its_ratio_to_the_design_space(tmp_path: Path) -> None:
    assert _scale_for(1280.0, 1024.0, tmp_path) == pytest.approx(2.0)
    assert _scale_for(800.0, 600.0, tmp_path) == pytest.approx(1.25)
    # The binding ratio is the smaller of the horizontal and vertical ones.
    assert _scale_for(1280.0, 480.0, tmp_path) == pytest.approx(1.0)
    assert _scale_for(2560.0, 720.0, tmp_path) == pytest.approx(1.5)
