#include "message_dialog.h"

#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include "native_button_row.h"
#include "native_document.h"
#include "native_text_view.h"
#include "typography.h"
#include "screen_fit.h"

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

    auto* buttons = new NativeButtonRow(this);
    if (kind == Kind::Question) {
        auto* ok = buttons->addButton(QStringLiteral("确定"), NativeButtonRow::Role::Primary);
        auto* cancel = buttons->addButton(QStringLiteral("取消"));
        connect(ok, &QPushButton::clicked, this, &QDialog::accept);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    } else {
        auto* close = buttons->addButton(QStringLiteral("关闭"), NativeButtonRow::Role::Primary);
        connect(close, &QPushButton::clicked, this, &QDialog::accept);
    }
    layout->addWidget(buttons);

    const int rows = qMax(1, static_cast<int>(lines.size()));
    qimen::ui::fit_dialog_to_screen(
        this, QSize(480, qBound(180, 120 + rows * 26, 440)));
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
