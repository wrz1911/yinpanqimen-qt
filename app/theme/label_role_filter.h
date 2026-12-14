#pragma once

#include <QObject>

class QLabel;

// 用 QPalette 实现 QLabel 的 role 颜色，不依赖样式表。
class LabelRoleFilter : public QObject {
public:
    explicit LabelRoleFilter(QObject* parent = nullptr);

    static void apply(QLabel* label);

protected:
    bool eventFilter(QObject* object, QEvent* event) override;
};
