#!/usr/bin/env python3
"""无头引擎调试验收：只验证 libqimen 原始输出与无 GUI 入口。

Agent 自维护接口；文档、功能特性、注释与测试由 Agent 自主决定，用户不参与。
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


class Runner:
    def __init__(self, binary: Path, app_mode: bool) -> None:
        self.binary = binary
        self.prefix = [str(binary), "--headless"] if app_mode else [str(binary)]
        self.env = os.environ.copy()
        for name in (
            "WAYLAND_DISPLAY",
            "DISPLAY",
            "XDG_RUNTIME_DIR",
            "DBUS_SESSION_BUS_ADDRESS",
            "XDG_SESSION_TYPE",
        ):
            self.env.pop(name, None)
        # 若误入 QApplication/离屏平台，Qt 会直接失败；无头路径应完全忽略它。
        self.env["QT_QPA_PLATFORM"] = "invalid"

    def run(self, *args: str, timeout: int = 30) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [*self.prefix, *args],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            env=self.env,
            timeout=timeout,
            check=False,
        )


failures: list[str] = []
check_count = 0


def check(condition: bool, message: str,
          proc: subprocess.CompletedProcess[str] | None = None) -> None:
    global check_count
    check_count += 1
    if condition:
        return
    failures.append(message)
    if proc is not None:
        print(f"FAIL: {message}", file=sys.stderr)
        print(f"  exit={proc.returncode}", file=sys.stderr)
        if proc.stdout:
            print("  stdout:", proc.stdout[:2000], file=sys.stderr)
        if proc.stderr:
            print("  stderr:", proc.stderr[:2000], file=sys.stderr)


def parse_json(proc: subprocess.CompletedProcess[str], label: str) -> dict | None:
    check(proc.returncode == 0, f"{label}: expected exit 0", proc)
    try:
        value = json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        check(False, f"{label}: stdout is not valid JSON: {exc}", proc)
        return None
    check(isinstance(value, dict), f"{label}: JSON root must be an object", proc)
    return value if isinstance(value, dict) else None


def stage(document: dict, name: str) -> dict:
    matches = [item for item in document.get("steps", []) if item.get("stage") == name]
    if len(matches) != 1:
        check(False, f"expected exactly one stage {name}, got {len(matches)}")
        return {}
    return matches[0]


def check_common(document: dict, mode: str) -> None:
    check(document.get("schema") == "qimen.headless.engine_raw", f"{mode}: schema")
    check(document.get("schema_version") == 1, f"{mode}: schema_version")
    check(document.get("ok") is True, f"{mode}: ok")
    check(document.get("mode") == mode, f"{mode}: mode")
    check(document.get("error") is None, f"{mode}: error must be null on success")
    provenance = document.get("provenance", {})
    check(provenance.get("ui_contract") is False, f"{mode}: ui_contract must be false")
    text = json.dumps(document, ensure_ascii=False)
    for forbidden in ("solar_text", "lunar_text_full", "background_palaces", "pillar_labels"):
        check(forbidden not in text, f"{mode}: must not contain UI contract field {forbidden}")


def test_help(runner: Runner) -> None:
    proc = runner.run("--help")
    check(proc.returncode == 0, "--help should exit 0", proc)
    check("无头" in proc.stdout and "--pan" in proc.stdout,
          "--help should explain headless usage", proc)


def test_shi(runner: Runner) -> None:
    proc = runner.run("--pan", "shi", "--time", "2026-12-15 19:00:00")
    document = parse_json(proc, "shi")
    if document is None:
        return
    check_common(document, "shi")
    check([item.get("stage") for item in document["steps"]] ==
          ["resolve_time", "compute_chart"], "shi: step order")
    check([item.get("function") for item in document["steps"]] ==
          ["qimen::time::resolve_time", "qimen::compute_chart"], "shi: functions")

    solar = stage(document, "resolve_time").get("result", {})
    chart = stage(document, "compute_chart").get("result", {})
    palaces = chart.get("palaces", [])
    check(len(palaces) == 10, "shi: ChartResult.palaces length")
    if len(palaces) == 10:
        check(palaces[5] is None, "shi: center palace is null")
        check(isinstance(palaces[1], dict), "shi: palace 1 present")
    check(len(chart.get("hidden_stems", [])) == 10, "shi: hidden_stems length")
    check(len(chart.get("tian_men", [])) == 12, "shi: tian_men length")
    check(len(chart.get("di_hu", [])) == 12, "shi: di_hu length")
    si_zhu = chart.get("si_zhu", {})
    check(solar.get("year_gz") == si_zhu.get("year", {}).get("gan_zhi"),
          "shi: time context year pillar matches engine result")
    check(solar.get("month_gz") == si_zhu.get("month", {}).get("gan_zhi"),
          "shi: time context month pillar matches engine result")
    check(solar.get("day_gz") == si_zhu.get("day", {}).get("gan_zhi"),
          "shi: time context day pillar matches engine result")
    check(solar.get("hour_gz") == si_zhu.get("hour", {}).get("gan_zhi"),
          "shi: time context hour pillar matches engine result")
    check(all(item.get("ok") is True for item in document.get("checks", [])),
          "shi: all structural checks pass")


def test_ke(runner: Runner) -> None:
    proc = runner.run("--pan", "ke", "--time", "2026-12-15 19:03:00",
                      "--custom-ju", "3", "--custom-yinyang", "阴")
    document = parse_json(proc, "ke")
    if document is None:
        return
    check_common(document, "ke")
    chart_step = stage(document, "compute_chart")
    request = chart_step.get("request", {})
    chart = chart_step.get("result", {})
    check(request.get("pan_type") == "刻盘", "ke: chart request pan type")
    check(request.get("custom_ju") == 3, "ke: custom ju passed through")
    check(request.get("custom_ju_yinyang") == "阴", "ke: custom yin/yang passed through")
    check(isinstance(chart.get("si_zhu", {}).get("minute"), str), "ke: ke pillar present")


def test_xin(runner: Runner) -> None:
    proc = runner.run("--pan", "xin", "--time", "2026-12-15 19:00:00")
    document = parse_json(proc, "xin")
    if document is None:
        return
    check_common(document, "xin")
    check(document.get("inputs", {}).get("xinpan_fill") is None,
          "xin: background run has no fill input")
    fill_proc = runner.run(
        "--pan", "xin", "--time", "2026-12-15 19:00:00",
        "--xin-anchor-palace", "4",
        "--xin-deity", "符",
        "--xin-heaven-stem", "戊",
        "--xin-earth-stem", "己",
        "--xin-star", "蓬",
        "--xin-gate", "休",
    )
    filled = parse_json(fill_proc, "xin-fill")
    if filled is None:
        return
    check_common(filled, "xin")
    check([item.get("stage") for item in filled["steps"]] ==
          ["resolve_time", "compute_chart", "compute_xinpan_fill"],
          "xin: fill step order")
    fill_step = stage(filled, "compute_xinpan_fill")
    fill_request = fill_step.get("request", {})
    fill_result = fill_step.get("result", {})
    check(fill_request.get("anchor_palace") == 4, "xin: anchor palace echoed")
    check(fill_request.get("anchor", {}).get("earth_stem") == "己", "xin: anchor earth stem")
    check(fill_result.get("error") == "", "xin: fill returns no error")
    check(isinstance(fill_result.get("ju_gong"), int) and 1 <= fill_result["ju_gong"] <= 9,
          "xin: fill root palace in 1..9")
    check(len(fill_result.get("cells", [])) == 9, "xin: fill cells length")
    check(len(fill_result.get("an_gan", [])) == 9, "xin: fill hidden stems length")
    check(any(item.get("name") == "xinpan_fill_success" and item.get("ok") is True
              for item in filled.get("checks", [])), "xin: fill success check")


def test_shanxiang(runner: Runner) -> None:
    proc = runner.run("--pan", "shanxiang", "--shanxiang-degree", "123",
                      "--shanxiang-year", "2026")
    document = parse_json(proc, "shanxiang")
    if document is None:
        return
    check_common(document, "shanxiang")
    check([item.get("stage") for item in document["steps"]] == ["compute_shanxiang"],
          "shanxiang: single engine call")
    shanxiang = stage(document, "compute_shanxiang")
    result = shanxiang.get("result", [])
    check(isinstance(result, list) and len(result) == 13, "shanxiang: 13 variants")
    check(all(len(item.get("palaces", [])) == 10 for item in result),
          "shanxiang: palaces arrays use 1..9 index layout")
    check(shanxiang.get("request") == {"degree": 123, "year": 2026},
          "shanxiang: raw request")

    fallback = runner.run("--pan", "shanxiang", "--shanxiang-degree", "0",
                          "--time", "2026-12-15 19:00:00")
    fallback_document = parse_json(fallback, "shanxiang-time")
    if fallback_document is not None:
        check_common(fallback_document, "shanxiang")
        check(fallback_document.get("inputs", {}).get("shanxiang_year") == 2026,
              "shanxiang: year falls back to --time")
        check(fallback_document.get("inputs", {}).get("shanxiang_year_source") == "time.year",
              "shanxiang: fallback source")


def test_chuanren(runner: Runner) -> None:
    proc = runner.run(
        "--pan", "chuanren", "--time", "2026-12-15 19:00:00",
        "--shi-ke", "刻家", "--zi-ju", "阴3", "--yong-shen", "甲",
        "--gui-ren", "阳贵", "--nian-ming", "丙",
    )
    document = parse_json(proc, "chuanren")
    if document is None:
        return
    check_common(document, "chuanren")
    check([item.get("stage") for item in document["steps"]] ==
          ["resolve_chuanren_time", "compute_chuanren", "compute_chart"],
          "chuanren: step order")
    chuanren = stage(document, "compute_chuanren")
    request = chuanren.get("request", {})
    result = chuanren.get("result", {})
    check(request.get("shi_ke") == "刻家", "chuanren: shi/ke option echoed")
    check(request.get("zi_ju") == "阴3", "chuanren: zi_ju option echoed")
    check(request.get("yong_shen") == "甲", "chuanren: yong_shen echoed")
    check(request.get("gui_ren") == "阳贵", "chuanren: gui_ren echoed")
    check(request.get("nian_ming") == "丙", "chuanren: nian_ming echoed")
    check(len(result.get("tian_pan", [])) == 13, "chuanren: tian_pan length")
    check(len(result.get("tian_gans", [])) == 13, "chuanren: tian_gans length")
    check(len(result.get("tian_jiangs", [])) == 13, "chuanren: tian_jiangs length")
    check(len(result.get("duty_by_branch", [])) == 12, "chuanren: duty_by_branch length")
    base = stage(document, "compute_chart")
    base_request = base.get("request", {})
    check(base_request.get("pan_type") == "刻盘", "chuanren: base chart pan type")
    check(base_request.get("custom_ju") == 3, "chuanren: base chart custom ju")
    check(base_request.get("custom_ju_yinyang") == "阴",
          "chuanren: base chart custom yin/yang")


def test_mingli(runner: Runner) -> None:
    proc = runner.run(
        "--pan", "mingli", "--birth", "1990-05-06 07:08:00",
        "--gender", "乾造", "--name", "测试", "--now-year", "2026",
    )
    document = parse_json(proc, "mingli")
    if document is None:
        return
    check_common(document, "mingli")
    check([item.get("stage") for item in document["steps"]] ==
          ["resolve_time", "compute_chart", "compute_bazi", "compute_mingli"],
          "mingli: substep order")
    check(document.get("inputs", {}).get("birth_source") == "birth",
          "mingli: explicit birth source")
    mingli = stage(document, "compute_mingli").get("result", {})
    check(len(mingli.get("si_zhu", [])) == 4, "mingli: four pillars array")
    check(isinstance(mingli.get("qr"), dict), "mingli: raw chart result present")
    check(isinstance(mingli.get("bz_full"), dict), "mingli: raw bazi chart present")
    check(isinstance(mingli.get("bz"), dict), "mingli: raw dayun result present")


def test_errors(runner: Runner) -> None:
    missing = runner.run("--pan", "shi")
    check(missing.returncode == 2, "missing time should exit 2", missing)
    check("missing required --time" in missing.stderr, "missing time diagnostic", missing)
    check(missing.stdout == "", "usage errors should keep stdout empty", missing)

    wrong = runner.run("--pan", "shi", "--time", "2026-12-15 19:00:00", "--gender", "男")
    check(wrong.returncode == 2, "mode-inapplicable option should exit 2", wrong)
    check("not valid for pan shi" in wrong.stderr, "mode option diagnostic", wrong)

    invalid = runner.run("--pan", "shi", "--time", "2026-02-30 12:00:00")
    invalid_doc = None
    try:
        invalid_doc = json.loads(invalid.stdout)
    except json.JSONDecodeError:
        check(False, "invalid date should still emit an error JSON document", invalid)
    check(invalid.returncode == 1, "invalid date should exit 1", invalid)
    if isinstance(invalid_doc, dict):
        check(invalid_doc.get("ok") is False, "invalid date: ok false")
        error = invalid_doc.get("error", {})
        check(isinstance(error, dict) and error.get("kind") == "engine",
              "invalid date: engine error kind")
        steps = invalid_doc.get("steps", [])
        check(bool(steps) and steps[0].get("stage") == "resolve_time",
              "invalid date: failing stage recorded")
        check(bool(steps) and "error" in steps[0],
              "invalid date: raw error step kept")

    bad_fill = runner.run(
        "--pan", "xin", "--time", "2026-12-15 19:00:00",
        "--xin-anchor-palace", "4", "--xin-deity", "符",
    )
    try:
        fill_doc = json.loads(bad_fill.stdout)
    except json.JSONDecodeError:
        check(False, "invalid fill should emit an error JSON document", bad_fill)
        fill_doc = {}
    check(bad_fill.returncode == 1, "invalid fill should exit 1", bad_fill)
    check(fill_doc.get("ok") is False, "invalid fill: ok false")
    check(any(item.get("name") == "xinpan_fill_success" and item.get("ok") is False
              for item in fill_doc.get("checks", [])), "invalid fill: failed check present")
    fill_step = stage(fill_doc, "compute_xinpan_fill") if fill_doc else {}
    check(fill_step.get("result", {}).get("error", "") != "",
          "invalid fill: raw engine error kept")


def test_output_and_compact(runner: Runner) -> None:
    proc_compact = runner.run("--pan", "shi", "--time", "2026-12-15 19:00:00", "--compact")
    compact = parse_json(proc_compact, "compact")
    if compact is not None:
        check(proc_compact.stdout.count("\n") <= 1, "compact: JSON should be a single line")

    pretty = runner.run("--pan", "shi", "--time", "2026-12-15 19:00:00")
    if pretty.returncode == 0:
        check(pretty.stdout.count("\n") > 5, "pretty JSON should be multi-line")

    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "raw.json"
        written = runner.run("--pan", "shi", "--time", "2026-12-15 19:00:00",
                             "--compact", "--output", str(path))
        check(written.returncode == 0, "--output should exit 0", written)
        check(written.stdout == "", "--output should not duplicate JSON on stdout", written)
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            check(False, f"--output file is not valid JSON: {exc}", written)
            data = None
        if isinstance(data, dict):
            check(data.get("schema") == "qimen.headless.engine_raw", "--output schema")


def test_standalone_has_no_qt(binary: Path) -> None:
    ldd = shutil.which("ldd")
    if ldd is None:
        return
    proc = subprocess.run([ldd, str(binary)], capture_output=True, text=True,
                          encoding="utf-8", errors="replace", check=False)
    if proc.returncode != 0:
        return
    check("libQt" not in proc.stdout and "Qt6" not in proc.stdout,
          "qimen_headless must not link Qt", proc)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("--app", action="store_true",
                        help="binary is qimen_app; invoke it through --headless")
    args = parser.parse_args()

    runner = Runner(args.binary.resolve(), args.app)
    test_help(runner)
    test_shi(runner)
    test_ke(runner)
    test_xin(runner)
    test_shanxiang(runner)
    test_chuanren(runner)
    test_mingli(runner)
    test_errors(runner)
    test_output_and_compact(runner)
    if not args.app:
        test_standalone_has_no_qt(args.binary)

    if failures:
        print(f"headless CLI test failed: {len(failures)} of {check_count} checks",
              file=sys.stderr)
        return 1
    print(f"headless CLI test passed: {check_count} checks")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
