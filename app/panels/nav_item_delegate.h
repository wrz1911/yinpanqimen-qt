#pragma once

#include <QStyledItemDelegate>

// 左侧导航条目的自绘：图标、盘型名、快捷键编号、圆角 hover。
// 选中行的药丸与滑动指示条仍由 NavIndicator 绘制。
class NavItemDelegate : public QStyledItemDelegate {
public:
    explicit NavItemDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
