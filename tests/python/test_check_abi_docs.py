#!/usr/bin/env python3
"""ABI 文档生成器的字段解析回归测试。"""
import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "check_abi_docs", ROOT / "tools" / "check_abi_docs.py"
)
abi = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(abi)


class FieldParserTests(unittest.TestCase):
    def test_brace_initializers_and_block_comments(self):
        fields = abi.parse_fields(
            """
            /// 九宫暗干，下标 1–9；0 未用。
            std::array<std::string, 10> hidden_stems{};
            std::array<int, 3> digits{1, 2, 3};
            std::string label = "x", alt = "y";
            """
        )
        by_name = {field["name"]: field for field in fields}
        self.assertEqual(list(by_name), ["hidden_stems", "digits", "label", "alt"])
        self.assertEqual(by_name["hidden_stems"]["type"], "std::array<std::string, 10>")
        self.assertEqual(by_name["hidden_stems"]["default"], "{}")
        self.assertEqual(by_name["hidden_stems"]["comment"], "九宫暗干，下标 1–9；0 未用。")
        self.assertEqual(by_name["digits"]["default"], "{1, 2, 3}")
        self.assertEqual(by_name["label"]["default"], '"x"')
        self.assertEqual(by_name["alt"]["type"], "std::string")
        self.assertEqual(by_name["alt"]["default"], '"y"')

    def test_unparseable_field_declaration_is_an_error(self):
        with self.assertRaises(ValueError):
            abi.parse_fields("std::array<int, 3>;\n")

    def test_public_headers_expose_all_brace_initialized_fields(self):
        structs, _enums, _functions, errors = abi.collect()
        self.assertEqual(errors, [])
        by_name = {
            struct["name"]: {field["name"] for field in struct["fields"]}
            for struct in structs
        }
        required = {
            "ChartResult": {"hidden_stems", "tian_men", "di_hu", "palaces"},
            "ChartData": {
                "outer_ring", "hidden_stems", "ma_markers", "earth_deities",
                "human_deities", "xuan_nv_ring", "xuan_nv_corners",
            },
            "ChuanRenResult": {"duty_by_branch"},
            "ChuanRenData": {
                "ring_branches", "ring_stems", "ring_generals", "ring_duty",
                "san_chuan_stems", "san_chuan_branches",
            },
            "MingLiResult": {"si_zhu", "kong"},
            "MingLiData": {
                "ten_gods", "hidden_stems", "na_yin", "stage", "self_sit",
                "kong", "pillar_shen_sha",
            },
            "ShanXiangItem": {"palaces", "kong_palaces", "expectations"},
        }
        for struct, fields in required.items():
            self.assertIn(struct, by_name)
            self.assertLessEqual(fields, by_name[struct],
                                 f"{struct} 漏掉字段: {sorted(fields - by_name[struct])}")


if __name__ == "__main__":
    unittest.main()
