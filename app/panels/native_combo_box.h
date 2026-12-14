// 阴盘奇门遁甲 · 纯 C++ 下拉框
// 自绘显示框与箭头，点击弹出 NativeMenu；支持 currentIndexChanged/currentTextChanged。
#pragma once

#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>
#include <QWidget>

class NativeMenu;

class NativeComboBox : public QWidget {
    Q_OBJECT
public:
    explicit NativeComboBox(QWidget* parent = nullptr);

    void addItem(const QString& text, const QVariant& data = {});
    void addItems(const QStringList& texts);
    void clear();
    int count() const;
    int currentIndex() const;
    void setCurrentIndex(int index);
    QString currentText() const;
    void setCurrentText(const QString& text);
    QVariant currentData() const;
    void setItemText(int index, const QString& text);
    int findText(const QString& text) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void currentIndexChanged(int index);
    void currentTextChanged(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    void openPopup();

    QStringList items_;
    QVector<QVariant> data_;
    int current_ = -1;
    bool hover_ = false;
    bool has_focus_ = false;
    NativeMenu* popup_ = nullptr;
};
