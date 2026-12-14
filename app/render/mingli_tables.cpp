#include "mingli_tables.h"

#include "theme.h"

#include "qimen/analysis/mingli_view.h"
#include "qimen/constants/wuxing.h"
#include "qimen/utf8.h"

#include <QDate>

#include <algorithm>
#include <string>

namespace {

QString qs(const std::string& value) {
    return QString::fromStdString(value);
}

QColor wuxing_color(QChar ch) {
    const auto wx = qimen::wuxing::of(ch.unicode());
    return wx == qimen::WuXing::None ? Theme::instance().textPrimary()
                                     : Theme::instance().wuxingText(wx);
}

UiRun run(const QString& text, const QColor& color = {}, int px = 0, bool bold = false,
          const QString& link = {}) {
    UiRun r;
    r.text = text;
    r.color = color;
    r.font_px = px;
    r.bold = bold;
    r.link = link;
    return r;
}

UiDocument doc(std::initializer_list<UiRun> runs) {
    UiDocument d;
    UiBlock block;
    for (const auto& r : runs) block.runs.append(r);
    d.blocks.append(block);
    return d;
}

UiDocument plain(const QString& text, const QColor& color = {}, int px = 0, bool bold = false,
                 const QString& link = {}) {
    return doc({run(text, color, px, bold, link)});
}

void append_wuxing(UiBlock& block, const std::string& text, int px = 0, bool bold = false) {
    for (std::size_t i = 0; i < qimen::utf8::count(text); ++i) {
        const auto one = qimen::utf8::at_str(text, i);
        const auto cp = qimen::utf8::at(text, i);
        UiRun r;
        r.text = QString::fromUtf8(one.data(), static_cast<int>(one.size()));
        r.color = wuxing_color(QChar(cp));
        r.font_px = px;
        r.bold = bold;
        block.runs.append(r);
    }
}

MingLiCell cell(UiDocument content, const QString& link = {}, bool selected = false) {
    MingLiCell c;
    c.content = std::move(content);
    c.link = link;
    c.selected = selected;
    return c;
}

MingLiCell label_cell(const QString& text, bool bold = false) {
    MingLiCell c;
    c.content = plain(text, Theme::instance().gold(), 11, bold);
    return c;
}

MingLiCell empty_cell() {
    return cell({});
}

QColor sha_color(const std::string& nature) {
    const bool dark = Theme::instance().isDark();
    if (nature == "吉") return QColor(dark ? "#66BB6A" : "#2E7D32");
    if (nature == "凶") return QColor(dark ? "#EF5350" : "#C62828");
    return Theme::instance().textTertiary();
}

UiDocument wuxing_document(const std::string& value, int px = 0, bool bold = false) {
    UiBlock block;
    append_wuxing(block, value, px, bold);
    UiDocument d;
    d.blocks.append(block);
    return d;
}


void add_row(MingLiTable& table, QVector<MingLiCell> cells) {
    while (cells.size() < table.columns) cells.append(empty_cell());
    table.rows.append(std::move(cells));
}

} // namespace

