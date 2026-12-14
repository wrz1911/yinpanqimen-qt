#pragma once

#include <QAbstractButton>
#include <QColor>

// 盘面工具列的胶囊按钮：自绘抗锯齿圆角，正常态透明，只强调文字和细边框。
class ToolButton : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(qreal phase READ phase WRITE setPhase)
public:
    explicit ToolButton(const QString& text, QWidget* parent = nullptr);

    void setAccent(const QColor& color);
    QSize sizeHint() const override;
    qreal phase() const { return phase_; }
    void setPhase(qreal value);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void updatePhase();

private:
    QColor accent_;
    bool hover_ = false;
    qreal phase_ = 0.0;
};
