// 阴盘奇门遁甲 · 纯 C++ 列表
// List 模式：图标 + 文本 + 右侧编号，支持选中/hover/隐藏/滚动/双击；
// Grid 模式：缩略图网格（副盘），图标在上、说明在下。
#pragma once

#include <QAbstractScrollArea>
#include <QMap>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QVariant>
#include <QVector>

class QKeyEvent;
class QMouseEvent;
class QPainter;
class QResizeEvent;

class NativeList : public QAbstractScrollArea {
    Q_OBJECT
public:
    enum class Mode { List, Grid };

    explicit NativeList(QWidget* parent = nullptr);

    void setMode(Mode mode);
    void setRowHeight(int px);
    void setIconSize(const QSize& size);
    void setGridSize(const QSize& size);
    void setSpacing(int px);
    void setCompact(bool compact);
    void setSelectionEnabled(bool enabled);
    void setSelectionPill(bool enabled);

    void clear();
    int addItem(const QString& text, const QPixmap& icon = QPixmap());
    int count() const;

    QString itemText(int index) const;
    void setItemText(int index, const QString& text);
    QPixmap itemIcon(int index) const;
    void setItemIcon(int index, const QPixmap& icon);
    void setItemData(int index, int role, const QVariant& value);
    QVariant itemData(int index, int role) const;
    void setItemToolTip(int index, const QString& text);

    int currentRow() const;
    void setCurrentRow(int index);
    QRect itemRect(int index) const;
    int rowAt(const QPoint& pos) const;

signals:
    void currentRowChanged(int index);
    void itemClicked(int index);
    void itemDoubleClicked(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    struct Item {
        QString text;
        QPixmap icon;
        QString tooltip;
        QMap<int, QVariant> data;
        bool hidden = false;
    };

    int visibleIndex(int index) const;
    int visibleCount() const;
    int columns() const;
    int contentHeight() const;
    void updateScrollRange();
    void applyHover(int index);
    void moveCurrent(int delta);
    void paintItem(QPainter& painter, int index, const QRect& rect) const;

    QVector<Item> items_;
    Mode mode_ = Mode::List;
    int row_height_ = 40;
    QSize icon_size_{20, 20};
    QSize grid_size_{326, 356};
    int spacing_ = 6;
    bool compact_ = false;
    bool selection_enabled_ = true;
    bool selection_pill_ = true;
    int current_ = -1;
    int hover_ = -1;
};
