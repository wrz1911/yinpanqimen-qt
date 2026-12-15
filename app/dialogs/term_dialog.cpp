#include "term_dialog.h"

#include <QPushButton>
#include <QVBoxLayout>

#include <string>

#include "qimen/constants/names.h"
#include "qimen/content/data.h"
#include "qimen/content/detail_formatter.h"

#include "native_document.h"
#include "native_button_row.h"
#include "native_text_view.h"
#include "typography.h"
#include "theme.h"
#include "screen_fit.h"

namespace {

const qimen::content::TermTip* find_in(
    const qimen::content::ContentMap<qimen::content::TermTip>& table,
    std::string_view key) {
    const auto it = table.find(key);
    return it == table.end() ? nullptr : &it->second;
}

UiRun run(const QString& text, const QColor& color = {}, int px = 0, bool bold = false) {
    UiRun r;
    r.text = text;
    r.color = color;
    r.font_px = px;
    r.bold = bold;
    return r;
}

void append_paragraph(UiDocument& document, const QString& text, qreal before = 0,
                      qreal after = 6) {
    UiBlock block;
    block.spacing_before = before;
    block.spacing_after = after;
    if (!text.isEmpty()) block.runs.append(run(text, {}, 14));
    document.blocks.append(block);
}

UiDocument content_document(const std::string& text) {
    UiDocument document;
    if (text.empty()) return document;
    const auto blocks = qimen::content::format_detail(text);
    for (const auto& block : blocks) {
        switch (block.kind) {
            case qimen::content::DetailBlockKind::Gap:
                append_paragraph(document, {}, 0, 6);
                break;
            case qimen::content::DetailBlockKind::Numbered: {
                UiBlock item;
                item.spacing_after = 4;
                if (!block.number.empty() || !block.title.empty()) {
                    item.runs.append(run(
                        QString::fromStdString(block.number) + QStringLiteral("、") +
                            QString::fromStdString(block.title),
                        {}, 14, true));
                }
                if (!block.description.empty()) {
                    item.runs.append(run(QString::fromStdString(block.description), {}, 14));
                }
                document.blocks.append(item);
                break;
            }
            case qimen::content::DetailBlockKind::Paragraph:
                append_paragraph(document, QString::fromStdString(block.text()), 0, 4);
                break;
        }
    }
    return document;
}

UiDocument tip_document(const qimen::content::TermTip& tip) {
    UiDocument document;
    if (!tip.c.empty()) append_paragraph(document, QString::fromStdString(tip.c), 0, 6);
    if (!tip.q.empty()) {
        append_paragraph(document, QStringLiteral("口诀"), 4, 2);
        if (!document.blocks.isEmpty() && !document.blocks.last().runs.isEmpty()) {
            document.blocks.last().runs.first().color = Theme::instance().gold();
            document.blocks.last().runs.first().bold = true;
        }
        append_paragraph(document, QString::fromStdString(tip.q), 0, 6);
    }
    if (!tip.jx.empty()) {
        append_paragraph(document, QStringLiteral("吉凶：") + QString::fromStdString(tip.jx));
    }
    if (!tip.g.empty()) {
        append_paragraph(document, QStringLiteral("分组：") + QString::fromStdString(tip.g));
    }
    return document;
}

}  // namespace

TermTipDialog::TermTipDialog(const QString& name, QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("术语 · ") + name);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);
    auto* view = new NativeTextView(this);
    view->setAccessibleName(QStringLiteral("术语释义"));
    view->setContentMargin(20);
    layout->addWidget(view, 1);

    const std::string key = name.toStdString();
    const qimen::content::TermTip* tip = nullptr;
    QString resolved = name;
    UiDocument special_document;

    if (name.startsWith(QStringLiteral("gong:"))) {
        const std::string gong_key = name.mid(5).toStdString();
        const auto it = qimen::content::gong_full().find(gong_key);
        if (it != qimen::content::gong_full().end()) {
            resolved = QString::fromStdString(it->second.name);
            special_document = content_document(it->second.text);
        }
    } else if (name.startsWith(QStringLiteral("geju:"))) {
        const std::string geju_key = name.mid(5).toStdString();
        const auto it = qimen::content::ge_ju81().find(geju_key);
        if (it != qimen::content::ge_ju81().end()) {
            resolved = QStringLiteral("格局 · ") + QString::fromStdString(geju_key);
            special_document = content_document(it->second);
        }
    } else {
        tip = find_in(qimen::content::shi_shen_tips(), qimen::names::ten_god_full(name.toStdString()));
    }
    if (!tip && special_document.blocks.isEmpty()) {
        if (!tip) tip = find_in(qimen::content::zhang_sheng_tips(), key);
        if (!tip) tip = find_in(qimen::content::na_yin_tips(), key);
        if (!tip && !key.empty()) {
            const auto resolved_key = qimen::content::resolve_shen_sha_key(key);
            tip = find_in(qimen::content::shen_sha_tips(), std::string(resolved_key));
        }
    }
    if (tip) resolved = QString::fromStdString(qimen::names::ten_god_full(name.toStdString()));

    UiDocument document;
    ui_text::add_title(document, resolved, 22);
    ui_text::add_subtitle(document, QStringLiteral("术语释义"));

    if (!special_document.blocks.isEmpty()) {
        for (const auto& block : special_document.blocks) document.blocks.append(block);
    } else if (tip) {
        const UiDocument body = tip_document(*tip);
        for (const auto& block : body.blocks) document.blocks.append(block);
    } else {
        UiBlock note;
        note.runs.append(run(QStringLiteral("暂无这条术语的内置释义。"),
                             Theme::instance().textTertiary()));
        document.blocks.append(note);
    }

    view->setDocument(document);

    auto* buttons = new NativeButtonRow(this);
    auto* close = buttons->addButton(QStringLiteral("关闭"));
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(buttons);
    qimen::ui::fit_dialog_to_screen(this, QSize(620, 560));
}