MingLiTableSet build_mingli_tables(const qimen::ChartData& chart, int ml_dayun, int ml_year,
                                   int ml_month, int ml_day) {
    MingLiTableSet set;
    if (!chart.ming_li) return set;
    const auto& m = *chart.ming_li;
    const auto& theme = Theme::instance();

    // ── 主表 ─────────────────────────────────────────────
    MingLiTable main;
    main.columns = 5;
    main.label_ratio = 0.16;
    main.font_px = 13;
    const auto add_main_row = [&](const QString& label,
                                  const std::array<UiDocument, 4>& values) {
        QVector<MingLiCell> row;
        row.append(label_cell(label));
        for (const auto& value : values) row.append(cell(value));
        add_row(main, row);
    };

    std::array<UiDocument, 4> values;
    for (int i = 0; i < 4; ++i) {
        values[static_cast<std::size_t>(i)] = plain(
            qs(m.ten_gods[static_cast<std::size_t>(i)]), theme.theme(), 0, false,
            QStringLiteral("term:") + qs(m.ten_gods[static_cast<std::size_t>(i)]));
    }
    add_main_row(QStringLiteral("十神"), values);

    const QString zao = m.gender == "女" ? QStringLiteral("坤造") : QStringLiteral("乾造");
    for (int i = 0; i < 4; ++i) {
        std::string gz;
        if (i < static_cast<int>(chart.pillars.size())) {
            gz = chart.pillars[static_cast<std::size_t>(i)];
        }
        values[static_cast<std::size_t>(i)] = wuxing_document(gz, 16, true);
    }
    add_main_row(zao, values);

    for (int i = 0; i < 4; ++i) {
        const QString raw = qs(m.hidden_stems[static_cast<std::size_t>(i)]);
        UiDocument d;
        UiBlock gans;
        UiBlock shen;
        for (const QString& pair : raw.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            const QStringList parts = pair.split(QChar(0x00B7));
            if (!parts.value(0).isEmpty()) {
                const auto gz = parts.value(0).toStdString();
                append_wuxing(gans, gz, 11);
            }
            if (!parts.value(1).isEmpty()) {
                shen.runs.append(run(parts.value(1).left(1), theme.textTertiary(), 10));
            }
        }
        if (!gans.runs.isEmpty()) d.blocks.append(gans);
        if (!shen.runs.isEmpty()) d.blocks.append(shen);
        values[static_cast<std::size_t>(i)] = d;
    }
    add_main_row(QStringLiteral("藏干"), values);

    for (int i = 0; i < 4; ++i) {
        const QString value = qs(m.na_yin[static_cast<std::size_t>(i)]);
        values[static_cast<std::size_t>(i)] =
            plain(value, theme.theme(), 0, false, QStringLiteral("term:") + value);
    }
    add_main_row(QStringLiteral("纳音"), values);

    for (int i = 0; i < 4; ++i) {
        const QString value = qs(m.stage[static_cast<std::size_t>(i)]);
        values[static_cast<std::size_t>(i)] =
            plain(value, theme.theme(), 0, false, QStringLiteral("term:") + value);
    }
    add_main_row(QStringLiteral("地势"), values);

    for (int i = 0; i < 4; ++i) {
        values[static_cast<std::size_t>(i)] =
            plain(qs(m.self_sit[static_cast<std::size_t>(i)]));
    }
    add_main_row(QStringLiteral("自坐"), values);

    for (int i = 0; i < 4; ++i) {
        values[static_cast<std::size_t>(i)] = plain(qs(m.kong[static_cast<std::size_t>(i)]));
    }
    add_main_row(QStringLiteral("空亡"), values);

    for (int i = 0; i < 4; ++i) {
        UiDocument d;
        const auto& names = m.pillar_shen_sha[static_cast<std::size_t>(i)];
        for (const auto& [name, nature] : names) {
            UiBlock block;
            block.runs.append(run(qs(name), sha_color(nature), 0, false,
                                  QStringLiteral("term:") + qs(name)));
            d.blocks.append(block);
        }
        values[static_cast<std::size_t>(i)] = d;
    }
    add_main_row(QStringLiteral("神煞"), values);

    {
        QVector<MingLiCell> row;
        for (const QString& label : {QStringLiteral("胎元"), QStringLiteral("命宫"),
                                     QStringLiteral("身宫"), QStringLiteral("旺相休囚死"),
                                     QStringLiteral("司令")}) {
            row.append(label_cell(label));
        }
        add_row(main, row);
    }
    {
        QVector<MingLiCell> row;
        const auto two_line = [&](const std::string& a, const std::string& b) {
            UiDocument d;
            UiBlock first;
            append_wuxing(first, a, 12);
            d.blocks.append(first);
            if (!b.empty()) {
                UiBlock second;
                second.runs.append(run(qs(b), theme.textTertiary(), 11));
                d.blocks.append(second);
            }
            return d;
        };
        row.append(cell(two_line(m.tai_yuan, m.tai_yuan_na_yin)));
        row.append(cell(two_line(m.ming_gong, m.ming_gong_na_yin)));
        row.append(cell(two_line(m.shen_gong, m.shen_gong_na_yin)));
        UiDocument wang;
        UiBlock wang_block;
        append_wuxing(wang_block, m.wang_xiang, 12);
        wang.blocks.append(wang_block);
        row.append(cell(wang));
        row.append(cell(wuxing_document(m.si_ling, 12)));
        add_row(main, row);
    }
    set.tables.append(main);

    const auto view = qimen::analysis::build_mingli_view(
        chart, ml_dayun, ml_year, ml_month, ml_day, QDate::currentDate().year());
    const int visual_yun = view.dayun.visual_yun;
    const bool is_small = visual_yun == 0;
    const int small_years = view.dayun.small_years;
    const int selected_year = view.dayun.selected_year;
    const auto& years = view.dayun.years;

    if (!view.dayun.dayuns.empty() || !years.empty()) {
        MingLiTable yun;
        yun.columns = 11;
        yun.label_ratio = 0.10;
        yun.font_px = 8;
        yun.pad_x = 1;
        yun.pad_y = 2;
        yun.caption = QStringLiteral("大运 · 流年");

        QVector<MingLiCell> header;
        header.append(label_cell(QStringLiteral("大运")));
        header.append(cell(plain(QStringLiteral("小运"), is_small ? theme.theme() : theme.gold(),
                                 0, is_small, QStringLiteral("dy:0")),
                           QStringLiteral("dy:0"), is_small));
        for (int i = 0; i < 9; ++i) {
            if (i < static_cast<int>(view.dayun.dayuns.size())) {
                const auto& dy = view.dayun.dayuns[static_cast<std::size_t>(i)];
                const bool on = (i + 1) == visual_yun;
                header.append(cell(plain(QString::number(dy.start_year),
                                         on ? theme.textPrimary() : theme.gold(), 0, on,
                                         QStringLiteral("dy:%1").arg(i + 1)),
                                   QStringLiteral("dy:%1").arg(i + 1), on));
            } else {
                header.append(empty_cell());
            }
        }
        add_row(yun, header);

        QVector<MingLiCell> ages;
        ages.append(label_cell(QStringLiteral("年龄")));
        const int first_age = std::max(1, small_years);
        ages.append(cell(plain(QStringLiteral("1~%1岁").arg(first_age), theme.textTertiary(), 0,
                               false, QStringLiteral("dy:0")),
                         QStringLiteral("dy:0"), is_small));
        for (int i = 0; i < 9; ++i) ages.append(empty_cell());
        add_row(yun, ages);

        QVector<MingLiCell> gz_row;
        gz_row.append(label_cell(QStringLiteral("干支")));
        gz_row.append(empty_cell());
        for (int i = 0; i < 9; ++i) {
            if (i < static_cast<int>(view.dayun.dayuns.size())) {
                const auto& dy = view.dayun.dayuns[static_cast<std::size_t>(i)];
                UiDocument d;
                UiBlock block;
                append_wuxing(block, dy.gan_zhi, 10);
                d.blocks.append(block);
                UiBlock god;
                god.runs.append(run(qs(dy.ten_god), theme.textTertiary(), 8, false,
                                    QStringLiteral("term:") + qs(dy.ten_god)));
                d.blocks.append(god);
                const bool on = (i + 1) == visual_yun;
                gz_row.append(cell(d, {}, on));
            } else {
                gz_row.append(empty_cell());
            }
        }
        add_row(yun, gz_row);

        QVector<MingLiCell> year_row;
        year_row.append(label_cell(QStringLiteral("流年")));
        for (int i = 0; i < 10; ++i) {
            if (i < static_cast<int>(years.size())) {
                const auto& ln = years[static_cast<int>(i)];
                const bool on = ln.year == selected_year;
                year_row.append(cell(plain(QString::number(ln.year),
                                           on ? theme.textPrimary() : theme.gold(), 0, on,
                                           QStringLiteral("ln:%1").arg(ln.year)),
                                     QStringLiteral("ln:%1").arg(ln.year), on));
            } else {
                year_row.append(empty_cell());
            }
        }
        add_row(yun, year_row);

        QVector<MingLiCell> age_row;
        age_row.append(label_cell(QStringLiteral("年龄")));
        for (int i = 0; i < 10; ++i) {
            if (i < static_cast<int>(years.size())) {
                const auto& ln = years[static_cast<int>(i)];
                const int age = ln.age;
                const bool on = ln.year == selected_year;
                age_row.append(cell(plain(QStringLiteral("%1岁").arg(age),
                                          on ? theme.textPrimary() : theme.textTertiary(), 0, on),
                                    {}, on));
            } else {
                age_row.append(empty_cell());
            }
        }
        add_row(yun, age_row);

        QVector<MingLiCell> ln_gz;
        ln_gz.append(label_cell(QStringLiteral("干支")));
        for (int i = 0; i < 10; ++i) {
            if (i < static_cast<int>(years.size())) {
                const auto& ln = years[static_cast<int>(i)];
                const bool on = ln.year == selected_year;
                ln_gz.append(cell(wuxing_document(ln.gan_zhi, 9), {}, on));
            } else {
                ln_gz.append(empty_cell());
            }
        }
        add_row(yun, ln_gz);

        QVector<MingLiCell> ln_sha;
        ln_sha.append(label_cell(QStringLiteral("神煞")));
        for (int i = 0; i < 10; ++i) {
            if (i < static_cast<int>(years.size())) {
                const auto& ln = years[static_cast<int>(i)];
                UiDocument d;
                if (!is_small) {
                    for (const auto& [name, nature] : ln.shen_sha) {
                        UiBlock block;
                        block.runs.append(run(qs(name), sha_color(nature), 8, false,
                                              QStringLiteral("term:") + qs(name)));
                        d.blocks.append(block);
                    }
                }
                const bool on = ln.year == selected_year;
                ln_sha.append(cell(d, {}, on));
            } else {
                ln_sha.append(empty_cell());
            }
        }
        add_row(yun, ln_sha);
        set.tables.append(yun);
    }

    if (!view.qi_yun_note.empty()) set.notes.append(qs(view.qi_yun_note));

    // ── 流月 ─────────────────────────────────────────────
    if (view.month) {
        const auto& month_view = *view.month;
        MingLiTable month;
        month.columns = 13;
        month.label_ratio = 0.08;
        month.font_px = 7;
        month.pad_x = 1;
        month.pad_y = 2;
        month.caption = QStringLiteral("流月 %1").arg(month_view.show_year);

        QVector<MingLiCell> m1;
        m1.append(label_cell(QStringLiteral("流月")));
        for (int i = 0; i < 12; ++i) {
            if (i < static_cast<int>(month_view.months.size())) {
                const auto& y = month_view.months[static_cast<std::size_t>(i)];
                const bool on = ml_month > 0 && y.solar_m == ml_month;
                m1.append(cell(wuxing_document(y.gz, 9),
                               QStringLiteral("yue:%1").arg(y.solar_m), on));
            } else {
                m1.append(empty_cell());
            }
        }
        add_row(month, m1);

        QVector<MingLiCell> m2;
        m2.append(label_cell(QStringLiteral("节气")));
        for (int i = 0; i < 12; ++i) {
            if (i < static_cast<int>(month_view.months.size())) {
                const auto& y = month_view.months[static_cast<std::size_t>(i)];
                const bool on = ml_month > 0 && y.solar_m == ml_month;
                UiDocument d;
                UiBlock block;
                block.runs.append(run(qs(y.jie), on ? theme.textPrimary()
                                                    : theme.textTertiary(), 0, on));
                d.blocks.append(block);
                UiBlock date;
                date.runs.append(run(QStringLiteral("%1/%2").arg(y.jie_m).arg(y.jie_d),
                                     theme.textTertiary(), 0));
                d.blocks.append(date);
                m2.append(cell(d, {}, on));
            } else {
                m2.append(empty_cell());
            }
        }
        add_row(month, m2);
        set.tables.append(month);
    }

    // ── 流日 / 流时 ───────────────────────────────────────
    if (view.day) {
        MingLiTable day;
        day.columns = 10;
        day.label_ratio = 0.0;
        day.font_px = 7;
        day.pad_x = 1;
        day.pad_y = 2;
        day.caption = QStringLiteral("流日");
        QVector<MingLiCell> row;
        for (const auto& d : view.day->days) {
            const bool on = ml_day > 0 && d.d == ml_day;
            UiDocument content;
            UiBlock first;
            first.runs.append(run(QString::number(d.d),
                                  on ? theme.textPrimary() : theme.gold(), 0, on,
                                  QStringLiteral("ri:%1-%2-%3").arg(d.y).arg(d.m).arg(d.d)));
            content.blocks.append(first);
            UiBlock second;
            second.runs.append(run(qs(d.gz), theme.textTertiary(), 0));
            content.blocks.append(second);
            row.append(cell(content, QStringLiteral("ri:%1-%2-%3").arg(d.y).arg(d.m).arg(d.d), on));
            if (row.size() == 10) {
                add_row(day, row);
                row.clear();
            }
        }
        if (!row.isEmpty()) {
            while (row.size() < 10) row.append(empty_cell());
            add_row(day, row);
        }
        set.tables.append(day);
    }
    if (view.hour) {
        MingLiTable hour;
        hour.columns = 12;
        hour.label_ratio = 0.0;
        hour.font_px = 7;
        hour.pad_x = 1;
        hour.pad_y = 2;
        hour.caption = QStringLiteral("流时");
        QVector<MingLiCell> row;
        for (const auto& h : view.hour->hours) {
            UiDocument content;
            UiBlock first;
            first.runs.append(run(QString::number(h.hour), theme.gold(), 0));
            content.blocks.append(first);
            UiBlock second;
            second.runs.append(run(qs(h.gz), theme.textTertiary(), 0));
            content.blocks.append(second);
            row.append(cell(content));
            if (row.size() == 12) {
                add_row(hour, row);
                row.clear();
            }
        }
        if (!row.isEmpty()) {
            while (row.size() < 12) row.append(empty_cell());
            add_row(hour, row);
        }
        set.tables.append(hour);
    }
    return set;
}
