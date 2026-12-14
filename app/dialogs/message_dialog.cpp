#include "message_dialog.h"

#include <QDialogButtonBox>
#include <QStringList>
#include <QVBoxLayout>

#include "native_document.h"
#include "native_text_view.h"
#include "typography.h"

MessageDialog::MessageDialog(QWidget* parent, const QString& title, const QString& text, Kind kind)
    : QDialog(parent) {
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 14);
    layout->setSpacing(10);

    auto* view = new NativeTextView(this);
    view->setAccessibleName(title);
    view->setContentMargin(8);
    UiDocument document;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString& line : lines) {
        ui_text::add_body(document, line, 14, 6);
    }
    view->setDocument(document);
    layout->addWidget(view, 1);

    auto* buttons = new QDialogButtonBox(this);
    if (kind == Kind::Question) {
        buttons->addButton(QStringLiteral("确定"), QDialogButtonBox::AcceptRole);
        buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    } else {
        buttons->addButton(QStringLiteral("关闭"), QDialogButtonBox::AcceptRole);
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    const int rows = qMax(1, static_cast<int>(lines.size()));
    resize(480, qBound(180, 120 + rows * 26, 440));
}

void MessageDialog::about(QWidget* parent, const QString& title, const QString& text) {
    MessageDialog dialog(parent, title, text, Kind::Info);
    dialog.exec();
}

void MessageDialog::warning(QWidget* parent, const QString& title, const QString& text) {
    MessageDialog dialog(parent, title, text, Kind::Info);
    dialog.exec();
}

bool MessageDialog::question(QWidget* parent, const QString& title, const QString& text) {
    MessageDialog dialog(parent, title, text, Kind::Question);
    return dialog.exec() == QDialog::Accepted;
}
