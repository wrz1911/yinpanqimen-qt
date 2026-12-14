// 穿壬起课参数
#pragma once

#include <QDialog>

#include <string>

#include "qimen/engine/chart_data_factory.h"

class NativeComboBox;

class ChuanRenDialog : public QDialog {
public:
    ChuanRenDialog(const qimen::ChartDataOptions& options, QWidget* parent = nullptr);

    std::string yongShen() const;
    std::string guiRen() const;
    std::string nianMing() const;
    std::string shiKe() const;
    std::string ziJu() const;

private:
    NativeComboBox* yong_ = nullptr;
    NativeComboBox* gui_ = nullptr;
    NativeComboBox* nian_ = nullptr;
    NativeComboBox* shi_ = nullptr;
    NativeComboBox* zi_ = nullptr;
};
