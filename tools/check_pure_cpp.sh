#!/usr/bin/env bash
# 纯 C++ UI 静态检查：应用代码中不得出现 HTML/QSS/WebKit/Qt 富文本控件与原生消息框。
set -euo pipefail
cd "$(dirname "$0")/.."
pattern='QTextBrowser|QTextDocument|QTextDocumentFragment|QTextEdit|QWebEngine|WebKit|setHtml|setStyleSheet|QSS|QMessageBox|QInputDialog|QDialogButtonBox|QMenu|QListWidget|QTabWidget|QComboBox|\.html'
if rg -n "$pattern" app/; then
    echo "check_pure_cpp: 发现 HTML/QSS/富文本或原生消息框依赖" >&2
    exit 1
fi
echo "check_pure_cpp: OK（仅 QTextLayout/QPlainTextEdit 等纯文本能力）"
