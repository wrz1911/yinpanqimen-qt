#include "software_backdrop.h"

#include <QPainter>
#include <QResizeEvent>

#include "backdrop_image.h"
#include "theme.h"

SoftwareBackdrop::SoftwareBackdrop(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);
    connect(&Theme::instance(), &Theme::changed, this, [this] {
        cache_ = QPixmap();
        update();
    });
}

void SoftwareBackdrop::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    cache_ = QPixmap();
}

void SoftwareBackdrop::rebuild() {
    const QSize size = this->size();
    if (size.isEmpty()) return;
    const int scale = qMax(1, qRound(devicePixelRatioF()));
    cache_ = QPixmap::fromImage(render_backdrop_image(size, scale));
    cache_.setDevicePixelRatio(scale);
}

void SoftwareBackdrop::paintEvent(QPaintEvent*) {
    if (!paint_enabled_) return;
    if (cache_.isNull()) rebuild();
    QPainter painter(this);
    painter.drawPixmap(0, 0, cache_);
}

void SoftwareBackdrop::setPaintEnabled(bool enabled) {
    if (paint_enabled_ == enabled) return;
    paint_enabled_ = enabled;
    setAttribute(Qt::WA_OpaquePaintEvent, enabled);
    setAttribute(Qt::WA_TranslucentBackground, !enabled);
    setAutoFillBackground(false);
    if (enabled) cache_ = QPixmap();
    update();
}
