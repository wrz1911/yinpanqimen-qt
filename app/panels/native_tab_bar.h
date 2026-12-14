// 阴盘奇门遁甲 · 纯 C++ 页签栏
// 自绘标签、hover、当前页下划线；只负责显示与点击，页面切换由 NativeTabView 处理。
#pragma once

#include <QString>
#include <QVector>
#include <QWidget>

class QKeyEvent;
class QMouseEvent;

class NativeTabBar : public QWidget {
    Q_OBJECT
public:
    struct Item {
        int page = -1;
        QString title;
        bool visible = true;
    };

    explicit NativeTabBar(QWidget* parent = nullptr);

    void setItems(const QVector<Item>& items);
    void setCurrentPage(int page);
    int currentPage() const;

    QSize sizeHint() const override;

signals:
    void tabClicked(int page);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QVector<QRect> itemRects() const;
    int pageAt(const QPoint& pos) const;
    void moveSelection(int delta);

    QVector<Item> items_;
    int current_page_ = -1;
    int hover_page_ = -1;
};
