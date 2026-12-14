#include "native_combo_box.h"

#include <QEnterEvent>
#include <QFocusEvent>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include "native_menu.h"
#include "theme.h"

NativeComboBox::NativeComboBox(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setFont(Theme::instance().uiFont(13));
    connect(&Theme::instance(), &Theme::changed, this, [this] {
        setFont(Theme::instance().uiFont(13));
        update();
    });
}

void NativeComboBox::addItem(const QString& text, const QVariant& data) {
    items_.append(text);
    data_.append(data);
    if (current_ < 0) current_ = 0;
    update();
}

void NativeComboBox::addItems(const QStringList& texts) {
    for (const QString& text : texts) addItem(text);
    update();
}

void NativeComboBox::clear() {
    items_.clear();
    data_.clear();
    current_ = -1;
    hover_ = false;
    update();
}

int NativeComboBox::count() const {
    return static_cast<int>(items_.size());
}

int NativeComboBox::currentIndex() const {
    return current_;
}

void NativeComboBox::setCurrentIndex(int index) {
    if (index < -1 || index >= items_.size()) return;
    if (current_ == index) return;
    current_ = index;
    update();
    emit currentIndexChanged(current_);
    emit currentTextChanged(currentText());
}

QString NativeComboBox::currentText() const {
    if (current_ < 0 || current_ >= items_.size()) return {};
    return items_[current_];
}

void NativeComboBox::setCurrentText(const QString& text) {
    const int index = findText(text);
    if (index >= 0) setCurrentIndex(index);
}

QVariant NativeComboBox::currentData() const {
    if (current_ < 0 || current_ >= data_.size()) return {};
    return data_[current_];
}

void NativeComboBox::setItemText(int index, const QString& text) {
    if (index < 0 || index >= items_.size()) return;
    items_[index] = text;
    update();
}

int NativeComboBox::findText(const QString& text) const {
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i] == text) return i;
    }
    return -1;
}

QSize NativeComboBox::sizeHint() const {
    const QFontMetricsF fm(font());
    int text_width = 0;
    for (const QString& item : items_) {
        text_width = qMax(text_width, qCeil(fm.horizontalAdvance(item)));
    }
    return {qMax(90, text_width + 40), qMax(30, qCeil(fm.height()) + 12)};
}

QSize NativeComboBox::minimumSizeHint() const {
    return {60, qMax(30, qCeil(QFontMetricsF(font()).height()) + 12)};
}

void NativeComboBox::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const auto& theme = Theme::instance();
    const bool enabled = isEnabled();
    QColor border = enabled ? (has_focus_ ? theme.theme() : theme.border()) : theme.border();
    if (!enabled) border.setAlphaF(0.5);
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(theme.surface());
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);

    const QRectF text_rect = QRectF(rect()).adjusted(10, 0, -26, 0);
    painter.setFont(font());
    painter.setPen(enabled ? theme.textPrimary() : theme.textTertiary());
    const QString elided = QFontMetricsF(font()).elidedText(currentText(), Qt::ElideRight,
                                                            qMax(0, int(text_rect.width())));
    painter.drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter, elided);

    const QPointF center(width() - 13.0, height() / 2.0);
    QPolygonF arrow;
    if (popup_) {
        arrow << QPointF(center.x() - 4, center.y() + 2)
              << QPointF(center.x() + 4, center.y() + 2)
              << QPointF(center.x(), center.y() - 3);
    } else {
        arrow << QPointF(center.x() - 4, center.y() - 2)
              << QPointF(center.x() + 4, center.y() - 2)
              << QPointF(center.x(), center.y() + 3);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(enabled ? theme.textSecondary() : theme.textTertiary());
    painter.drawPolygon(arrow);
}

void NativeComboBox::openPopup() {
    if (!isEnabled() || items_.isEmpty() || popup_) return;
    auto* menu = new NativeMenu(this);
    for (int i = 0; i < items_.size(); ++i) {
        menu->addItem(items_[i], [this, i] { setCurrentIndex(i); }, i == current_);
    }
    connect(menu, &QObject::destroyed, this, [this] {
        popup_ = nullptr;
        update();
    });
    popup_ = menu;
    menu->popupAt(mapToGlobal(QPoint(0, height())), width());
    update();
}

void NativeComboBox::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) setFocus(Qt::MouseFocusReason);
    QWidget::mousePressEvent(event);
}

void NativeComboBox::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) openPopup();
    QWidget::mouseReleaseEvent(event);
}

void NativeComboBox::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Up:
            if (current_ > 0) setCurrentIndex(current_ - 1);
            break;
        case Qt::Key_Down:
            if (current_ + 1 < items_.size()) setCurrentIndex(current_ + 1);
            break;
        case Qt::Key_Home:
            if (!items_.isEmpty()) setCurrentIndex(0);
            break;
        case Qt::Key_End:
            if (!items_.isEmpty()) setCurrentIndex(static_cast<int>(items_.size()) - 1);
            break;
        case Qt::Key_Space:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_F4:
            openPopup();
            break;
        default:
            QWidget::keyPressEvent(event);
            break;
    }
}

void NativeComboBox::enterEvent(QEnterEvent* event) {
    hover_ = true;
    update();
    QWidget::enterEvent(event);
}

void NativeComboBox::leaveEvent(QEvent* event) {
    hover_ = false;
    update();
    QWidget::leaveEvent(event);
}

void NativeComboBox::focusInEvent(QFocusEvent* event) {
    has_focus_ = true;
    update();
    QWidget::focusInEvent(event);
}

void NativeComboBox::focusOutEvent(QFocusEvent* event) {
    has_focus_ = false;
    update();
    QWidget::focusOutEvent(event);
}
