#pragma once

#include <QColor>
#include <QString>
#include <QList>
#include <QWidget>

struct InfoItem {
    QString name;
    QString value;
    QList<QColor> colors; // 逐字五行色；空则用主文字色
    QColor valueColor;      // 整值强调色（如局数）
};

// 信息栏左右两列的自绘：名称 + 值，值支持逐字五行色。
class InfoRows : public QWidget {
public:
    explicit InfoRows(QWidget* parent = nullptr);

    void setItems(const QList<InfoItem>& items);
    void setCompact(bool compact);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QList<InfoItem> items_;
    bool compact_ = false;
};
