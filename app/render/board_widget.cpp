#include "board_widget.h"

#include "text_shadow.h"

#include <QFontInfo>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <cstdio>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QScreen>
#include <QSizePolicy>
#include <QPaintEvent>
#include <QStringList>
#include <Qt>

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>

#include "qimen/constants/changsheng.h"
#include "qimen/constants/names.h"
#include "qimen/constants/sihai.h"
#include "qimen/constants/tianmendihu.h"
#include "qimen/constants/wuxing.h"
#include "qimen/utf8.h"

#include "theme.h"

namespace {

QString qs(std::string_view s) {
    return QString::fromUtf8(s.data(), static_cast<int>(s.size()));
}

QString qs(const std::string& s) { return qs(std::string_view(s)); }

QString qs(const std::optional<std::string>& s) {
    return s ? qs(*s) : QString();
}

QColor state_color(qimen::SiHai state) {
    if (state == qimen::SiHai::None) return Theme::instance().textPrimary();
    return Theme::instance().sihai(state);
}

QColor wuxing_color(qimen::WuXing wx) { return Theme::instance().wuxing(wx); }

constexpr int int_grid[3][3] = {{4, 9, 2}, {3, 5, 7}, {8, 1, 6}};

}  // namespace

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(420, 420);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAutoFillBackground(false);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(QStringLiteral("九宫盘"));
    setAccessibleDescription(QStringLiteral("方向键选择宫位，回车打开详解，Esc 取消选中。"));
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void BoardWidget::setChart(const qimen::ChartData& chart) {
    chart_ = chart;
    update();
}

void BoardWidget::setSelectedPalace(int palace) {
    if (selected_ == palace) return;
    previous_selected_ = selected_;
    previous_spring_.value = selection_spring_.value;
    previous_spring_.velocity = selection_spring_.velocity;
    selected_ = palace;
    selection_spring_.value = 0.0;
    selection_spring_.velocity = 0.0;
    start_selection_animation();
    updateSelectionArea();
}

int BoardWidget::animationIntervalMs() const {
    const QScreen* screen = this->screen();
    const qreal hz = screen ? screen->refreshRate() : 0.0;
    if (hz <= 0.0) return 16;
    return qBound(6, int(1000.0 / hz + 0.5), 33);
}

