// 阴盘奇门遁甲 · 完整详解弹窗
#pragma once

#include <QDialog>

#include "qimen/model/chart_data.h"

class NativeTabView;

class DetailDialog : public QDialog {
public:
    DetailDialog(const qimen::ChartData& chart, int palace, QWidget* parent = nullptr);

private:
    QWidget* makeTextPage(const QString& title, const std::string& text);
    QWidget* makeSectionPage(const QString& title, const std::string& text,
                             const std::string& extra = {});
    NativeTabView* tabs_ = nullptr;
};
