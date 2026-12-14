#include "native_button_row.h"

#include <QHBoxLayout>
#include <QPushButton>

NativeButtonRow::NativeButtonRow(QWidget* parent) : QWidget(parent) {
    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(8);
    layout_->addStretch(1);
}

QPushButton* NativeButtonRow::addButton(const QString& text, Role role) {
    auto* button = new QPushButton(text, this);
    button->setAccessibleName(text);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumWidth(78);
    if (role == Role::Primary) button->setProperty("role", "primary");
    layout_->addWidget(button);
    return button;
}
