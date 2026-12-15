#include "info_strip.h"

#include "info_rows.h"
#include "pillar_strip.h"
#include "theme.h"

#include <QResizeEvent>
#include <QSizePolicy>
#include <QtMath>

namespace {

constexpr int kFullHeight = 92;
// Mini 不再缩小字符：字号与全尺寸一致，只把上下边距从 4 收紧到 2。
constexpr int kCompactHeight = 84;
constexpr int kFullMinColumn = 36;
constexpr int kFullMaxColumn = 72;
constexpr int kCompactMinColumn = 38;
constexpr int kCompactMaxColumn = 52;

}  // namespace

InfoStrip::InfoStrip(QWidget* parent) : QFrame(parent) {
    setFrameShape(QFrame::NoFrame);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(kFullHeight);

    left_ = new InfoRows(this);
    pillars_ = new PillarStrip(this);
    right_ = new InfoRows(this);

    connect(&Theme::instance(), &Theme::changed, this, [this] {
        updateGeometry();
        relayout();
    });
}

void InfoStrip::setCompact(bool compact) {
    if (compact_ == compact) return;
    compact_ = compact;
    left_->setCompact(compact);
    pillars_->setCompact(compact);
    right_->setCompact(compact);
    setFixedHeight(compact ? kCompactHeight : kFullHeight);
    updateGeometry();
    relayout();
}

QSize InfoStrip::sizeHint() const {
    const int margin = compact_ ? 10 : 16;
    const int gap = compact_ ? 8 : 18;
    const int column = compact_ ? kCompactMinColumn : kFullMinColumn;
    const int count = pillars_ ? qMax(1, pillars_->pillarCount()) : 4;
    const int preferred = margin * 2 + gap * 2 +
                          (left_ ? left_->sizeHint().width() : 0) +
                          (right_ ? right_->sizeHint().width() : 0) +
                          count * column;
    return {qMax(480, preferred), compact_ ? kCompactHeight : kFullHeight};
}

QSize InfoStrip::minimumSizeHint() const {
    return {minimumWidthForNoCollision(), compact_ ? kCompactHeight : kFullHeight};
}

int InfoStrip::minimumWidthForNoCollision() const {
    if (!left_ || !pillars_ || !right_) return 0;
    const int count = qMax(1, pillars_->pillarCount());
    const int margin = compact_ ? 10 : 8;
    const int gap = compact_ ? 8 : 4;
    const int column = compact_ ? kCompactMinColumn : kFullMinColumn;
    return margin * 2 + gap * 2 +
           left_->sizeHint().width() + right_->sizeHint().width() +
           count * column;
}

void InfoStrip::resizeEvent(QResizeEvent* event) {
    QFrame::resizeEvent(event);
    relayout();
}

void InfoStrip::relayout() {
    if (!left_ || !pillars_ || !right_) return;

    const int width = this->width();
    const int count = qMax(1, pillars_->pillarCount());
    int margin_x = compact_ ? 10 : 16;
    int margin_y = compact_ ? 2 : 4;
    int gap = compact_ ? 8 : 18;
    // 1080p@150% 及最窄窗口下中心栏变窄，分档收紧两侧与间距，
    // 让四柱仍能真正居中（而不是退到右侧内容宽度后的剩余空间）。
    if (!compact_ && width < 650) {
        margin_x = 8;
        gap = 4;
    } else if (!compact_ && width < 760) {
        margin_x = 10;
        gap = 8;
    }
    const int inner_height = qMax(0, height() - margin_y * 2);
    const int left_width = left_->sizeHint().width();
    const int right_width = right_->sizeHint().width();
    const int min_column = compact_ ? kCompactMinColumn : kFullMinColumn;
    const int max_column = compact_ ? kCompactMaxColumn : kFullMaxColumn;
    int column = qBound(min_column,
                        qRound(width * (compact_ ? 0.28 : 0.30) / count),
                        max_column);
    int group_width = column * count;
    const int center = width / 2;
    const int side_width = qMax(left_width, right_width);
    const int max_centered = 2 * qMax(0, center - margin_x - gap - side_width);
    group_width = qMin(group_width, (max_centered / count) * count);

    int pillar_x = 0;
    int pillar_width = 0;
    if (group_width >= count * min_column) {
        // 四柱组以信息条中心线居中；group_width 已按左右信息的最窄容差收缩。
        pillar_width = group_width;
        pillar_x = center - pillar_width / 2;
    } else {
        // 极窄兜底：四柱留在左右信息之间，不覆盖左右内容。
        const int slot_left = margin_x + left_width + gap;
        const int slot_right = width - margin_x - right_width - gap;
        const int slot_width = qMax(0, slot_right - slot_left);
        pillar_width = qMin(column * count, slot_width);
        pillar_x = slot_left + (slot_width - pillar_width) / 2;
    }

    left_->setGeometry(margin_x, margin_y, left_width, inner_height);
    pillars_->setGeometry(pillar_x, margin_y, pillar_width, inner_height);
    right_->setGeometry(width - margin_x - right_width, margin_y,
                        right_width, inner_height);
}