void BoardWidget::playEntranceScale() {
    auto* anim = new QPropertyAnimation(this, "entranceScale", this);
    anim->setDuration(220);
    anim->setStartValue(0.97);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void BoardWidget::setEntranceScale(qreal value) {
    entrance_scale_ = value;
    update();
}

void BoardWidget::animateContentIn() {
    if (!content_timer_) {
        content_timer_ = new QTimer(this);
        content_timer_->setInterval(animationIntervalMs());
        content_timer_->setTimerType(Qt::PreciseTimer);
        connect(content_timer_, &QTimer::timeout, this, &BoardWidget::tickContentIn);
    }
    content_elapsed_ = 0.0;
    content_alpha_ = 0.0;
    content_offset_ = 6.0;
    content_clock_.restart();
    content_timer_->start();
    update();
}

void BoardWidget::tickContentIn() {
    const double dt = content_clock_.restart() / 1000.0;
    content_elapsed_ += dt;
    const double t = std::clamp(content_elapsed_ / 0.18, 0.0, 1.0);
    // 强调曲线：进入内容淡入 + 从下方 6px 收拢。
    const double eased = qimen::motion::ease::emphasized(static_cast<float>(t));
    content_alpha_ = eased;
    content_offset_ = (1.0 - eased) * 6.0;
    update();
    if (t >= 1.0) {
        content_alpha_ = 1.0;
        content_offset_ = 0.0;
        content_timer_->stop();
        update();
    }
}

void BoardWidget::start_selection_animation() {
    if (!selection_timer_) {
        selection_timer_ = new QTimer(this);
        selection_timer_->setInterval(animationIntervalMs());
        selection_timer_->setTimerType(Qt::PreciseTimer);
        connect(selection_timer_, &QTimer::timeout, this,
                &BoardWidget::tick_selection_animation);
    }
    selection_clock_.restart();
    selection_timer_->start();
}

void BoardWidget::tick_selection_animation() {
    const double dt = selection_clock_.restart() / 1000.0;
    const bool has_current = selected_ >= 1 && selected_ <= 9 && selected_ != 5;
    selection_spring_.advance(has_current ? 1.0 : 0.0, dt, 0.22, 0.16);
    previous_spring_.advance(0.0, dt, 0.16, 0.0);
    updateSelectionArea();
    const bool current_done =
        std::abs(selection_spring_.value - (has_current ? 1.0 : 0.0)) < 0.002 &&
        std::abs(selection_spring_.velocity) < 0.02;
    const bool previous_done = std::abs(previous_spring_.value) < 0.002 &&
                               std::abs(previous_spring_.velocity) < 0.02;
    if (current_done && previous_done) {
        selection_spring_.value = has_current ? 1.0 : 0.0;
        selection_spring_.velocity = 0.0;
        previous_spring_.value = 0.0;
        previous_spring_.velocity = 0.0;
        previous_selected_ = 0;
        selection_timer_->stop();
        updateSelectionArea();
    }
}

void BoardWidget::updateSelectionArea() {
    const auto g = geometry();
    if (g.cell <= 0.0) {
        update();
        return;
    }
    QRect area;
    auto add = [&](int palace) {
        if (palace < 1 || palace > 9 || palace == 5) return;
        const auto pos = qimen::names::palace_grid_position(palace);
        const QRectF cell(g.nine.left() + pos.second * g.cell,
                          g.nine.top() + pos.first * g.cell, g.cell, g.cell);
        area |= cell.toAlignedRect();
    };
    add(previous_selected_);
    add(selected_);
    for (int palace : {previous_selected_, selected_}) {
        if (palace < 1 || palace > 9 || palace == 5) continue;
        add(qimen::names::xian_tian_palace(palace));
        add(qimen::names::hou_tian_palace(palace));
    }
    if (area.isNull()) {
        update();
    } else {
        update(area.adjusted(-6, -6, 6, 6));
    }
}

void BoardWidget::setRingMode(RingMode mode) {
    if (ring_ == mode) return;
    ring_ = mode;
    if (mode == RingMode::None) {
        if (ring_anim_) {
            ring_anim_->stop();
            ring_anim_->deleteLater();
            ring_anim_ = nullptr;
        }
        ring_alpha_ = 0.0;
        update();
    } else {
        ring_alpha_ = 0.0;
        animateToolAlpha(ring_alpha_, ring_anim_, 1.0);
    }
}

void BoardWidget::setShowLifeStage(bool show) {
    if (show_life_stage_ == show) return;
    show_life_stage_ = show;
    if (show) {
        life_alpha_ = 0.0;
        animateToolAlpha(life_alpha_, life_anim_, 1.0);
    } else {
        if (life_anim_) {
            life_anim_->stop();
            life_anim_->deleteLater();
            life_anim_ = nullptr;
        }
        life_alpha_ = 0.0;
        update();
    }
}

void BoardWidget::setShowThreePalaces(bool show) {
    if (show_three_ == show) return;
    show_three_ = show;
    update();
}

void BoardWidget::setShowEarthDeities(bool show) {
    if (show_earth_deities_ == show) return;
    show_earth_deities_ = show;
    if (show) {
        earth_alpha_ = 0.0;
        animateToolAlpha(earth_alpha_, earth_anim_, 1.0);
    } else {
        if (earth_anim_) {
            earth_anim_->stop();
            earth_anim_->deleteLater();
            earth_anim_ = nullptr;
        }
        earth_alpha_ = 0.0;
        update();
    }
}

void BoardWidget::setOpaqueBackground(bool opaque) {
    if (opaque_background_ == opaque) return;
    opaque_background_ = opaque;
    update();
}

void BoardWidget::setShowHumanDeities(bool show) {
    if (show_human_deities_ == show) return;
    show_human_deities_ = show;
    if (show) {
        human_alpha_ = 0.0;
        animateToolAlpha(human_alpha_, human_anim_, 1.0);
    } else {
        if (human_anim_) {
            human_anim_->stop();
            human_anim_->deleteLater();
            human_anim_ = nullptr;
        }
        human_alpha_ = 0.0;
        update();
    }
}

void BoardWidget::animateToolAlpha(qreal& value, QVariantAnimation*& anim, qreal target) {
    if (anim) {
        anim->stop();
        anim->deleteLater();
        anim = nullptr;
    }
    if (qFuzzyCompare(value, target)) {
        value = target;
        update();
        return;
    }
    auto* animation = new QVariantAnimation(this);
    animation->setDuration(160);
    animation->setStartValue(value);
    animation->setEndValue(target);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QVariantAnimation::valueChanged, this,
            [this, &value](const QVariant& v) {
                value = v.toReal();
                update();
            });
    connect(animation, &QVariantAnimation::finished, this, [&anim] { anim = nullptr; });
    anim = animation;
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void BoardWidget::setPreviewMode(bool preview) {
    if (preview_mode_ == preview) return;
    preview_mode_ = preview;
    update();
}

void BoardWidget::setRotation(int rotation) {
    rotation = ((rotation % 8) + 8) % 8;
    if (rotation_ == rotation) return;
    rotation_ = rotation;
    update();
}

int BoardWidget::sourcePalace(int palace) const {
    if (rotation_ == 0 || palace < 1 || palace > 9 || palace == 5) return palace;
    int dst = 0;
    for (int i = 1; i <= 8; ++i) {
        if (qimen::names::kRingToPalaceIndex[static_cast<std::size_t>(i)] == palace) {
            dst = i;
            break;
        }
    }
    if (dst == 0) return palace;
    int src = (dst - rotation_ + 8) % 8;
    if (src == 0) src = 8;
    return qimen::names::kRingToPalaceIndex[static_cast<std::size_t>(src)];
}

QSize BoardWidget::sizeHint() const { return {820, 820}; }

QSize BoardWidget::minimumSizeHint() const {
    // MINI（预览）渲染下元素按 600 基准放大，允许更小的盘面以缩小整个窗口。
    return preview_mode_ ? QSize(440, 440) : QSize(620, 620);
}

BoardWidget::Geometry BoardWidget::geometry() const {
    Geometry g;
    const qreal margin = 14.0;
    g.side = std::max<qreal>(200.0, std::min(width(), height()) - margin * 2);
    // 副盘缩略图直接按 300px 渲染，不能先 600px 再缩放，否则字被二次插值模糊。
    // 预览模式下把相对字号放大（仍按同一套 820 基准布局）。
    g.scale = g.side / (preview_mode_ ? 600.0 : 820.0);
    // 穿壬外圈每一位要放「干 / 将 / 支 / 建」四层，44px 放不下；
    // 只对穿壬加宽到 72px，其他外圈模式保持原 44px。
    const qreal ring_thickness = (ring_ == RingMode::ChuanRen) ? 90.0 : 44.0;
    g.ring = (ring_ == RingMode::None) ? 0.0 : ring_thickness * g.scale;
    int max_hidden = 1;
    for (const auto& stem : chart_.hidden_stems) {
        max_hidden = std::max(max_hidden, static_cast<int>(qimen::utf8::count(stem)));
    }
    // 寄干横排必须保字号；两字时把暗干带加宽，而不是缩小文字。
    // 穿壬盘不放暗干，且十二位外圈要贴近宫格；不要把暗干带留成空档。
    if (ring_ == RingMode::ChuanRen) {
        g.hidden = 0.0;
    } else {
        g.hidden = (max_hidden > 1 ? 58.0 : 34.0) * g.scale;
    }
    g.band = g.ring + g.hidden;
    const qreal left = (width() - g.side) / 2.0;
    const qreal top = (height() - g.side) / 2.0;
    g.board = QRectF(left, top, g.side, g.side);
    g.nine = g.board.adjusted(g.band, g.band, -g.band, -g.band);
    g.cell = g.nine.width() / 3.0;
    return g;
}

int BoardWidget::palaceAt(const QPointF& pos) const {
    const auto g = geometry();
    if (!g.nine.contains(pos)) return 0;
    const int col = std::clamp(static_cast<int>((pos.x() - g.nine.left()) / g.cell), 0, 2);
    const int row = std::clamp(static_cast<int>((pos.y() - g.nine.top()) / g.cell), 0, 2);
    return int_grid[row][col];
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setOpacity(std::clamp(content_alpha_, 0.0, 1.0));
    painter.translate(0.0, content_offset_);
    if (!qFuzzyCompare(entrance_scale_, 1.0)) {
        const QPointF center = rect().center();
        painter.translate(center);
        painter.scale(entrance_scale_, entrance_scale_);
        painter.translate(-center);
    }
    // 统一单底色：盘面区与面板同色，不额外铺背景块。
    // Vulkan 背景模式下改成透明，让父级 QRhiWidget 的渐变透出。
    if (opaque_background_) painter.fillRect(rect(), Theme::instance().surface());

    const auto g = geometry();
    if (g.side <= 0) return;

    // 盘面底
    if (opaque_background_) painter.fillRect(g.board, Theme::instance().surface());

    // 九宫格底与边框
    painter.setPen(QPen(Theme::instance().boardBorder(), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(g.nine);

    // 内部格线比外框淡一档，形成层次；外框在 paintEvent 末尾再压一次。
    painter.setPen(QPen(Theme::instance().boardGrid(), 1.0));
    painter.setRenderHint(QPainter::Antialiasing, false);
    for (int i = 1; i <= 2; ++i) {
        const qreal x = g.nine.left() + g.cell * i;
        const qreal y = g.nine.top() + g.cell * i;
        painter.drawLine(QPointF(x, g.nine.top()), QPointF(x, g.nine.bottom()));
        painter.drawLine(QPointF(g.nine.left(), y), QPointF(g.nine.right(), y));
    }
    painter.setRenderHint(QPainter::Antialiasing, true);

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            const int palace = int_grid[row][col];
            const QRectF cell(g.nine.left() + col * g.cell, g.nine.top() + row * g.cell, g.cell,
                              g.cell);
            paintCell(painter, palace, cell, g);
        }
    }

    if (ring_alpha_ > 0.001) {
        painter.save();
        painter.setOpacity(ring_alpha_);
        paintRing(painter, g);
        painter.restore();
    }
    paintHiddenStems(painter, g);
    paintMa(painter, g);
    paintThreePalaces(painter, g);
    paintSelection(painter, g);

    // 外框压在格线之上，保证内外线一致
    painter.setPen(QPen(Theme::instance().boardBorder(), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(g.nine);
}

QFont BoardWidget::symbolFontFor(int pixelSize) const {
    // MINI 模式不做任何字重/几何干预：字体、字重、hinting 全部交给目标平台
    // 的系统字体设置，避免不同发行版字体档位不一致导致「这边细、那边粗」。
    // 正常模式仍用项目默认 Medium。
    if (preview_mode_) return Theme::instance().uiFont(pixelSize);
    return Theme::instance().symbolFont(pixelSize);
}

void BoardWidget::drawTextShadowed(QPainter& painter, const QPointF& pos, const QString& text,
                                   const QColor& color) {
    // 模糊阴影（KOS 那种「虚浮感」）：见 app/text_shadow.h 的实测说明。
    const Theme& theme = Theme::instance();
    const int px = painter.font().pixelSize();
    textshadow::drawText(painter, pos, text, color, theme.textShadowBlur(px),
                         theme.textShadowAlpha(px), theme.textShadowOffset(px));
}

void BoardWidget::drawSymbols(QPainter& painter, const QRectF& rect, Qt::Alignment align,
                              const QString& text, const QVector<QColor>& colors,
                              const QFont& font) {
    if (text.isEmpty()) return;

    painter.setFont(font);
    const QFontMetricsF fm(font);
    qreal total = 0;
    for (int i = 0; i < text.size(); ++i) total += fm.horizontalAdvance(text.at(i));

    qreal x = rect.left();
    if (align & Qt::AlignHCenter) x = rect.center().x() - total / 2.0;
    if (align & Qt::AlignRight) x = rect.right() - total;

    qreal baseline = rect.top() + fm.ascent();
    if (align & Qt::AlignVCenter) {
        baseline = rect.center().y() + (fm.ascent() - fm.descent()) / 2.0;
    } else if (align & Qt::AlignBottom) {
        baseline = rect.bottom() - fm.descent();
    }

    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        const QColor color = colors.isEmpty() ? Theme::instance().textPrimary()
                                              : colors.at(std::min<int>(i, static_cast<int>(colors.size()) - 1));
        drawTextShadowed(painter, QPointF(x, baseline), QString(ch), color);
        x += fm.horizontalAdvance(ch);
    }
}

void BoardWidget::paintCell(QPainter& painter, int palace, const QRectF& rect,
                            const Geometry& g) {
    if (palace == 5) return;

    if (palace == hover_palace_ && hover_alpha_ > 0.01) {
        QColor wash = Theme::instance().theme();
        wash.setAlphaF(0.055 * hover_alpha_);
        painter.fillRect(rect, wash);
    }

    const auto& data = chart_[sourcePalace(palace)];
    const qreal pad = 10.0 * g.scale;
    const int symbol_px = std::max(10, qRound(34.0 * g.scale));
    const QFont symbol_font = symbolFontFor(symbol_px);

    const QRectF row0(rect.left(), rect.top(), rect.width(), rect.height() / 3.0);
    const QRectF row1(rect.left(), rect.top() + rect.height() / 3.0, rect.width(),
                      rect.height() / 3.0);
    const QRectF row2(rect.left(), rect.top() + rect.height() * 2.0 / 3.0, rect.width(),
                      rect.height() / 3.0);

    const QRectF left0(rect.left() + pad, row0.top(), rect.width() / 2.0, row0.height());
    const QRectF mid0(rect.left() + rect.width() * 0.25, row0.top(), rect.width() * 0.5,
                      row0.height());
    const QRectF right0(rect.right() - pad - rect.width() / 2.0, row0.top(),
                        rect.width() / 2.0, row0.height());
    const QRectF left1(rect.left() + pad, row1.top(), rect.width() / 2.0, row1.height());
    const QRectF mid1(rect.left() + rect.width() * 0.25, row1.top(), rect.width() * 0.5,
                      row1.height());
    const QRectF right1(rect.right() - pad - rect.width() / 2.0, row1.top(),
                        rect.width() / 2.0, row1.height());
    const QRectF left2(rect.left() + pad, row2.top(), rect.width() / 2.0, row2.height());
    const QRectF mid2(rect.left() + rect.width() * 0.25, row2.top(), rect.width() * 0.5,
                      row2.height());
    const QRectF right2(rect.right() - pad - rect.width() / 2.0, row2.top(),
                        rect.width() / 2.0, row2.height());

    const QColor primary = Theme::instance().textPrimary();

    // 行 1：八神 / 四维字 / 空亡
    if (data.deity) {
        drawSymbols(painter, left0, Qt::AlignLeft | Qt::AlignTop, qs(data.deity), {primary},
                    symbol_font);
    }
    QString corner = data.four_corner_word ? qs(data.four_corner_word) : QString();
    if (corner.isEmpty() && ring_ == RingMode::XuanNv) {
        const int src = sourcePalace(palace);
        if (src >= 1 && src <= 9) corner = qs(chart_.xuan_nv_corners[static_cast<std::size_t>(src - 1)]);
    }
    if (!corner.isEmpty()) {
        drawSymbols(painter, mid0, Qt::AlignHCenter | Qt::AlignTop, corner,
                    {Theme::instance().gold()}, symbol_font);
    }
    const bool chuanren = chart_.pan_type == qimen::PanType::ChuanRen;
    const QString an_gan =
        chuanren ? qs(chart_.hidden_stems[static_cast<std::size_t>(palace - 1)]) : QString();
    if (data.is_kong || !an_gan.isEmpty()) {
        // 穿壬按 JS 版把暗干放在宫位内右上角；空亡圈也放在同一侧，
        // 顺序仍是「圈在左、阴干在右」。
        // 空亡圈不再用字体字符 ○：Windows 系统字体的 ○ 只有字号的四成左右，
        // 同一字号比 Linux/macOS 小一圈。这里按符号字号比例画几何圆环，
        // 直径/线宽固定，三端一致。
        const QFontMetricsF fm(symbol_font);
        const qreal an_w = an_gan.isEmpty() ? 0.0 : fm.horizontalAdvance(an_gan);
        if (!an_gan.isEmpty()) {
            drawSymbols(painter, right0, Qt::AlignRight | Qt::AlignTop, an_gan,
                        {Theme::instance().textTertiary()}, symbol_font);
        }
        if (data.is_kong) {
            const qreal d = symbol_px * 0.55;
            const qreal gap = symbol_px * 0.20;
            const qreal cx = right0.right() - an_w - (an_gan.isEmpty() ? 0.0 : gap) - d / 2.0;
            const qreal cy = right0.top() + symbol_px * 0.46;
            painter.save();
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.setBrush(Qt::NoBrush);
            QPen pen(Theme::instance().sihai(qimen::SiHai::Kong));
            pen.setWidthF(qMax(1.2, d * 0.11));
            painter.setPen(pen);
            painter.drawEllipse(QRectF(cx - d / 2.0, cy - d / 2.0, d, d));
            painter.restore();
        }
    }

    // 行 2：天盘干 / 人八神 / 九星
    if (data.heaven_stem) {
        const QString text = qs(data.heaven_stem);
        QVector<QColor> colors;
        for (int i = 0; i < text.size(); ++i) {
            colors.push_back(state_color(i == 0 ? data.heaven_state : data.heaven_state2));
        }
        drawSymbols(painter, left1, Qt::AlignLeft | Qt::AlignVCenter, text, colors, symbol_font);
    }
    QString human = data.human_deity ? qs(data.human_deity) : QString();
    if (human.isEmpty()) {
        const int src = sourcePalace(palace);
        if (src >= 1 && src <= 9) human = qs(chart_.human_deities[static_cast<std::size_t>(src - 1)]);
    }
    if (show_human_deities_ && human_alpha_ > 0.001 && !human.isEmpty()) {
        painter.save();
        painter.setOpacity(human_alpha_);
        drawSymbols(painter, mid1, Qt::AlignHCenter | Qt::AlignVCenter, human,
                    {wuxing_color(qimen::WuXing::Water)}, symbol_font);
        painter.restore();
    }
    if (data.star) {
        drawSymbols(painter, right1, Qt::AlignRight | Qt::AlignVCenter, qs(data.star), {primary},
                    symbol_font);
    }

    // 行 3：地盘干 / 地八神 / 八门
    if (data.earth_stem) {
        const QString text = qs(data.earth_stem);
        QVector<QColor> colors;
        for (int i = 0; i < text.size(); ++i) {
            colors.push_back(state_color(i == 0 ? data.earth_state : data.earth_state2));
        }
        drawSymbols(painter, left2, Qt::AlignLeft | Qt::AlignBottom, text, colors, symbol_font);
    }
    QString earth = data.earth_deity ? qs(data.earth_deity) : QString();
    if (earth.isEmpty()) {
        const int src = sourcePalace(palace);
        if (src >= 1 && src <= 9) earth = qs(chart_.earth_deities[static_cast<std::size_t>(src - 1)]);
    }
    if (show_earth_deities_ && earth_alpha_ > 0.001 && !earth.isEmpty()) {
        painter.save();
        painter.setOpacity(earth_alpha_);
        drawSymbols(painter, mid2, Qt::AlignHCenter | Qt::AlignBottom, earth,
                    {wuxing_color(qimen::WuXing::Earth)}, symbol_font);
        painter.restore();
    }
    if (data.gate) {
        const QColor color = data.is_gate_po() ? Theme::instance().sihai(qimen::SiHai::Po) : primary;
        drawSymbols(painter, right2, Qt::AlignRight | Qt::AlignBottom, qs(data.gate), {color},
                    symbol_font);
    }

    // 长生状态：每个干独立显示，字号按符号字号比例；位置相对干字上方，
    // 并限制在该符号行内，避免与上一行/相邻符号重叠。
    if (show_life_stage_ && life_alpha_ > 0.001) {
        painter.save();
        painter.setOpacity(life_alpha_);
        const int stage_px = qBound(8, qRound(symbol_px * 0.30), 10);
        const QFont stage_font = Theme::instance().uiFont(stage_px);
        const QFontMetricsF stage_fm(stage_font);
        const QFontMetricsF symbol_fm(symbol_font);
        painter.setFont(stage_font);
        painter.setPen(Theme::instance().textTertiary());

        const auto draw_stage = [&](const std::optional<std::string>& stem, const QRectF& row,
                                    const QRectF& stem_rect, bool bottom_aligned) {
            if (!stem || stem->empty()) return;
            const QString stem_text = qs(*stem);
            const qreal baseline = bottom_aligned
                                       ? row.bottom() - symbol_fm.descent()
                                       : row.center().y() +
                                             (symbol_fm.ascent() - symbol_fm.descent()) / 2.0;
            const qreal stem_top = baseline - symbol_fm.ascent();
            // 地盘干的 4px 间距观感正好；天盘干上方空间被行高挤掉，
            // 单独留更大间距，并允许标签略微进入上一行底部。
            const qreal gap = bottom_aligned ? 4.0 * g.scale : 7.0 * g.scale;
            const qreal min_top = bottom_aligned ? row.top() + 1.0
                                                 : row.top() - 6.0 * g.scale;
            const qreal stage_top = std::clamp(stem_top - stage_fm.height() - gap, min_top,
                                               row.bottom() - stage_fm.height() - 1.0);
            // 寄宫时干有两字：逐字取各自的长生状态，分别居中在对应字的上方，
            // 不合并、不加顿号，像拼音注音一样。
            qreal x = stem_rect.left();
            for (QChar ch : stem_text) {
                const QString glyph(ch);
                const qreal glyph_w = symbol_fm.horizontalAdvance(glyph);
                const auto stage = qimen::changsheng::for_stem(
                    palace, qimen::utf8::from_cp(ch.unicode()));
                if (!stage.empty()) {
                    const QString stage_text = qs(stage);
                    const qreal stage_w = stage_fm.horizontalAdvance(stage_text);
                    const qreal center = x + glyph_w / 2.0;
                    const qreal label_x = std::clamp(center - stage_w / 2.0,
                                                     rect.left() + 1.0,
                                                     rect.right() - stage_w - 1.0);
                    // 小字号默认不加阴影；这里单独用很淡的阴影，保持注音可读又不糊。
                    textshadow::drawText(painter, QPointF(label_x, stage_top + stage_fm.ascent()),
                                         stage_text, Theme::instance().textTertiary(), 2, 40, 1,
                                         6);
                }
                x += glyph_w;
            }
        };

        draw_stage(data.heaven_stem, row1, left1, false);
        draw_stage(data.earth_stem, row2, left2, true);
        painter.restore();
    }
}

void BoardWidget::paintRing(QPainter& painter, const Geometry& g) {
    if (ring_ == RingMode::None || g.ring <= 0) return;
    if (ring_ == RingMode::ChuanRen) {
        paintChuanRenRing(painter, g);
        return;
    }

    std::array<QString, 12> text{};
    std::array<QString, 12> accent{};
    std::array<bool, 12> vertical{};
    QColor color = Theme::instance().textSecondary();
    int font_px = std::max(8, qRound(19.0 * g.scale));

    if (ring_ == RingMode::TianMenDiHu) {
        for (int i = 0; i < 12; ++i) {
            const QString s = qs(chart_.outer_ring[static_cast<std::size_t>(i)]);
            const QStringList parts = s.split(QChar(0x00B7));  // ·
            text[static_cast<std::size_t>(i)] = parts.value(0);
            accent[static_cast<std::size_t>(i)] = parts.value(1);
            vertical[static_cast<std::size_t>(i)] =
                qimen::tianmendihu::is_vertical(i + 1);
        }
    } else if (ring_ == RingMode::XuanNv) {
        color = Theme::instance().gold();
        font_px = std::max(8, qRound(28.0 * g.scale));
        for (int i = 0; i < 12; ++i) {
            text[static_cast<std::size_t>(i)] = qs(chart_.xuan_nv_ring[static_cast<std::size_t>(i)]);
            vertical[static_cast<std::size_t>(i)] =
                qimen::tianmendihu::is_vertical(i + 1);
        }
    } else if (ring_ == RingMode::GeneralYear || ring_ == RingMode::GeneralMonth ||
               ring_ == RingMode::GeneralDay || ring_ == RingMode::GeneralHour) {
        int pillar = 0;
        if (ring_ == RingMode::GeneralMonth) pillar = 1;
        if (ring_ == RingMode::GeneralDay) pillar = 2;
        if (ring_ == RingMode::GeneralHour) pillar = 3;

        if (pillar < static_cast<int>(chart_.pillars.size())) {
            const std::string& gz = chart_.pillars[static_cast<std::size_t>(pillar)];
            const auto zhi = qimen::utf8::slice(gz, 1, 1);
            const int zhi_index = qimen::names::zhi_index(zhi);
            if (zhi_index >= 0) {
                const int start_palace = qimen::names::kTwelveGeneralsStartPalace[
                    static_cast<std::size_t>(zhi_index)];
                const int start_seat = (start_palace - 1 + 12) % 12;
                for (int i = 0; i < 12; ++i) {
                    const int seat = (start_seat + i) % 12;
                    text[static_cast<std::size_t>(seat)] = qs(
                        qimen::names::kTwelveGenerals[static_cast<std::size_t>(i)]);
                    // 神将：左右两侧（外圈位 3/4/5、9/10/11）竖排；
                    // 上/下两条仍横排。
                    vertical[static_cast<std::size_t>(seat)] =
                        qimen::tianmendihu::is_vertical(seat + 1);
                }
            }
        }
    } else if (ring_ == RingMode::ChuanRen) {
        color = Theme::instance().theme();
        font_px = std::max(8, qRound(18.0 * g.scale));
        for (int i = 0; i < 12; ++i) {
            text[static_cast<std::size_t>(i)] =
                qs(chart_.outer_ring[static_cast<std::size_t>(i)]);
            vertical[static_cast<std::size_t>(i)] =
                qimen::tianmendihu::is_vertical(i + 1);
        }
    } else {
        return;
    }

    const QFont font = Theme::instance().uiFont(font_px);
    const QFontMetricsF fm(font);
    painter.setFont(font);

    // 天门地户：月将全名为「从魁酉」这类三字，末字才是地支。
    // 只给地支按五行着色，月将名与建除保持默认/主题色。
    const bool branch_colors = ring_ == RingMode::TianMenDiHu;
    auto color_for = [&](QChar ch) {
        if (!branch_colors) return color;
        const int index = QStringLiteral("子丑寅卯辰巳午未申酉戌亥").indexOf(ch);
        if (index < 0) return color;
        static constexpr std::array<qimen::WuXing, 12> wuxing = {
            qimen::WuXing::Water, qimen::WuXing::Earth, qimen::WuXing::Wood,
            qimen::WuXing::Wood, qimen::WuXing::Earth, qimen::WuXing::Fire,
            qimen::WuXing::Fire, qimen::WuXing::Earth, qimen::WuXing::Metal,
            qimen::WuXing::Metal, qimen::WuXing::Earth, qimen::WuXing::Water};
        return wuxing_color(wuxing[static_cast<std::size_t>(index)]);
    };

    // 只按字形墨迹排字：普通 advance 带左右 side bearing，横排看起来
    // 每个字之间都夹着空格；tightBoundingRect 把墨迹边贴边。
    const qreal text_gap = 0.5 * g.scale;
    auto tight_rect = [&](QChar ch) { return fm.tightBoundingRect(QString(ch)); };

    auto rect_for = [&](int position) -> QRectF {
        switch (position) {
            case 6: return {g.nine.left(), g.board.top(), g.cell, g.ring};
            case 7: return {g.nine.left() + g.cell, g.board.top(), g.cell, g.ring};
            case 8: return {g.nine.left() + g.cell * 2, g.board.top(), g.cell, g.ring};
            case 5: return {g.board.left(), g.nine.top(), g.ring, g.cell};
            case 4: return {g.board.left(), g.nine.top() + g.cell, g.ring, g.cell};
            case 3: return {g.board.left(), g.nine.top() + g.cell * 2, g.ring, g.cell};
            // 右侧/下侧必须贴 board 外缘，不能从 nine 边缘起，
            // 否则 44px 外圈会压进 34px 暗干带，与阴干重叠。
            case 9: return {g.board.right() - g.ring, g.nine.top(), g.ring, g.cell};
            case 10: return {g.board.right() - g.ring, g.nine.top() + g.cell, g.ring, g.cell};
            case 11: return {g.board.right() - g.ring, g.nine.top() + g.cell * 2, g.ring, g.cell};
            case 2: return {g.nine.left(), g.board.bottom() - g.ring, g.cell, g.ring};
            case 1: return {g.nine.left() + g.cell, g.board.bottom() - g.ring, g.cell, g.ring};
            default: return {g.nine.left() + g.cell * 2, g.board.bottom() - g.ring, g.cell, g.ring};
        }
    };

    for (int position = 1; position <= 12; ++position) {
        const int i = position - 1;
        const QString& body = text[static_cast<std::size_t>(i)];
        if (body.isEmpty()) continue;
        const QRectF r = rect_for(position);
        const bool is_vertical = vertical[static_cast<std::size_t>(i)];

        painter.setPen(color);
        const QString& acc = accent[static_cast<std::size_t>(i)];
        if (is_vertical) {
            // 月将（可含五行色）+ 建除按墨迹边界纵向紧贴。
            const QString combined = body + acc;
            qreal total = 0;
            for (QChar ch : combined) total += tight_rect(ch).height();
            total += text_gap * std::max(0, static_cast<int>(combined.size()) - 1);
            qreal top = r.center().y() - total / 2.0;
            for (int k = 0; k < combined.size(); ++k) {
                const QChar ch = combined.at(k);
                const QRectF ink = tight_rect(ch);
                const qreal x = r.center().x() - (ink.left() + ink.right()) / 2.0;
                drawTextShadowed(painter, QPointF(x, top - ink.top()), QString(ch),
                                 k < body.size() ? color_for(ch) : Theme::instance().theme());
                top += ink.height() + text_gap;
            }
        } else {
            // 横排：正文与建除都按墨迹宽度，不再让 side bearing 形成空格。
            const QString combined = body + acc;
            qreal total = 0;
            for (QChar ch : combined) total += tight_rect(ch).width();
            total += text_gap * std::max(0, static_cast<int>(combined.size()) - 1);
            qreal cursor = r.center().x() - total / 2.0;
            const qreal baseline = r.center().y() + (fm.ascent() - fm.descent()) / 2.0;
            for (int k = 0; k < combined.size(); ++k) {
                const QChar ch = combined.at(k);
                const QRectF ink = tight_rect(ch);
                drawTextShadowed(painter, QPointF(cursor - ink.left(), baseline), QString(ch),
                                 k < body.size() ? color_for(ch) : Theme::instance().theme());
                cursor += ink.width() + text_gap;
            }
        }
    }
}

void BoardWidget::paintChuanRenRing(QPainter& painter, const Geometry& g) {
    if (!chart_.chuan_ren) return;
    const int font_px = std::max(10, qRound(17.0 * g.scale));
    const QFont font = Theme::instance().uiFont(font_px);
    const QFontMetricsF fm(font);
    painter.setFont(font);

    // 穿壬外圈显示顺序与 JS renderChuanRen 一致：
    // top 巳午未 / left 辰卯寅 / right 申酉戌 / bottom 亥子丑。
    const std::array<std::string_view, 12> zhi = {
        "巳", "午", "未", "辰", "卯", "寅", "申", "酉", "戌", "亥", "子", "丑"};
    const std::array<int, 12> sides = {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3};
    const auto& data = *chart_.chuan_ren;

    auto color_for = [&](char32_t cp) {
        const auto wx = qimen::wuxing::of(cp);
        return wx == qimen::WuXing::None ? Theme::instance().textPrimary()
                                         : Theme::instance().wuxing(wx);
    };

    for (int i = 0; i < 12; ++i) {
        const int zi = qimen::names::zhi_index(zhi[static_cast<std::size_t>(i)]);
        if (zi < 0) continue;
        const QString gan = qs(data.ring_stems[static_cast<std::size_t>(zi)]);
        const QString general = qs(data.ring_generals[static_cast<std::size_t>(zi)]);
        const QString branch = qs(data.ring_branches[static_cast<std::size_t>(zi)]);
        const QString duty = qs(data.ring_duty[static_cast<std::size_t>(zi)]);
        if (gan.isEmpty() && general.isEmpty() && branch.isEmpty() && duty.isEmpty()) continue;

        QRectF r;
        const int side = sides[static_cast<std::size_t>(i)];
        const int seq = i % 3;
        if (side == 0) {  // top
            r = QRectF(g.nine.left() + g.cell * seq, g.board.top(), g.cell, g.ring);
        } else if (side == 1) {  // left
            r = QRectF(g.board.left(), g.nine.top() + g.cell * seq, g.ring, g.cell);
        } else if (side == 2) {  // right
            r = QRectF(g.board.right() - g.ring, g.nine.top() + g.cell * seq,
                       g.ring, g.cell);
        } else {  // bottom
            r = QRectF(g.nine.left() + g.cell * seq, g.board.bottom() - g.ring,
                       g.cell, g.ring);
        }

        const std::array<QString, 4> layers = {gan, general, branch, duty};
        if (side == 0 || side == 3) {
            // 上：干/将/支/建；下：建/支/将/干，均纵向排列。
            std::array<int, 4> order = side == 0 ? std::array<int, 4>{0, 1, 2, 3}
                                                 : std::array<int, 4>{3, 2, 1, 0};
            const qreal pad = 5.0 * g.scale;
            const qreal line_h = std::min(fm.ascent() + fm.descent(),
                                         (g.ring - 2.0 * pad) / 4.0);
            const qreal total_h = line_h * 4.0;
            const qreal block_top = side == 0 ? r.bottom() - pad - total_h
                                              : r.top() + pad;
            // drawText 的 y 是基线，不是文字块顶部；必须加 ascent，
            // 否则首行会向上顶出外圈，末行会压到宫格边界。
            qreal y = block_top + fm.ascent();
            for (int layer : order) {
                const QString& text = layers[static_cast<std::size_t>(layer)];
                const qreal x = r.center().x() - fm.horizontalAdvance(text) / 2.0;
                drawTextShadowed(painter, QPointF(x, y), text,
                                 color_for(text.isEmpty() ? U' ' : text.at(0).unicode()));
                y += line_h;
            }
        } else {
            // 左：干/将/支/建；右：建/支/将/干，均横排。
            std::array<int, 4> order = side == 1 ? std::array<int, 4>{0, 1, 2, 3}
                                                 : std::array<int, 4>{3, 2, 1, 0};
            qreal total = 0;
            for (int layer : order) {
                total += fm.horizontalAdvance(layers[static_cast<std::size_t>(layer)]);
            }
            qreal x = side == 1 ? r.right() - 5.0 * g.scale - total
                                : r.left() + 5.0 * g.scale;
            const qreal y = r.center().y() + (fm.ascent() - fm.descent()) / 2.0;
            for (int layer : order) {
                const QString& text = layers[static_cast<std::size_t>(layer)];
                drawTextShadowed(painter, QPointF(x, y), text,
                                 color_for(text.isEmpty() ? U' ' : text.at(0).unicode()));
                x += fm.horizontalAdvance(text);
            }
        }
    }
}

void BoardWidget::paintHiddenStems(QPainter& painter, const Geometry& g) {
    if (g.hidden <= 0) return;
    if (chart_.pan_type == qimen::PanType::ChuanRen) return;

    const QFont base_font = symbolFontFor(std::max(8, qRound(28.0 * g.scale)));
    const QFontMetricsF base_fm(base_font);
    painter.setFont(base_font);

    auto color_of = [&](int palace, QChar ch) {
        const auto state = qimen::sihai::for_hidden_stem(
            palace, ch.unicode() == 0 ? std::string_view{}
                                      : qimen::utf8::from_cp(ch.unicode()));
        return state == qimen::SiHai::None ? Theme::instance().textPrimary()
                                           : Theme::instance().sihai(state);
    };

    auto draw_horizontal = [&](int palace, const QString& text, qreal cx, qreal baseline,
                               const QFontMetricsF& metrics) {
        if (text.isEmpty()) return;
        // 用墨迹宽度把寄干两字压在加宽后的暗干带内，保持原字号与左右顺序。
        qreal total = 0;
        for (QChar ch : text) total += metrics.tightBoundingRect(QString(ch)).width();
        qreal cursor = cx - total / 2.0;
        for (QChar ch : text) {
            const QRectF ink = metrics.tightBoundingRect(QString(ch));
            drawTextShadowed(painter, QPointF(cursor - ink.left(), baseline), QString(ch),
                             color_of(palace, ch));
            cursor += ink.width();
        }
    };

    // 左右寄干横排，保持前字在左、后字在右；字号不缩，靠 geometry()
    // 在存在寄干时把暗干带加宽到 58px 来避让外圈。
    auto draw_side = [&](int palace, const QString& text, qreal cx, qreal cy) {
        if (text.isEmpty()) return;
        draw_horizontal(palace, text, cx,
                        cy + (base_fm.ascent() - base_fm.descent()) / 2.0, base_fm);
    };

    auto stem = [&](int palace) -> QString {
        return qs(chart_.hidden_stems[static_cast<std::size_t>(palace - 1)]);
    };

    // 上 / 下：横排，居中在暗干带。
    draw_horizontal(9, stem(9), g.nine.center().x(),
                    g.nine.top() - g.hidden / 2.0 +
                        (base_fm.ascent() - base_fm.descent()) / 2.0,
                    base_fm);
    draw_horizontal(1, stem(1), g.nine.center().x(),
                    g.nine.bottom() + g.hidden / 2.0 +
                        (base_fm.ascent() - base_fm.descent()) / 2.0,
                    base_fm);

    // 左 / 右：横排；寄干两字缩字号塞入 34px 带内。
    const int left_palaces[3] = {4, 3, 8};
    for (int row = 0; row < 3; ++row) {
        const int p = left_palaces[row];
        const qreal cy = g.nine.top() + g.cell * (row + 0.5);
        draw_side(p, stem(p), g.nine.left() - g.hidden / 2.0, cy);
    }

    const int right_palaces[3] = {2, 7, 6};
    for (int row = 0; row < 3; ++row) {
        const int p = right_palaces[row];
        const qreal cy = g.nine.top() + g.cell * (row + 0.5);
        draw_side(p, stem(p), g.nine.right() + g.hidden / 2.0, cy);
    }
}

void BoardWidget::paintMa(QPainter& painter, const Geometry& g) {
    const QFont font = symbolFontFor(std::max(10, qRound(34.0 * g.scale)));
    painter.setFont(font);
    painter.setPen(Theme::instance().sihai(qimen::SiHai::Ma));

    const qreal size = 36.0 * g.scale;
    const QRectF ma_rects[4] = {
        {g.board.left(), g.board.top(), size, size},
        {g.board.right() - size, g.board.top(), size, size},
        {g.board.left(), g.board.bottom() - size, size, size},
        {g.board.right() - size, g.board.bottom() - size, size, size},
    };

    for (int i = 0; i < 4; ++i) {
        // ma_markers 存的是地支（用于信息条）；盘面角标只显示“马”字。
        const QString branch = qs(chart_.ma_markers[static_cast<std::size_t>(i)]);
        if (branch.isEmpty()) continue;
        // 改为按基线绘制，以便复用带阴影的绘字路径。
        const QFontMetricsF ma_fm(painter.font());
        const QRectF& r = ma_rects[i];
        const QString ma = QStringLiteral("马");
        const qreal w = ma_fm.horizontalAdvance(ma);
        const qreal baseline = r.center().y() + (ma_fm.ascent() - ma_fm.descent()) / 2.0;
        drawTextShadowed(painter, QPointF(r.center().x() - w / 2.0, baseline), ma,
                         Theme::instance().sihai(qimen::SiHai::Ma));
    }
}

void BoardWidget::updatePalaceArea(int palace) {
    if (palace < 1 || palace > 9 || palace == 5) return;
    const auto g = geometry();
    if (g.cell <= 0.0) return;
    const auto pos = qimen::names::palace_grid_position(palace);
    const QRectF cell(g.nine.left() + pos.second * g.cell,
                      g.nine.top() + pos.first * g.cell, g.cell, g.cell);
    update(cell.toAlignedRect().adjusted(-4, -4, 4, 4));
}

void BoardWidget::startHoverAnimation() {
    if (!hover_timer_) {
        hover_timer_ = new QTimer(this);
        hover_timer_->setTimerType(Qt::PreciseTimer);
        connect(hover_timer_, &QTimer::timeout, this, &BoardWidget::tickHoverAnimation);
    }
    hover_timer_->setInterval(animationIntervalMs());
    hover_clock_.restart();
    hover_timer_->start();
}

void BoardWidget::tickHoverAnimation() {
    const double dt = hover_clock_.restart() / 1000.0;
    hover_alpha_ = std::min(1.0, hover_alpha_ + dt / 0.12);
    updatePalaceArea(hover_palace_);
    if (hover_alpha_ >= 1.0) hover_timer_->stop();
}

void BoardWidget::mouseMoveEvent(QMouseEvent* event) {
    const int palace = palaceAt(event->position());
    if (palace != hover_palace_) {
        const int old = hover_palace_;
        hover_palace_ = palace;
        hover_alpha_ = 0.0;
        if (hover_palace_ > 0) startHoverAnimation();
        updatePalaceArea(old);
        updatePalaceArea(hover_palace_);
    }
    QWidget::mouseMoveEvent(event);
}

void BoardWidget::leaveEvent(QEvent* event) {
    if (hover_palace_ != 0) {
        const int old = hover_palace_;
        hover_palace_ = 0;
        hover_alpha_ = 0.0;
        updatePalaceArea(old);
    }
    QWidget::leaveEvent(event);
}

void BoardWidget::paintSelection(QPainter& painter, const Geometry& g) {
    auto draw = [&](int palace, double alpha) {
        if (palace < 1 || palace > 9 || palace == 5) return;
        const double a = std::clamp(alpha, 0.0, 1.0);
        if (a <= 0.01) return;
        const auto pos = qimen::names::palace_grid_position(palace);
        const QRectF cell(g.nine.left() + pos.second * g.cell,
                          g.nine.top() + pos.first * g.cell, g.cell, g.cell);
        QColor color = Theme::instance().theme();
        color.setAlphaF(a);
        const qreal inset = 1.0 + (1.0 - a) * 4.0;
        painter.setPen(QPen(color, 1.0 + 1.2 * a));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(cell.adjusted(inset, inset, -inset, -inset));
    };
    if (previous_selected_ != selected_) draw(previous_selected_, previous_spring_.value);
    draw(selected_, selection_spring_.value);
}

void BoardWidget::paintThreePalaces(QPainter& painter, const Geometry& g) {
    if (!show_three_) return;

    auto rect_for = [&](int palace) {
        const auto pos = qimen::names::palace_grid_position(palace);
        return QRectF(g.nine.left() + pos.second * g.cell,
                      g.nine.top() + pos.first * g.cell, g.cell, g.cell);
    };
    auto draw_mark = [&](int palace, const QColor& color, const QString& label) {
        if (palace < 1 || palace > 9 || palace == 5) return;
        const QRectF r = rect_for(palace);
        QColor wash = color;
        wash.setAlpha(26);
        painter.fillRect(r, wash);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 3.0));
        painter.drawRect(r.adjusted(1.5, 1.5, -1.5, -1.5));

        const QFont badge_font = Theme::instance().uiFont(11, QFont::DemiBold);
        painter.setFont(badge_font);
        const QFontMetricsF fm(badge_font);
        const qreal w = fm.horizontalAdvance(label) + 8;
        const QRectF badge(r.center().x() - w / 2, r.top() + 3, w, fm.height() + 2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(badge, 2, 2);
        painter.setPen(QColor("#FFFFFF"));
        painter.drawText(badge, Qt::AlignCenter, label);
    };
    auto draw_group = [&](int palace, double alpha) {
        if (palace < 1 || palace > 9 || palace == 5) return;
        const double a = std::clamp(alpha, 0.0, 1.0);
        if (a <= 0.01) return;
        painter.save();
        painter.setOpacity(a);
        const int xian = qimen::names::xian_tian_palace(palace);
        const int hou = qimen::names::hou_tian_palace(palace);
        draw_mark(xian, Theme::instance().xianTian(), QStringLiteral("先"));
        if (hou != xian) draw_mark(hou, Theme::instance().houTian(), QStringLiteral("后"));
        draw_mark(palace, Theme::instance().theme(), QStringLiteral("本"));
        painter.restore();
    };
    if (previous_selected_ != selected_) {
        draw_group(previous_selected_, previous_spring_.value);
    }
    draw_group(selected_, selection_spring_.value);
}

void BoardWidget::mousePressEvent(QMouseEvent* event) {
    const int palace = palaceAt(event->position());
    if (palace == 0) return;

    if (event->button() == Qt::LeftButton) {
        emit palaceClicked(palace);
    } else if (event->button() == Qt::RightButton) {
        emit palaceRightClicked(palace, event->globalPosition().toPoint());
    }
}

void BoardWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;
    const int palace = palaceAt(event->position());
    if (palace != 0) emit palaceDoubleClicked(palace);
}

