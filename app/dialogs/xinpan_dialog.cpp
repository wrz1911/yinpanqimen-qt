#include "xinpan_dialog.h"

#include <QFontMetrics>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "qimen/constants/names.h"
#include "native_button_row.h"
#include "theme.h"
#include "screen_fit.h"

namespace {

const QStringList kDeities = {QStringLiteral("符"), QStringLiteral("蛇"), QStringLiteral("阴"),
                              QStringLiteral("六"), QStringLiteral("白"), QStringLiteral("玄"),
                              QStringLiteral("地"), QStringLiteral("天")};
const QStringList kStems = {QStringLiteral("戊"), QStringLiteral("己"), QStringLiteral("庚"),
                            QStringLiteral("辛"), QStringLiteral("壬"), QStringLiteral("癸"),
                            QStringLiteral("丁"), QStringLiteral("丙"), QStringLiteral("乙")};
const QStringList kStars = {QStringLiteral("蓬"), QStringLiteral("任"), QStringLiteral("冲"),
                            QStringLiteral("辅"), QStringLiteral("英"), QStringLiteral("芮"),
                            QStringLiteral("柱"), QStringLiteral("心")};
const QStringList kGates = {QStringLiteral("休"), QStringLiteral("生"), QStringLiteral("伤"),
                            QStringLiteral("杜"), QStringLiteral("景"), QStringLiteral("死"),
                            QStringLiteral("惊"), QStringLiteral("开")};

QString qs(const std::string& s) {
    return QString::fromUtf8(s.data(), static_cast<int>(s.size()));
}

}  // namespace

XinPanDialog::XinPanDialog(const qimen::ChartData& chart, int palace, QWidget* parent)
    : QDialog(parent), palace_(palace >= 1 && palace <= 9 ? palace : 1),
      is_yin_(chart.yin_yang != "阳") {
    for (const auto& p : chart.pillars) si_zhu_.push_back(p);
    setWindowTitle(QStringLiteral("布置宫位符号"));
    buildUi(chart);
}

void XinPanDialog::buildUi(const qimen::ChartData& chart) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(18, 14, 18, 12);
    outer->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("布置宫位符号"), this);
    title->setFont(Theme::instance().uiFont(20, QFont::DemiBold));
    outer->addWidget(title);

    const auto& p = chart[palace_];
    const QString trigram = QString::fromStdString(
        std::string(qimen::names::palace_trigram(palace_)));
    const QString element = QString::fromStdString(
        std::string(qimen::names::palace_element(palace_)));
    auto* palace_label = new QLabel(QStringLiteral("%1宫  %2卦 · %3")
                                        .arg(palace_)
                                        .arg(trigram, element),
                                    this);
    palace_label->setProperty("role", "muted");
    palace_label->setFont(Theme::instance().uiFont(13));
    outer->addWidget(palace_label);

    // 空宫不预选任何符号；已有符号的宫位仍回显当前值。
    deity_ = p.deity.value_or(std::string());
    heaven_ = p.heaven_stem.value_or(std::string());
    earth_ = p.earth_stem.value_or(std::string());
    star_ = p.star.value_or(std::string());
    gate_ = p.gate.value_or(std::string());

    auto add_row = [&](const QString& label, const QStringList& values, std::string* value) {
        ChipRow row;
        row.label = label;
        row.values = values;
        row.value = value;

        auto* line = new QHBoxLayout;
        line->setSpacing(8);
        auto* caption = new QLabel(label, this);
        caption->setFixedWidth(58);
        caption->setProperty("role", "muted");
        caption->setFont(Theme::instance().uiFont(12));
        line->addWidget(caption);

        for (const QString& text : values) {
            auto* chip = new QPushButton(text, this);
            chip->setFixedHeight(32);
            chip->setMinimumWidth(44);
            chip->setAccessibleName(label + QStringLiteral(" · ") + text);
            chip->setCursor(Qt::PointingHandCursor);
            const QString captured = text;
            connect(chip, &QPushButton::clicked, this, [this, value, captured, label] {
                *value = captured.toStdString();
                refreshChips();
                // 坤2 地盘干点「戊」后弹出 2/5 局选择，编辑器本身不关闭。
                if (palace_ == 2 && label == QStringLiteral("地盘干") && captured == QStringLiteral("戊")) {
                    showKun2JuSelect();
                }
            });
            row.buttons.push_back(chip);
            line->addWidget(chip);
        }
        line->addStretch(1);
        outer->addLayout(line);
        rows_.push_back(row);
    };

    add_row(QStringLiteral("八神"), kDeities, &deity_);
    add_row(QStringLiteral("天盘干"), kStems, &heaven_);
    add_row(QStringLiteral("地盘干"), kStems, &earth_);
    add_row(QStringLiteral("九星"), kStars, &star_);
    add_row(QStringLiteral("八门"), kGates, &gate_);

    auto* hint = new QLabel(
        QStringLiteral("「以此宫推算全盘」按本宫地盘干反推局数，再铺满八神/九星/八门/天地盘干与暗干。"),
        this);
    hint->setProperty("role", "muted");
    hint->setWordWrap(true);
    outer->addWidget(hint);
    outer->addStretch(1);

    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setProperty("role", "muted");
    outer->addWidget(status_);

    auto* buttons = new NativeButtonRow(this);
    auto* compute = buttons->addButton(QStringLiteral("以此宫推算全盘"),
                                       NativeButtonRow::Role::Primary);
    auto* close = buttons->addButton(QStringLiteral("关闭"));
    connect(compute, &QPushButton::clicked, this, &XinPanDialog::computeFill);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    outer->addWidget(buttons);

    refreshChips();
    qimen::ui::fit_dialog_to_screen(this, QSize(640, 590));
}

