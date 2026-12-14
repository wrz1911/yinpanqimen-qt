// 阴盘奇门遁甲 · 纯 C++ 页签容器
// NativeTabBar + QStackedLayout：页面索引与 addTab 顺序一致，
// 支持 setTabVisible/moveTab/setCurrentWidget，外观与交互由 NativeTabBar 自绘。
#pragma once

#include <QString>
#include <QVector>
#include <QWidget>

class NativeTabBar;
class QStackedLayout;

class NativeTabView : public QWidget {
    Q_OBJECT
public:
    explicit NativeTabView(QWidget* parent = nullptr);

    int addTab(QWidget* page, const QString& title);
    void setTabText(int index, const QString& title);
    void setTabVisible(int index, bool visible);
    bool isTabVisible(int index) const;
    void moveTab(int from, int to);

    int count() const;
    QWidget* widget(int index) const;
    int indexOf(QWidget* page) const;
    int currentIndex() const;
    void setCurrentIndex(int index);
    QWidget* currentWidget() const;
    void setCurrentWidget(QWidget* page);

signals:
    void currentChanged(int index);

private:
    struct Page {
        QWidget* widget = nullptr;
        QString title;
        bool visible = true;
    };

    void refreshBar();

    NativeTabBar* bar_ = nullptr;
    QWidget* host_ = nullptr;
    QStackedLayout* stack_ = nullptr;
    QVector<Page> pages_;
    QVector<int> order_;
    int current_ = -1;
};
