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

    return failures == 0 ? 0 : 1;
}
