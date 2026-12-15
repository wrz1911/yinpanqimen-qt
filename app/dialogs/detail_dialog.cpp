#include "detail_dialog.h"

#include <QPushButton>
#include <QVBoxLayout>

#include <array>
#include <string>

#include "qimen/constants/names.h"
#include "qimen/content/data.h"
#include "qimen/content/detail_formatter.h"
#include "qimen/utf8.h"

#include "native_document.h"
#include "native_button_row.h"
#include "native_tab_view.h"
#include "native_text_view.h"
#include "typography.h"
#include "theme.h"
#include "screen_fit.h"

namespace {

QString sanitize(const std::string& text) {
    QString s = QString::fromStdString(text);
    // 内容表来自上游，含少量全角标点/装饰符；某些系统字体在这些码点上
    // 会画成「菱形问号」的缺字框。详情窗口统一换成可稳定显示的安全字符。
    s.remove(QChar(0xFEFF));
    s.replace(QChar(0xFF1A), QLatin1Char(':'));
    s.replace(QChar(0xFF0B), QLatin1Char('+'));
    s.replace(QChar(0x2500), QLatin1Char('-'));
    s.replace(QChar(0x25CF), QChar(0x00B7));
    s.replace(QChar(0xFFFD), QLatin1Char('?'));
    return s;
}

void append_content(UiDocument& document, const std::string& text) {
    if (text.empty()) return;
    const auto blocks = qimen::content::format_detail(text);
    for (const auto& block : blocks) {
        UiBlock out;
        switch (block.kind) {
            case qimen::content::DetailBlockKind::Gap:
                out.spacing_after = 8;
                document.blocks.append(out);
                break;
            case qimen::content::DetailBlockKind::Numbered: {
                out.spacing_after = 8;
                UiRun head;
                head.text = sanitize(block.number) + QStringLiteral("、") + sanitize(block.title);
                head.bold = true;
                head.font_px = 14;
                out.runs.append(head);
                if (!block.description.empty()) {
                    UiRun body;
                    body.text = sanitize(block.description);
                    body.font_px = 14;
                    out.runs.append(body);
                }
                document.blocks.append(out);
                break;
            }
            case qimen::content::DetailBlockKind::Paragraph: {
                out.spacing_after = 8;
                out.indent = block.indent ? 24 : 0;
                for (const auto& span : block.spans) {
                    UiRun run;
                    run.text = sanitize(span.text);
                    run.bold = span.bold;
                    run.font_px = 14;
                    out.runs.append(run);
                }
                document.blocks.append(out);
                break;
            }
        }
    }
}


}  // namespace

