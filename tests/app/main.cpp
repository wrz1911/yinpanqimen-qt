#include <QCoreApplication>
#include <QJsonObject>

#include <iostream>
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

    return failures == 0 ? 0 : 1;
}
