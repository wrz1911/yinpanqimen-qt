#!/usr/bin/env python3
"""用权威公开数据验收 libqimen 的日期/时间计算。

只比较可证伪的量：节气时刻、HKO 农历日/月首、干支日。
不评判奇门/八字/六壬规则本身。
"""

from __future__ import annotations

import csv
import json
import re
import subprocess
import sys
from collections import defaultdict
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RAW = ROOT / "data" / "astronomy" / "raw"
REF = ROOT / "data" / "astronomy" / "reference"
TMP = ROOT / ".tmp"
HKO = RAW / "hko" / "calendar-text"
ZENODO = RAW / "zenodo" / "extracted"

HKO_TERMS = {
    "Moderate Cold": "小寒",
    "Severe Cold": "大寒",
    "Spring Commences": "立春",
    "Spring Showers": "雨水",
    "Insects Waken": "惊蛰",
    "Vernal Equinox": "春分",
    "Bright & Clear": "清明",
    "Corn Rain": "谷雨",
    "Summer Commences": "立夏",
    "Corn Forms": "小满",
    "Corn on Ear": "芒种",
    "Summer Solstice": "夏至",
    "Moderate Heat": "小暑",
    "Great Heat": "大暑",
    "Autumn Commences": "立秋",
    "End of Heat": "处暑",
    "White Dew": "白露",
    "Autumnal Equinox": "秋分",
    "Cold Dew": "寒露",
    "Frost": "霜降",
    "Winter Commences": "立冬",
    "Light Snow": "小雪",
    "Heavy Snow": "大雪",
    "Winter Solstice": "冬至",
}
TERM_INDEX = {
    "冬至": 0, "小寒": 1, "大寒": 2, "立春": 3, "雨水": 4, "惊蛰": 5, "春分": 6,
    "清明": 7, "谷雨": 8, "立夏": 9, "小满": 10, "芒种": 11, "夏至": 12, "小暑": 13,
    "大暑": 14, "立秋": 15, "处暑": 16, "白露": 17, "秋分": 18, "寒露": 19, "霜降": 20,
    "立冬": 21, "小雪": 22, "大雪": 23,
}
WEEKDAYS = "Monday|Tuesday|Wednesday|Thursday|Friday|Saturday|Sunday"
LINE_RE = re.compile(
    rf"^(\d{{4}})/(\d{{1,2}})/(\d{{1,2}})\s+(.*?)\s{{2,}}({WEEKDAYS})\s*(.*?)\s*$"
)
MONTH_RE = re.compile(r"^(\d+)(?:st|nd|rd|th) Lunar [Mm]onth$")


def parse_hko() -> tuple[list[dict], list[dict], list[dict]]:
    day_rows: list[dict] = []
    month_starts: list[dict] = []
    term_rows: list[dict] = []
    for path in sorted(HKO.glob("*.txt")):
        prev_ordinal: int | None = None
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            match = LINE_RE.match(line.strip())
            if not match:
                continue
            year, month, day, lunar_text, _weekday, term_text = match.groups()
            date = f"{int(year):04d}-{int(month):02d}-{int(day):02d}"
            lunar_text = lunar_text.strip()
            term_text = term_text.strip()

            month_match = MONTH_RE.match(lunar_text)
            if month_match:
                ordinal = int(month_match.group(1))
                leap = ordinal == prev_ordinal
                if not leap:
                    prev_ordinal = ordinal
                day_rows.append({"date": date, "lunar_day": 1})
                month_starts.append({"date": date, "month": ordinal, "leap": leap})
            elif lunar_text.isdigit():
                lunar_day = int(lunar_text)
                day_rows.append({"date": date, "lunar_day": lunar_day})
                # 较早年份 HKO 只给日序、不标月首；日序回到 1 即月首。
                if lunar_day == 1:
                    month_starts.append({"date": date, "month": None, "leap": None})
            else:
                continue

            if term_text in HKO_TERMS:
                term_rows.append({"date": date, "name": HKO_TERMS[term_text]})
    return day_rows, month_starts, term_rows


def parse_zenodo_terms() -> dict[tuple[int, int], dict]:
    result: dict[tuple[int, int], dict] = {}
    path = ZENODO / "solar_terms_1900_2052.csv"
    with path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            # Zenodo 的 term_index 1..24 是公历年内序号；24=冬至，
            # 对应 tyme 下一年的 index 0（冬至周期起点）。
            raw_index = int(row["term_index"])
            year = int(row["year"])
            index = 0 if raw_index == 24 else raw_index
            key = (year + 1 if raw_index == 24 else year, index)
            result[key] = {
                "name": row["term"],
                "datetime": datetime.fromisoformat(
                    f'{row["beijing_date"]}T{row["beijing_time"]}'
                ),
            }
    return result


def parse_zenodo_ganzhi() -> dict[str, str]:
    result: dict[str, str] = {}
    path = ZENODO / "ganzhi_day_1900_2052.csv"
    with path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            result[row["date"]] = row["ganzhi_day"]
    return result


