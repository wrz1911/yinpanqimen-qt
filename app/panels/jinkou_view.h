#pragma once

#include <QColor>
#include <QWidget>

#include <optional>

#include "qimen/engine/jinkou.h"

// 金口诀 4×4 宫格与中宫当前课的纯 C++ 绘制。
// 数据由 MainWindow 从 JinKouPan 传入；点击宫位发出 houseClicked(di_fen)。
class JinKouView : public QWidget {
    Q_OBJECT
public:
    explicit JinKouView(QWidget* parent = nullptr);

    void setPan(const qimen::JinKouPan* pan);

    QSize sizeHint() const override;

signals:
    void houseClicked(int di_fen);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void drawCell(QPainter& painter, const QRectF& rect, int di_fen);
    void drawCenter(QPainter& painter, const QRectF& rect);
    void drawMixedLine(QPainter& painter, const QRectF& rect, const QString& value,
                       const QString& mark, bool yong);
    void drawHeader(QPainter& painter, qreal top, qreal width);
    void drawFooter(QPainter& painter, qreal top, qreal width);

    std::optional<qimen::JinKouPan> pan_;
};
