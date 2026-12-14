// 阴盘奇门遁甲 · 纯 C++ 按钮行
// 右对齐的对话框按钮行：按钮外观由 NativeStyle 绘制，文本/角色由调用方决定。
#pragma once

#include <QString>
#include <QWidget>

class QHBoxLayout;
class QPushButton;

class NativeButtonRow : public QWidget {
public:
    enum class Role { Normal, Primary };

    explicit NativeButtonRow(QWidget* parent = nullptr);

    QPushButton* addButton(const QString& text, Role role = Role::Normal);

private:
    QHBoxLayout* layout_ = nullptr;
};
