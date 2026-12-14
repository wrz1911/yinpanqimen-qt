#include "backdrop_image.h"

#include <QPainter>
#include <QRadialGradient>

#include "theme.h"

QImage render_backdrop_image(const QSize& logical_size, const QSize& pixel_size) {
    const QSize logical(qMax(1, logical_size.width()), qMax(1, logical_size.height()));
    const QSize pixels(qMax(1, pixel_size.width()), qMax(1, pixel_size.height()));
    QImage image(pixels, QImage::Format_RGB32);
    QPainter painter(&image);
    painter.scale(pixels.width() / static_cast<qreal>(logical.width()),
                  pixels.height() / static_cast<qreal>(logical.height()));
    const QRectF rect(0, 0, logical.width(), logical.height());
    const auto& theme = Theme::instance();
    painter.fillRect(rect, theme.surface());

    // 与 backdrop.frag 等价的轻暗角：中心与边缘接近原色，中环略暗。
    const qreal vignette = theme.isDark() ? 0.04 : 0.02;
    QRadialGradient gradient(rect.center(), qMax(rect.width(), rect.height()) * 0.62);
    gradient.setColorAt(0.0, QColor(0, 0, 0, 0));
    gradient.setColorAt(0.40, QColor(0, 0, 0, 0));
    gradient.setColorAt(0.75, QColor(0, 0, 0, qRound(255.0 * vignette)));
    gradient.setColorAt(1.0, QColor(0, 0, 0, 0));
    painter.fillRect(rect, gradient);
    return image;
}

QImage render_backdrop_image(const QSize& logical_size, int scale) {
    const int s = qMax(1, scale);
    return render_backdrop_image(logical_size,
                                 QSize(qMax(1, logical_size.width() * s),
                                       qMax(1, logical_size.height() * s)));
}
