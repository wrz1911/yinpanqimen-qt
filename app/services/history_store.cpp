#include "history_store.h"

#include "app_paths.h"
#include "app_limits.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QTime>

#include <algorithm>
#include <utility>

namespace {

QJsonValue opt(const std::optional<std::string>& value) {
    return value ? QJsonValue(QString::fromStdString(*value)) : QJsonValue(QJsonValue::Null);
}

std::optional<std::string> readOpt(const QJsonObject& object, const QString& key) {
    const QJsonValue value = object.value(key);
    if (!value.isString()) return std::nullopt;
    return value.toString().toStdString();
}

QJsonObject cellJson(const qimen::XinPanCell& cell) {
    return QJsonObject{{"deity", QString::fromStdString(cell.deity)},
                       {"heavenStem", QString::fromStdString(cell.heaven_stem)},
                       {"heavenStem2", QString::fromStdString(cell.heaven_stem2)},
                       {"earthStem", QString::fromStdString(cell.earth_stem)},
                       {"earthStem2", QString::fromStdString(cell.earth_stem2)},
                       {"star", QString::fromStdString(cell.star)},
                       {"gate", QString::fromStdString(cell.gate)}};
}

bool readCell(const QJsonValue& value, std::optional<qimen::XinPanCell>& out) {
    if (value.isNull() || value.isUndefined()) {
        out.reset();
        return true;
    }
    if (!value.isObject()) return false;
    const auto o = value.toObject();
    qimen::XinPanCell cell;
    cell.deity = o.value("deity").toString().toStdString();
    cell.heaven_stem = o.value("heavenStem").toString().toStdString();
    cell.heaven_stem2 = o.value("heavenStem2").toString().toStdString();
    cell.earth_stem = o.value("earthStem").toString().toStdString();
    cell.earth_stem2 = o.value("earthStem2").toString().toStdString();
    cell.star = o.value("star").toString().toStdString();
    cell.gate = o.value("gate").toString().toStdString();
    out = cell;
    return true;
}

bool readXinPan(const QJsonObject& object, HistoryEntry& entry) {
    const QJsonValue fill_value = object.value("xinpanFill");
    if (!fill_value.isUndefined() && !fill_value.isNull()) {
        if (!fill_value.isObject()) return false;
        const auto f = fill_value.toObject();
        if (!f.value("cells").isArray() || !f.value("anGan").isArray()) return false;
        const QJsonArray cells = f.value("cells").toArray();
        const QJsonArray an_gan = f.value("anGan").toArray();
        if (cells.size() != 9 || an_gan.size() != 9) return false;
        qimen::XinPanFillResult fill;
        fill.ju_gong = f.value("juGong").toInt(0);
        if (fill.ju_gong < 0 || fill.ju_gong > 9) return false;
        for (int i = 0; i < 9; ++i) {
            std::optional<qimen::XinPanCell> cell;
            if (!readCell(cells.at(i), cell) || !cell) return false;
            fill.cells[static_cast<std::size_t>(i)] = *cell;
            if (!an_gan.at(i).isString()) return false;
            fill.an_gan[static_cast<std::size_t>(i)] =
                an_gan.at(i).toString().toStdString();
        }
        entry.xinpan_fill = std::move(fill);
    }
    const QJsonValue cells_value = object.value("xinpanCells");
    if (!cells_value.isUndefined() && !cells_value.isNull()) {
        if (!cells_value.isArray()) return false;
        const QJsonArray cells = cells_value.toArray();
        if (cells.size() != 9) return false;
        for (int i = 0; i < 9; ++i) {
            if (!readCell(cells.at(i), entry.xinpan_cells[static_cast<std::size_t>(i)])) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace

QJsonObject HistoryEntry::optionsJson() const {
    QJsonObject o;
    o["panType"] = std::to_underlying(options.pan_type);
    o["year"] = options.time.year;
    o["month"] = options.time.month;
    o["day"] = options.time.day;
    o["hour"] = options.time.hour;
    o["minute"] = options.time.minute;
    o["second"] = options.time.second;
    o["customJu"] = options.custom_ju;
    o["customJuYinYang"] = opt(options.custom_ju_yinyang);
    o["gender"] = QString::fromStdString(options.gender);
    o["name"] = opt(options.name);
    o["degree"] = options.degree;
    o["shanxiangVariant"] = options.shanxiang_variant;
    o["shanxiangYear"] = options.shanxiang_year;
    o["yongShen"] = opt(options.yong_shen);
    o["guiRen"] = QString::fromStdString(options.gui_ren);
    o["shiKe"] = QString::fromStdString(options.shi_ke);
    o["ziJu"] = QString::fromStdString(options.zi_ju);
    o["jinkouJiangMode"] = options.jinkou_jiang_mode;
    o["nianMing"] = opt(options.nian_ming);
    o["nowYear"] = options.now_year;
    if (options.mingli_time) {
        const auto& b = *options.mingli_time;
        o["mingliTime"] = QJsonObject{{"year", b.year}, {"month", b.month}, {"day", b.day},
                                      {"hour", b.hour}, {"minute", b.minute}};
    } else {
        o["mingliTime"] = QJsonValue(QJsonValue::Null);
    }
    return o;
}

QJsonObject HistoryEntry::stateJson() const {
    QJsonObject o = optionsJson();
    if (xinpan_fill && xinpan_fill->error.empty()) {
        QJsonArray cells;
        for (const auto& cell : xinpan_fill->cells) cells.push_back(cellJson(cell));
        QJsonArray an_gan;
        for (const auto& stem : xinpan_fill->an_gan) an_gan.push_back(QString::fromStdString(stem));
        o["xinpanFill"] = QJsonObject{{"juGong", xinpan_fill->ju_gong},
                                      {"cells", cells},
                                      {"anGan", an_gan}};
    }
    bool has_cells = false;
    for (const auto& cell : xinpan_cells) has_cells = has_cells || cell.has_value();
    if (has_cells) {
        QJsonArray cells;
        for (const auto& cell : xinpan_cells) {
            cells.push_back(cell ? QJsonValue(cellJson(*cell)) : QJsonValue(QJsonValue::Null));
        }
        o["xinpanCells"] = cells;
    }
    return o;
}

QJsonObject HistoryEntry::toJson() const {
    QJsonObject o = stateJson();
    o["title"] = title;
    o["createdAt"] = created_at;
    o["favorite"] = favorite;
    o["note"] = note;
    o["version"] = 1;
    return o;
}

std::optional<HistoryEntry> HistoryEntry::fromJson(const QJsonObject& object) {
    if (object.value("version").toInt(0) != 1) return std::nullopt;
    HistoryEntry e;
    e.title = object.value("title").toString();
    e.created_at = object.value("createdAt").toString();
    e.favorite = object.value("favorite").toBool();
    e.note = object.value("note").toString();
    const int pan_value = object.value("panType").toInt(1);
    if (pan_value < 1 || pan_value > 6) return std::nullopt;
    e.options.pan_type = qimen::pan_type_from_value(pan_value);
    e.options.time.year = object.value("year").toInt(2000);
    e.options.time.month = object.value("month").toInt(1);
    e.options.time.day = object.value("day").toInt(1);
    e.options.time.hour = object.value("hour").toInt(0);
    e.options.time.minute = object.value("minute").toInt(0);
    e.options.time.second = object.value("second").toInt(0);
    e.options.custom_ju = object.value("customJu").toInt(0);
    e.options.custom_ju_yinyang = readOpt(object, "customJuYinYang");
    e.options.gender = object.value("gender").toString("乾造").toStdString();
    e.options.name = readOpt(object, "name");
    e.options.degree = object.value("degree").toInt(0);
    e.options.shanxiang_variant = object.value("shanxiangVariant").toInt(6);
    e.options.shanxiang_year = object.value("shanxiangYear").toInt(0);
    e.options.yong_shen = readOpt(object, "yongShen");
    e.options.gui_ren = object.value("guiRen").toString("阳贵").toStdString();
    e.options.shi_ke = object.value("shiKe").toString("时家").toStdString();
    e.options.zi_ju = object.value("ziJu").toString("自动").toStdString();
    e.options.jinkou_jiang_mode = object.value("jinkouJiangMode").toInt(1);
    e.options.nian_ming = readOpt(object, "nianMing");
    e.options.now_year = object.value("nowYear").toInt(2026);
    if (object.value("mingliTime").isObject()) {
        const auto t = object.value("mingliTime").toObject();
        e.options.mingli_time = qimen::CivilTime{
            t.value("year").toInt(e.options.time.year),
            t.value("month").toInt(e.options.time.month),
            t.value("day").toInt(e.options.time.day),
            t.value("hour").toInt(e.options.time.hour),
            t.value("minute").toInt(e.options.time.minute), 0};
    }
    const auto valid_time = [](const qimen::CivilTime& t) {
        return QDate(t.year, t.month, t.day).isValid() &&
               QTime(t.hour, t.minute, t.second).isValid();
    };
    if (!valid_time(e.options.time) ||
        (e.options.mingli_time && !valid_time(*e.options.mingli_time))) {
        return std::nullopt;
    }
    const auto valid_year = [](int year) {
        return year >= app::limits::kMinYear && year <= app::limits::kMaxYear;
    };
    if (!valid_year(e.options.time.year) ||
        (e.options.mingli_time && !valid_year(e.options.mingli_time->year))) {
        return std::nullopt;
    }
    if (e.options.custom_ju < 0 || e.options.custom_ju > 9 ||
        e.options.degree < 0 || e.options.degree > 359 ||
        e.options.shanxiang_variant < 0 || e.options.shanxiang_variant > 12 ||
        (e.options.shanxiang_year != 0 && !valid_year(e.options.shanxiang_year)) ||
        (e.options.jinkou_jiang_mode != 0 && e.options.jinkou_jiang_mode != 1) ||
        (e.options.custom_ju_yinyang && !e.options.custom_ju_yinyang->empty() &&
         *e.options.custom_ju_yinyang != "阴" && *e.options.custom_ju_yinyang != "阳")) {
        return std::nullopt;
    }
    if (!readXinPan(object, e)) return std::nullopt;
    return e;
}

QString HistoryEntry::signature() const {
    return QString::fromUtf8(
        QJsonDocument(stateJson()).toJson(QJsonDocument::Compact));
}

QString HistoryStore::filePath() {
    const QString target = qimen::paths::historyFile();
    // 上一版曾把历史放到 <文档>/奇门；回迁到 XDG_DATA 后清理文档副本。
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (!docs.isEmpty()) {
        const QString misplaced = QDir(docs).filePath(QStringLiteral("奇门/history.json"));
        if (QFile::exists(misplaced)) {
            if (!QFile::exists(target) && !QFile::copy(misplaced, target)) {
                // 目标目录不可写或复制失败时保留旧文件，下次启动重试；
                // 不能在复制失败后删除唯一副本。
                return target;
            }
            QFile::remove(misplaced);
        }
    }
    return target;
}

QList<HistoryEntry> HistoryStore::load() {
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly)) return {};
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) return {};
    const auto arr = doc.object().value("entries").toArray();
    QList<HistoryEntry> entries;
    for (const auto& value : arr) {
        if (!value.isObject()) continue;
        if (auto entry = HistoryEntry::fromJson(value.toObject())) entries.push_back(*entry);
        if (entries.size() >= 50) break;
    }
    return entries;
}

bool HistoryStore::save(const QList<HistoryEntry>& entries) {
    const QString path = filePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QJsonArray arr;
    for (int i = 0; i < entries.size() && i < 50; ++i) arr.push_back(entries[i].toJson());
    QJsonObject root;
    root["version"] = 1;
    root["entries"] = arr;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}
