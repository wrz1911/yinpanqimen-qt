#!/usr/bin/env python3
"""校验公共 ABI 头、字段注释与 ABI 文档是否一一对应。

用法：
  python3 tools/check_abi_docs.py --write   # 生成 docs/ABI-SURFACE.md
  python3 tools/check_abi_docs.py --check   # 校验（CTest 使用）
  python3 tools/check_abi_docs.py --report  # 只打印审计结果

范围是下方 TARGETS 明确列出的公共结果/领域类型；请求结构、Raw 桥接层
和内部实现不在 ABI-SURFACE 范围内，避免文档被实现细节淹没。
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SURFACE = ROOT / "docs" / "ABI-SURFACE.md"

# (header, [enum/struct names])。顺序就是文档顺序。
TARGETS = [
    ("libqimen/include/qimen/types.h", ["PanType", "WuXing", "SiHai", "CivilTime",
                                           "PalaceNumber", "SolarTermIndex"]),
    ("libqimen/include/qimen/model/chart_result.h",
     ["PillarResult", "SiZhuResult", "LocatedResult", "MaResult", "GzResult",
      "PalaceResult", "ChartResult"]),
    ("libqimen/include/qimen/model/palace_data.h", ["PalaceData"]),
    ("libqimen/include/qimen/model/chart_data.h",
     ["DaYunItem", "LiuNianItem", "MingLiData", "ChuanRenData", "ShanXiangData",
      "ChartData"]),
    ("libqimen/include/qimen/engine/shanxiang.h",
     ["ShanXiangPalace", "ShanXiangExpect", "ShanXiangItem"]),
    ("libqimen/include/qimen/engine/mingli.h", ["PillarSlot", "MingLiResult"]),
    ("libqimen/include/qimen/engine/chuanren.h",
     ["MoonGeneralInfo", "NobleInfo", "ChuanRenCustomJu", "ShiYunMing",
      "ChuanRenResult"]),
    ("libqimen/include/qimen/engine/jinkou.h",
     ["JinKouCourse", "JinKouPan", "JinKouDunItem", "JinKouDunResult",
      "JinKouLiuQinItem", "JinKouYinKeResult", "JinKouXianQiResult"]),
    ("libqimen/include/qimen/engine/xinpan.h", ["XinPanCell", "XinPanFillResult"]),
]


FUNCTION_TARGETS = [
    ("libqimen/include/qimen/time/tyme_bridge.h",
     ["resolve_time", "resolve_chuanren_time", "jie_qi_text", "lunar_short",
      "lunar_full", "lunar_texts"]),
    ("libqimen/include/qimen/engine/chart_engine.h", ["compute_chart"]),
    ("libqimen/include/qimen/engine/chart_data_factory.h",
     ["create_chart_data", "create_chart_data_from_result", "create_jinkou_panel",
      "parse_gongli"]),
    ("libqimen/include/qimen/engine/bazi.h",
     ["compute_bazi", "compute_dayun", "compute_dayun_from_chart", "compute_xiaoyun",
      "compute_yun_shensha", "compute_liu_yue", "compute_liu_ri", "compute_liu_shi"]),
    ("libqimen/include/qimen/engine/chuanren.h", ["compute_chuanren"]),
    ("libqimen/include/qimen/engine/mingli.h", ["compute_mingli", "xun_kong_of"]),
    ("libqimen/include/qimen/engine/shanxiang.h", ["compute_shanxiang"]),
    ("libqimen/include/qimen/engine/jinkou.h",
     ["compute_jinkou", "compute_jinkou_dun", "compute_jinkou_liu_qin",
      "compute_jinkou_yin_ke", "compute_jinkou_xianqi_ren_yuan",
      "compute_jinkou_xianqi_gui_shen"]),
    ("libqimen/include/qimen/engine/xinpan.h",
     ["compute_xinpan_fill", "xinpan_kun2_options", "xinpan_build_fly_order"]),
    ("libqimen/include/qimen/engine/shensha.h", ["compute_shensha"]),
]


def strip_comment(text: str) -> tuple[str, str]:
    """把一行拆成（代码, 注释）；只处理本仓库使用的 // 与 /// 注释。"""
    quote = None
    i = 0
    while i < len(text):
        c = text[i]
        if quote:
            if c == "\\":
                i += 2
                continue
            if c == quote:
                quote = None
            i += 1
            continue
        if c in "\"'":
            quote = c
            i += 1
            continue
        if c == "/" and i + 1 < len(text) and text[i + 1] == "/":
            comment = text[i + 2:].strip().lstrip("/").strip()
            if comment.startswith("<"):
                comment = comment[1:].lstrip()
            return text[:i].rstrip(), comment
        i += 1
    return text.rstrip(), ""