def parse_project_export(path: Path) -> tuple[dict, dict, dict]:
    terms: dict[tuple[int, int], dict] = {}
    days: dict[str, dict] = {}
    ganzhi: dict[str, str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split(",")
        if parts[0] == "TERM":
            _, year, index, date, clock, name = parts
            terms[(int(year), int(index))] = {
                "datetime": datetime.fromisoformat(f"{date}T{clock}"),
                "name": name,
            }
        elif parts[0] == "DAY":
            _, date, lunar_year, month, lunar_day, leap, gz, term_index, term_name = parts
            days[date] = {
                "lunar_year": int(lunar_year),
                "month": int(month),
                "lunar_day": int(lunar_day),
                "leap": leap == "1",
                "term_index": int(term_index),
                "term_name": term_name,
            }
            ganzhi[date] = gz
    return terms, days, ganzhi


def compile_export() -> Path:
    TMP.mkdir(exist_ok=True)
    out = TMP / "astronomy_export"
    candidates = [ROOT / "build" / "libqimen" / "libtyme.a", ROOT.parent / "qimen-release" / "libqimen" / "libtyme.a"]
    archive = next((p for p in candidates if p.exists()), None)
    if archive is None:
        raise SystemExit("找不到 libtyme.a；先构建 build/")
    subprocess.run(
        [
            "c++", "-std=c++26", "-O2", "-I", str(ROOT / "libqimen/third_party/tyme4cpp"),
            str(ROOT / "tools/astronomy_export.cpp"), str(archive), "-o", str(out),
        ],
        check=True,
    )
    export = TMP / "astronomy_export.csv"
    with export.open("w", encoding="utf-8") as handle:
        subprocess.run([str(out)], check=True, stdout=handle)
    return export


def main() -> int:
    export = compile_export()
    project_terms, project_days, project_ganzhi = parse_project_export(export)
    zenodo_terms = parse_zenodo_terms()
    zenodo_ganzhi = parse_zenodo_ganzhi()
    hko_days, hko_starts, hko_terms = parse_hko()

    report: dict = {"sources": {}, "solar_terms": {}, "hko": {}, "ganzhi": {}}
    report["sources"]["project_export"] = str(export.relative_to(ROOT))

    # 1) 节气：与 Zenodo/DE421 北京时间秒级对拍。
    diffs = []
    missing = []
    for key, reference in zenodo_terms.items():
        ours = project_terms.get(key)
        if ours is None:
            missing.append(key)
            continue
        diffs.append(abs((ours["datetime"] - reference["datetime"]).total_seconds()))
    max_diff = max(diffs) if diffs else None
    term_mismatch = []
    for key, reference in zenodo_terms.items():
        ours = project_terms.get(key)
        if ours is not None:
            delta = abs((ours["datetime"] - reference["datetime"]).total_seconds())
            if delta > 60:
                term_mismatch.append((key, str(reference["datetime"]), str(ours["datetime"]), delta))
    report["solar_terms"] = {
        "reference": "Zenodo 23097011 / JPL DE421 / Beijing time",
        "checked": len(diffs),
        "missing": len(missing),
        "max_abs_seconds": max_diff,
        "tolerance_seconds": 60,
        "target_seconds": 5,
        "over_5_seconds": sum(d > 5 for d in diffs),
        "over_60_seconds": sum(d > 60 for d in diffs),
        "examples": term_mismatch[:5],
    }

    # 2) HKO 农历日序、月首与节气日期。
    lunar_day_mismatch = []
    month_mismatch = []
    hko_term_mismatch = []
    missing_days = []
    for row in hko_days:
        ours = project_days.get(row["date"])
        if ours is None:
            missing_days.append(row["date"])
        elif ours["lunar_day"] != row["lunar_day"]:
            lunar_day_mismatch.append((row["date"], row["lunar_day"], ours["lunar_day"]))
    for row in hko_starts:
        ours = project_days.get(row["date"])
        if ours is None:
            continue
        if ours["lunar_day"] != 1:
            month_mismatch.append((row["date"], row, ours))
        elif row["month"] is not None and (
            ours["month"] != row["month"] or ours["leap"] != row["leap"]
        ):
            month_mismatch.append((row["date"], row, ours))
    for row in hko_terms:
        ours = project_days.get(row["date"])
        if ours is not None and ours["term_name"] != row["name"]:
            hko_term_mismatch.append((row["date"], row["name"], ours["term_name"]))
    report["hko"] = {
        "reference": "Hong Kong Observatory 1901-2100",
        "days_checked": len(hko_days),
        "month_starts_checked": len(hko_starts),
        "term_dates_checked": len(hko_terms),
        "missing_days": len(missing_days),
        "lunar_day_mismatches": len(lunar_day_mismatch),
        "month_start_mismatches": len(month_mismatch),
        "term_date_mismatches": len(hko_term_mismatch),
        "examples": {
            "lunar_day": lunar_day_mismatch[:5],
            "month_start": month_mismatch[:5],
            "term_date": hko_term_mismatch[:5],
        },
    }

    # 3) 干支日：与 Zenodo 对拍。
    gz_mismatch = []
    for date, reference in zenodo_ganzhi.items():
        ours = project_ganzhi.get(date)
        if ours is not None and ours != reference:
            gz_mismatch.append((date, reference, ours))
    report["ganzhi"] = {
        "reference": "Zenodo 23097011 / sexagenary day",
        "checked": len(zenodo_ganzhi),
        "mismatches": len(gz_mismatch),
        "examples": gz_mismatch[:5],
    }

    REF.mkdir(parents=True, exist_ok=True)
    (REF / "report.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )

    print(json.dumps(report, ensure_ascii=False, indent=2))
    failed = (
        missing
        or (max_diff is not None and max_diff > 60)
        or missing_days
        or lunar_day_mismatch
        or month_mismatch
        or hko_term_mismatch
        or gz_mismatch
    )
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
