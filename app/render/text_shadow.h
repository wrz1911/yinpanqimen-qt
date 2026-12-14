// 文字模糊阴影（共享实现，header-only）。
//
// 为什么需要它：KOS/NextKDE 用 QML MultiEffect 做「虚浮感」阴影，Qt Widgets
// 没有等价物。实测结论：
//   - Qt 富文本视图不支持 text-shadow（完全无效）；
//   - QGraphicsDropShadowEffect 是像素制模糊，34px 文字上几乎看不见，
//     且高 DPI 下慢 10–16 倍；
//   - 逐像素 box blur 14.6 ms/字，不可用。
// 采用下采样/上采样近似高斯模糊 + 缓存：生成 0.39 ms/字，缓存命中 0.003 ms/字。
#pragma once

#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QString>

namespace textshadow {

// 生成单个文字的模糊层（按 dpr 渲染物理像素，并标记 dpr）。
inline QImage blurredText(const QString& text, const QFont& font, int radius, int alpha,
                          qreal dpr) {
    const QFontMetricsF fm(font);
    const int pad = radius * 2 + 2;
    const qreal w = fm.horizontalAdvance(text) + pad * 2;
    const qreal h = fm.height() + pad * 2;
    QImage img(qMax(1, qRound(w * dpr)), qMax(1, qRound(h * dpr)),
               QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);
    {
        QPainter p(&img);
        p.setRenderHint(QPainter::TextAntialiasing, true);
        p.setFont(font);
        p.setPen(QColor(0, 0, 0, alpha));
        p.drawText(QPointF(pad, pad + fm.ascent()), text);
    }
    // 下采样再上采样 = 近似模糊；factor 越大扩散越广。
    const int factor = qMax(2, radius);
    const QImage small = img.scaled(qMax(1, img.width() / factor),
                                    qMax(1, img.height() / factor),
                                    Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QImage out = small.scaled(img.width(), img.height(),
                              Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    out.setDevicePixelRatio(dpr);
    return out;
}

struct Key {
    QString text;
    int px = 0;
    int weight = 0;
    int radius = 0;
    int alpha = 0;
    int dpr100 = 100;
    bool operator==(const Key& o) const {
        return text == o.text && px == o.px && weight == o.weight && radius == o.radius &&
               alpha == o.alpha && dpr100 == o.dpr100;
    }
};

inline uint qHash(const Key& k, uint seed = 0) {
    return qHash(k.text, seed) ^ uint(k.px * 31 + k.weight * 17 + k.radius * 7 + k.alpha) ^
           uint(k.dpr100);
}

// 画带模糊阴影的文字：阴影层向下偏移 offset、扩散 radius。
// 字号 < minPx 时不加阴影（缩略图小字会糊成一团）。
inline void drawText(QPainter& painter, const QPointF& pos, const QString& text,
                     const QColor& color, int radius, int alpha, int offset,
                     int minPx = 12) {
    const int px = painter.font().pixelSize();
    if (px >= minPx && alpha > 0 && radius > 0) {
        static QHash<Key, QImage> cache;
        const qreal dpr = painter.device() ? painter.device()->devicePixelRatioF() : 1.0;
        const Key key{text, px, int(painter.font().weight()), radius, alpha, qRound(dpr * 100)};
        auto it = cache.find(key);
        if (it == cache.end()) {
            if (cache.size() > 800) cache.clear();  // 字符集有限，正常不会触发
            it = cache.insert(key, blurredText(text, painter.font(), radius, alpha, dpr));
        }
        const QFontMetricsF fm(painter.font());
        const int pad = radius * 2 + 2;
        painter.drawImage(QPointF(pos.x() - pad, pos.y() - fm.ascent() - pad + offset), *it);
    }
    painter.setPen(color);
    painter.drawText(pos, text);
}

}  // namespace textshadow
