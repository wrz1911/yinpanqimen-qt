#include "native_menu.h"

#include <QFocusEvent>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QHideEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>

#include "theme.h"

namespace {
constexpr int kItemHeight = 30;
constexpr int kSeparatorHeight = 9;
constexpr int kMenuPadding = 6;
constexpr int kMenuRadius = 8;
}  // namespace

NativeMenu::NativeMenu(QWidget* parent) : QWidget(parent) {
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(QStringLiteral("菜单"));
    font_ = Theme::instance().uiFont(13);
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void NativeMenu::addItem(const QString& text, std::function<void()> action, bool checked) {
    items_.append(Item{text, std::move(action), false, checked});
}

void NativeMenu::addSeparator() {
    items_.append(Item{QString(), {}, true, false});
}

void NativeMenu::resizeToContent(int min_width) {
    font_ = Theme::instance().uiFont(13);
    const QFontMetricsF fm(font_);
    int text_width = 0;
    int height = kMenuPadding * 2;
    for (const auto& item : items_) {
        if (item.separator) {
            height += kSeparatorHeight;
        } else {
            height += kItemHeight;
            text_width = qMax(text_width, qCeil(fm.horizontalAdvance(item.text)));
        }
    }
    resize(qMax(qMax(160, min_width), text_width + 40), height);
}

void NativeMenu::popupAt(const QPoint& global_pos, int min_width) {
    resizeToContent(min_width);
    hover_ = -1;
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].checked) {
            hover_ = i;
            break;
        }
    }
    int x = global_pos.x();
    int y = global_pos.y();
    if (QScreen* screen = QGuiApplication::screenAt(global_pos)) {
        const QRect available = screen->availableGeometry();
        x = qBound(available.left(), x, available.right() - width());
        y = qBound(available.top(), y, available.bottom() - height());
    }
    move(x, y);
    show();
    setFocus();
    update();
}

QRect NativeMenu::itemRect(int index) const {
    int y = kMenuPadding;
    for (int i = 0; i < index && i < items_.size(); ++i) {
        y += items_[i].separator ? kSeparatorHeight : kItemHeight;
    }
    const int height = index >= 0 && index < items_.size() && items_[index].separator
                           ? kSeparatorHeight
                           : kItemHeight;
    return {kMenuPadding, y, width() - kMenuPadding * 2, height};
}

int NativeMenu::itemAt(const QPoint& pos) const {
    for (int i = 0; i < items_.size(); ++i) {
        if (!items_[i].separator && itemRect(i).contains(pos)) return i;
    }
    return -1;
}

void NativeMenu::moveHover(int delta) {
    if (items_.isEmpty()) return;
    int index = hover_;
    for (int step = 0; step < items_.size(); ++step) {
        index = (index + delta + items_.size()) % items_.size();
        if (!items_[index].separator && !items_[index].text.isEmpty()) {
            hover_ = index;
            update();
            return;
        }
    }
}

void NativeMenu::activate(int index) {
    if (index < 0 || index >= items_.size() || items_[index].separator) return;
    const auto action = items_[index].action;
    close();
    if (action) action();
}

void NativeMenu::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QPainterPath card;
    card.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), kMenuRadius, kMenuRadius);
    painter.fillPath(card, Theme::instance().card());
    painter.setPen(QPen(Theme::instance().border(), 1.0));
    painter.drawPath(card);

    painter.setFont(font_);
    for (int i = 0; i < items_.size(); ++i) {
        const QRect r = itemRect(i);
        if (items_[i].separator) {
            QColor line = Theme::instance().border();
            line.setAlphaF(0.6);
            painter.setPen(QPen(line, 1.0));
            painter.drawLine(r.left() + 8, r.center().y(), r.right() - 8, r.center().y());
            continue;
        }
        if (i == hover_) {
            QColor wash = Theme::instance().theme();
            wash.setAlphaF(0.08);
            QPainterPath highlight;
            highlight.addRoundedRect(QRectF(r).adjusted(2, 1, -2, -1), kMenuRadius - 2,
                                     kMenuRadius - 2);
            painter.fillPath(highlight, wash);
        }
        painter.setPen(items_[i].checked ? Theme::instance().theme()
                                         : Theme::instance().textPrimary());
        painter.drawText(r.adjusted(10, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft,
                         items_[i].text);
    }
}

void NativeMenu::mouseMoveEvent(QMouseEvent* event) {
    const int index = itemAt(event->position().toPoint());
    if (index != hover_) {
        hover_ = index;
        update();
    }
}

void NativeMenu::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;
    const int index = itemAt(event->position().toPoint());
    if (index >= 0) {
        activate(index);
    } else {
        close();
    }
}

void NativeMenu::leaveEvent(QEvent*) {
    if (hover_ != -1) {
        hover_ = -1;
        update();
    }
}

void NativeMenu::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Escape:
            close();
            break;
        case Qt::Key_Down:
            moveHover(1);
            break;
        case Qt::Key_Up:
            moveHover(-1);
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (hover_ >= 0) activate(hover_);
            break;
        default:
            QWidget::keyPressEvent(event);
            break;
    }
}

void NativeMenu::focusOutEvent(QFocusEvent* event) {
    QWidget::focusOutEvent(event);
    close();
}

void NativeMenu::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    deleteLater();
}
