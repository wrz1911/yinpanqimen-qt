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
#include <QWheelEvent>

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
    content_height_ = height;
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
        // 长列表（例如年份 101 项）限制在屏幕 3/4 高度内，内部滚动；
        // 同时防御 qBound 的 min > max：菜单比屏幕还高时贴顶显示。
        const int max_view = qMax(120, available.height() * 3 / 4);
        if (content_height_ > max_view) resize(width(), max_view);
        const int max_x = qMax(available.left(), available.right() - width());
        x = qBound(available.left(), x, max_x);
        const int max_y = qMax(available.top(), available.bottom() - height());
        y = qBound(available.top(), y, max_y);
    }
    if (hover_ >= 0) ensureVisible(hover_);
    move(x, y);
    show();
    setFocus();
    update();
}

QRect NativeMenu::itemRect(int index) const {
    int y = kMenuPadding - scroll_;
    for (int i = 0; i < index && i < items_.size(); ++i) {
        y += items_[i].separator ? kSeparatorHeight : kItemHeight;
    }
    const int height = index >= 0 && index < items_.size() && items_[index].separator
                           ? kSeparatorHeight
                           : kItemHeight;
    return {kMenuPadding, y, width() - kMenuPadding * 2, height};
}

void NativeMenu::ensureVisible(int index) {
    if (index < 0 || index >= items_.size()) return;
    int top = kMenuPadding;
    for (int i = 0; i < index; ++i) {
        top += items_[i].separator ? kSeparatorHeight : kItemHeight;
    }
    const int item_height = items_[index].separator ? kSeparatorHeight : kItemHeight;
    const int bottom = top + item_height;
    if (top - scroll_ < 0) {
        scroll_ = top;
    } else if (bottom - scroll_ > height()) {
        scroll_ = bottom - height();
    }
    scroll_ = qBound(0, scroll_, qMax(0, content_height_ - height()));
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
            ensureVisible(index);
            update();
            return;
        }
    }
}

void NativeMenu::wheelEvent(QWheelEvent* event) {
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        event->ignore();
        return;
    }
    const int max_scroll = qMax(0, content_height_ - height());
    scroll_ = qBound(0, scroll_ - delta, max_scroll);
    update();
    event->accept();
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
        if (r.bottom() < 0 || r.top() > height()) continue;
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

    if (content_height_ > height() && height() > 0) {
        const int track_top = kMenuPadding;
        const int track_height = height() - kMenuPadding * 2;
        const int thumb_height = qMax(24, track_height * height() / content_height_);
        const int max_scroll = content_height_ - height();
        const int thumb_y = max_scroll > 0
                                ? track_top + (track_height - thumb_height) * scroll_ /
                                                  max_scroll
                                : track_top;
        QColor bar = Theme::instance().textTertiary();
        bar.setAlphaF(0.5);
        painter.setPen(Qt::NoPen);
        painter.setBrush(bar);
        painter.drawRoundedRect(QRectF(width() - 7.0, thumb_y, 3.0, thumb_height), 1.5, 1.5);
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
