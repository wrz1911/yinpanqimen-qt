#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QStringList>

#include <array>
#include <iostream>
#include <random>
#include <string>

#include "services/history_store.h"
#include "services/session_controller.h"

namespace {

int failures = 0;

void expect(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

qimen::ChartDataOptions validOptions() {
    qimen::ChartDataOptions options;
    options.time = qimen::CivilTime{2026, 9, 23, 0, 6, 0};
    options.pan_type = qimen::PanType::Shi;
    options.custom_ju = 2;
    options.custom_ju_yinyang = "阴";
    options.degree = 123;
    options.shanxiang_variant = 6;
    options.shanxiang_year = 2026;
    return options;
}

qimen::XinPanFillResult sampleFill() {
    qimen::XinPanFillResult fill;
    fill.ju_gong = 1;
    fill.cells[0].deity = "符";
    fill.cells[0].heaven_stem = "戊";
    fill.cells[0].earth_stem = "己";
    fill.cells[0].star = "蓬";
    fill.cells[0].gate = "休";
    fill.an_gan[0] = "庚";
    return fill;
}

qimen::XinPanCell sampleCell() {
    qimen::XinPanCell cell;
    cell.deity = "蛇";
    cell.heaven_stem = "庚";
    cell.earth_stem = "辛";
    cell.star = "芮";
    cell.gate = "死";
    return cell;
}

QJsonValue randomJsonValue(std::mt19937& rng, int depth) {
    static const std::array<QString, 18> samples = {
        QStringLiteral(""),           QStringLiteral("阴"),       QStringLiteral("阳"),
        QStringLiteral("乾造"),       QStringLiteral("坤造"),     QStringLiteral("时家"),
        QStringLiteral("刻家"),       QStringLiteral("自动"),     QStringLiteral("阳贵"),
        QStringLiteral("阴贵"),       QStringLiteral("符"),       QStringLiteral("天"),
        QStringLiteral("癸"),         QStringLiteral("9"),        QStringLiteral("2026"),
        QStringLiteral("2026-12-14"), QStringLiteral("自动/阴"),  QStringLiteral("UI 回归"),
    };
    switch (rng() % 7) {
        case 0:
            return QJsonValue(QJsonValue::Null);
        case 1:
            return QJsonValue((rng() & 1U) != 0);
        case 2:
            return QJsonValue(static_cast<double>(static_cast<int>(rng() % 2001) - 1000) +
                              ((rng() & 1U) ? 0.5 : 0.0));
        case 3:
            return QJsonValue(samples[rng() % samples.size()]);
        case 4: {
            QString text;
            const int count = static_cast<int>(rng() % 12);
            for (int i = 0; i < count; ++i) {
                text.append(QChar(static_cast<char16_t>('a' + (rng() % 26))));
            }
            return QJsonValue(text);
        }
        case 5: {
            QJsonArray array;
            if (depth < 2) {
                const int count = static_cast<int>(rng() % 4);
                for (int i = 0; i < count; ++i) array.append(randomJsonValue(rng, depth + 1));
            }
            return array;
        }
        default: {
            QJsonObject object;
            if (depth < 2) {
                const int count = static_cast<int>(rng() % 3);
                for (int i = 0; i < count; ++i) {
                    object.insert(QStringLiteral("k") + QString::number(i),
                                  randomJsonValue(rng, depth + 1));
                }
            }
            return object;
        }
    }
}

void testHistoryJsonFuzz() {
    std::mt19937 rng(20261214U);
    HistoryEntry base;
    base.title = QStringLiteral("基准");
    base.created_at = QStringLiteral("2026-12-14 00:00");
    base.note = QStringLiteral("备注");
    base.options = validOptions();
    base.xinpan_fill = sampleFill();
    base.xinpan_cells[1] = sampleCell();
    const QJsonObject base_json = base.toJson();
    const QStringList keys = base_json.keys();

    int accepted = 0;
    for (int i = 0; i < 3000; ++i) {
        QJsonObject object = base_json;
        const int edits = 1 + static_cast<int>(rng() % 6);
        for (int edit = 0; edit < edits; ++edit) {
            const QString& key = keys.at(static_cast<int>(rng() % static_cast<std::size_t>(keys.size())));
            if (rng() % 5 == 0) {
                object.remove(key);
            } else {
                object.insert(key, randomJsonValue(rng, 0));
            }
        }
        if (rng() % 4 == 0) {
            object.insert(QStringLiteral("extra") + QString::number(rng() % 16),
                          randomJsonValue(rng, 0));
        }
        const auto parsed = HistoryEntry::fromJson(object);
        if (!parsed) continue;
        ++accepted;
        const auto again = HistoryEntry::fromJson(parsed->toJson());
        expect(again.has_value(), "history fuzz accepted value round trips");
        if (again) {
            expect(parsed->signature() == again->signature(), "history fuzz signature stable");
        }
    }
    expect(accepted > 0, "history fuzz reaches accepted states");

    const QByteArray base_text = QJsonDocument(base_json).toJson(QJsonDocument::Compact);
    int parsed_objects = 0;
    for (int i = 0; i < 800; ++i) {
        QByteArray bytes = base_text;
        const int edits = 1 + static_cast<int>(rng() % 4);
        for (int edit = 0; edit < edits; ++edit) {
            const int op = static_cast<int>(rng() % 3);
            if (op == 0 && !bytes.isEmpty()) {
                bytes.remove(static_cast<int>(rng() % static_cast<std::size_t>(bytes.size())), 1);
            } else if (op == 1) {
                bytes.insert(static_cast<int>(rng() % static_cast<std::size_t>(bytes.size() + 1)),
                             static_cast<char>(rng() % 128));
            } else if (!bytes.isEmpty()) {
                bytes[static_cast<int>(rng() % static_cast<std::size_t>(bytes.size()))] =
                    static_cast<char>(rng() % 128);
            }
        }
        QJsonParseError error;
        const auto doc = QJsonDocument::fromJson(bytes, &error);
        if (!doc.isObject()) continue;
        ++parsed_objects;
        const auto parsed = HistoryEntry::fromJson(doc.object());
        if (!parsed) continue;
        const auto again = HistoryEntry::fromJson(parsed->toJson());
        expect(again.has_value(), "history raw fuzz accepted value round trips");
        if (again) {
            expect(parsed->signature() == again->signature(), "history raw fuzz signature stable");
        }
    }
    expect(parsed_objects > 0, "history JSON fuzz parses some mutated objects");
}

}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    HistoryEntry entry;
    entry.title = QStringLiteral("测试");
    entry.options = validOptions();
    const auto restored = HistoryEntry::fromJson(entry.toJson());
    expect(restored.has_value(), "history round trip");
    if (restored) {
        expect(restored->options.pan_type == qimen::PanType::Shi, "history pan type");
        expect(restored->options.custom_ju == 2, "history custom ju");
        expect(restored->options.custom_ju_yinyang == "阴", "history custom ju yin yang");
        expect(restored->options.time.year == 2026 && restored->options.time.minute == 6,
               "history time");
    }

