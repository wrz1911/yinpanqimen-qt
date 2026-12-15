#include "native_list.h"

#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollBar>

#include "theme.h"

NativeList::NativeList(QWidget* parent) : QAbstractScrollArea(parent) {
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    viewport()->setMouseTracking(true);
    viewport()->setAutoFillBackground(false);
    setAccessibleName(QStringLiteral("列表"));
    connect(&Theme::instance(), &Theme::changed, this, [this] { viewport()->update(); });
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this] { viewport()->update(); });
}

void NativeList::setMode(Mode mode) {
    if (mode_ == mode) return;
    mode_ = mode;
    updateScrollRange();
    viewport()->update();
}

void NativeList::setRowHeight(int px) {
    row_height_ = qMax(16, px);
    updateScrollRange();
    viewport()->update();
}

void NativeList::setIconSize(const QSize& size) {
    icon_size_ = size;
    viewport()->update();
}

void NativeList::setGridSize(const QSize& size) {
    grid_size_ = size;
    updateScrollRange();
    viewport()->update();
}

void NativeList::setSpacing(int px) {
    spacing_ = qMax(0, px);
    updateScrollRange();
    viewport()->update();
}

void NativeList::setCompact(bool compact) {
    if (compact_ == compact) return;
    compact_ = compact;
    viewport()->update();
}

void NativeList::setSelectionEnabled(bool enabled) {
    selection_enabled_ = enabled;
    viewport()->update();
}

void NativeList::setSelectionPill(bool enabled) {
    selection_pill_ = enabled;
    viewport()->update();
}

void NativeList::clear() {
    items_.clear();
    current_ = -1;
    hover_ = -1;
    updateScrollRange();
    viewport()->update();
}

int NativeList::addItem(const QString& text, const QPixmap& icon) {
    Item item;
    item.text = text;
    item.icon = icon;
    items_.append(std::move(item));
    updateScrollRange();
    viewport()->update();
    return static_cast<int>(items_.size()) - 1;
}

int NativeList::count() const {
    return static_cast<int>(items_.size());
}

QString NativeList::itemText(int index) const {
    if (index < 0 || index >= items_.size()) return {};
    return items_[index].text;
}

void NativeList::setItemText(int index, const QString& text) {
    if (index < 0 || index >= items_.size()) return;
    items_[index].text = text;
    viewport()->update();
}

QPixmap NativeList::itemIcon(int index) const {
    if (index < 0 || index >= items_.size()) return {};
    return items_[index].icon;
}

void NativeList::setItemIcon(int index, const QPixmap& icon) {
    if (index < 0 || index >= items_.size()) return;
    items_[index].icon = icon;
    viewport()->update();
}

void NativeList::setItemData(int index, int role, const QVariant& value) {
    if (index < 0 || index >= items_.size()) return;
    items_[index].data[role] = value;
}

QVariant NativeList::itemData(int index, int role) const {
    if (index < 0 || index >= items_.size()) return {};
    return items_[index].data.value(role);
}

void NativeList::setItemToolTip(int index, const QString& text) {
    if (index < 0 || index >= items_.size()) return;
    items_[index].tooltip = text;
}

int NativeList::currentRow() const {
    return current_;
}

void NativeList::setCurrentRow(int index) {
    if (index < -1 || index >= items_.size()) return;
    if (index >= 0 && items_[index].hidden) return;
    if (current_ == index) return;
    current_ = index;
    viewport()->update();
    emit currentRowChanged(current_);
}

int NativeList::visibleIndex(int index) const {
    int visible = 0;
    for (int i = 0; i < index && i < items_.size(); ++i) {
        if (!items_[i].hidden) ++visible;
    }
    return visible;
}

int NativeList::visibleCount() const {
    int visible = 0;
    for (const auto& item : items_) {
        if (!item.hidden) ++visible;
    }
    return visible;
}

int NativeList::columns() const {
    const int width = viewport()->width();
    if (width <= 0) return 1;
    return qMax(1, (width + spacing_) / (grid_size_.width() + spacing_));
}

int NativeList::contentHeight() const {
    if (mode_ == Mode::List) return visibleCount() * row_height_;
    const int visible = visibleCount();
    if (visible == 0) return 0;
    const int rows = (visible + columns() - 1) / columns();
    return spacing_ + rows * (grid_size_.height() + spacing_);
}

