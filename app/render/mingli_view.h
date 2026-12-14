#pragma once

#include <QScrollArea>

#include "mingli_tables.h"

class QVBoxLayout;
class QTableView;

// 命理表只读视图。
//
// 结构：QScrollArea -> content_（QWidget + QVBoxLayout）-> 每张表一个 QTableView。
// - model 只暴露行列/跨度，单元格内容由 delegate 直接用 QTextLayout 绘制；
// - delegate 不依赖富文本文档/标记语言，颜色/字号来自 MingLiTable 与 Theme；
// - 链接分两种：run 内链接，或整格 MingLiCell::link（流月/大运等）。
class MingLiView : public QScrollArea {
    Q_OBJECT
public:
    explicit MingLiView(QWidget* parent = nullptr);

    void setTables(const MingLiTableSet& tables);
    void clear();

signals:
    void linkActivated(const QString& href);

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void updateTableHeights();

    QWidget* content_ = nullptr;
    QVBoxLayout* layout_ = nullptr;
    QVector<QTableView*> tables_;
};