def matching_brace(text: str, open_pos: int) -> int:
    depth = 0
    for i in range(open_pos, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
    raise ValueError("unmatched brace")


def struct_body(header: str, name: str) -> str:
    m = re.search(rf"\bstruct\s+{re.escape(name)}\s*\{{", header)
    if not m:
        raise ValueError(f"struct {name} not found")
    end = matching_brace(header, m.end() - 1)
    return header[m.end():end]


def enum_body(header: str, name: str) -> str:
    m = re.search(rf"\benum\s+class\s+{re.escape(name)}(?:\s*:\s*[^\{{]+)?\s*\{{", header)
    if not m:
        raise ValueError(f"enum {name} not found")
    end = matching_brace(header, m.end() - 1)
    return header[m.end():end]


def split_top_level(text: str) -> list[str]:
    """按顶层逗号拆声明；模板/括号/方括号里的逗号不拆。"""
    parts: list[str] = []
    start = 0
    depth = 0
    for i, ch in enumerate(text):
        if ch in "<([":
            depth += 1
        elif ch in ">)]":
            depth -= 1
        elif ch == "," and depth == 0:
            parts.append(text[start:i].strip())
            start = i + 1
    parts.append(text[start:].strip())
    return [p for p in parts if p]


def balanced_type(text: str) -> bool:
    depth = 0
    for ch in text:
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
            if depth < 0:
                return False
    return depth == 0


def parse_fields(body: str) -> list[dict[str, str]]:
    fields: list[dict[str, str]] = []
    pending: list[str] = []
    brace = 0
    for raw in body.splitlines():
        code, inline = strip_comment(raw)
        stripped = code.strip()
        if not stripped:
            if inline:
                pending.append(inline)
            continue
        # 方法体：进入大括号后跳过，直到闭合。
        if brace > 0:
            brace += stripped.count("{") - stripped.count("}")
            continue
        if "(" in stripped and stripped.endswith(";"):
            pending.clear()
            continue
        if "{" in stripped and "}" not in stripped and not stripped.endswith(";"):
            brace += stripped.count("{") - stripped.count("}")
            pending.clear()
            continue
        if not stripped.endswith(";"):
            if inline:
                pending.append(inline)
            continue
        decl = stripped.rstrip(";").strip()
        # 去掉函数指针/方法等（字段声明不含括号）。
        if "(" in decl or ")" in decl:
            pending.clear()
            continue
        # 顶层逗号多声明（如 int sy = 0, sm = 1）；模板内逗号不拆。
        parts = split_top_level(decl)
        for part in parts:
            m = re.match(r"^(.*?)\s+([A-Za-z_]\w*)\s*(?:=\s*(.*))?$", part)
            if not m:
                continue
            typ = re.sub(r"\s+", " ", m.group(1)).strip()
            name = m.group(2)
            default = (m.group(3) or "").strip()
            # 去掉尾部 {} 初始化。
            if default == "{}":
                default = "{}"
            comment = inline or " ".join(pending).strip()
            if not typ or not balanced_type(typ) or typ[0].isdigit():
                raise ValueError(f"struct field type parse failed: {name}: {part!r}")
            fields.append({"name": name, "type": typ, "default": default,
                           "comment": comment})
        pending.clear()
    return fields


def parse_enum(body: str) -> list[dict[str, str]]:
    values: list[dict[str, str]] = []
    pending: list[str] = []
    nxt = 0
    for raw in body.splitlines():
        code, inline = strip_comment(raw)
        if not code.strip():
            if inline:
                pending.append(inline)
            continue
        for part in code.split(","):
            part = part.strip()
            if not part:
                continue
            m = re.match(r"^([A-Za-z_]\w*)(?:\s*=\s*(.+))?$", part)
            if not m:
                continue
            value = m.group(1)
            explicit = (m.group(2) or "").strip()
            if explicit:
                try:
                    nxt = int(explicit, 0)
                except ValueError:
                    pass
            values.append({"name": value, "value": str(nxt),
                           "comment": inline or " ".join(pending).strip()})
            nxt += 1
        pending.clear()
    return values


def parse_functions(header: str, rel: str, names: list[str]) -> tuple[list[dict], list[str]]:
    """提取指定公共函数的完整声明和紧邻上方的注释。"""
    functions: list[dict] = []
    errors: list[str] = []
    for name in names:
        pattern = re.compile(rf"\b{re.escape(name)}\s*\([^;{{}}]*\)\s*"
                             r"(?:const\s*)?(?:noexcept\s*)?;", re.S)
        m = pattern.search(header)
        if not m:
            errors.append(f"{rel}: function {name} 声明未找到")
            continue
        line_start = header.rfind("\n", 0, m.start()) + 1
        signature = re.sub(r"\s+", " ", header[line_start:m.end()]).strip()
        # 找上方连续的 /// 文档注释块（允许夹一行空行）。
        before = header[:line_start].splitlines()
        comments: list[str] = []
        skipping_blank = True
        for line in reversed(before):
            t = line.strip()
            if not t:
                if comments or skipping_blank:
                    skipping_blank = False
                    continue
                break
            if t.startswith("///") or t.startswith("//"):
                comments.append(t.lstrip("/").strip())
                skipping_blank = False
            else:
                break
        comments.reverse()
        comment = " ".join(comments).strip()
        # 去掉 Doxygen 标签前缀，保留可读文本。
        comment = re.sub(r"@(?:brief|param|return|note)\s*", "", comment).strip()
        if not comment:
            errors.append(f"{rel}: function {name} 缺少注释")
        functions.append({"name": name, "header": rel, "signature": signature,
                          "comment": comment})
    return functions, errors


def collect() -> tuple[list[dict], list[dict], list[dict], list[str]]:
    enums: list[dict] = []
    structs: list[dict] = []
    functions: list[dict] = []
    errors: list[str] = []
    for rel, names in TARGETS:
        header_path = ROOT / rel
        header = header_path.read_text()
        for name in names:
            try:
                if re.search(rf"\benum\s+class\s+{re.escape(name)}\b", header):
                    body = enum_body(header, name)
                    values = parse_enum(body)
                    enums.append({"name": name, "header": rel, "values": values})
                    for v in values:
                        if not v["comment"]:
                            errors.append(f"{rel}: enum {name}::{v['name']} 缺少注释")
                else:
                    body = struct_body(header, name)
                    fields = parse_fields(body)
                    structs.append({"name": name, "header": rel, "fields": fields})
                    for f in fields:
                        if not f["comment"]:
                            errors.append(f"{rel}: struct {name}::{f['name']} 缺少注释")
                    if not fields:
                        errors.append(f"{rel}: struct {name} 没有解析到字段")
            except ValueError as exc:
                errors.append(f"{rel}: {exc}")
    for rel, names in FUNCTION_TARGETS:
        parsed, ferrors = parse_functions((ROOT / rel).read_text(), rel, names)
        functions.extend(parsed)
        errors.extend(ferrors)
    return structs, enums, functions, errors


def render(structs: list[dict], enums: list[dict], functions: list[dict]) -> str:
    lines = [
        "# qimen 公共 ABI 表面（自动生成）",
        "",
        "> 由 `tools/check_abi_docs.py` 从公共头生成；不要手改。",
        "> 唯一真源是 `libqimen/include/qimen/**` 的声明与注释。",
        "> `ctest` 中的 `qimen_abi_docs` 会拒绝代码、注释或文档漂移。",
        "",
        "## 枚举",
        "",
    ]
    for e in enums:
        lines += [f"### `{e['name']}`", "", f"来源：`{e['header']}`", "",
                  "| 枚举值 | 数值 | 注释 |", "|---|---:|---|"]
        for v in e["values"]:
            lines.append(f"| `{v['name']}` | `{v['value']}` | {v['comment'] or '—'} |")
        lines.append("")
    lines += ["## 结构", "", "字段顺序即声明顺序；类型串完全保留源码写法。", ""]
    for s in structs:
        lines += [f"### `{s['name']}`", "", f"来源：`{s['header']}`", "",
                  "| 字段 | 类型 | 默认值 | 注释 |", "|---|---|---|---|"]
        for f in s["fields"]:
            default = f"`{f['default']}`" if f["default"] else "—"
            lines.append(f"| `{f['name']}` | `{f['type']}` | {default} | {f['comment'] or '—'} |")
        lines.append("")
    lines += ["## 公共入口函数", "",
              "函数签名同样由公共头生成；注释来自声明上方的 Doxygen 块。", "",
              "| 函数 | 签名 | 注释 |", "|---|---|---|"]
    for fn in functions:
        sig = fn["signature"].replace("|", "\\|")
        comment = fn["comment"].replace("|", "\\|")
        lines.append(f"| `{fn['name']}` | `{sig}` | {comment or '—'} |")
    lines.append("")
    lines += [
        "## 范围",
        "",
        "本表覆盖结果/领域 ABI 结构、强类型枚举和 33 个公共入口函数；",
        "请求结构、Raw 桥接层与内部类型由 `API-REFERENCE.md` / 头文件注释单独说明。",
        "",
        "## 校验",
        "",
        "```bash",
        "python3 tools/check_abi_docs.py --check",
        "```",
        "",
        "失败时按以下顺序修：先改头文件声明/注释，再 `--write` 更新本文件，",
        "最后把行为变化记录到 `ABI-MODERNIZATION.md`。",
        "",
    ]
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--report", action="store_true")
    args = ap.parse_args()

    structs, enums, functions, errors = collect()
    expected = render(structs, enums, functions)
    if args.write:
        SURFACE.write_text(expected)
        print(f"wrote {SURFACE.relative_to(ROOT)}")
    if args.report or not (args.write or args.check):
        print(f"enums={len(enums)} structs={len(structs)} functions={len(functions)}")
        for err in errors:
            print(f"[comment] {err}")
        if not errors:
            print("all ABI fields/enums have comments")
    if args.check:
        if errors:
            for err in errors:
                print(f"[ABI-DOC] {err}", file=sys.stderr)
            return 1
        if not SURFACE.exists():
            print(f"[ABI-DOC] missing {SURFACE.relative_to(ROOT)}; run --write", file=sys.stderr)
            return 1
        actual = SURFACE.read_text()
        if actual != expected:
            print("[ABI-DOC] docs/ABI-SURFACE.md 与头文件不一致；"
                  "先确认改动，再运行 --write", file=sys.stderr)
            # 给出第一个差异，避免只报“有差异”。
            al, el = actual.splitlines(), expected.splitlines()
            for i, (a, e) in enumerate(zip(al, el), 1):
                if a != e:
                    print(f"[ABI-DOC] 首个差异在第 {i} 行:\n  doc: {a}\n  code: {e}",
                          file=sys.stderr)
                    break
            else:
                print(f"[ABI-DOC] 行数不同: doc={len(al)} code={len(el)}", file=sys.stderr)
            return 1
        print("ABI docs audit: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