void NativeList::updateScrollRange() {
    auto* bar = verticalScrollBar();
    const int viewport_height = viewport()->height();
    bar->setRange(0, qMax(0, contentHeight() - viewport_height));
    bar->setPageStep(qMax(1, viewport_height));
    bar->setSingleStep(mode_ == Mode::List ? row_height_ : grid_size_.height() + spacing_);
    bar->setVisible(bar->maximum() > 0);
}

QRect NativeList::itemRect(int index) const {
    if (index < 0 || index >= items_.size() || items_[index].hidden) return {};
    const int offset = verticalScrollBar()->value();
    if (mode_ == Mode::List) {
        int y = 0;
        for (int i = 0; i < index; ++i) {
            if (!items_[i].hidden) y += row_height_;
        }
        return {0, y - offset, viewport()->width(), row_height_};
    }
    const int order = visibleIndex(index);
    const int cols = columns();
    const int col = order % cols;
    const int row = order / cols;
    const int x = spacing_ + col * (grid_size_.width() + spacing_);
    const int y = spacing_ + row * (grid_size_.height() + spacing_) - offset;
    return {x, y, grid_size_.width(), grid_size_.height()};
}

int NativeList::rowAt(const QPoint& pos) const {
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].hidden) continue;
        if (itemRect(i).contains(pos)) return i;
    }
    return -1;
}

void NativeList::applyHover(int index) {
    if (index == hover_) return;
    hover_ = index;
    viewport()->setToolTip(index >= 0 ? items_[index].tooltip : QString());
    viewport()->update();
}

void NativeList::moveCurrent(int delta) {
    if (items_.isEmpty()) return;
    int index = current_;
    for (int step = 0; step < items_.size(); ++step) {
        index += delta;
        if (index < 0 || index >= items_.size()) return;
        if (!items_[index].hidden) {
            setCurrentRow(index);
            return;
        }
    }
}

