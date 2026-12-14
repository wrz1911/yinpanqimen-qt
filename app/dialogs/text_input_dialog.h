// 阴盘奇门遁甲 · 纯 C++ 多行文本输入框
// 输入区用 QPlainTextEdit（纯文本，保留输入法与无障碍），按钮走 NativeStyle。
#pragma once

#include <QDialog>
#include <QString>

#include <optional>

class QPlainTextEdit;

class TextInputDialog : public QDialog {
public:
    static std::optional<QString> getMultiLineText(QWidget* parent, const QString& title,
                                                   const QString& label, const QString& text);

private:
    TextInputDialog(QWidget* parent, const QString& title, const QString& label,
                    const QString& text);
    QPlainTextEdit* edit_ = nullptr;
};
