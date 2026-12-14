#include "nav_item_delegate.h"

#include "theme.h"

#include <QIcon>
#include <QPainter>

NavItemDelegate::NavItemDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void NavItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                            const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const auto& theme = Theme::instance();
    const QRectF row = option.rect;
    const bool selected = option.state & QStyle::State_Selected;
    const bool hover = option.state & QStyle::State_MouseOver;
    const bool compact = row.width() < 70;

    if (hover && !selected) {
        QColor wash = theme.surfaceSubtle();
        wash.setAlphaF(0.75);
        painter->setPen(Qt::NoPen);
        painter->setBrush(wash);
        painter->drawRoundedRect(row.adjusted(4, 4, -4, -4), 8, 8);
    }

    const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
    const QPixmap pixmap = icon.pixmap(QSize(20, 20));
    const qreal icon_x = compact ? row.center().x() - 10.0 : row.left() + 12.0;
    const qreal icon_y = row.center().y() - 10.0;
    painter->drawPixmap(QPointF(icon_x, icon_y), pixmap);

    if (compact) {
        painter->restore();
        return;
    }

    QString display = index.data(Qt::DisplayRole).toString();
    QString label = display;
    QString number;
    const int sep = display.indexOf(QStringLiteral("  "));
    if (sep > 0) {
        label = display.left(sep);
        number = display.mid(sep + 2);
    }

    QFont font = option.font;
    font.setPixelSize(13);
    font.setWeight(selected ? QFont::DemiBold : QFont::Normal);
    painter->setFont(font);
    painter->setPen(selected ? theme.textPrimary() : theme.textPrimary());
    const QRectF text_rect(row.left() + 40.0, row.top(), row.width() - 52.0, row.height());
    painter->drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, label);

    if (!number.isEmpty()) {
        QFont number_font = font;
        number_font.setPixelSize(11);
        number_font.setWeight(QFont::Normal);
        painter->setFont(number_font);
        painter->setPen(theme.textTertiary());
        painter->drawText(row.adjusted(0, 0, -12, 0), Qt::AlignRight | Qt::AlignVCenter, number);
    }

    painter->restore();
}

QSize NavItemDelegate::sizeHint(const QStyleOptionViewItem& option,
                                const QModelIndex& index) const {
    Q_UNUSED(index);
    return QSize(option.rect.width(), 40);
}
