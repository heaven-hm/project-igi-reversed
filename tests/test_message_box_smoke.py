"""Tests for scripts/message_box_smoke.py log analysis and ini preparation."""
from __future__ import annotations

import configparser
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SMOKE = ROOT / "scripts" / "message_box_smoke.py"

WARNING_LOG = """\
[  5.196] toolkit-message: raising Warning_Show
[  5.196] toolkit-message: warning box "Warning:

test warning for the message box"
[  5.196] toolkit-message: host dialog unavailable; message shown in the log only
[  5.196] toolkit-message: Warning_Show returned
"""

ERROR_LOG = """\
[  5.200] toolkit-message: raising Error_Show
[  5.200] toolkit-message: error box "Fatal error:

test error for the message box"
[  5.200] toolkit-message: host dialog unavailable; message shown in the log only
"""


def _load():
    spec = importlib.util.spec_from_file_location("message_box_smoke", SMOKE)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def test_warning_and_error_logs_require_their_markers() -> None:
    smoke = _load()
    warning = smoke.analyze("warning", WARNING_LOG)
    assert warning["all_effects"] is True
    assert any("warning box" in line for line in warning["samples"])
    error = smoke.analyze("error", ERROR_LOG)
    assert error["all_effects"] is True
    assert any("error box" in line for line in error["samples"])

    for marker in ("warning box", "Warning:", "test warning for the message box",
                   "Warning_Show returned"):
        missing = smoke.analyze("warning", WARNING_LOG.replace(marker, "MISSING"))
        assert missing["all_effects"] is False, marker
    for marker in ("error box", "Fatal error:", "test error for the message box"):
        missing = smoke.analyze("error", ERROR_LOG.replace(marker, "MISSING"))
        assert missing["all_effects"] is False, marker
    assert smoke.analyze("warning", ERROR_LOG)["all_effects"] is False
    assert smoke.analyze("error", WARNING_LOG)["all_effects"] is False


def test_prepare_smoke_ini_pins_hybrid_and_toolkit(tmp_path: Path) -> None:
    smoke = _load()
    destination = tmp_path / "smoke.igi.ini"
    smoke.prepare_smoke_ini(ROOT / "scripts" / "config.ini", destination)
    parser = configparser.ConfigParser(inline_comment_prefixes=("#", ";"), interpolation=None)
    parser.read(destination)
    assert parser.get("execution", "mode") == "hybrid"
    assert parser.get("toolkit", "enabled") == "true"
    assert parser.get("toolkit", "console") == "true"
