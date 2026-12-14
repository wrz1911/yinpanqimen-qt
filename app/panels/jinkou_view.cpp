#include "jinkou_view.h"

#include "theme.h"

#include "theme/wuxing_lookup.h"

#include <QMouseEvent>
#include <QPainter>
#include <QFontMetricsF>

#include <array>

namespace {
const std::array<std::array<int, 4>, 4> kLayout = {{
    {5, 6, 7, 8},
    {4, -1, -1, 9},
    {3, -1, -1, 10},
    {2, 1, 0, 11},
}};

QColor mark_color(const QString& mark) {
    if (mark == QStringLiteral("旺")) return Theme::instance().wuxingText(qimen::WuXing::Fire);
    if (mark == QStringLiteral("相")) return Theme::instance().wuxingText(qimen::WuXing::Wood);
    return Theme::instance().textTertiary();
}
} // namespace

JinKouView::JinKouView(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setMinimumHeight(520);
    setAccessibleName(QStringLiteral("金口诀盘"));
    connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
}

void JinKouView::setPan(const qimen::JinKouPan* pan) {
    if (pan) {
        pan_ = *pan;
    } else {
        pan_.reset();
    }
    updateGeometry();
    update();
}

QSize JinKouView::sizeHint() const {
    const int cell = 96;
    return {cell * 4 + 16, 56 + cell * 4 + 96};
}

void JinKouView::drawMixedLine(QPainter& painter, const QRectF& rect, const QString& value,
                               const QString& mark, bool yong) {
    const QFont value_font = Theme::instance().uiFont(12);
    const QFont mark_font = Theme::instance().uiFont(10);
    const QFontMetricsF value_fm(value_font);
    const QFontMetricsF mark_fm(mark_font);
    QString mark_text = mark;
    if (yong) mark_text += QStringLiteral("用");

    qreal total = 0;
    for (QChar ch : value) total += value_fm.horizontalAdvance(QString(ch));
    total += value.isEmpty() ? 0 : 4;
    total += mark_fm.horizontalAdvance(mark_text);
    qreal x = rect.center().x() - total / 2.0;
    const qreal baseline = rect.center().y() + (value_fm.ascent() - value_fm.descent()) / 2.0;

    painter.setFont(value_font);
    for (QChar ch : value) {
        const auto cp = ch.unicode();
        const auto wx = app::wuxing_lookup::of(cp);
        painter.setPen(wx == qimen::WuXing::None ? Theme::instance().textPrimary()
                                                 : Theme::instance().wuxingText(wx));
        const QString glyph(ch);
        painter.drawText(QPointF(x, baseline), glyph);
        x += value_fm.horizontalAdvance(glyph);
    }
    x += value.isEmpty() ? 0 : 4;
    painter.setFont(mark_font);
    painter.setPen(mark_color(mark));
    painter.drawText(QPointF(x, baseline), mark_text);
}

void JinKouView::drawCell(QPainter& painter, const QRectF& rect, int di_fen) {
    if (!pan_ || di_fen < 0 || di_fen >= static_cast<int>(pan_->houses.size())) return;
    const auto& h = pan_->houses[static_cast<std::size_t>(di_fen)];
    const QRectF body = rect.adjusted(4, 4, -4, -4);
    painter.setPen(QPen(Theme::instance().border(), 1.0));
    painter.setBrush(Theme::instance().surface());
    painter.drawRoundedRect(body, 6, 6);

    const qreal row_h = body.height() / 4.0;
    const auto line = [&](int index, const QString& value, const QString& mark, bool yong) {
        drawMixedLine(painter,
                      QRectF(body.left(), body.top() + row_h * index, body.width(), row_h),
                      value, mark, yong);
    };
    line(0, QString::fromStdString(h.ren_yuan), QString::fromStdString(h.ren_wang_shuai), false);
    line(1, QString::fromStdString(h.gui_gan_zhi), QString::fromStdString(h.gui_wang_shuai),
         h.yong_wei == 2);
    line(2, QString::fromStdString(h.jiang_gan_zhi), QString::fromStdString(h.jiang_wang_shuai),
         h.yong_wei == 3);
    line(3, QString::fromStdString(h.di_fen_zhi), QString::fromStdString(h.di_fen_wang_shuai),
         false);
}

void JinKouView::drawCenter(QPainter& painter, const QRectF& rect) {
    if (!pan_) return;
    const auto& cur = pan_->current();
    painter.setPen(QPen(Theme::instance().border(), 1.0));
    painter.setBrush(Theme::instance().surface());
    painter.drawRoundedRect(rect, 6, 6);
    const QRectF body = rect.adjusted(8, 8, -8, -8);
    const qreal row_h = body.height() / 4.0;
    const auto row = [&](int index, const QString& label, const QString& value,
                         const QString& mark, bool yong) {
        const QRectF line_rect(body.left(), body.top() + row_h * index, body.width(), row_h);
        const QFont label_font = Theme::instance().uiFont(11);
        painter.setFont(label_font);
        painter.setPen(Theme::instance().gold());
        painter.drawText(line_rect, Qt::AlignLeft | Qt::AlignVCenter, label);
        drawMixedLine(painter, line_rect.adjusted(28, 0, -32, 0), value, mark, yong);
    };
    row(0, QStringLiteral("人元"), QString::fromStdString(cur.ren_yuan),
        QString::fromStdString(cur.ren_wang_shuai), false);
    row(1, QStringLiteral("贵神"), QString::fromStdString(cur.gui_gan_zhi),
        QString::fromStdString(cur.gui_wang_shuai), cur.yong_wei == 2);
    row(2, QStringLiteral("将神"), QString::fromStdString(cur.jiang_gan_zhi),
        QString::fromStdString(cur.jiang_wang_shuai), cur.yong_wei == 3);
    row(3, QStringLiteral("地分"), QString::fromStdString(cur.di_fen_zhi),
        QString::fromStdString(cur.di_fen_wang_shuai), false);
}