void NativeList::paintItem(QPainter& painter, int index, const QRect& rect) const {
    const auto& theme = Theme::instance();
    const Item& item = items_[index];

    if (mode_ == Mode::Grid) {
        if (!item.icon.isNull()) {
            const qreal dpr = item.icon.devicePixelRatio();
            const QSize target(qRound(icon_size_.width() * dpr),
                               qRound(icon_size_.height() * dpr));
            QPixmap scaled = item.icon.scaled(target, Qt::KeepAspectRatio,
                                              Qt::SmoothTransformation);
            scaled.setDevicePixelRatio(dpr);
            const qreal logical_width = scaled.width() / dpr;
            const qreal x = rect.left() + (rect.width() - logical_width) / 2.0;
            const qreal y = rect.top() + 4.0;
            painter.drawPixmap(QPointF(x, y), scaled);
        }
        if (!item.text.isEmpty()) {
            QFont font = theme.uiFont(12);
            painter.setFont(font);
            painter.setPen(theme.textPrimary());
            const qreal text_top = rect.top() + icon_size_.height() + 8.0;
            const QRectF text_rect(rect.left() + 4.0, text_top, rect.width() - 8.0,
                                   rect.bottom() - text_top);
            const QString elided = QFontMetricsF(font).elidedText(
                item.text, Qt::ElideRight, qMax(0, int(text_rect.width())));
            painter.drawText(text_rect, Qt::AlignHCenter | Qt::AlignTop, elided);
        }
        return;
    }

    const bool selected = selection_enabled_ && index == current_;
    const bool hovered = index == hover_;
    if (hovered && !selected) {
        QColor wash = theme.surfaceSubtle();
        wash.setAlphaF(0.75);
        painter.setPen(Qt::NoPen);
        painter.setBrush(wash);
        painter.drawRoundedRect(QRectF(rect).adjusted(8, 4, -8, -4), 10, 10);
    }
    if (selected && selection_pill_) {
        QColor wash = theme.theme();
        wash.setAlphaF(0.07);
        painter.setPen(Qt::NoPen);
        painter.setBrush(wash);
        painter.drawRoundedRect(QRectF(rect).adjusted(8, 4, -8, -4), 10, 10);
    }

    if (!item.icon.isNull()) {
        const qreal dpr = item.icon.devicePixelRatio();
        const QSize target(qRound(icon_size_.width() * dpr),
                           qRound(icon_size_.height() * dpr));
        QPixmap pixmap = item.icon.scaled(target, Qt::KeepAspectRatio,
                                          Qt::SmoothTransformation);
        pixmap.setDevicePixelRatio(dpr);
        const qreal logical_width = pixmap.width() / dpr;
        const qreal logical_height = pixmap.height() / dpr;
        const QPointF center = QRectF(rect).center();
        const qreal x = compact_ ? center.x() - logical_width / 2.0 : rect.left() + 16.0;
        const qreal y = center.y() - logical_height / 2.0;
        painter.drawPixmap(QPointF(x, y), pixmap);
    }
    if (compact_) return;

    QString label = item.text;
    QString number;
    const int sep = label.lastIndexOf(QStringLiteral("  "));
    if (sep > 0) {
        const QString tail = label.mid(sep + 2);
        bool digits = !tail.isEmpty();
        for (const QChar ch : tail) {
            if (!ch.isDigit()) {
                digits = false;
                break;
            }
        }
        if (digits) {
            number = tail;
            label = label.left(sep);
        }
    }
    const QFont font = theme.uiFont(13, selected ? QFont::DemiBold : QFont::Normal);
    painter.setFont(font);
    painter.setPen(theme.textPrimary());
    const qreal text_left = rect.left() + (item.icon.isNull() ? 16.0 : 44.0);
    // 窄列表右侧留给快捷键键帽，正文与键帽之间保持 6px 间距。
    const qreal text_width = rect.right() - (number.isEmpty() ? 12.0 : 36.0) - text_left;
    const QString elided =
        QFontMetricsF(font).elidedText(label, Qt::ElideRight, qMax(0, int(text_width)));
    painter.drawText(QRectF(text_left, rect.top(), text_width, rect.height()),
                     Qt::AlignLeft | Qt::AlignVCenter, elided);

    if (!number.isEmpty()) {
        const QRectF key(rect.right() - 30.0, QRectF(rect).center().y() - 9.0, 18.0, 18.0);
        QColor key_fill = selected ? theme.theme() : theme.surfaceSubtle();
        key_fill.setAlphaF(selected ? 0.12 : 0.70);
        painter.setPen(Qt::NoPen);
        painter.setBrush(key_fill);
        painter.drawRoundedRect(key, 5.0, 5.0);
        const QFont number_font = theme.uiFont(10, selected ? QFont::DemiBold : QFont::Normal);
        painter.setFont(number_font);
        painter.setPen(selected ? theme.theme() : theme.textTertiary());
        painter.drawText(key, Qt::AlignCenter, number);
    }
}

void NativeList::paintEvent(QPaintEvent*) {
    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].hidden) continue;
        const QRect rect = itemRect(i);
        if (rect.isEmpty() || rect.bottom() < 0 || rect.top() > viewport()->height()) continue;
        paintItem(painter, i, rect);
    }
}

void NativeList::resizeEvent(QResizeEvent* event) {
    QAbstractScrollArea::resizeEvent(event);
    updateScrollRange();
    viewport()->update();
}

void NativeList::mouseMoveEvent(QMouseEvent* event) {
    applyHover(rowAt(event->position().toPoint()));
}

void NativeList::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const int index = rowAt(event->position().toPoint());
        if (index >= 0) {
            if (selection_enabled_) setCurrentRow(index);
            emit itemClicked(index);
        }
    }
    QAbstractScrollArea::mousePressEvent(event);
}

void NativeList::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const int index = rowAt(event->position().toPoint());
        if (index >= 0) {
            if (selection_enabled_) setCurrentRow(index);
            emit itemDoubleClicked(index);
        }
    }
}

void NativeList::leaveEvent(QEvent* event) {
    applyHover(-1);
    QAbstractScrollArea::leaveEvent(event);
}

void NativeList::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Up:
            moveCurrent(-1);
            break;
        case Qt::Key_Down:
            moveCurrent(1);
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (current_ >= 0) emit itemDoubleClicked(current_);
            break;
        default:
            QAbstractScrollArea::keyPressEvent(event);
            break;
    }
}
