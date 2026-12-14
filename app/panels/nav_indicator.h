#pragma once

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

#include "motion.h"

// 左侧导航的弹簧滑动选中条。
class NavIndicator : public QWidget {
public:
    explicit NavIndicator(QWidget* parent);

    void setTarget(int center_y, int height, int row_height, int width);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qimen::motion::Spring spring_;
    int target_y_ = 0;
    int bar_h_ = 18;
    int row_h_ = 0;
    int width_ = 0;
    bool initialized_ = false;
    QTimer* timer_ = nullptr;
    QElapsedTimer clock_;
};
