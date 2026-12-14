#include "text_input_dialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTextCursor>
#include <QVBoxLayout>

TextInputDialog::TextInputDialog(QWidget* parent, const QString& title, const QString& label,
                                 const QString& text)
    : QDialog(parent) {
    setWindowTitle(title);
    setModal(true);
    resize(520, 360);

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

    auto* buttons = new QDialogButtonBox(this);
    buttons->addButton(QStringLiteral("确定"), QDialogButtonBox::AcceptRole);
    buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    edit_->setFocus();
}

std::optional<QString> TextInputDialog::getMultiLineText(QWidget* parent, const QString& title,
                                                         const QString& label,
                                                         const QString& text) {
    TextInputDialog dialog(parent, title, label, text);
    if (dialog.exec() != QDialog::Accepted) return std::nullopt;
    return dialog.edit_->toPlainText();
}