void JinKouView::drawHeader(QPainter& painter, qreal top, qreal width) {
    if (!pan_) return;
    const auto& theme = Theme::instance();
    painter.setFont(theme.uiFont(11));
    painter.setPen(theme.textSecondary());
    painter.drawText(QRectF(4, top, width - 8, 16), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("月将 %1 · %2 · 贵人 %3（%4）")
                         .arg(QString::fromStdString(pan_->yue_jiang),
                              QString::fromStdString(pan_->yue_jiang_name),
                              QString::fromStdString(pan_->gui_ren_zhi),
                              QString::fromStdString(pan_->gui_ren_dir)));
    const auto& cur = pan_->current();
    painter.setFont(theme.uiFont(12));
    painter.setPen(theme.theme());
    painter.drawText(QPointF(4, top + 34), QStringLiteral("当前课"));
    painter.setPen(theme.textSecondary());
    const QString text = QStringLiteral("人元 %1　贵神 %2　将神 %3　地分 %4　用位 %5")
                             .arg(QString::fromStdString(cur.ren_yuan),
                                  QString::fromStdString(cur.gui_gan_zhi),
                                  QString::fromStdString(cur.jiang_gan_zhi),
                                  QString::fromStdString(cur.di_fen_zhi))
                             .arg(cur.yong_wei);
    painter.drawText(QRectF(56, top + 18, width - 60, 16),
                     Qt::AlignLeft | Qt::AlignVCenter, text);
}

void JinKouView::drawFooter(QPainter& painter, qreal top, qreal width) {
    if (!pan_) return;
    const auto& theme = Theme::instance();
    qreal y = top;
    painter.setFont(theme.uiFont(11));
    painter.setPen(theme.gold());
    if (!pan_->wu_dong.empty() || !pan_->san_dong.empty()) {
        QStringList dong;
        for (const auto& s : pan_->wu_dong) dong << QString::fromStdString(s);
        for (const auto& s : pan_->san_dong) dong << QString::fromStdString(s);
        painter.drawText(QRectF(4, y, width - 8, 16),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("五动三动：") + dong.join(QStringLiteral("、")));
        y += 18;
    }
    const auto& shen = pan_->shen_sha;
    if (!shen.shen_shi4[1].empty() || !shen.shen_shi4[4].empty()) {
        painter.setPen(theme.gold());
        painter.drawText(QPointF(4, y + 12), QStringLiteral("神煞"));
        y += 16;
        painter.setPen(theme.textPrimary());
        const std::array<QString, 4> names = {QStringLiteral("人元"), QStringLiteral("贵神"),
                                              QStringLiteral("将神"), QStringLiteral("地分")};
        for (int i = 1; i <= 4; ++i) {
            painter.drawText(QRectF(4, y, width - 8, 15),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             names[static_cast<std::size_t>(i - 1)] + QStringLiteral("：") +
                                 QString::fromStdString(shen.shen_shi4[static_cast<std::size_t>(i)]));
            y += 15;
        }
        if (!shen.si_sh.empty()) {
            painter.drawText(QPointF(4, y + 12),
                             QStringLiteral("四大空亡：") + QString::fromStdString(shen.si_sh));
        }
    }
}

void JinKouView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    if (!pan_) {
        painter.setPen(Theme::instance().textTertiary());
        painter.setFont(Theme::instance().uiFont(12));
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("当前盘型没有金口诀数据"));
        return;
    }

    const qreal header_h = 46.0;
    drawHeader(painter, 4, width());
    const int cell = qBound(64, int((width() - 16) / 4), 96);
    const qreal grid_w = cell * 4.0;
    const qreal left = (width() - grid_w) / 2.0;
    const qreal top = header_h + 8.0;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            const int di = kLayout[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
            if (di < 0) continue;
            drawCell(painter,
                     QRectF(left + c * cell, top + r * cell, cell, cell), di);
        }
    }
    drawCenter(painter, QRectF(left + cell, top + cell, cell * 2, cell * 2));
    drawFooter(painter, top + grid_w + 12, width());
}

void JinKouView::mouseReleaseEvent(QMouseEvent* event) {
    if (!pan_ || event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    const qreal header_h = 46.0;
    const int cell = qBound(64, int((width() - 16) / 4), 96);
    const qreal grid_w = cell * 4.0;
    const qreal left = (width() - grid_w) / 2.0;
    const qreal top = header_h + 8.0;
    const QPointF pos = event->position();
    if (pos.x() < left || pos.x() >= left + grid_w || pos.y() < top ||
        pos.y() >= top + grid_w) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    const int col = int((pos.x() - left) / cell);
    const int row = int((pos.y() - top) / cell);
    const int di = kLayout[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
    if (di >= 0) emit houseClicked(di);
    QWidget::mouseReleaseEvent(event);
}
