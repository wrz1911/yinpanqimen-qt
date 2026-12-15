#include "detail_documents.h"

#include <QStringList>

#include "theme/theme.h"
#include "theme/wuxing_lookup.h"

#include "qimen/constants/names.h"
#include "qimen/constants/wuxing.h"
#include "qimen/content/data.h"
#include "qimen/utf8.h"

UiDocument build_palace_detail(const qimen::ChartData& chart, int palace) {
    const auto& theme = Theme::instance();
    UiDocument document;
    if (palace < 1 || palace > 9 || palace == 5) {
        UiBlock block;
        UiRun run;
        run.text = chart.pan_type == qimen::PanType::Xin
                       ? QStringLiteral("左键点击宫位打开单宫编辑器，点「以此宫推算全盘」可推算全盘；"
                                        "右键点击宫位显示/收起先后天三宫。")
                       : QStringLiteral("左键点击宫位查看详情；右键点击宫位打开完整详解。");
        run.color = theme.textTertiary();
        run.font_px = 13;
        block.runs.append(run);
        document.blocks.append(block);
        return document;
    }

    const auto& p = chart[palace];
    const QColor gold = theme.gold();
    const auto add_run = [](UiBlock& block, const QString& text, const QColor& color,
                            int px = 0, bool bold = false, const QString& link = {}) {
        UiRun run;
        run.text = text;
        run.color = color;
        run.font_px = px;
        run.bold = bold;
        run.link = link;
        block.runs.append(run);
    };
    const auto add_wuxing = [&](UiBlock& block, const std::string& value) {
        for (std::size_t k = 0; k < qimen::utf8::count(value); ++k) {
            const auto cp = qimen::utf8::at(value, k);
            const auto one = qimen::utf8::at_str(value, k);
            const auto wx = app::wuxing_lookup::of(cp);
            UiRun run;
            run.text = QString::fromUtf8(one.data(), static_cast<int>(one.size()));
            run.color = wx == qimen::WuXing::None ? theme.textPrimary() : theme.wuxing(wx);
            run.font_px = 15;
            block.runs.append(run);
        }
    };

    {
        UiBlock head;
        head.spacing_after = 4;
        add_run(head, QString::fromStdString(p.display_name()), gold, 20, true,
                QStringLiteral("term:gong:%1").arg(palace));
        add_run(head, QStringLiteral("宫"), theme.textPrimary(), 20, true);
        document.blocks.append(head);
    }
    {
        UiBlock sub;
        sub.spacing_after = 12;
        add_run(sub,
                QString::fromUtf8(p.trigram().data(), static_cast<int>(p.trigram().size())) +
                    QStringLiteral("卦 · ") +
                    QString::fromUtf8(p.element().data(), static_cast<int>(p.element().size())),
                theme.textSecondary(), 12);
        document.blocks.append(sub);
    }

    const auto row_plain = [&](const QString& name, const QString& value) {
        UiBlock block;
        block.spacing_after = 4;
        add_run(block, name, gold, 13);
        add_run(block, QStringLiteral("　"), theme.textPrimary());
        add_run(block, value, theme.textPrimary(), 13);
        document.blocks.append(block);
    };
    const auto row_wuxing = [&](const QString& name, const std::string& value) {
        UiBlock block;
        block.spacing_after = 4;
        add_run(block, name, gold, 13);
        add_run(block, QStringLiteral("　"), theme.textPrimary());
        add_wuxing(block, value);
        document.blocks.append(block);
    };

    if (p.deity) {
        const auto full = qimen::names::deity_full_name(*p.deity);
        row_plain(QStringLiteral("八神"),
                  QString::fromUtf8(full.data(), static_cast<int>(full.size())));
    }
    if (p.star) {
        const auto full = qimen::names::star_full_name(*p.star);
        row_plain(QStringLiteral("九星"),
                  QString::fromUtf8(full.data(), static_cast<int>(full.size())));
    }
    if (p.gate) {
        const auto full = qimen::names::gate_full_name(*p.gate);
        row_plain(QStringLiteral("八门"),
                  QString::fromUtf8(full.data(), static_cast<int>(full.size())));
    }
    if (p.heaven_stem) row_wuxing(QStringLiteral("天盘"), *p.heaven_stem);
    if (p.earth_stem) row_wuxing(QStringLiteral("地盘"), *p.earth_stem);
    if (p.hidden_stem) row_wuxing(QStringLiteral("暗干"), *p.hidden_stem);

    QStringList marks;
    if (p.heaven_state != qimen::SiHai::None) {
        marks << QStringLiteral("天盘") +
                     QString::fromUtf8(qimen::wuxing::si_hai_display_name(p.heaven_state).data());
    }
    if (p.earth_state != qimen::SiHai::None) {
        marks << QStringLiteral("地盘") +
                     QString::fromUtf8(qimen::wuxing::si_hai_display_name(p.earth_state).data());
    }
    if (p.is_gate_po()) marks << QStringLiteral("门迫");
    if (p.is_kong) marks << QStringLiteral("空亡");
    if (p.is_ma) marks << QStringLiteral("驿马");
    row_plain(QStringLiteral("四害"), marks.isEmpty() ? QStringLiteral("—")
                                                      : marks.join(QStringLiteral("、")));

    if (p.heaven_stem && p.earth_stem) {
        const QString tian = QString::fromStdString(qimen::utf8::first(*p.heaven_stem));
        const QString di = QString::fromStdString(qimen::utf8::first(*p.earth_stem));
        const QString key = tian + di;
        if (qimen::content::ge_ju81().find(key.toStdString()) !=
            qimen::content::ge_ju81().end()) {
            UiBlock block;
            block.spacing_after = 4;
            add_run(block, QStringLiteral("格局"), gold, 13);
            add_run(block, QStringLiteral("　"), theme.textPrimary());
            add_run(block, key, theme.theme(), 13, false,
                    QStringLiteral("term:geju:%1").arg(key));
            document.blocks.append(block);
        }
    }

    UiBlock footer;
    footer.spacing_before = 12;
    add_run(footer,
            chart.pan_type == qimen::PanType::Xin
                ? QStringLiteral("左键点击宫位打开单宫编辑器；"
                                 "右键点击宫位显示/收起先后天三宫。")
                : QStringLiteral("右键点击宫位打开完整详解（宫/八神/九星/八门/干支/格局六页签）。"),
            theme.textTertiary(), 12);
    document.blocks.append(footer);
    return document;
}


