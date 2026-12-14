#include "software_backdrop.h"

#include <QPainter>
#include <QRadialGradient>
#include <QResizeEvent>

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
    const qreal dpr = devicePixelRatioF();
    QPixmap pixmap(qMax(1, qRound(size.width() * dpr)),
                   qMax(1, qRound(size.height() * dpr)));
    pixmap.setDevicePixelRatio(dpr);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto& theme = Theme::instance();
    const QColor surface = theme.surface();
    painter.fillRect(QRectF(QPointF(0, 0), QSizeF(size)), surface);

    // 与 backdrop.frag 等价的轻暗角：中心与边缘接近原色，中环略暗。
    const qreal vignette = theme.isDark() ? 0.04 : 0.02;
    const QPointF center(size.width() / 2.0, size.height() / 2.0);
    const qreal radius = qMax(size.width(), size.height()) * 0.62;
    QRadialGradient gradient(center, radius);
    gradient.setColorAt(0.0, QColor(0, 0, 0, 0));
    gradient.setColorAt(0.40, QColor(0, 0, 0, 0));
    gradient.setColorAt(0.75, QColor(0, 0, 0, qRound(255.0 * vignette)));
    gradient.setColorAt(1.0, QColor(0, 0, 0, 0));
    painter.fillRect(QRectF(QPointF(0, 0), QSizeF(size)), gradient);

    cache_ = pixmap;
}

void SoftwareBackdrop::paintEvent(QPaintEvent*) {
    if (cache_.isNull()) rebuild();
    QPainter painter(this);
    painter.drawPixmap(0, 0, cache_);
}
