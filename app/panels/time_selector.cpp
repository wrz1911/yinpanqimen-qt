#include "time_selector.h"

#include "theme.h"
#include "services/app_limits.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QtMath>

#include "native_combo_box.h"

TimeSelector::TimeSelector(QWidget* parent) : QWidget(parent) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(3);

    // 宽度按字体实际度量计算，而不是写死像素：Windows 的微软雅黑与
    // Linux 的苹方/Noto 数字宽度、行高不同，固定宽度会在窄窗口里被
    // 布局压缩，出现「分钟框只剩一半」「小时显示成 4」这类切断。
    // 左右 padding 10+8、下拉箭头 18px、边框 2px，另留 4px 余量。
    const QFont combo_font = Theme::instance().uiFont(13);
    const QFontMetricsF metrics(combo_font);
    const int chrome = 42;
    const int box_h = qMax(30, qCeil(metrics.height()) + 10);

    auto makeBox = [this, combo_font, metrics, chrome, box_h](int min, int max, int digits,
                                                              bool pad, int min_width) {
        auto* box = new NativeComboBox(this);
        for (int v = min; v <= max; ++v) {
            box->addItem(pad ? QString("%1").arg(v, 2, 10, QChar('0')) : QString::number(v));
        }
        box->setFont(combo_font);
        const int text_w = qCeil(metrics.horizontalAdvance(QString(digits, QLatin1Char('8'))));
        box->setFixedWidth(qMax(min_width, text_w + chrome));
        box->setFixedHeight(box_h);
        connect(box, &NativeComboBox::currentIndexChanged, this, &TimeSelector::onPartChanged);
        return box;
    };

    year_ = makeBox(app::limits::kMinYear, app::limits::kMaxYear, 4, false, 76);
    month_ = makeBox(1, 12, 2, true, 56);
    day_ = new NativeComboBox(this);
    day_->setFont(combo_font);
    day_->setFixedWidth(qMax(56, qCeil(metrics.horizontalAdvance(QStringLiteral("88"))) + chrome));
    day_->setFixedHeight(box_h);
    connect(day_, &NativeComboBox::currentIndexChanged, this, &TimeSelector::onPartChanged);
    hour_ = makeBox(0, 23, 2, true, 56);
    minute_ = makeBox(0, 59, 2, true, 56);

    auto addSeparator = [&](const QString& text) {
        auto* label = new QLabel(text, this);
        label->setFixedWidth(8);
        label->setAlignment(Qt::AlignCenter);
        label->setFont(Theme::instance().uiFont(13));
        label->setProperty("role", "muted");
        layout->addWidget(label);
    };
    layout->addWidget(year_);
    addSeparator(QStringLiteral("-"));
    layout->addWidget(month_);
    addSeparator(QStringLiteral("-"));
    layout->addWidget(day_);
    layout->addSpacing(4);
    layout->addWidget(hour_);
    addSeparator(QStringLiteral(":"));
    layout->addWidget(minute_);

    setDateTime(QDateTime::currentDateTime());
}

QDateTime TimeSelector::dateTime() const {
    return QDateTime(QDate(year_->currentText().toInt(), month_->currentIndex() + 1,
                           day_->currentIndex() + 1),
                     QTime(hour_->currentIndex(), minute_->currentIndex()));
}

void TimeSelector::setDateTime(const QDateTime& dt) {
    if (!dt.isValid() || dt.date().year() < app::limits::kMinYear ||
        dt.date().year() > app::limits::kMaxYear) {
        return;
    }

    syncing_ = true;
    const QSignalBlocker b1(year_);
    const QSignalBlocker b2(month_);
    const QSignalBlocker b3(day_);
    const QSignalBlocker b4(hour_);
    const QSignalBlocker b5(minute_);

    const QDate date = dt.date();
    year_->setCurrentText(QString::number(date.year()));
    month_->setCurrentIndex(date.month() - 1);
    rebuildDays(date.year(), date.month(), date.day());
    hour_->setCurrentIndex(dt.time().hour());
    minute_->setCurrentIndex(dt.time().minute());
    syncing_ = false;
}

void TimeSelector::rebuildDays(int year, int month, int keepDay) {
    const QSignalBlocker blocker(day_);
    const int days = QDate(year, month, 1).daysInMonth();
    day_->clear();
    for (int d = 1; d <= days; ++d) day_->addItem(QStringLiteral("%1").arg(d, 2, 10, QChar('0')));
    day_->setCurrentIndex(qBound(1, keepDay, days) - 1);
}

void TimeSelector::onPartChanged() {
    if (syncing_) return;

    syncing_ = true;
    const QSignalBlocker b(day_);
    const int y = year_->currentText().toInt();
    const int m = month_->currentIndex() + 1;
    const int keep = day_->currentIndex() + 1;
    rebuildDays(y, m, keep);
    syncing_ = false;

    emitChanged();
}

void TimeSelector::emitChanged() {
    if (!syncing_) emit dateTimeChanged(dateTime());
}
