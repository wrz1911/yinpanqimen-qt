#include "nav_indicator.h"

#include "theme.h"

#include <QPainter>
#include <QScreen>
#include <cmath>

NavIndicator::NavIndicator(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_TranslucentBackground);
    timer_ = new QTimer(this);
    timer_->setInterval(16);
    connect(timer_, &QTimer::timeout, this, [this] {
        const double dt = clock_.restart() / 1000.0;
        spring_.advance(target_y_, dt, 0.26, 0.12);
        update();
        if (std::abs(spring_.value - target_y_) < 0.5 &&
            std::abs(spring_.velocity) < 0.5) {
            spring_.value = target_y_;
            timer_->stop();
            update();
        }
    });
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void NavIndicator::setTarget(int center_y, int height, int row_height, int width) {
    const QScreen* scr = screen();
    const qreal hz = scr ? scr->refreshRate() : 0.0;
    timer_->setInterval(hz > 0.0 ? qBound(6, int(1000.0 / hz + 0.5), 33) : 16);
    target_y_ = center_y;
    bar_h_ = height;
    row_h_ = row_height;
    width_ = width;
    if (!initialized_) {
        spring_.value = center_y;
        initialized_ = true;
        update();
        return;
    }
    clock_.restart();
    timer_->start();
    update();
}

void NavIndicator::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);

    // 选中行的淡主题药丸背景，随指示条一起弹簧滑动。
    if (row_h_ > 0 && width_ > 16) {
        QColor wash = Theme::instance().theme();
        wash.setAlphaF(Theme::instance().isDark() ? 0.11 : 0.065);
        painter.setBrush(wash);
        painter.drawRoundedRect(
            QRectF(8.0, spring_.value - row_h_ / 2.0, width_ - 16.0, row_h_), 10.0, 10.0);
    }

    painter.setBrush(Theme::instance().theme());
    painter.drawRoundedRect(QRectF(2.0, spring_.value - bar_h_ / 2.0, 3.0, bar_h_), 1.5, 1.5);
}
