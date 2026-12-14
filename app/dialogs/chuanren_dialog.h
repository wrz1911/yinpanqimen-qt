// 穿壬起课参数
#pragma once

#include <QDialog>

#include <string>

#include "qimen/engine/chart_data_factory.h"

class QComboBox;

class ChuanRenDialog : public QDialog {
public:
    ChuanRenDialog(const qimen::ChartDataOptions& options, QWidget* parent = nullptr);

    std::string yongShen() const;
    std::string guiRen() const;
    std::string nianMing() const;
    std::string shiKe() const;
    std::string ziJu() const;

private:
    QComboBox* yong_ = nullptr;
    QComboBox* gui_ = nullptr;
    QComboBox* nian_ = nullptr;
    QComboBox* shi_ = nullptr;
    QComboBox* zi_ = nullptr;
};
