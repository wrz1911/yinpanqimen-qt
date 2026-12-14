// 阴盘奇门遁甲 · Qt Widgets 应用
// 九宫盘控件（自绘）
#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QFont>
#include <QPoint>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include "motion.h"
#include "qimen/model/chart_data.h"

class QVariantAnimation;

class BoardWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal entranceScale READ entranceScale WRITE setEntranceScale)
public:
    enum class RingMode {
        None = 0,
        TianMenDiHu,
        GeneralYear,
        GeneralMonth,
        GeneralDay,
        GeneralHour,
        XuanNv,
        ChuanRen,
    };

    explicit BoardWidget(QWidget* parent = nullptr);

    void setChart(const qimen::ChartData& chart);
    void setSelectedPalace(int palace);
    void setRingMode(RingMode mode);
    void setShowLifeStage(bool show);
    void setShowThreePalaces(bool show);
    void setShowEarthDeities(bool show);
    void setRotation(int rotation);
    void setPreviewMode(bool preview);
    void setShowHumanDeities(bool show);
    // Vulkan 背景模式：不铺盘面底色，让父级 QRhiWidget 的渐变透出。
    void setOpaqueBackground(bool opaque);
    // 盘型切换：盘面内容 160ms 淡入。
    void animateContentIn();
    void animateToolAlpha(qreal& value, QVariantAnimation*& anim, qreal target);
    void playEntranceScale();
    qreal entranceScale() const { return entrance_scale_; }
    void setEntranceScale(qreal value);

    int selectedPalace() const { return selected_; }
    RingMode ringMode() const { return ring_; }
    bool showThreePalaces() const { return show_three_; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void palaceClicked(int palace);
    void palaceDoubleClicked(int palace);
    void palaceRightClicked(int palace, const QPoint& globalPos);
    void palaceFocused(int palace);
    void selectionCleared();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    struct Geometry {
        QRectF board;
        QRectF nine;
        qreal side = 0;
        qreal scale = 1;
        qreal ring = 0;
        qreal hidden = 0;
        qreal band = 0;
        qreal cell = 0;
    };

    Geometry geometry() const;
    int palaceAt(const QPointF& pos) const;

    int sourcePalace(int palace) const;
    void paintCell(QPainter& painter, int palace, const QRectF& rect, const Geometry& geo);
    void paintRing(QPainter& painter, const Geometry& geo);
    void paintChuanRenRing(QPainter& painter, const Geometry& geo);
    void paintHiddenStems(QPainter& painter, const Geometry& geo);
    void paintMa(QPainter& painter, const Geometry& geo);
    void paintSelection(QPainter& painter, const Geometry& geo);
    void paintThreePalaces(QPainter& painter, const Geometry& geo);
    void start_selection_animation();
    void updateSelectionArea();
    void updatePalaceArea(int palace);
    void startHoverAnimation();
    void tickHoverAnimation();
    void tick_selection_animation();
    void tickContentIn();
    int animationIntervalMs() const;

    void drawSymbols(QPainter& painter, const QRectF& rect, Qt::Alignment align,
                     const QString& text, const QVector<QColor>& colors, const QFont& font);

    // 带阴影绘字：按当前字体字号先画一遍偏移的半透明墨色，再画原色。
    // 偏移 = 字号 × 3%（正下方），字号 < 14 时跳过（缩略图/小字不糊）。
    void drawTextShadowed(QPainter& painter, const QPointF& pos, const QString& text,
                          const QColor& color);
    // 盘面符号字体：MINI（预览）模式下字重降一档，避免小窗里笔画糊成团。
    QFont symbolFontFor(int pixelSize) const;

    qimen::ChartData chart_;
    int selected_ = 0;
    RingMode ring_ = RingMode::None;
    bool show_life_stage_ = false;
    bool show_three_ = true;
    bool show_earth_deities_ = false;
    bool show_human_deities_ = false;
    int rotation_ = 0;
    bool preview_mode_ = false;
    bool opaque_background_ = true;

    // 选中宫/三宫标记的弹簧交叉淡入淡出。
    qimen::motion::Spring selection_spring_;
    qimen::motion::Spring previous_spring_;
    int previous_selected_ = 0;
    QTimer* selection_timer_ = nullptr;
    QElapsedTimer selection_clock_;

    double content_alpha_ = 1.0;
    double content_offset_ = 0.0;
    qreal entrance_scale_ = 1.0;
    qreal ring_alpha_ = 0.0;
    qreal life_alpha_ = 0.0;
    qreal earth_alpha_ = 0.0;
    qreal human_alpha_ = 0.0;
    QVariantAnimation* ring_anim_ = nullptr;
    QVariantAnimation* life_anim_ = nullptr;
    QVariantAnimation* earth_anim_ = nullptr;
    QVariantAnimation* human_anim_ = nullptr;
    double content_elapsed_ = 0.0;
    QTimer* content_timer_ = nullptr;
    QElapsedTimer content_clock_;

    int hover_palace_ = 0;
    double hover_alpha_ = 0.0;
    QTimer* hover_timer_ = nullptr;
    QElapsedTimer hover_clock_;
};
