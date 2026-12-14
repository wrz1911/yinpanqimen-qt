// 本地历史 / 存档记录
#pragma once

#include <QJsonObject>
#include <QString>
#include <QVector>

#include <optional>

#include "qimen/engine/chart_data_factory.h"

struct HistoryEntry {
    QString title;
    QString created_at;
    bool favorite = false;
    QString note;
    qimen::ChartDataOptions options;

    QJsonObject optionsJson() const;
    QJsonObject toJson() const;
    static std::optional<HistoryEntry> fromJson(const QJsonObject& object);
    QString signature() const;
};

class HistoryStore {
public:
    static QString filePath();
    static QVector<HistoryEntry> load();
    static bool save(const QVector<HistoryEntry>& entries);
};
