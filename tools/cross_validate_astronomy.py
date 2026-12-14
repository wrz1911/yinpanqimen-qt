#!/usr/bin/env python3
"""多来源并行交叉对拍。

设计原则：
- LLM 负责查源、写适配器和归纳冲突，不负责充当数值真值；
- 每个 oracle 独立解析，进程/线程并行；
- 结果按“官方权威、独立复算、被验收实现”分层，不做简单多数投票；
- 原始数据与报告都不进入 Git。
"""

from __future__ import annotations

import concurrent.futures
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify_astronomy as va  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
REF = ROOT / "data" / "astronomy" / "reference"


def load_sources() -> dict:
    """并行加载每个独立 oracle。"""
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        f_hko = pool.submit(va.parse_hko)
        f_zenodo_terms = pool.submit(va.parse_zenodo_terms)
        f_zenodo_ganzhi = pool.submit(va.parse_zenodo_ganzhi)
        f_export = pool.submit(va.compile_export)

        hko_days, hko_starts, hko_terms = f_hko.result()
        zenodo_terms = f_zenodo_terms.result()
        zenodo_ganzhi = f_zenodo_ganzhi.result()
        export = f_export.result()
        project_terms, project_days, project_ganzhi = va.parse_project_export(export)
    return {
        "hko_days": hko_days,
        "hko_starts": hko_starts,
        "hko_terms": hko_terms,
        "zenodo_terms": zenodo_terms,
        "zenodo_ganzhi": zenodo_ganzhi,
        "project_terms": project_terms,
        "project_days": project_days,
        "project_ganzhi": project_ganzhi,
    }


def main() -> int:
    s = load_sources()
    hko_term_by_name_date = {(r["name"], r["date"]) for r in s["hko_terms"]}

    # 1) 节气秒级：目前只有两个独立秒级来源；正确表述是 pairwise，不是多数投票。
    term_deltas = []
    term_missing = []
    zenodo_date_vs_hko = []
    boundary_terms = []
    for key, reference in s["zenodo_terms"].items():
        ours = s["project_terms"].get(key)
        if ours is None:
            term_missing.append(key)
            continue
        delta = (ours["datetime"] - reference["datetime"]).total_seconds()
        term_deltas.append(delta)
        expected_date = reference["datetime"].date().isoformat()
        # HKO 从 1901 开始；1900 的 24 个节气不属于其覆盖范围。
        if reference["datetime"].year < 1901:
            continue
        hko_has = (reference["name"], expected_date) in hko_term_by_name_date
        if not hko_has:
            midnight = reference["datetime"].hour * 3600 + reference["datetime"].minute * 60 + reference["datetime"].second
            distance = min(midnight, 86400 - midnight)
            item = (key, reference["name"], str(reference["datetime"]), distance)
            zenodo_date_vs_hko.append(item)
            if distance <= 900:
                boundary_terms.append(item)

    # 2) HKO 日期级：项目 vs 官方日期表。
    lunar_day_mismatch = []
    month_start_mismatch = []
    hko_term_date_mismatch = []
    for row in s["hko_days"]:
        ours = s["project_days"].get(row["date"])
        if ours is not None and ours["lunar_day"] != row["lunar_day"]:
            lunar_day_mismatch.append((row["date"], row["lunar_day"], ours["lunar_day"]))
    for row in s["hko_starts"]:
        ours = s["project_days"].get(row["date"])
        if ours is None:
            continue
        if ours["lunar_day"] != 1:
            month_start_mismatch.append((row["date"], "not day 1", ours["lunar_day"]))
        elif row["month"] is not None and (ours["month"] != row["month"] or ours["leap"] != row["leap"]):
            month_start_mismatch.append((row["date"], row["month"], row["leap"], ours["month"], ours["leap"]))
    for row in s["hko_terms"]:
        ours = s["project_days"].get(row["date"])
        if ours is not None and ours["term_name"] != row["name"]:
            hko_term_date_mismatch.append((row["date"], row["name"], ours["term_name"]))

    # 3) 干支：独立第二来源。
    ganzhi_mismatch = [
        (date, gz, s["project_ganzhi"].get(date))
        for date, gz in s["zenodo_ganzhi"].items()
        if s["project_ganzhi"].get(date) not in (None, gz)
    ]

    report = {
        "mode": "parallel-cross-validation",
        "authority_policy": [
            "紫金山天文台/GB/T 33661：最终历法权威",
            "HKO：官方日期级民用历",
            "JPL/DE：高精度星历复算",
            "Swiss Ephemeris：可选外部星历 oracle（AGPL，未并入）",
            "Zenodo DE421：独立第二来源",
            "tyme/libqimen：被验收实现",
        ],
        "sources": [
            {"name": "HKO", "role": "official date-level", "license": "government open data"},
            {"name": "Zenodo 23097011", "role": "independent DE421 reanalysis", "license": "CC BY 4.0"},
            {"name": "project/tyme", "role": "under test", "license": "MIT"},
        ],
        "term_seconds_pairwise": {
            "checked": len(term_deltas),
            "missing": len(term_missing),
            "max_abs_seconds": max((abs(x) for x in term_deltas), default=None),
            "mean_seconds": (sum(term_deltas) / len(term_deltas)) if term_deltas else None,
            "tolerance_seconds": 60,
            "target_seconds": 5,
            "over_5_seconds": sum(abs(x) > 5 for x in term_deltas),
            "over_60_seconds": sum(abs(x) > 60 for x in term_deltas),
            "cross_source": "Zenodo/DE421 vs project/tyme",
        },
        "hko_date_level": {
            "days_checked": len(s["hko_days"]),
            "lunar_day_mismatches": len(lunar_day_mismatch),
            "month_start_mismatches": len(month_start_mismatch),
            "term_date_mismatches": len(hko_term_date_mismatch),
            "zenodo_term_dates_missing_in_hko": len(zenodo_date_vs_hko),
            "boundary_disagreements": len(boundary_terms),
            "examples": {
                "lunar_day": lunar_day_mismatch[:3],
                "month_start": month_start_mismatch[:3],
                "term_date": hko_term_date_mismatch[:3],
            },
        },
        "ganzhi": {
            "checked": len(s["zenodo_ganzhi"]),
            "mismatches": len(ganzhi_mismatch),
            "examples": ganzhi_mismatch[:3],
        },
        "boundary_examples": [
            {"key": k, "term": n, "instant": d, "seconds_to_midnight": sec}
            for k, n, d, sec in boundary_terms[:8]
        ],
        "source_conflicts": {
            "solar_term_seconds": len(term_missing) + sum(abs(x) > 60 for x in term_deltas),
            "lunar_dates": len(lunar_day_mismatch) + len(month_start_mismatch),
            "term_dates": len(hko_term_date_mismatch) + len(zenodo_date_vs_hko) - len(boundary_terms),
            "ganzhi": len(ganzhi_mismatch),
        },
    }

    REF.mkdir(parents=True, exist_ok=True)
    (REF / "cross-report.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 1 if any(report["source_conflicts"].values()) else 0


if __name__ == "__main__":
    sys.exit(main())
