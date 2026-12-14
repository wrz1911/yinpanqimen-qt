#!/usr/bin/env python3
"""综合实时/按需天文接口检查。

- HKO 当日农历 API 与项目当日结果对比；
- NASA NeoWs 近地天体当日数据；
- NASA/JPL SBDB、Fireball 公开 API 可达性；
- JPL Horizons、USNO 月相 API 探测（网络不可达时记录，不伪装成功）。

原始响应写入 data/astronomy/raw/live/，报告写入 data/astronomy/reference/live-report.json，
两者都不进入 Git。
"""

from __future__ import annotations

import json
import subprocess
import sys
import urllib.error
import urllib.request
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RAW = ROOT / "data" / "astronomy" / "raw" / "live"
REF = ROOT / "data" / "astronomy" / "reference"
TMP = ROOT / ".tmp"
UA = "libqimen-live-astronomy/1.0"


def get(url: str, timeout: int = 30) -> tuple[int, bytes, str]:
    request = urllib.request.Request(url, headers={"User-Agent": UA})
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            return response.status, response.read(), ""
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        return 0, b"", str(exc)


def save(name: str, data: bytes) -> None:
    RAW.mkdir(parents=True, exist_ok=True)
    (RAW / name).write_bytes(data)


def query_project(day: str) -> dict:
    TMP.mkdir(exist_ok=True)
    binary = TMP / "astronomy_query"
    libqimen = ROOT / "build" / "libqimen" / "libqimen.a"
    libtyme = ROOT / "build" / "libqimen" / "libtyme.a"
    if not binary.exists() or binary.stat().st_mtime < (ROOT / "tools/astronomy_query.cpp").stat().st_mtime:
        subprocess.run(
            [
                "c++", "-std=c++26", "-O2",
                "-I", str(ROOT / "libqimen/include"),
                "-I", str(ROOT / "libqimen/third_party/tyme4cpp"),
                str(ROOT / "tools/astronomy_query.cpp"),
                str(libqimen), str(libtyme), "-o", str(binary),
            ],
            check=True,
        )
    output = subprocess.check_output([str(binary), day], text=True)
    result = {}
    for line in output.splitlines():
        parts = line.split(",", 1)
        result[parts[0]] = parts[1] if len(parts) == 2 else ""
    return result


def main() -> int:
    today = date.today().isoformat()
    report: dict = {"date": today, "project": {}, "hko": {}, "nasa": {}, "jpl": {}, "usno": {}}
    errors = []

    try:
        report["project"] = query_project(today)
    except (OSError, subprocess.CalledProcessError) as exc:
        errors.append(f"project query: {exc}")
        report["project"] = {"error": str(exc)}

    # HKO 当日农历 API；只保证当前/近期日期。
    status, body, error = get(
        f"https://data.weather.gov.hk/weatherAPI/opendata/lunardate.php?date={today}"
    )
    if status == 200 and body:
        save("hko-lunardate.json", body)
        try:
            hko = json.loads(body)
            report["hko"] = hko
            project_short = report["project"].get("LUNAR", "").split(",")[4] if "," in report["project"].get("LUNAR", "") else ""
            report["hko_match"] = hko.get("LunarDate") == project_short
        except json.JSONDecodeError as exc:
            errors.append(f"HKO JSON: {exc}")
    else:
        report["hko"] = {"error": error or f"HTTP {status}"}

    # NASA NeoWs：近地天体当日数据，DEMO_KEY 仅用于低频查询。
    neo_url = (
        "https://api.nasa.gov/neo/rest/v1/feed"
        f"?start_date={today}&end_date={today}&api_key=DEMO_KEY"
    )
    status, body, error = get(neo_url)
    if status == 200 and body:
        save("nasa-neows.json", body)
        try:
            neo = json.loads(body)
            report["nasa"]["neows"] = {
                "element_count": neo.get("element_count"),
                "dates": list(neo.get("near_earth_objects", {})),
            }
        except json.JSONDecodeError as exc:
            errors.append(f"NeoWs JSON: {exc}")
    else:
        report["nasa"]["neows"] = {"error": error or f"HTTP {status}"}

    # JPL SBDB / Fireball：公开，无需 key。
    for name, url in (
        ("sbdb", "https://ssd-api.jpl.nasa.gov/sbdb.api?sstr=1"),
        ("fireball", "https://ssd-api.jpl.nasa.gov/fireball.api?limit=2"),
    ):
        status, body, error = get(url)
        if status == 200 and body:
            save(f"jpl-{name}.json", body)
            try:
                data = json.loads(body)
                report["jpl"][name] = {
                    "ok": True,
                    "bytes": len(body),
                    "source": data.get("signature", {}).get("source"),
                    "count": data.get("count"),
                }
            except json.JSONDecodeError:
                report["jpl"][name] = {"ok": True, "bytes": len(body)}
        else:
            report["jpl"][name] = {"ok": False, "error": error or f"HTTP {status}"}

    # Horizons/USNO：目标权威接口，当前网络不稳定；记录真实可达性。
    horizons_url = (
        "https://ssd.jpl.nasa.gov/api/horizons.api?format=json&COMMAND=%2710%27"
        "&OBJ_DATA=NO&MAKE_EPHEM=YES&EPHEM_TYPE=OBSERVER&CENTER=%27500@399%27"
        f"&START_TIME=%27{today}%27&STOP_TIME=%27{today}%27"
        "&STEP_SIZE=%271%20d%27&QUANTITIES=%2731%27"
    )
    status, body, error = get(horizons_url, timeout=20)
    report["jpl"]["horizons"] = {
        "ok": status == 200 and bool(body),
        "error": None if status == 200 and body else (error or f"HTTP {status}"),
    }
    if status == 200 and body:
        save("jpl-horizons.json", body)

    status, body, error = get(
        f"https://aa.usno.navy.mil/api/moon/phases/date?date={today}&nump=2", timeout=15
    )
    report["usno"] = {
        "ok": status == 200 and bool(body),
        "error": None if status == 200 and body else (error or f"HTTP {status}"),
    }
    if status == 200 and body:
        save("usno-moon-phases.json", body)

    REF.mkdir(parents=True, exist_ok=True)
    (REF / "live-report.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 1 if errors or report.get("hko_match") is False else 0


if __name__ == "__main__":
    sys.exit(main())
