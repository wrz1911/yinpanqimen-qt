#include "label_role_filter.h"

#include "theme.h"

#include <QApplication>
#include <QEvent>
#include <QLabel>
#include <QPalette>

LabelRoleFilter::LabelRoleFilter(QObject* parent) : QObject(parent) {
    connect(&Theme::instance(), &Theme::changed, this, [] {
        for (QWidget* widget : QApplication::allWidgets()) {
            if (auto* label = qobject_cast<QLabel*>(widget)) apply(label);
        }
    });
}

void LabelRoleFilter::apply(QLabel* label) {
    if (!label) return;
    const QString role = label->property("role").toString();
    QColor color = Theme::instance().textPrimary();
    if (role == QStringLiteral("gold")) color = Theme::instance().gold();
    else if (role == QStringLiteral("accent")) color = Theme::instance().theme();
    else if (role == QStringLiteral("muted")) color = Theme::instance().textSecondary();
    else if (role == QStringLiteral("value")) color = Theme::instance().textPrimary();

    QPalette palette = label->palette();
    palette.setColor(QPalette::WindowText, color);
    palette.setColor(QPalette::Text, color);
    label->setPalette(palette);
}

bool LabelRoleFilter::eventFilter(QObject* object, QEvent* event) {
    if (auto* label = qobject_cast<QLabel*>(object)) {
        if (event->type() == QEvent::Polish || event->type() == QEvent::Show ||
            event->type() == QEvent::DynamicPropertyChange) {
            apply(label);
        }
    }
    return QObject::eventFilter(object, event);
}