DetailDialog::DetailDialog(const qimen::ChartData& chart, int palace, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("宫位完整详解"));

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(12, 12, 12, 12);
    outer->setSpacing(8);
    tabs_ = new NativeTabView(this);
    outer->addWidget(tabs_, 1);

    if (palace < 1 || palace > 9 || palace == 5) {
        auto* page = new NativeTextView(this);
        page->setContentMargin(20);
        UiDocument document;
        ui_text::add_note(document, QStringLiteral("请选择 1–9 宫（中宫不排主盘符号）。"));
        page->setDocument(document);
        tabs_->addTab(page, QStringLiteral("提示"));
    } else {
        const auto& p = chart[palace];
        auto gong = qimen::content::gong_full().find(std::to_string(palace));
        if (gong != qimen::content::gong_full().end()) {
            tabs_->addTab(makeSectionPage(QStringLiteral("%1宫 · %2")
                                              .arg(palace)
                                              .arg(QString::fromStdString(gong->second.name)),
                                          gong->second.text),
                          QStringLiteral("宫位"));
        }
        if (p.deity) {
            const std::string full(qimen::names::deity_full_name(*p.deity));
            const auto base = qimen::content::shen_full().find(full);
            const auto extra = qimen::content::wu_cheng_shen().find(full);
            std::string text = base == qimen::content::shen_full().end() ? std::string()
                                                                         : base->second;
            std::string extra_text = extra == qimen::content::wu_cheng_shen().end()
                                         ? std::string()
                                         : extra->second;
            tabs_->addTab(makeSectionPage(QStringLiteral("八神 · ") + QString::fromStdString(full),
                                          text, extra_text),
                          QStringLiteral("八神"));
        }
        if (p.star) {
            const std::string full(qimen::names::star_full_name(*p.star));
            const auto base = qimen::content::xing_full().find(full);
            const auto extra = qimen::content::wu_cheng_xing().find(full);
            std::string text = base == qimen::content::xing_full().end() ? std::string()
                                                                         : base->second;
            std::string extra_text = extra == qimen::content::wu_cheng_xing().end()
                                         ? std::string()
                                         : extra->second;
            tabs_->addTab(makeSectionPage(QStringLiteral("九星 · ") + QString::fromStdString(full),
                                          text, extra_text),
                          QStringLiteral("九星"));
        }
        if (p.gate) {
            const std::string full(qimen::names::gate_full_name(*p.gate));
            const auto base = qimen::content::men_full().find(full);
            const auto extra = qimen::content::wu_cheng_men().find(full);
            std::string text = base == qimen::content::men_full().end() ? std::string()
                                                                        : base->second;
            std::string extra_text = extra == qimen::content::wu_cheng_men().end()
                                         ? std::string()
                                         : extra->second;
            tabs_->addTab(makeSectionPage(QStringLiteral("八门 · ") + QString::fromStdString(full),
                                          text, extra_text),
                          QStringLiteral("八门"));
        }
        if (p.heaven_stem || p.earth_stem) {
            std::string text;
            const auto add = [&](const std::optional<std::string>& stem) {
                if (!stem || stem->empty()) return;
                const std::string first = qimen::utf8::first(*stem);
                const auto it = qimen::content::gan_full().find(first);
                if (it != qimen::content::gan_full().end()) {
                    if (!text.empty()) text += "\n\n";
                    text += it->second;
                }
            };
            add(p.heaven_stem);
            if (p.earth_stem && p.earth_stem != p.heaven_stem) add(p.earth_stem);
            tabs_->addTab(makeTextPage(QStringLiteral("干支"), text), QStringLiteral("干支"));
        }
        if (p.heaven_stem && p.earth_stem) {
            const std::string tian = qimen::utf8::first(*p.heaven_stem);
            const std::string di = qimen::utf8::first(*p.earth_stem);
            std::string text;
            const auto it = qimen::content::ge_ju81().find(tian + di);
            if (it != qimen::content::ge_ju81().end()) text = it->second;
            const auto ke = qimen::content::wu_cheng_gan_ke_ying().find(tian);
            if (ke != qimen::content::wu_cheng_gan_ke_ying().end()) {
                if (!text.empty()) text += "\n\n";
                text += ke->second;
            }
            tabs_->addTab(makeTextPage(QStringLiteral("格局"), text), QStringLiteral("格局"));
        }
    }

    auto* buttons = new NativeButtonRow(this);
    auto* close = buttons->addButton(QStringLiteral("关闭"));
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    outer->addWidget(buttons);
    qimen::ui::fit_dialog_to_screen(this, QSize(960, 800));
}

QWidget* DetailDialog::makeTextPage(const QString& title, const std::string& text) {
    auto* page = new NativeTextView(this);
    page->setAccessibleName(title);
    page->setContentMargin(20);
    UiDocument document;
    ui_text::add_title(document, title, 22);
    append_content(document, text);
    page->setDocument(document);
    return page;
}

QWidget* DetailDialog::makeSectionPage(const QString& title, const std::string& text,
                                       const std::string& extra) {
    auto* page = new NativeTextView(this);
    page->setAccessibleName(title);
    page->setContentMargin(20);
    UiDocument document;
    ui_text::add_title(document, title, 22);
    append_content(document, text);
    if (!extra.empty()) {
        ui_text::add_heading(document, QStringLiteral("武称"), 16);
        append_content(document, extra);
    }
    page->setDocument(document);
    return page;
}
