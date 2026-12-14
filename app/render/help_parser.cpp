#include "help_parser.h"

#include "theme.h"
#include "typography.h"

UiDocument help_text::parse(const QString& text) {
    UiDocument document;
    const QStringList lines = text.split(QLatin1Char('\n'));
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
    return document;
}