UiDocument build_legend_document() {
    UiDocument document;
    const auto& theme = Theme::instance();

    UiBlock line1;
    auto add = [&](UiBlock& block, const QString& text, const QColor& color) {
        UiRun run;
        run.text = text;
        run.color = color;
        block.runs.append(run);
    };
    add(line1, QStringLiteral("击刑"), theme.sihai(qimen::SiHai::Xing));
    add(line1, QStringLiteral("　"), theme.textPrimary());
    add(line1, QStringLiteral("入墓"), theme.sihai(qimen::SiHai::Mu));
    add(line1, QStringLiteral("　"), theme.textPrimary());
    add(line1, QStringLiteral("刑+墓"), theme.sihai(qimen::SiHai::XingMu));
    line1.spacing_after = 4;
    document.blocks.append(line1);

    UiBlock line2;
    add(line2, QStringLiteral("门迫"), theme.sihai(qimen::SiHai::Po));
    add(line2, QStringLiteral("　"), theme.textPrimary());
    add(line2, QStringLiteral("空亡"), theme.sihai(qimen::SiHai::Kong));
    add(line2, QStringLiteral("　"), theme.textPrimary());
    add(line2, QStringLiteral("驿马"), theme.sihai(qimen::SiHai::Ma));
    line2.spacing_after = 10;
    document.blocks.append(line2);

    UiBlock note;
    add(note, QStringLiteral("盘面以四害着色；人八神固定水色、地八神固定土色、"
                             "玄女与四维字固定金色。五行色只用于上方信息条与四柱。"),
        theme.textTertiary());
    document.blocks.append(note);
    return document;
}
