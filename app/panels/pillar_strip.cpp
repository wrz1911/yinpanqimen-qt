#include "pillar_strip.h"

#include "theme.h"

#include <QPainter>

PillarStrip::PillarStrip(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void PillarStrip::setPillars(const QVector<PillarData>& pillars) {
    pillars_ = pillars;
    updateGeometry();
    update();
}

void PillarStrip::setCompact(bool compact) {
    if (compact_ == compact) return;
    compact_ = compact;
    updateGeometry();
    update();
}

QSize PillarStrip::sizeHint() const {
    return {qMax(220, int(pillars_.size()) * 64), compact_ ? 56 : 72};
}

void PillarStrip::paintEvent(QPaintEvent*) {
    if (pillars_.isEmpty()) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const int header_px = compact_ ? 10 : 11;
    const int chars = 2;
    const qreal header_h = QFontMetricsF(Theme::instance().uiFont(header_px)).height();
    const qreal avail = qMax(0.0, height() - header_h - (compact_ ? 2.0 : 4.0));
    const int char_px = qBound(10, int(avail / (chars * 1.35)), compact_ ? 16 : 20);
    const qreal char_h = QFontMetricsF(Theme::instance().uiFont(char_px)).height();
    const qreal content_h = header_h + char_h * chars + (compact_ ? 2 : 4);
    const qreal col_w = 64.0;
    const qreal group_w = col_w * pillars_.size();
    const qreal start_x = (width() - group_w) / 2.0;
    const qreal start_y = qMax(0.0, (height() - content_h) / 2.0);

    for (int i = 0; i < pillars_.size(); ++i) {
        const auto& p = pillars_[i];
        const qreal cx = start_x + col_w * (i + 0.5);

        QFont header_font = Theme::instance().uiFont(header_px);
        painter.setFont(header_font);
        painter.setPen(Theme::instance().textSecondary());
        painter.drawText(QRectF(cx - col_w / 2.0, start_y, col_w, header_h),
                         Qt::AlignHCenter | Qt::AlignTop, p.label);

        QFont char_font = Theme::instance().uiFont(char_px);
        painter.setFont(char_font);
        const int n = qMin(chars, p.chars.size());
        for (int k = 0; k < n; ++k) {
            const QColor color = k < p.colors.size() ? p.colors[k] : Theme::instance().textPrimary();
            painter.setPen(color);
            painter.drawText(QRectF(cx - col_w / 2.0, start_y + header_h + char_h * k, col_w, char_h),
                             Qt::AlignHCenter | Qt::AlignVCenter, p.chars.mid(k, 1));
        }
    }
}
