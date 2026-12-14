// 阴盘奇门遁甲 · 纯 C++ 弹出菜单
// 自绘卡片、条目、悬停高亮与分隔线；键盘上下/回车/Esc；关闭即自删。
#pragma once

#include <QFont>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

class QFocusEvent;
class QHideEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QWheelEvent;

class NativeMenu : public QWidget {
public:
    explicit NativeMenu(QWidget* parent = nullptr);

    void addItem(const QString& text, std::function<void()> action, bool checked = false);
    void addSeparator();
    void popupAt(const QPoint& global_pos, int min_width = 0);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    struct Item {
        QString text;
        std::function<void()> action;
        bool separator = false;
        bool checked = false;
    };

    int itemAt(const QPoint& pos) const;
    QRect itemRect(int index) const;
    void moveHover(int delta);
    void activate(int index);
    void resizeToContent(int min_width);
    void ensureVisible(int index);

    QVector<Item> items_;
    int hover_ = -1;
    int scroll_ = 0;
    int content_height_ = 0;
    QFont font_;
};
