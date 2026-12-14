#!/usr/bin/env python3
"""用 IERS EOP 20 C04 与闰秒表核对当前 ΔT 模型。

只做时间尺度评估，不改变运行时结果。输入数据由
fetch_astronomy_data.py 下载到 data/astronomy/raw/（Git 忽略）。
"""

from __future__ import annotations

import bisect
import hashlib
import json
import os
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RAW = ROOT / "data" / "astronomy" / "raw"
REF = ROOT / "data" / "astronomy" / "reference"
TMP = ROOT / ".tmp"
EOP_FILE = RAW / "iers" / "eopc04.1962-now"
LEAP_FILE = RAW / "nadc" / "Leap_Second.dat"


def parse_leap_seconds() -> list[tuple[float, int]]:
    rows: list[tuple[float, int]] = []
    for line in LEAP_FILE.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) < 5 or not parts[0].replace(".", "", 1).isdigit():
            continue
        try:
            rows.append((float(parts[0]), int(parts[4])))
        except ValueError:
            continue
    rows.sort()
    if not rows:
        raise SystemExit(f"无法解析闰秒表: {LEAP_FILE}")
    return rows


def parse_eop() -> list[tuple[int, int, int, float, float]]:
    rows: list[tuple[int, int, int, float, float]] = []
    for line in EOP_FILE.read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) < 8:
            continue
        try:
            rows.append(
                (
                    int(parts[0]),
                    int(parts[1]),
                    int(parts[2]),
                    float(parts[4]),
                    float(parts[7]),
                )
            )
        except ValueError:
            continue
    return rows


def compile_export() -> Path:
    TMP.mkdir(exist_ok=True)
    out = TMP / "delta_t_export"
    archive = ROOT / "build" / "libqimen" / "libtyme.a"
    if not archive.exists():
        raise SystemExit("找不到 libtyme.a；先构建 build/")
    subprocess.run(
        [
            os.environ.get("CXX", "c++"),
            "-std=c++26",
            "-O2",
            "-I",
            str(ROOT / "libqimen/third_party/tyme4cpp"),
            str(ROOT / "tools/delta_t_export.cpp"),
            str(archive),
            "-o",
            str(out),
        ],
        check=True,
    )
    return out


def decimal_year(mjd: float) -> float:
    # 与 tyme::util::ShouXingUtil::dt_calc 的年份输入保持一致。
    return 2000.0 + (mjd + 2400000.5 - 2451545.0) / 365.2425


def main() -> int:
    if not EOP_FILE.exists() or not LEAP_FILE.exists():
        print("缺少 EOP/闰秒数据；先运行 python3 tools/fetch_astronomy_data.py")
        return 1

    leaps = parse_leap_seconds()
    leap_mjds = [item[0] for item in leaps]
    rows = [row for row in parse_eop() if row[3] >= 41317.0]  # 1972-01-01 起有 TAI-UTC
    years: list[float] = []
    references: list[float] = []
    dut1: list[float] = []
    dates: list[tuple[int, int, int, float]] = []
    for year, month, day, mjd, ut1_minus_utc in rows:
        index = bisect.bisect_right(leap_mjds, mjd) - 1
        if index < 0:
            continue
        tai_minus_utc = leaps[index][1]
        years.append(decimal_year(mjd))
        references.append(tai_minus_utc + 32.184 - ut1_minus_utc)
        dut1.append(ut1_minus_utc)
        dates.append((year, month, day, mjd))

    helper = compile_export()
    output = subprocess.run(
        [str(helper)],
        input="".join(f"{year:.12f}\n" for year in years),
        text=True,
        capture_output=True,
        check=True,
    ).stdout.split()
    projects = [float(value) for value in output]
    diffs = [project - reference for project, reference in zip(projects, references)]

    def stats(values: list[float]) -> dict:
        return {
            "max_abs_seconds": round(max(abs(value) for value in values), 6),
            "mean_seconds": round(sum(values) / len(values), 6),
            "min_seconds": round(min(values), 6),
            "max_seconds": round(max(values), 6),
        }

    max_index = max(range(len(diffs)), key=lambda index: abs(diffs[index]))
    recent = [index for index, (year, *_rest) in enumerate(dates) if year >= 2012]
    report = {
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "sources": {
            "eop": "IERS EOP 20 C04 (https://hpiers.obspm.fr/iers/eop/eopc04/eopc04.1962-now)",
            "leap_seconds": "IERS Leap_Second.dat",
            "project": "tyme dt_calc",
        },
        "files": {
            "eop_sha256": hashlib.sha256(EOP_FILE.read_bytes()).hexdigest(),
            "leap_seconds_sha256": hashlib.sha256(LEAP_FILE.read_bytes()).hexdigest(),
        },
        "checked": {
            "start_date": f"{dates[0][0]:04d}-{dates[0][1]:02d}-{dates[0][2]:02d}",
            "end_date": f"{dates[-1][0]:04d}-{dates[-1][1]:02d}-{dates[-1][2]:02d}",
            "days": len(dates),
            "start_mjd": dates[0][3],
            "end_mjd": dates[-1][3],
        },
        "dut1_seconds": {
            "min": round(min(dut1), 9),
            "max": round(max(dut1), 9),
        },
        "project_minus_iers_seconds": {
            **stats(diffs),
            "max_abs_date": f"{dates[max_index][0]:04d}-{dates[max_index][1]:02d}-{dates[max_index][2]:02d}",
            "recent_2012_plus_max_abs_seconds": round(
                max(abs(diffs[index]) for index in recent), 6
            ),
        },
        "note": "TT-UT1 = TAI-UTC + 32.184 - (UT1-UTC); decimal year = 2000 + (MJD+2400000.5-2451545)/365.2425.",
    }
    REF.mkdir(parents=True, exist_ok=True)
    output_path = REF / "eop-report.json"
    output_path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    print(f"报告：{output_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
