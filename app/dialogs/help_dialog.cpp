#include "help_dialog.h"

#include <QFile>
#include <QPushButton>
#include <QVBoxLayout>

#include "native_button_row.h"
#include "native_document.h"
#include "native_text_view.h"
#include "typography.h"
#include "theme.h"

HelpDialog::HelpDialog(const QString& title, const QString& resource, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(title);
    resize(920, 820);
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
        const QStringList lines =
            QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
        for (const QString& raw : lines) {
            const QString line = raw.trimmed();
            if (line.isEmpty()) continue;
            if (line.startsWith(QStringLiteral("# "))) {
                ui_text::add_heading(document, line.mid(2), 20, Theme::instance().gold());
            } else if (line.startsWith(QStringLiteral("## "))) {
                ui_text::add_heading(document, line.mid(3), 16);
            } else if (line.startsWith(QStringLiteral("· "))) {
                ui_text::add_bullet(document, line.mid(2));
            } else {
                ui_text::add_body(document, line, 14, 4);
            }
        }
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
}
