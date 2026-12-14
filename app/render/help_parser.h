#pragma once

#include <QString>

#include "native_document.h"

// 帮助文本（# / ## 标题、· 列表、其余为正文）到 UiDocument 的纯解析。
namespace help_text {

UiDocument parse(const QString& text);

}  // namespace help_text
