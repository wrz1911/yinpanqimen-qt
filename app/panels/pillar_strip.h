#pragma once

#include <QColor>
#include <QString>
#include <QList>
#include <QWidget>

struct PillarData {
    QString label;
    QString chars;
    QList<QColor> colors;
};

// 信息栏中央的四柱自绘：柱标题 + 天干/地支竖排，五行色。
class PillarStrip : public QWidget {
public:
    explicit PillarStrip(QWidget* parent = nullptr);

    void setPillars(const QList<PillarData>& pillars);
    void setCompact(bool compact);
    int pillarCount() const { return pillars_.size(); }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QList<PillarData> pillars_;
    bool compact_ = false;
};
