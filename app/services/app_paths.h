#pragma once

#include <QString>

namespace qimen::paths {

// 用户主动导出的奇门存档目录：<系统文档目录>/奇门。
QString exportDir();
// 配置：XDG_CONFIG_HOME/DiTianTai/YinPanQiMen/settings.ini。
QString settingsFile();
// 历史：XDG_DATA_HOME/DiTianTai/YinPanQiMen/history.json。
QString historyFile();

// 把旧版 QSettings（~/.config、注册表或 plist）迁移到文档/奇门/settings.ini。
void migrateLegacySettings();

} // namespace qimen::paths
