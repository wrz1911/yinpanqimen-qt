// 金口诀 / 玄女十六字诀说明窗口
#pragma once

#include <QDialog>

class HelpDialog : public QDialog {
public:
    HelpDialog(const QString& title, const QString& resource, QWidget* parent = nullptr);
};
