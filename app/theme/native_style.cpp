#include "native_style.h"

#include "theme.h"

#include <QApplication>
#include <QAbstractSpinBox>
#include <QPainter>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyleOptionButton>
#include <QStyleOptionComboBox>
#include <QStyleOptionSlider>
#include <QStyleOptionSpinBox>
#include <QStyleOptionTab>
#include <QStyleOptionToolButton>
#include <QToolButton>
#include <QtMath>

namespace {
QColor with_alpha(QColor color, qreal alpha) {
    color.setAlphaF(alpha);
    return color;
}

QRectF field_rect(const QRect& rect) {
    return QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5);
}
} // namespace

NativeStyle::NativeStyle() : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion"))) {}

int NativeStyle::pixelMetric(PixelMetric metric, const QStyleOption* option,
                             const QWidget* widget) const {
    switch (metric) {
        case PM_ScrollBarExtent: return 8;
        case PM_ScrollBarSliderMin: return 24;
        case PM_ButtonMargin: return 8;
        case PM_ButtonDefaultIndicator: return 0;
        case PM_TabBarTabHSpace: return 14;
        case PM_TabBarTabVSpace: return 8;
        default: return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

QSize NativeStyle::sizeFromContents(ContentsType type, const QStyleOption* option,
                                    const QSize& size, const QWidget* widget) const {
    QSize out = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_PushButton || type == CT_ToolButton) {
        out.setHeight(qMax(26, out.height()));
    } else if (type == CT_ComboBox || type == CT_LineEdit || type == CT_SpinBox) {
        out.setHeight(qMax(28, out.height()));
    }
    return out;
}

void NativeStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option,
                                QPainter* painter, const QWidget* widget) const {
    const auto& theme = Theme::instance();
    switch (element) {
        case PE_PanelLineEdit:
        case PE_FrameLineEdit: {
            // QSpinBox 内部的 QLineEdit 不再画第二层圆角面板：
            // 外层 CC_SpinBox 已经画出与 NativeComboBox 相同的字段。
            if (widget && qobject_cast<const QAbstractSpinBox*>(widget->parentWidget())) {
                return;
            }
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(QPen(option->state & State_HasFocus ? theme.theme() : theme.border(),
                                 1.0));
            painter->setBrush(theme.surface());
            painter->drawRoundedRect(field_rect(option->rect), 8, 8);
            painter->restore();
            return;
        }
        case PE_PanelButtonTool: {
            if (widget && widget->property("flat").toBool()) return;
            const bool hover = option->state & State_MouseOver;
            const bool down = option->state & State_Sunken;
            const bool checked = option->state & State_On;
            QColor fill = theme.surface();
            if (hover) fill = theme.surfaceSubtle();
            if (down) fill = theme.surfaceSubtle();
            if (checked) fill = theme.theme();
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(QPen(checked ? theme.theme() : theme.border(), 1.0));
            painter->setBrush(fill);
            painter->drawRoundedRect(field_rect(option->rect), 8, 8);
            painter->restore();
            return;
        }
        case PE_FrameTabWidget:
        case PE_FrameTabBarBase:
            return;
        case PE_FrameFocusRect:
        case PE_Frame:
            return;
        default:
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            return;
    }
}

