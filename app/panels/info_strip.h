#pragma once

#include <QFrame>
#include <QSize>

class InfoRows;
class PillarStrip;
class QResizeEvent;

// 顶部信息条：左侧五行信息、中央四柱、右侧神煞信息。
// 四柱按信息条中心线居中（左右信息宽度不等，不能用等分/自然宽度的 HBox）；
// 空间不足时四柱缩到左右信息之间仍不碰撞。全尺寸高 92，Mini 高 84 且不缩小字号。
class InfoStrip : public QFrame {
public:
    explicit InfoStrip(QWidget* parent = nullptr);

    InfoRows* leftRows() const { return left_; }
    PillarStrip* pillars() const { return pillars_; }
    InfoRows* rightRows() const { return right_; }

    void setCompact(bool compact);
    bool isCompact() const { return compact_; }
    void relayout();
    // 左右信息 + 四柱都按最小列宽排布、互不碰撞所需的宽度。
    int minimumWidthForNoCollision() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    InfoRows* left_ = nullptr;
    PillarStrip* pillars_ = nullptr;
    InfoRows* right_ = nullptr;
    bool compact_ = false;
};
