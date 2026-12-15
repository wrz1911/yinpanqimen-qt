#include "help_dialog.h"

#include <QFile>
#include <QPushButton>
#include <QVBoxLayout>

#include "native_button_row.h"
#include "native_document.h"
#include "native_text_view.h"
#include "help_parser.h"
#include "theme.h"
#include "screen_fit.h"

HelpDialog::HelpDialog(const QString& title, const QString& resource, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(title);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);
    auto* view = new NativeTextView(this);
    view->setAccessibleName(title);
    view->setContentMargin(22);
    layout->addWidget(view, 1);

    QFile file(resource);
    UiDocument document;
    if (file.open(QIODevice::ReadOnly)) {
        document = help_text::parse(QString::fromUtf8(file.readAll()));
    } else {
        UiBlock block;
        UiRun run;
        run.text = QStringLiteral("帮助内容缺失：") + resource;
        run.color = Theme::instance().textTertiary();
        block.runs.append(run);
        document.blocks.append(block);
    }
    view->setDocument(document);

    auto* buttons = new NativeButtonRow(this);
    auto* close = buttons->addButton(QStringLiteral("关闭"));
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(buttons);
    qimen::ui::fit_dialog_to_screen(this, QSize(920, 820));
}
