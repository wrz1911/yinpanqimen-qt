#include "tool_button.h"

#include "theme.h"

#include <QEnterEvent>
#include <QPropertyAnimation>
#include <QFontMetricsF>
#include <QPainter>
#include <QtMath>

ToolButton::ToolButton(const QString& text, QWidget* parent) : QAbstractButton(parent) {
    setText(text);
    setCursor(Qt::PointingHandCursor);
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
    connect(this, &QAbstractButton::toggled, this, [this] { updatePhase(); });
    connect(this, &QAbstractButton::pressed, this, [this] { updatePhase(); });
    connect(this, &QAbstractButton::released, this, [this] { updatePhase(); });
}

void ToolButton::setAccent(const QColor& color) {
    accent_ = color;
    update();
}

void ToolButton::setPhase(qreal value) {
    phase_ = qBound(0.0, value, 1.0);
    update();
}

void ToolButton::updatePhase() {
    const qreal target = (hover_ || isChecked() || isDown()) ? 1.0 : 0.0;
    if (qFuzzyCompare(phase_, target)) return;
    auto* anim = new QPropertyAnimation(this, "phase", this);
    anim->setDuration(120);
    anim->setStartValue(phase_);
    anim->setEndValue(target);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

QSize ToolButton::sizeHint() const {
    const QFontMetricsF metrics(font());
    return {qCeil(metrics.horizontalAdvance(text())) + 28, 30};
}

void ToolButton::enterEvent(QEnterEvent* event) {
    hover_ = true;
    updatePhase();
    QAbstractButton::enterEvent(event);
}

void ToolButton::leaveEvent(QEvent* event) {
    hover_ = false;
    updatePhase();
    QAbstractButton::leaveEvent(event);
}

void ToolButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const auto& theme = Theme::instance();
    const QRectF body = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = body.height() / 2.0;

    const auto blend = [](const QColor& a, const QColor& b, qreal t) {
        QColor out;
        out.setRedF(a.redF() * (1.0 - t) + b.redF() * t);
        out.setGreenF(a.greenF() * (1.0 - t) + b.greenF() * t);
        out.setBlueF(a.blueF() * (1.0 - t) + b.blueF() * t);
        out.setAlphaF(a.alphaF() * (1.0 - t) + b.alphaF() * t);
        return out;
    };

    QColor base_border = theme.border();
    base_border.setAlphaF(0.85);
    const QColor base_fill = Qt::transparent;
    const QColor base_fg = theme.textPrimary();

    QColor target_fill = Qt::transparent;
    QColor target_border = base_border;
    QColor target_fg = base_fg;
    if (isChecked()) {
        const QColor accent = accent_.isValid() ? accent_ : theme.theme();
        target_fill = accent;
        target_fill.setAlphaF(isDown() ? 0.22 : 0.14);
        target_border = accent;
        target_fg = accent;
    } else if (isDown()) {
        target_fill = theme.surfaceSubtle();
        target_border = theme.theme();
    } else if (hover_) {
        target_fill = theme.surfaceSubtle();
        target_border = theme.border();
    }

    const qreal t = phase_;
    painter.setPen(QPen(blend(base_border, target_border, t), 1.0));
    painter.setBrush(blend(base_fill, target_fill, t));
    painter.drawRoundedRect(body, radius, radius);

    painter.setPen(blend(base_fg, target_fg, t));
    painter.setFont(font());
    painter.drawText(rect(), Qt::AlignCenter, text());
}
