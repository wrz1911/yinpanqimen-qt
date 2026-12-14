// 阴盘奇门遁甲 · 心盘单宫编辑器
#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>
#include <QVector>

#include <optional>
#include <string>
#include <vector>

#include "qimen/engine/xinpan.h"
#include "qimen/model/chart_data.h"

class QPushButton;

class XinPanDialog : public QDialog {
public:
    XinPanDialog(const qimen::ChartData& chart, int palace, QWidget* parent = nullptr);

    std::optional<qimen::XinPanFillResult> result() const { return result_; }
    qimen::XinPanCell cell() const { return readCell(); }
    int palace() const { return palace_; }

protected:
    void accept() override;

private:
    struct ChipRow {
        QString label;
        QStringList values;
        std::string* value = nullptr;
        QVector<QPushButton*> buttons;
    };

    void buildUi(const qimen::ChartData& chart);
    void refreshChips();
    void showKun2JuSelect();
    void computeFill();
    qimen::XinPanCell readCell() const;

    int palace_ = 1;
    bool is_yin_ = true;
    std::vector<std::string> si_zhu_;
    std::string deity_;
    std::string star_;
    std::string gate_;
    std::string heaven_;
    std::string earth_;
    QVector<ChipRow> rows_;

    class QLabel* status_ = nullptr;
    std::optional<qimen::XinPanFillResult> result_;
};
