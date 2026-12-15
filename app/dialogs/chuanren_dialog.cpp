#include "chuanren_dialog.h"

#include <QFormLayout>
#include <QPushButton>
#include <QVBoxLayout>

#include "qimen/constants/names.h"
#include "native_button_row.h"
#include "native_combo_box.h"
#include "screen_fit.h"

namespace {

void selectText(NativeComboBox* combo, const std::string& text) {
    const int index = combo->findText(QString::fromStdString(text));
    combo->setCurrentIndex(index >= 0 ? index : 0);
}

}  // namespace

ChuanRenDialog::ChuanRenDialog(const qimen::ChartDataOptions& options, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("穿壬 · 起课参数"));
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 14, 16, 12);
    outer->setSpacing(10);
    auto* form = new QFormLayout;
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    yong_ = new NativeComboBox(this);
    yong_->addItem(QString());
    for (auto s : qimen::names::kHeavenStems) {
        yong_->addItem(QString::fromUtf8(s.data(), static_cast<int>(s.size())));
    }
    for (auto z : qimen::names::kEarthBranches) {
        yong_->addItem(QString::fromUtf8(z.data(), static_cast<int>(z.size())));
    }
    if (options.yong_shen) selectText(yong_, *options.yong_shen);
    form->addRow(QStringLiteral("用神"), yong_);

    gui_ = new NativeComboBox(this);
    gui_->addItems({QStringLiteral("自动"), QStringLiteral("阳贵"), QStringLiteral("阴贵")});
    selectText(gui_, options.gui_ren);
    form->addRow(QStringLiteral("贵人取法"), gui_);

    nian_ = new NativeComboBox(this);
    nian_->addItem(QString());
    for (auto gz : qimen::names::sixty_jia_zi()) {
        nian_->addItem(QString::fromUtf8(gz.data(), static_cast<int>(gz.size())));
    }
    if (options.nian_ming) selectText(nian_, *options.nian_ming);
    form->addRow(QStringLiteral("年命"), nian_);

    shi_ = new NativeComboBox(this);
    shi_->addItems({QStringLiteral("时家"), QStringLiteral("刻家")});
    selectText(shi_, options.shi_ke);
    form->addRow(QStringLiteral("起课法"), shi_);

    zi_ = new NativeComboBox(this);
    for (auto option : qimen::names::kCustomJuOptions) {
        zi_->addItem(QString::fromUtf8(option.data(), static_cast<int>(option.size())));
    }
    selectText(zi_, options.zi_ju);
    form->addRow(QStringLiteral("自选局"), zi_);

    outer->addLayout(form);
    outer->addStretch(1);
    auto* buttons = new NativeButtonRow(this);
    auto* ok = buttons->addButton(QStringLiteral("确定"), NativeButtonRow::Role::Primary);
    auto* cancel = buttons->addButton(QStringLiteral("取消"));
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    outer->addWidget(buttons);
    qimen::ui::fit_dialog_to_screen(this, QSize(360, 300));
}

std::string ChuanRenDialog::yongShen() const {
    return yong_->currentText().toStdString();
}
std::string ChuanRenDialog::guiRen() const { return gui_->currentText().toStdString(); }
std::string ChuanRenDialog::nianMing() const { return nian_->currentText().toStdString(); }
std::string ChuanRenDialog::shiKe() const { return shi_->currentText().toStdString(); }
std::string ChuanRenDialog::ziJu() const { return zi_->currentText().toStdString(); }
