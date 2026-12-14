#pragma once

#include <QColor>
#include <QString>
#include <QVector>
#include <QWidget>

struct PillarData {
    QString label;
    QString chars;
    QVector<QColor> colors;
};

// 信息栏中央的四柱自绘：柱标题 + 天干/地支竖排，五行色。
class PillarStrip : public QWidget {
public:
    explicit PillarStrip(QWidget* parent = nullptr);

    void setPillars(const QVector<PillarData>& pillars);
    void setCompact(bool compact);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<PillarData> pillars_;
    bool compact_ = false;
};
