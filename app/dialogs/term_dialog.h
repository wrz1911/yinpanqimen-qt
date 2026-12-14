// 术语释义弹窗
#pragma once

#include <QDialog>

class TermTipDialog : public QDialog {
public:
    explicit TermTipDialog(const QString& name, QWidget* parent = nullptr);
};
