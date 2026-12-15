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
        cache_dpr_ = 0.0;
        update();
    });
}

void SoftwareBackdrop::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    cache_ = QPixmap();
    cache_dpr_ = 0.0;
}

void SoftwareBackdrop::rebuild() {
    const QSize size = this->size();
    if (size.isEmpty()) return;
    const qreal dpr = qMax<qreal>(1.0, devicePixelRatioF());
    const QSize pixels(qMax(1, qRound(size.width() * dpr)),
                       qMax(1, qRound(size.height() * dpr)));
    cache_ = QPixmap::fromImage(render_backdrop_image(size, pixels));
    cache_.setDevicePixelRatio(dpr);
    cache_dpr_ = dpr;
}

void SoftwareBackdrop::paintEvent(QPaintEvent*) {
    if (!paint_enabled_) return;
    const qreal dpr = qMax<qreal>(1.0, devicePixelRatioF());
    if (cache_.isNull() || !qFuzzyCompare(cache_dpr_, dpr)) rebuild();
    QPainter painter(this);
    painter.drawPixmap(0, 0, cache_);
}

void SoftwareBackdrop::setPaintEnabled(bool enabled) {
    if (paint_enabled_ == enabled) return;
    paint_enabled_ = enabled;
    setAttribute(Qt::WA_OpaquePaintEvent, enabled);
    setAttribute(Qt::WA_TranslucentBackground, !enabled);
    setAutoFillBackground(false);
    if (enabled) {
        cache_ = QPixmap();
        cache_dpr_ = 0.0;
    }
    update();
}