    {
        QJsonObject bad = entry.toJson();
        bad["panType"] = 7;
        expect(!HistoryEntry::fromJson(bad).has_value(), "history rejects bad pan type");
    }
    {
        QJsonObject bad = entry.toJson();
        bad["month"] = 13;
        expect(!HistoryEntry::fromJson(bad).has_value(), "history rejects bad date");
    }
    {
        QJsonObject bad = entry.toJson();
        bad["version"] = 2;
        expect(!HistoryEntry::fromJson(bad).has_value(), "history rejects bad version");
    }
    {
        QJsonObject ok = entry.toJson();
        ok["year"] = 1900;
        expect(HistoryEntry::fromJson(ok).has_value(), "history accepts min year");
    }
    {
        QJsonObject bad = entry.toJson();
        bad["year"] = 1899;
        expect(!HistoryEntry::fromJson(bad).has_value(), "history rejects before app range");
    }
    {
        QJsonObject bad = entry.toJson();
        bad["year"] = 2201;
        expect(!HistoryEntry::fromJson(bad).has_value(), "history rejects after app range");
    }

    {
        HistoryEntry overlay;
        overlay.options = validOptions();
        overlay.xinpan_fill = sampleFill();
        const auto round_trip = HistoryEntry::fromJson(overlay.toJson());
        expect(round_trip.has_value(), "history xinpan fill round trip");
        if (round_trip) {
            expect(round_trip->xinpan_fill.has_value(), "history xinpan fill present");
            if (round_trip->xinpan_fill) {
                expect(round_trip->xinpan_fill->ju_gong == 1, "history xinpan ju");
                expect(round_trip->xinpan_fill->cells[0].heaven_stem == "戊",
                       "history xinpan cell");
                expect(round_trip->xinpan_fill->an_gan[0] == "庚",
                       "history xinpan hidden stem");
            }
        }
        HistoryEntry plain;
        plain.options = overlay.options;
        expect(overlay.signature() != plain.signature(), "history signature includes xinpan");
    }
    {
        HistoryEntry overlay;
        overlay.options = validOptions();
        overlay.xinpan_cells[1] = sampleCell();
        const auto round_trip = HistoryEntry::fromJson(overlay.toJson());
        expect(round_trip.has_value(), "history xinpan cells round trip");
        if (round_trip) {
            expect(round_trip->xinpan_cells[1].has_value(), "history xinpan manual cell");
            if (round_trip->xinpan_cells[1]) {
                expect(round_trip->xinpan_cells[1]->gate == "死", "history xinpan manual gate");
            }
        }
    }

