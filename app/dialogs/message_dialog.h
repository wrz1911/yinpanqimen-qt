// 阴盘奇门遁甲 · 纯 C++ 消息框
// 标题由窗口承担，正文用 NativeTextView 绘制，按钮走 NativeStyle。
#pragma once

#include <QDialog>
#include <QString>

class MessageDialog : public QDialog {
public:
    static void about(QWidget* parent, const QString& title, const QString& text);
    static void warning(QWidget* parent, const QString& title, const QString& text);
    static bool question(QWidget* parent, const QString& title, const QString& text);

private:
    enum class Kind { Info, Question };
    MessageDialog(QWidget* parent, const QString& title, const QString& text, Kind kind);
};
