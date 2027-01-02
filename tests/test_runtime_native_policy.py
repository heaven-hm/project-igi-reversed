"""The Game Runtime may only drive recovered game natives, never fakes or raw guesses.

The five rules from AGENTS.md section 6 and the owner's 2027-01-01 instruction are
checked by tools/check_runtime_natives.py. These tests prove the rules speak in both
directions (a planted violation fails and its removal passes), that the allowlist
cannot accept a bare entry without a reason, and that the committed tree is clean
against its own pinned debt register.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from tools import check_runtime_natives as policy  # noqa: E402


def _write(root: Path, relative: str, content: str) -> Path:
    path = root / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content)
    return path


def _registers(root: Path, allowlist: list[dict] | None = None, debt: str = "") -> None:
    _write(root, policy.ALLOWLIST_FILE, json.dumps({"entries": allowlist or []}, indent=2) + "\n")
    _write(root, policy.DEBT_FILE, debt)


def _symbol_table(root: Path) -> None:
    _write(
        root,
        "symbols/symbols.tsv",
        "address\tname\tsignature\tmodule\tgate\tconfidence\tverification\tcallgraph_score\t"
        "catalog_name\treference_name\torigin\n"
        "004CEBA0\tVirModel_Add\tVirModel * VirModel_Add(const char * text)\tvirmodel\tPASS\t5/6\t"
        "callgraph\t1.0\tX\tY\tZ\n",
    )


def test_planted_fake_method_turns_the_verifier_red_and_removing_it_restores_green(tmp_path):
    _registers(tmp_path)
    module = _write(
        tmp_path,
        "runtime/src/viewer_model.c",
        "/* Game viewer: load the named model through the game's own loader. */\n"
        "#include \"runtime.h\"\n"
        "\n"
        "int viewer_model_init(const char *name)\n"
        "{\n"
        "    return viewer_call_by_name(\"ModelFile_Load\", name);\n"
        "}\n",
    )
    assert policy.run_check(tmp_path)["ok"]

    module.write_text(
        "/* Game viewer: load the named model through the game's own loader. */\n"
        "#include \"runtime.h\"\n"
        "\n"
        "static void fake_draw_model(uint32_t model)\n"
        "{\n"
        "    (void)model;\n"
        "}\n"
        "\n"
        "int viewer_model_init(const char *name)\n"
        "{\n"
        "    return viewer_call_by_name(\"ModelFile_Load\", name);\n"
        "}\n"
    )
    report = policy.run_check(tmp_path)
    assert not report["ok"], "the planted fake method must fail the verifier"
    planted = [finding for finding in report["new_violations"] if finding.rule == "fake-stand-in"]
    assert planted, report["new_violations"]
    assert planted[0].path == "runtime/src/viewer_model.c"
    assert planted[0].line == 4
    assert "fake_draw_model" in planted[0].symbol

    module.write_text(
        "/* Game viewer: load the named model through the game's own loader. */\n"
        "#include \"runtime.h\"\n"
        "\n"
        "int viewer_model_init(const char *name)\n"
        "{\n"
        "    return viewer_call_by_name(\"ModelFile_Load\", name);\n"
        "}\n"
    )
    assert policy.run_check(tmp_path)["ok"]


def test_raw_guest_pokes_and_hardcoded_game_data_are_reported(tmp_path):
    _registers(tmp_path)
    _write(
        tmp_path,
        "runtime/src/viewer_scene.c",
        "/* Game viewer scene. */\n"
        "#include \"runtime.h\"\n"
        "#define CAMERA_RECORD_BYTES 0x60u\n"
        "static void place(uint32_t camera)\n"
        "{\n"
        "    WR32(camera + 0x20u, 0u);\n"
        "    memcpy(g_mem + 0x1000u, &camera, 4);\n"
        "    (void)\"LOCAL:common/\";\n"
        "}\n",
    )
    findings = policy.scan(tmp_path)
    rules = {(finding.path, finding.line, finding.rule) for finding in findings}
    assert ("runtime/src/viewer_scene.c", 3, "hardcoded-game-data") in rules
    assert ("runtime/src/viewer_scene.c", 6, "raw-guest-poke") in rules
    assert ("runtime/src/viewer_scene.c", 7, "raw-guest-poke") in rules
    assert ("runtime/src/viewer_scene.c", 8, "hardcoded-game-data") in rules


def test_bare_recovered_address_and_hand_written_native_are_reported(tmp_path):
    _registers(tmp_path)
    _symbol_table(tmp_path)
    _write(
        tmp_path,
        "src/virmodel/VirModel_Add.c",
        "/* Project I.G.I. (2000) - decompiled function 004CEBA0 */\nvoid VirModel_Add(void) {}\n",
    )
    _write(
        tmp_path,
        "runtime/src/native_hand.c",
        "/* Hand-decompiled game function of IGI.exe.\n"
        " *   0x004CEBA0  VirModel_Add\n"
        " */\n"
        "#include \"runtime.h\"\n"
        "#define ADDR_VIRMODEL_ADD 0x004CEBA0u\n",
    )
    findings = policy.scan(tmp_path)
    rules = {(finding.path, finding.line, finding.rule) for finding in findings}
    assert ("runtime/src/native_hand.c", 2, "hand-written-game-native") in rules
    assert ("runtime/src/native_hand.c", 5, "bare-recovered-address") in rules


def test_allowlist_entry_without_a_reason_is_a_register_problem(tmp_path):
    _registers(
        tmp_path,
        allowlist=[{"path": "shim/src/kernel32.c", "rule": "fake-stand-in", "match": "fake_clock"}],
    )
    _write(tmp_path, "shim/src/kernel32.c", "static uint64_t fake_clock;\n")
    report = policy.run_check(tmp_path)
    assert not report["ok"]
    assert any("missing reason" in problem for problem in report["problems"]), report["problems"]


def test_allowlist_entry_that_matches_nothing_is_a_register_problem(tmp_path):
    _registers(
        tmp_path,
        allowlist=[
            {
                "path": "shim/src/kernel32.c",
                "rule": "fake-stand-in",
                "match": "fake_clock",
                "reason": "Win32 KERNEL32 shim scripted host clock for tests",
            }
        ],
    )
    _write(tmp_path, "shim/src/kernel32.c", "static int host_clock;\n")
    report = policy.run_check(tmp_path)
    assert not report["ok"]
    assert any("stale entry" in problem for problem in report["problems"]), report["problems"]


def test_debt_register_may_not_absorb_a_new_violation(tmp_path):
    _registers(tmp_path, debt="runtime/src/viewer.c\tfake-stand-in\t1\tpre-existing viewer fake method\n")
    _write(tmp_path, "runtime/src/viewer.c", "static void fake_one(void) {}\n")
    assert policy.run_check(tmp_path)["ok"], "the single pinned occurrence is allowed"

    _write(tmp_path, "runtime/src/viewer.c", "static void fake_one(void) {}\nstatic void fake_two(void) {}\n")
    report = policy.run_check(tmp_path)
    assert not report["ok"]
    assert report["new_violations"][0].rule == "fake-stand-in"
    assert report["new_violations"][0].path == "runtime/src/viewer.c"


def test_debt_register_row_that_became_stale_must_be_lowered(tmp_path):
    _registers(tmp_path, debt="runtime/src/viewer.c\tfake-stand-in\t1\tpre-existing viewer fake method\n")
    _write(tmp_path, "runtime/src/viewer.c", "int viewer_model_init(void);\n")
    report = policy.run_check(tmp_path)
    assert not report["ok"]
    assert report["stale_rows"], report["stale_rows"]


def test_committed_tree_is_clean_against_its_pinned_policy():
    report = policy.run_check(ROOT)
    assert not report["problems"], "\n".join(report["problems"])
    assert not report["stale_rows"], "\n".join(report["stale_rows"])
    assert not report["new_violations"], "\n".join(
        finding.render() for finding in report["new_violations"]
    )


def test_cli_runs_with_a_base_ref_and_fails_on_the_new_violation(tmp_path):
    subprocess.run(["git", "init", "-q", str(tmp_path)], check=True)
    subprocess.run(["git", "-C", str(tmp_path), "config", "user.email", "test@example.com"], check=True)
    subprocess.run(["git", "-C", str(tmp_path), "config", "user.name", "Test"], check=True)
    _registers(tmp_path)
    module = _write(tmp_path, "runtime/src/viewer.c", "int viewer_init(void) { return 1; }\n")
    subprocess.run(["git", "-C", str(tmp_path), "add", "-A"], check=True)
    subprocess.run(["git", "-C", str(tmp_path), "commit", "-qm", "clean tree"], check=True)

    module.write_text("int viewer_init(void) { return 1; }\nstatic void mock_renderer(void) {}\n")
    subprocess.run(["git", "-C", str(tmp_path), "add", "-A"], check=True)
    subprocess.run(["git", "-C", str(tmp_path), "commit", "-qm", "planted mock"], check=True)

    result = subprocess.run(
        [
            sys.executable,
            str(ROOT / "tools" / "check_runtime_natives.py"),
            "--root",
            str(tmp_path),
            "--base-ref",
            "HEAD~1",
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert result.returncode == 1, result.stdout + result.stderr
    assert "runtime/src/viewer.c:2" in result.stdout
    assert "[fake-stand-in]" in result.stdout