    SessionController controller;
    qimen::ChartDataOptions invalid = validOptions();
    invalid.time.month = 13;
    controller.applyOptions(invalid);
    expect(!controller.chartError().isEmpty(), "session exposes chart error");

    qimen::ChartDataOptions restored_options = validOptions();
    controller.applyOptions(restored_options);
    expect(controller.chartError().isEmpty(), "session clears chart error");
    expect(controller.customJuIndex() == 8, "session restores custom ju index");
    expect(controller.options().custom_ju == 2, "session keeps custom ju");

    {
        SessionController overlay_controller;
        qimen::ChartDataOptions options = validOptions();
        options.pan_type = qimen::PanType::Xin;
        overlay_controller.applyOptions(options);
        const auto fill = sampleFill();
        overlay_controller.restoreXinPan(fill, {});
        expect(overlay_controller.chartError().isEmpty(), "session xinpan fill chart");
        expect(overlay_controller.xinPanFill().has_value(), "session stores xinpan fill");
        expect(overlay_controller.chart().hidden_stems[0] == "庚",
               "session applies xinpan hidden stem");
        expect(overlay_controller.chart()[1].heaven_stem &&
                   *overlay_controller.chart()[1].heaven_stem == "戊",
               "session applies xinpan heaven stem");
    }
    {
        SessionController overlay_controller;
        qimen::ChartDataOptions options = validOptions();
        options.pan_type = qimen::PanType::Xin;
        overlay_controller.applyOptions(options);
        overlay_controller.restoreXinPan(std::nullopt, {std::nullopt, sampleCell()});
        expect(overlay_controller.xinPanCells()[1].has_value(),
               "session stores xinpan manual cell");
        expect(overlay_controller.chart()[2].gate &&
                   *overlay_controller.chart()[2].gate == "死",
               "session applies xinpan manual cell");
    }

    testHistoryJsonFuzz();

    return failures == 0 ? 0 : 1;
}
