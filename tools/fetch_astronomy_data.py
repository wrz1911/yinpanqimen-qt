#!/usr/bin/env python3
"""拉取公开的天文/历法验收参考数据。

原始数据写入 data/astronomy/raw/，不进入 Git；清单同时写入 raw/manifest.json。
只使用可追溯的公开来源，具体许可见 data/astronomy/SOURCES.md。
"""

from __future__ import annotations

import concurrent.futures
import hashlib
import json
import os
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RAW = ROOT / "data" / "astronomy" / "raw"
HKO = RAW / "hko" / "calendar-text"
NASA = RAW / "nasa" / "eclipse"
JPL = RAW / "jpl"
ZENODO = RAW / "zenodo"
NADC = RAW / "nadc"
IERS = RAW / "iers"

UA = "libqimen-astronomy-acceptance/1.0 (+https://github.com/)"

SOURCES = {
    "hko": "https://www.hko.gov.hk/en/gts/time/calendar/text/files/T{y}e.txt",
    "zenodo": (
        "https://zenodo.org/api/records/23097011/files/"
        "%E6%95%B0%E6%8D%AE%E9%9B%86-%E5%85%AC%E5%85%B1%E8%B5%84%E4%BA%A7-v1.0.1.zip/content"
    ),
    "jpl": "https://cdn.jsdelivr.net/npm/@node-jhora/ephe@440.2.0/de440s.bsp",
    "nasa": "https://eclipse.gsfc.nasa.gov/{path}",
    "nadc": "https://nadc.china-vo.org/timedb/TimeFrequency_Bulletin_download?id=148",
    "iers": "https://hpiers.obspm.fr/iers/bul/bulc/Leap_Second.dat",
    "eop": "https://hpiers.obspm.fr/iers/eop/eopc04/eopc04.1962-now",
}


def fetch(url: str, target: Path, retries: int = 4) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists() and target.stat().st_size > 0:
        return
    for attempt in range(1, retries + 1):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": UA})
            with urllib.request.urlopen(req, timeout=90) as response:
                data = response.read()
            if not data:
                raise RuntimeError("empty response")
            tmp = target.with_suffix(target.suffix + ".part")
            tmp.write_bytes(data)
            tmp.replace(target)
            return
        except (urllib.error.URLError, TimeoutError, OSError) as exc:
            if attempt == retries:
                raise
            time.sleep(attempt * 2)


def hko_year(year: int) -> None:
    fetch(SOURCES["hko"].format(y=year), HKO / f"{year}.txt")


def main() -> int:
    for path in (HKO, NASA, JPL, ZENODO, NADC, IERS):
        path.mkdir(parents=True, exist_ok=True)

    with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
        list(pool.map(hko_year, range(1901, 2101)))

    fetch(SOURCES["zenodo"], ZENODO / "chinese-calendar-v1.0.1.zip")
    fetch(SOURCES["jpl"], JPL / "de440s.bsp")
    fetch(SOURCES["nadc"], NADC / "time-frequency-bulletin-148.pdf")
    fetch(SOURCES["iers"], NADC / "Leap_Second.dat")
    fetch(SOURCES["eop"], IERS / "eopc04.1962-now")

    for path in (
        "SEcat5/SE1901-2000.html",
        "SEcat5/SE2001-2100.html",
        "LEcat5/LE1901-2000.html",
        "LEcat5/LE2001-2100.html",
    ):
        fetch(SOURCES["nasa"].format(path=path), NASA / path.replace("/", "_"))

    # 解压 Zenodo 参考 CSV，供 verify 直接使用；原始 zip 同时保留。
    zenodo_zip = ZENODO / "chinese-calendar-v1.0.1.zip"
    zenodo_out = ZENODO / "extracted"
    zenodo_out.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zenodo_zip) as archive:
        for info in archive.infolist():
            name = Path(info.filename).name
            if name in {"solar_terms_1900_2052.csv", "ganzhi_day_1900_2052.csv",
                        "verification_2026_vs_zijinshan.csv"}:
                (zenodo_out / name).write_bytes(archive.read(info))

    manifest = []
    for path in sorted(RAW.rglob("*")):
        if not path.is_file():
            continue
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        manifest.append(
            {
                "path": str(path.relative_to(ROOT)),
                "bytes": path.stat().st_size,
                "sha256": digest,
            }
        )
    (RAW / "manifest.json").write_text(
        json.dumps({"generated_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"), "files": manifest},
                   ensure_ascii=False, indent=2)
        + "\n",
        encoding="utf-8",
    )
    print(f"下载完成：{len(manifest)} 个文件，清单 {RAW / 'manifest.json'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
