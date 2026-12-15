#include "text_input_dialog.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QVBoxLayout>

#include "native_button_row.h"
#include "screen_fit.h"

TextInputDialog::TextInputDialog(QWidget* parent, const QString& title, const QString& label,
                                 const QString& text)
    : QDialog(parent) {
    setWindowTitle(title);
    setModal(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 14);
    layout->setSpacing(10);

    auto* caption = new QLabel(label, this);
    caption->setProperty("role", "muted");
    layout->addWidget(caption);

    edit_ = new QPlainTextEdit(this);
    edit_->setAccessibleName(label);
    edit_->setPlainText(text);
    edit_->moveCursor(QTextCursor::End);
    layout->addWidget(edit_, 1);

    auto* buttons = new NativeButtonRow(this);
    auto* ok = buttons->addButton(QStringLiteral("确定"), NativeButtonRow::Role::Primary);
    auto* cancel = buttons->addButton(QStringLiteral("取消"));
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(buttons);

    edit_->setFocus();
    qimen::ui::fit_dialog_to_screen(this, QSize(520, 360));
}

std::optional<QString> TextInputDialog::getMultiLineText(QWidget* parent, const QString& title,
                                                         const QString& label,
                                                         const QString& text) {
    TextInputDialog dialog(parent, title, label, text);
    if (dialog.exec() != QDialog::Accepted) return std::nullopt;
    return dialog.edit_->toPlainText();
}
