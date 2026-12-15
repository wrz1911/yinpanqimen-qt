#include "info_rows.h"

#include "theme.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QtMath>

InfoRows::InfoRows(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void InfoRows::setItems(const QList<InfoItem>& items) {
    items_ = items;
    updateGeometry();
    update();
}

void InfoRows::setCompact(bool compact) {
    if (compact_ == compact) return;
    compact_ = compact;
    updateGeometry();
    update();
}

QSize InfoRows::sizeHint() const {
    const int name_px = 11;
    const int value_px = 12;
    const QFontMetricsF name_fm(Theme::instance().uiFont(name_px));
    const QFontMetricsF value_fm(Theme::instance().uiFont(value_px));
    qreal name_w = 0;
    qreal value_w = 0;
    for (const auto& item : items_) {
        name_w = qMax(name_w, name_fm.horizontalAdvance(item.name));
        value_w = qMax(value_w, value_fm.horizontalAdvance(item.value));
    }
    const qreal row_h = compact_ ? 16.0 : 16.8;
    // 向上取整再多留 1 逻辑像素，避免最长值（如节气时间）最后 1 个字被裁掉。
    return {int(qCeil(name_w + 10 + value_w)) + 1, int(row_h * items_.size())};
}

void InfoRows::paintEvent(QPaintEvent*) {
    if (items_.isEmpty()) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 行高跟随容器实际高度压缩，保证 5 行都能放下。
    const qreal row_h = height() / qMax(1, items_.size());
    const int name_px = qBound(7, int(row_h * 0.72), 11);
    const int value_px = qBound(8, int(row_h * 0.78), 12);
    const QFont name_font = Theme::instance().uiFont(name_px);
    const QFont value_font = Theme::instance().uiFont(value_px);
    const QFontMetricsF name_fm(name_font);
    const QFontMetricsF value_fm(value_font);

    qreal name_w = 0;
    for (const auto& item : items_) {
        name_w = qMax(name_w, name_fm.horizontalAdvance(item.name));
    }
    const qreal value_x = name_w + 10.0;

    for (int i = 0; i < items_.size(); ++i) {
        const auto& item = items_[i];
        const qreal top = i * row_h;
        painter.setFont(name_font);
        painter.setPen(Theme::instance().textSecondary());
        painter.drawText(QRectF(0, top, name_w, row_h), Qt::AlignLeft | Qt::AlignVCenter,
                         item.name);

        painter.setFont(value_font);
        if (item.colors.isEmpty()) {
            painter.setPen(item.valueColor.isValid() ? item.valueColor
                                                     : Theme::instance().textPrimary());
            painter.drawText(QRectF(value_x, top, width() - value_x, row_h),
                             Qt::AlignLeft | Qt::AlignVCenter, item.value);
            continue;
        }

        qreal x = value_x;
        const qreal baseline = top + (row_h - value_fm.height()) / 2.0 + value_fm.ascent();
        for (int k = 0; k < item.value.size(); ++k) {
            const QChar ch = item.value.at(k);
            const QColor color = k < item.colors.size() ? item.colors[k]
                                                         : Theme::instance().textPrimary();
            painter.setPen(color);
            const QString glyph(ch);
            painter.drawText(QPointF(x, baseline), glyph);
            x += value_fm.horizontalAdvance(glyph);
        }
    }
}