void XinPanDialog::showKun2JuSelect() {
    const auto options = qimen::xinpan_kun2_options(is_yin_);
    const QString yin_yang = is_yin_ ? QStringLiteral("阴遁") : QStringLiteral("阳遁");

    QDialog chooser(this);
    chooser.setWindowTitle(QStringLiteral("坤2宫取局"));
    chooser.setModal(true);
    chooser.setFixedWidth(360);
    auto* layout = new QVBoxLayout(&chooser);
    layout->setContentsMargins(18, 16, 18, 14);
    layout->setSpacing(8);

    auto* title = new QLabel(QStringLiteral("坤2宫地盘干 戊"), &chooser);
    title->setAlignment(Qt::AlignCenter);
    title->setFont(Theme::instance().uiFont(15, QFont::DemiBold));
    layout->addWidget(title);

    auto* hint = new QLabel(QStringLiteral("请选择局数（中5寄坤2宫）"), &chooser);
    hint->setAlignment(Qt::AlignCenter);
    hint->setProperty("role", "muted");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    const auto make_button = [&](const QString& text, bool primary) {
        auto* button = new QPushButton(text, &chooser);
        button->setFixedHeight(38);
        if (primary) button->setProperty("role", "primary");
        return button;
    };

    auto* ju2 = make_button(
        QStringLiteral("%1 2局  →  %2").arg(yin_yang, qs(options.first)), true);
    auto* ju5 = make_button(
        QStringLiteral("%1 5局  →  %2").arg(yin_yang, qs(options.second)), false);
    ju2->setAccessibleName(yin_yang + QStringLiteral("2局"));
    ju5->setAccessibleName(yin_yang + QStringLiteral("5局"));
    layout->addWidget(ju2);
    layout->addWidget(ju5);

    connect(ju2, &QPushButton::clicked, &chooser, [&] {
        earth_ = options.first;
        chooser.accept();
    });
    connect(ju5, &QPushButton::clicked, &chooser, [&] {
        earth_ = options.second;
        chooser.accept();
    });

    if (chooser.exec() == QDialog::Accepted) {
        if (status_) {
            const auto chosen = earth_ == options.first ? QStringLiteral("2局")
                                                        : QStringLiteral("5局");
            status_->setText(QStringLiteral("坤2取局：%1 · 地盘干 %2").arg(chosen, qs(earth_)));
        }
        refreshChips();
    }
}

void XinPanDialog::refreshChips() {
    const QString theme = Theme::instance().theme().name();
    for (auto& row : rows_) {
        const QString current = qs(*row.value);
        for (int i = 0; i < row.buttons.size(); ++i) {
            const QString value = row.values.at(i);
            const bool kun2_wu = palace_ == 2 && row.label == QStringLiteral("地盘干") &&
                                 value == QStringLiteral("戊") && current.endsWith(QStringLiteral("戊"));
            const bool selected = value == current || kun2_wu ||
                                  (current.size() > 1 && value == current.left(1));
            auto* chip = row.buttons.at(i);
            chip->setProperty("selected", selected);
            chip->update();
        }
    }
}

qimen::XinPanCell XinPanDialog::readCell() const {
    qimen::XinPanCell cell;
    cell.deity = deity_;
    cell.star = star_;
    cell.gate = gate_;
    cell.heaven_stem = heaven_;
    cell.earth_stem = earth_;
    return cell;
}

void XinPanDialog::computeFill() {
    qimen::XinPanFillInput input;
    input.anchor_palace = palace_;
    input.is_yin = is_yin_;
    input.si_zhu = si_zhu_;
    input.anchor = readCell();
    auto result = qimen::compute_xinpan_fill(input);
    if (!result.error.empty()) {
        result_.reset();
        status_->setText(QStringLiteral("无法推算：%1").arg(QString::fromStdString(result.error)));
        return;
    }
    result_ = result;
    status_->setText(QStringLiteral("推算出 %1遁 %2 局。")
                         .arg(is_yin_ ? QStringLiteral("阴") : QStringLiteral("阳"))
                         .arg(result.ju_gong));
    QDialog::accept();
}

void XinPanDialog::accept() {
    computeFill();
}