void NativeStyle::drawControl(ControlElement element, const QStyleOption* option,
                              QPainter* painter, const QWidget* widget) const {
    const auto& theme = Theme::instance();
    switch (element) {
        case CE_PushButtonBevel: {
            if (const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option)) {
                const bool primary = widget && widget->property("role").toString() ==
                                                  QStringLiteral("primary");
                const bool selected = widget && widget->property("selected").toBool();
                const bool choice = widget && widget->property("choice").toBool();
                const bool accent = primary || (selected && !choice);
                const bool hover = button->state & State_MouseOver;
                const bool down = button->state & State_Sunken;
                QColor fill;
                QColor border;
                if (choice) {
                    fill = selected ? with_alpha(theme.theme(), 0.12)
                                    : (hover || down ? theme.surfaceSubtle() : theme.surface());
                    border = selected ? theme.theme() : theme.border();
                } else {
                    fill = accent ? theme.theme() : theme.surface();
                    if (hover) fill = accent ? theme.theme().lighter(112) : theme.surfaceSubtle();
                    if (down) fill = accent ? theme.theme().darker(112) : theme.surfaceSubtle();
                    border = accent ? theme.theme() : theme.border();
                }
                painter->save();
                painter->setRenderHint(QPainter::Antialiasing, true);
                painter->setPen(QPen(border, 1.0));
                painter->setBrush(fill);
                painter->drawRoundedRect(field_rect(button->rect), 8, 8);
                painter->restore();
            }
            return;
        }
        case CE_PushButtonLabel: {
            if (const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option)) {
                const bool primary = widget && widget->property("role").toString() ==
                                                  QStringLiteral("primary");
                const bool selected = widget && widget->property("selected").toBool();
                const bool choice = widget && widget->property("choice").toBool();
                QFont font = widget ? widget->font() : QApplication::font();
                if (choice && selected) font.setWeight(QFont::DemiBold);
                painter->save();
                QColor text = theme.textPrimary();
                if (primary || (selected && !choice)) text = QColor("#FFFFFF");
                else if (selected && choice) text = theme.theme();
                painter->setPen(text);
                painter->setFont(font);
                painter->drawText(button->rect, Qt::AlignCenter, button->text);
                painter->restore();
            }
            return;
        }
        case CE_TabBarTabShape: {
            const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
            if (!tab) return;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            if (tab->state & State_Selected) {
                painter->setPen(QPen(theme.theme(), 2.0));
                const QRectF line(tab->rect.left() + 8, tab->rect.bottom() - 1,
                                  tab->rect.width() - 16, 2);
                painter->drawLine(line.topLeft(), line.topRight());
            }
            painter->restore();
            return;
        }
        case CE_TabBarTabLabel: {
            const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
            if (!tab) return;
            painter->save();
            painter->setFont(widget ? widget->font() : QApplication::font());
            painter->setPen(tab->state & State_Selected ? theme.textPrimary()
                                                       : theme.textSecondary());
            painter->drawText(tab->rect, Qt::AlignCenter, tab->text);
            painter->restore();
            return;
        }
        case CE_ToolButtonLabel: {
            const auto* tool = qstyleoption_cast<const QStyleOptionToolButton*>(option);
            if (!tool) return;
            const bool flat = widget && widget->property("flat").toBool();
            const QFont font = widget ? widget->font() : QApplication::font();
            painter->save();
            painter->setFont(font);
            painter->setPen(theme.textPrimary());
            QRect content = tool->rect;
            if (flat) content.adjust(4, 0, -4, 0);
            if (!tool->icon.isNull()) {
                const qreal dpr = painter->device()
                                      ? painter->device()->devicePixelRatioF()
                                      : 1.0;
                const QPixmap pixmap = tool->icon.pixmap(QSize(20, 20), dpr);
                const QSizeF icon_size = pixmap.deviceIndependentSize();
                const int text_width = tool->text.isEmpty() ? 0
                                                            : QFontMetrics(font).horizontalAdvance(tool->text);
                const int total = qCeil(icon_size.width()) +
                                  (text_width > 0 ? 6 + text_width : 0);
                int x = content.center().x() - total / 2;
                painter->drawPixmap(
                    QPointF(x, content.center().y() - icon_size.height() / 2.0), pixmap);
                x += qCeil(icon_size.width()) + 6;
                if (!tool->text.isEmpty()) {
                    painter->drawText(QRect(x, content.top(), text_width + 4, content.height()),
                                      Qt::AlignLeft | Qt::AlignVCenter, tool->text);
                }
            } else if (!tool->text.isEmpty()) {
                const int flags = flat ? (Qt::AlignLeft | Qt::AlignVCenter)
                                       : (Qt::AlignCenter);
                painter->drawText(content, flags, tool->text);
            }
            painter->restore();
            return;
        }
        case CE_ItemViewItem: {
            if (const auto* item = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
                painter->save();
                if (item->state & State_Selected) {
                    painter->fillRect(item->rect, with_alpha(theme.theme(), 0.10));
                } else if (item->state & State_MouseOver) {
                    painter->fillRect(item->rect, with_alpha(theme.surfaceSubtle(), 0.75));
                }
                painter->restore();
            }
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
        }
        default:
            QProxyStyle::drawControl(element, option, painter, widget);
            return;
    }
}

void NativeStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                                     QPainter* painter, const QWidget* widget) const {
    const auto& theme = Theme::instance();
    switch (control) {
        case CC_ComboBox: {
            const auto* combo = qstyleoption_cast<const QStyleOptionComboBox*>(option);
            if (!combo) return;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(QPen(combo->state & State_HasFocus ? theme.theme() : theme.border(),
                                 1.0));
            painter->setBrush(theme.surface());
            painter->drawRoundedRect(field_rect(combo->rect), 8, 8);
            const QPointF c(combo->rect.right() - 12, combo->rect.center().y());
            QPolygonF arrow;
            arrow << QPointF(c.x() - 4, c.y() - 2) << QPointF(c.x() + 4, c.y() - 2)
                  << QPointF(c.x(), c.y() + 3);
            painter->setPen(Qt::NoPen);
            painter->setBrush(theme.textSecondary());
            painter->drawPolygon(arrow);
            painter->restore();
            return;
        }
        case CC_SpinBox: {
            const auto* spin = qstyleoption_cast<const QStyleOptionSpinBox*>(option);
            if (!spin) return;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(QPen(spin->state & State_HasFocus ? theme.theme() : theme.border(),
                                 1.0));
            painter->setBrush(theme.surface());
            painter->drawRoundedRect(field_rect(spin->rect), 8, 8);
            // 上下箭头按控件高度居中，30px 与 36px 等高度下都保持平衡。
            const qreal center_y = spin->rect.center().y();
            const QRectF up(spin->rect.right() - 17, center_y - 8.0, 13, 7);
            const QRectF down(spin->rect.right() - 17, center_y + 1.0, 13, 7);
            painter->setPen(Qt::NoPen);
            painter->setBrush(theme.textSecondary());
            QPolygonF up_arrow;
            up_arrow << QPointF(up.center().x() - 3, up.center().y() + 2)
                     << QPointF(up.center().x() + 3, up.center().y() + 2)
                     << QPointF(up.center().x(), up.center().y() - 2);
            painter->drawPolygon(up_arrow);
            QPolygonF down_arrow;
            down_arrow << QPointF(down.center().x() - 3, down.center().y() - 2)
                       << QPointF(down.center().x() + 3, down.center().y() - 2)
                       << QPointF(down.center().x(), down.center().y() + 2);
            painter->drawPolygon(down_arrow);
            painter->restore();
            return;
        }
        case CC_ScrollBar: {
            const auto* bar = qstyleoption_cast<const QStyleOptionSlider*>(option);
            if (!bar) return;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            if (bar->orientation == Qt::Vertical) {
                const QRectF handle(bar->rect.left() + 2, bar->rect.top(),
                                    bar->rect.width() - 4, bar->rect.height());
                painter->setPen(Qt::NoPen);
                painter->setBrush(theme.border().darker(105));
                painter->drawRoundedRect(handle, 3, 3);
            } else {
                const QRectF handle(bar->rect.left(), bar->rect.top() + 2,
                                    bar->rect.width(), bar->rect.height() - 4);
                painter->setPen(Qt::NoPen);
                painter->setBrush(theme.border().darker(105));
                painter->drawRoundedRect(handle, 3, 3);
            }
            painter->restore();
            return;
        }
        default:
            QProxyStyle::drawComplexControl(control, option, painter, widget);
            return;
    }
}
