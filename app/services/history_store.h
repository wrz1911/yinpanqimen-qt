// 本地历史 / 存档记录
#pragma once

#include <QJsonObject>
#include <QString>
#include <QList>

#include <array>
#include <optional>

#include "qimen/engine/chart_data_factory.h"
#include "qimen/engine/xinpan.h"

struct HistoryEntry {
    QString title;
    QString created_at;
    bool favorite = false;
    QString note;
    qimen::ChartDataOptions options;
    std::optional<qimen::XinPanFillResult> xinpan_fill;
    std::array<std::optional<qimen::XinPanCell>, 9> xinpan_cells{};

    QJsonObject optionsJson() const;
    QJsonObject stateJson() const;
    QJsonObject toJson() const;
    static std::optional<HistoryEntry> fromJson(const QJsonObject& object);
    QString signature() const;
};

class HistoryStore {
public:
    static QString filePath();
    static QList<HistoryEntry> load();
    static bool save(const QList<HistoryEntry>& entries);
};
