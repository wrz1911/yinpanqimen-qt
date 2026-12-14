#include "app_paths.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>

namespace qimen::paths {

QString exportDir() {
    QString root = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (root.isEmpty()) {
        root = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    const QString dir = QDir(root).filePath(QStringLiteral("奇门"));
    QDir().mkpath(dir);
    return dir;
}

QString settingsFile() {
    QString root = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (root.isEmpty()) {
        root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    }
    QDir().mkpath(root);
    return QDir(root).filePath(QStringLiteral("settings.ini"));
}

QString historyFile() {
    QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (root.isEmpty()) {
        root = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    }
    QDir().mkpath(root);
    return QDir(root).filePath(QStringLiteral("history.json"));
}

void migrateLegacySettings() {
    const QString target = settingsFile();
    if (QFile::exists(target)) return;

    // 上一版曾把配置放到 <文档>/奇门，先回迁并从文档移除。
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!docs.isEmpty()) {
        const QString misplaced = QDir(docs).filePath(QStringLiteral("奇门/settings.ini"));
        if (QFile::exists(misplaced)) {
            if (QFile::copy(misplaced, target)) {
                QFile::remove(misplaced);
            }
            return;
        }
    }

    QSettings legacy;
    const QStringList keys = legacy.allKeys();
    if (keys.isEmpty()) return;

    QSettings migrated(target, QSettings::IniFormat);
    for (const QString& key : keys) {
        migrated.setValue(key, legacy.value(key));
    }
    migrated.sync();
}

} // namespace qimen::paths