void BoardWidget::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        if (selected_ != 0) {
            selected_ = 0;
            update();
            emit selectionCleared();
        }
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (selected_ != 0) emit palaceDoubleClicked(selected_);
        return;
    }
    const bool left = event->key() == Qt::Key_Left;
    const bool right = event->key() == Qt::Key_Right;
    const bool up = event->key() == Qt::Key_Up;
    const bool down = event->key() == Qt::Key_Down;
    if (!left && !right && !up && !down) {
        QWidget::keyPressEvent(event);
        return;
    }
    int palace = selected_ == 0 ? 1 : selected_;
    const auto pos = qimen::names::palace_grid_position(palace);
    int row = pos.first;
    int col = pos.second;
    if (left) --col;
    if (right) ++col;
    if (up) --row;
    if (down) ++row;
    row = std::clamp(row, 0, 2);
    col = std::clamp(col, 0, 2);
    palace = int_grid[row][col];
    if (palace == 5) {
        // 中宫不选，按方向再走一格（越界则回退）。
        if (left) --col;
        if (right) ++col;
        if (up) --row;
        if (down) ++row;
        row = std::clamp(row, 0, 2);
        col = std::clamp(col, 0, 2);
        palace = int_grid[row][col];
    }
    if (palace != 0 && palace != 5) {
        selected_ = palace;
        update();
        emit palaceFocused(palace);
    }
}
