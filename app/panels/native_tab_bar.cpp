#include "native_tab_bar.h"

#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include "theme.h"

namespace {
constexpr int kBarHeight = 34;
constexpr int kSidePadding = 12;
constexpr int kMinItemWidth = 56;
}  // namespace

NativeTabBar::NativeTabBar(QWidget* parent) : QWidget(parent) {
    setFixedHeight(kBarHeight);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(QStringLiteral("页签"));
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void NativeTabBar::setItems(const QVector<Item>& items) {
    items_ = items;
    if (hover_page_ >= 0) {
        bool exists = false;
        for (const auto& item : items_) {
            if (item.page == hover_page_ && item.visible) exists = true;
        }
        if (!exists) hover_page_ = -1;
    }
    update();
}

void NativeTabBar::setCurrentPage(int page) {
    if (current_page_ == page) return;
    current_page_ = page;
    update();
}

int NativeTabBar::currentPage() const {
    return current_page_;
}

QSize NativeTabBar::sizeHint() const {
    return {0, kBarHeight};
}

QVector<QRect> NativeTabBar::itemRects() const {
    QVector<int> visible;
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].visible) visible.append(i);
    }
    QVector<QRect> rects;
    if (visible.isEmpty()) return rects;

    const QFont font = Theme::instance().uiFont(13);
    const QFontMetricsF fm(font);
    QVector<int> natural;
    int total = 0;
    for (int index : visible) {
        const int width = qMax(kMinItemWidth, int(fm.horizontalAdvance(items_[index].title)) +
                                                 kSidePadding * 2);
        natural.append(width);
        total += width;
    }
    const int available = width();
    if (total > available && available > 0) {
        // 宽度不足时等分，文本由绘制时省略。
        const int even = available / visible.size();
        for (int& value : natural) value = qMax(24, even);
    }
    int x = 0;
    for (int i = 0; i < visible.size(); ++i) {
        rects.append({x, 0, natural[i], height()});
        x += natural[i];
    }
    return rects;
}

int NativeTabBar::pageAt(const QPoint& pos) const {
    const QVector<QRect> rects = itemRects();
    int visible_index = 0;
    for (const auto& item : items_) {
        if (!item.visible) continue;
        if (visible_index < rects.size() && rects[visible_index].contains(pos)) return item.page;
        ++visible_index;
    }
    return -1;
}

void NativeTabBar::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QColor line = Theme::instance().border();
    line.setAlphaF(0.5);
    painter.setPen(QPen(line, 1.0));
    painter.drawLine(0, height() - 1, width(), height() - 1);

    const QVector<QRect> rects = itemRects();
    const QFont font = Theme::instance().uiFont(13);
    const QFontMetricsF fm(font);
    int visible_index = 0;
    for (const auto& item : items_) {
        if (!item.visible) continue;
        if (visible_index >= rects.size()) break;
        const QRect rect = rects[visible_index++];
        const bool current = item.page == current_page_;
        const bool hovered = item.page == hover_page_ && !current;

        if (hovered) {
            QColor wash = Theme::instance().surfaceSubtle();
            wash.setAlphaF(0.75);
            painter.setPen(Qt::NoPen);
            painter.setBrush(wash);
            painter.drawRoundedRect(QRectF(rect).adjusted(3, 5, -3, -5), 7, 7);
        }

        QFont text_font = font;
        text_font.setWeight(current ? QFont::DemiBold : QFont::Normal);
        painter.setFont(text_font);
        painter.setPen(current ? Theme::instance().theme() : Theme::instance().textSecondary());
        const QRectF text_rect = QRectF(rect).adjusted(kSidePadding, 0, -kSidePadding, -2);
        const QString elided =
            fm.elidedText(item.title, Qt::ElideRight, qMax(0, int(text_rect.width())));
        painter.drawText(text_rect, Qt::AlignHCenter | Qt::AlignVCenter, elided);

        if (current) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(Theme::instance().theme());
            const qreal underline_width = qMin<qreal>(28.0, rect.width() - 16.0);
            painter.drawRoundedRect(
                QRectF(rect.center().x() - underline_width / 2.0, height() - 3.0,
                       underline_width, 2.0),
                1.0, 1.0);
        }
    }
}

void NativeTabBar::mouseMoveEvent(QMouseEvent* event) {
    const int page = pageAt(event->position().toPoint());
    if (page != hover_page_) {
        hover_page_ = page;
        update();
    }
}

void NativeTabBar::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;
    const int page = pageAt(event->position().toPoint());
    if (page >= 0) emit tabClicked(page);
}

void NativeTabBar::leaveEvent(QEvent* event) {
    if (hover_page_ != -1) {
        hover_page_ = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

void NativeTabBar::moveSelection(int delta) {
    QVector<int> visible;
    for (const auto& item : items_) {
        if (item.visible) visible.append(item.page);
    }
    if (visible.isEmpty()) return;
    int index = visible.indexOf(current_page_);
    if (index < 0) index = 0;
    else index = (index + delta + visible.size()) % visible.size();
    emit tabClicked(visible[index]);
}

void NativeTabBar::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Left:
            moveSelection(-1);
            break;
        case Qt::Key_Right:
            moveSelection(1);
            break;
        default:
            QWidget::keyPressEvent(event);
            break;
    }
}
