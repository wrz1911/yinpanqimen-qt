#!/usr/bin/env bash
# libqimen 纯净性检查：领域层不得依赖 Qt/UI 类型。
set -euo pipefail
cd "$(dirname "$0")/.."
pattern='#include[[:space:]]*[<"]Q|QT_|QWidget|QColor|UiDocument|QString|QTextLayout'
if rg -n "$pattern" libqimen/include libqimen/src; then
    echo "check_core_no_qt: libqimen 出现 Qt/UI 依赖" >&2
    exit 1
fi
echo "check_core_no_qt: OK（libqimen 无 Qt/UI 类型）"
