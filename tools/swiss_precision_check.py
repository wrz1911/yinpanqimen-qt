#!/usr/bin/env python3
"""用外部 Swiss Ephemeris 生成当前 fork 的节气秒级残差报告。

Swiss 源码与星历文件不进入仓库；需要本机提供 swephexp.h、libswe.a 和 .se1 文件。
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REF = ROOT / "data" / "astronomy" / "reference"
TMP = ROOT / ".tmp"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--swiss-src", default=os.environ.get("SWISSEPH_SRC", "/tmp/swisseph-src"))
    parser.add_argument("--ephe", default=str(ROOT / "data/astronomy/raw/swisseph/ephe"))
    parser.add_argument("--start", type=int, default=1900)
    parser.add_argument("--end", type=int, default=2100)
    return parser.parse_args()


def ensure_tools(args: argparse.Namespace) -> tuple[Path, Path]:
    swiss_src = Path(args.swiss_src)
    swiss_lib = swiss_src / "libswe.a"
    header = swiss_src / "swephexp.h"
    ephe = Path(args.ephe)
    for path, hint in (
        (swiss_lib, "Swiss 静态库 libswe.a"),
        (header, "Swiss 头文件 swephexp.h"),
        (ephe, "Swiss 星历目录"),
    ):
        if not path.exists():
            raise SystemExit(f"缺少 {hint}: {path}（用 --swiss-src/--ephe 指定）")
    return swiss_src, ephe


def build_probe(swiss_src: Path) -> Path:
    TMP.mkdir(exist_ok=True)
    helper = TMP / "swiss_precision_probe"
    archive = ROOT / "build" / "libqimen" / "libtyme.a"
    if not archive.exists():
        raise SystemExit("找不到 build/libqimen/libtyme.a；先构建 build/")
    subprocess.run(
        [
            os.environ.get("CXX", "c++"),
            "-std=c++26",
            "-O2",
            "-I",
            str(ROOT / "libqimen/third_party/tyme4cpp"),
            "-I",
            str(swiss_src),
            str(ROOT / "tools/swiss_precision_probe.cpp"),
            str(archive),
            str(swiss_src / "libswe.a"),
            "-lm",
            "-o",
            str(helper),
        ],
        check=True,
    )
    return helper


def summarize(rows: list[dict], start: int, end: int) -> dict:
    selected = [row for row in rows if start <= row["year"] <= end]
    if not selected:
        return {"checked": 0}
    final = [row["diff"] for row in selected]
    model = [row["model"] for row in selected]
    return {
        "checked": len(selected),
        "project_minus_swiss_seconds": {
            "max_abs_seconds": round(max(abs(value) for value in final), 3),
            "mean_seconds": round(sum(final) / len(final), 3),
        },
        "model_residual_seconds": {
            "max_abs_seconds": round(max(abs(value) for value in model), 3),
            "mean_seconds": round(sum(model) / len(model), 3),
        },
    }


def main() -> int:
    args = parse_args()
    swiss_src, ephe = ensure_tools(args)
    helper = build_probe(swiss_src)
    output = subprocess.run(
        [str(helper), str(ephe), str(args.start), str(args.end)],
        text=True,
        capture_output=True,
        check=True,
    ).stdout
    version = ""
    rows: list[dict] = []
    for line in output.splitlines():
        if line.startswith("# SWISS_VERSION "):
            version = line.split(maxsplit=2)[2]
        elif line.startswith("TERM "):
            parts = line.split()
            rows.append(
                {
                    "year": int(parts[1]),
                    "index": int(parts[2]),
                    "diff": float(parts[5]),
                    "model": float(parts[8]),
                }
            )
    report = {
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "swiss_version": version,
        "swiss_src": str(swiss_src),
        "ephe": str(ephe),
        "ranges": {
            "1900-2052": summarize(rows, 1900, 2052),
            "1900-2100": summarize(rows, 1900, 2100),
        },
    }
    REF.mkdir(parents=True, exist_ok=True)
    path = REF / "swiss-report.json"
    path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    print(f"报告：{path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
