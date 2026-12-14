// 阴盘奇门遁甲 · L2 文本栈原型
//
// 目的：用 HarfBuzz shaping + FreeType 光栅 + LRU 字形缓存渲染中文，
// 与现有 QTextLayout 同文同字体对比清晰度与耗时。
// 本程序是开发期工具，不进入主程序运行时依赖。
//
// 用法：
//   native_text_probe [--output out.png] [--size 14] [--width 640]
//                     [--font "Noto Sans CJK SC"] [--hinting light|normal|none]
//                     [--iterations 100]

#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QStringList>
#include <QTextLayout>
#include <QTextOption>
#include <QElapsedTimer>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <hb-ft.h>
#include <hb.h>

namespace {

constexpr int kMargin = 16;

struct CachedGlyph {
    QImage image;
    int left = 0;
    int top = 0;
    int advance = 0;  // 26.6
};

struct Stats {
    qint64 shape_us = 0;
    qint64 cold_us = 0;
    qint64 warm_total_us = 0;
    int iterations = 0;
    int cache_hits = 0;
    int cache_misses = 0;
    int cache_entries = 0;
    qint64 cache_bytes = 0;
};

struct FontFile {
    std::string path;
    int index = 0;
};

bool find_font(const char* family, FontFile& out) {
    FcInit();
    FcPattern* pattern = FcNameParse(reinterpret_cast<const FcChar8*>(family));
    if (!pattern) return false;
    FcConfigSubstitute(nullptr, pattern, FcMatchPattern);
    FcDefaultSubstitute(pattern);
    FcResult result = FcResultNoMatch;
    FcPattern* match = FcFontMatch(nullptr, pattern, &result);
    bool ok = false;
    if (match) {
        FcChar8* file = nullptr;
        int index = 0;
        if (FcPatternGetString(match, FC_FILE, 0, &file) == FcResultMatch) {
            out.path = reinterpret_cast<const char*>(file);
            FcPatternGetInteger(match, FC_INDEX, 0, &index);
            out.index = index;
            ok = true;
        }
        FcPatternDestroy(match);
    }
    FcPatternDestroy(pattern);
    return ok;
}

class FreeTypeRenderer {
public:
    FreeTypeRenderer(const FontFile& file, int px, int hinting) : px_(px) {
        if (FT_Init_FreeType(&ft_) != 0) {
            std::fprintf(stderr, "FT_Init_FreeType failed\n");
            std::exit(2);
        }
        if (FT_New_Face(ft_, file.path.c_str(), file.index, &face_) != 0) {
            std::fprintf(stderr, "FT_New_Face failed: %s\n", file.path.c_str());
            std::exit(2);
        }
        FT_Set_Pixel_Sizes(face_, 0, static_cast<FT_UInt>(px));
        load_flags_ = FT_LOAD_RENDER | hinting_flags(hinting);
        hb_font_ = hb_ft_font_create_referenced(face_);
        hb_font_set_scale(hb_font_, px * 64, px * 64);
        hb_ft_font_set_load_flags(hb_font_, hinting_flags(hinting));
    }

    ~FreeTypeRenderer() {
        hb_font_destroy(hb_font_);
        FT_Done_Face(face_);
        FT_Done_FreeType(ft_);
    }

    FreeTypeRenderer(const FreeTypeRenderer&) = delete;
    FreeTypeRenderer& operator=(const FreeTypeRenderer&) = delete;

    int ascender() const { return face_->size->metrics.ascender >> 6; }
    int line_height() const { return face_->size->metrics.height >> 6; }
    int px() const { return px_; }
    const Stats& stats() const { return stats_; }
    Stats& stats() { return stats_; }

    void shape_only(const QString& line) {
        const QByteArray utf8 = line.toUtf8();
        hb_buffer_t* buffer = hb_buffer_create();
        hb_buffer_add_utf8(buffer, utf8.constData(), utf8.size(), 0, utf8.size());
        hb_buffer_guess_segment_properties(buffer);
        hb_shape(hb_font_, buffer, nullptr, 0);
        hb_buffer_destroy(buffer);
    }

    QImage render(const QStringList& lines, int width, int height) {
        QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const int advance_line = line_height();
        int baseline = kMargin + ascender();
        const int right = width - kMargin;

        for (const QString& line : lines) {
            if (line.isEmpty()) {
                baseline += advance_line;
                continue;
            }
            const QByteArray utf8 = line.toUtf8();
            hb_buffer_t* buffer = hb_buffer_create();
            hb_buffer_add_utf8(buffer, utf8.constData(), utf8.size(), 0, utf8.size());
            hb_buffer_guess_segment_properties(buffer);
            hb_shape(hb_font_, buffer, nullptr, 0);
            unsigned int count = 0;
            const hb_glyph_info_t* infos = hb_buffer_get_glyph_infos(buffer, &count);
            const hb_glyph_position_t* positions = hb_buffer_get_glyph_positions(buffer, &count);

            qreal pen_x = kMargin;
            for (unsigned int i = 0; i < count; ++i) {
                const int advance = positions[i].x_advance;
                if (pen_x + advance / 64.0 > right && pen_x > kMargin) {
                    pen_x = kMargin;
                    baseline += advance_line;
                }
                const CachedGlyph& glyph = load(infos[i].codepoint);
                if (!glyph.image.isNull()) {
                    const qreal x = pen_x + positions[i].x_offset / 64.0 + glyph.left;
                    const qreal y = baseline - glyph.top;
                    painter.drawImage(QPointF(x, y), glyph.image);
                }
                pen_x += advance / 64.0;
            }
            hb_buffer_destroy(buffer);
            baseline += advance_line;
        }
        return image;
    }

private:
    static FT_Int32 hinting_flags(int hinting) {
        switch (hinting) {
            case 1: return FT_LOAD_TARGET_NORMAL;
            case 2: return FT_LOAD_NO_HINTING;
            default: return FT_LOAD_TARGET_LIGHT;
        }
    }
    const CachedGlyph& load(unsigned int glyph) {
        const quint64 key = (static_cast<quint64>(glyph) << 32) |
                            static_cast<quint32>(load_flags_);
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            ++stats_.cache_hits;
            return *it;
        }
        ++stats_.cache_misses;
        if (FT_Load_Glyph(face_, glyph, load_flags_) != 0) {
            static const CachedGlyph empty;
            return empty;
        }
        FT_GlyphSlot slot = face_->glyph;
        CachedGlyph cached;
        cached.advance = slot->advance.x;
        if (slot->bitmap.width > 0 && slot->bitmap.rows > 0) {
            QImage bitmap(static_cast<int>(slot->bitmap.width),
                          static_cast<int>(slot->bitmap.rows),
                          QImage::Format_ARGB32_Premultiplied);
            bitmap.fill(Qt::transparent);
            for (unsigned int y = 0; y < slot->bitmap.rows; ++y) {
                QRgb* row = reinterpret_cast<QRgb*>(bitmap.scanLine(static_cast<int>(y)));
                for (unsigned int x = 0; x < slot->bitmap.width; ++x) {
                    const unsigned int alpha = pixel_alpha(slot->bitmap, x, y);
                    row[x] = qRgba(0, 0, 0, static_cast<int>(alpha));
                }
            }
            cached.image = bitmap;
            cached.left = slot->bitmap_left;
            cached.top = slot->bitmap_top;
            stats_.cache_bytes += bitmap.sizeInBytes();
        }
        ++stats_.cache_entries;
        return *cache_.insert(key, cached);
    }

    static unsigned int pixel_alpha(const FT_Bitmap& bitmap, unsigned int x, unsigned int y) {
        switch (bitmap.pixel_mode) {
            case FT_PIXEL_MODE_GRAY:
                return bitmap.buffer[y * bitmap.pitch + x];
            case FT_PIXEL_MODE_MONO: {
                const unsigned char byte = bitmap.buffer[y * bitmap.pitch + x / 8];
                return (byte & (0x80 >> (x % 8))) ? 255 : 0;
            }
            default:
                return 0;
        }
    }

    FT_Library ft_ = nullptr;
    FT_Face face_ = nullptr;
    hb_font_t* hb_font_ = nullptr;
    int px_ = 0;
    FT_Int32 load_flags_ = 0;
    QHash<quint64, CachedGlyph> cache_;
    Stats stats_;
};

QImage render_qt(const QStringList& lines, int width, int height, const QString& family, int px) {
    QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    QFont font(family);
    font.setPixelSize(px);
    painter.setFont(font);

    qreal y = kMargin;
    for (const QString& line : lines) {
        if (line.isEmpty()) {
            y += QFontMetricsF(font).height();
            continue;
        }
        QTextLayout layout(line, font);
        QTextOption option;
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        layout.setTextOption(option);
        layout.beginLayout();
        for (;;) {
            QTextLine text_line = layout.createLine();
            if (!text_line.isValid()) break;
            text_line.setLineWidth(width - kMargin * 2);
            text_line.setPosition(QPointF(kMargin, y));
            y += text_line.height();
        }
        layout.endLayout();
        layout.draw(&painter, QPointF(0, 0));
        y += 4;
    }
    return image;
}

int parse_int(const char* value, int fallback) {
    if (!value) return fallback;
    char* end = nullptr;
    const long parsed = std::strtol(value, &end, 10);
    return end != value ? static_cast<int>(parsed) : fallback;
}

}  // namespace

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);

    QString output = QStringLiteral("native-text-compare.png");
    int px = 14;
    int width = 640;
    int iterations = 100;
    QString family = QStringLiteral("Noto Sans CJK SC");
    int hinting = 0;  // 0 = light, 1 = normal, 2 = none
    QString text = QStringLiteral(
        "阴盘奇门遁甲 · 六盘同参\n"
        "时盘 刻盘 心盘 山向 穿壬 命理\n"
        "阳遁四局 · 天乙值符 · 休门在坎一宫\n"
        "0123456789 · ABC · 天地玄黄");

    for (int i = 1; i + 1 < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--output") output = QString::fromUtf8(argv[i + 1]);
        else if (arg == "--size") px = parse_int(argv[i + 1], px);
        else if (arg == "--width") width = parse_int(argv[i + 1], width);
        else if (arg == "--iterations") iterations = parse_int(argv[i + 1], iterations);
        else if (arg == "--font") family = QString::fromUtf8(argv[i + 1]);
        else if (arg == "--hinting") {
            const std::string value = argv[i + 1];
            if (value == "normal") hinting = 1;
            else if (value == "none") hinting = 2;
            else hinting = 0;
        } else if (arg == "--text") {
            text = QString::fromUtf8(argv[i + 1]);
        }
    }
    if (iterations < 1) iterations = 1;

    FontFile found;
    if (!find_font(family.toUtf8().constData(), found)) {
        std::fprintf(stderr, "font not found: %s\n", family.toUtf8().constData());
        return 2;
    }

    const QStringList lines = text.split(QLatin1Char('\n'));
    const int estimated_height = kMargin * 2 + static_cast<int>(lines.size()) * (px * 2 + 8);
    const int height = qMax(120, estimated_height);

    FreeTypeRenderer renderer(found, px, hinting);
    Stats& stats = renderer.stats();

    QElapsedTimer timer;
    timer.start();
    QImage ft_image = renderer.render(lines, width, height);
    stats.cold_us = timer.nsecsElapsed() / 1000;

    timer.restart();
    for (int i = 0; i < iterations; ++i) {
        for (const QString& line : lines) renderer.shape_only(line);
    }
    const qint64 shape_total_us = timer.nsecsElapsed() / 1000;

    timer.restart();
    for (int i = 0; i < iterations; ++i) {
        QImage warm = renderer.render(lines, width, height);
        (void)warm;
    }
    stats.warm_total_us = timer.nsecsElapsed() / 1000;
    stats.iterations = iterations;

    timer.restart();
    for (int i = 0; i < iterations; ++i) {
        QImage base = render_qt(lines, width, height, family, px);
        (void)base;
    }
    const qint64 qt_total_us = timer.nsecsElapsed() / 1000;

    // 预布局后只 draw：对应 NativeTextView 复用 QTextLayout 的路径。
    QFont draw_font(family);
    draw_font.setPixelSize(px);
    std::vector<std::unique_ptr<QTextLayout>> cached_layouts;
    {
        qreal y = kMargin;
        for (const QString& line : lines) {
            if (line.isEmpty()) {
                y += QFontMetricsF(draw_font).height();
                continue;
            }
            auto layout = std::make_unique<QTextLayout>(line, draw_font);
            QTextOption option;
            option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            layout->setTextOption(option);
            layout->beginLayout();
            for (;;) {
                QTextLine text_line = layout->createLine();
                if (!text_line.isValid()) break;
                text_line.setLineWidth(width - kMargin * 2);
                text_line.setPosition(QPointF(kMargin, y));
                y += text_line.height();
            }
            layout->endLayout();
            y += 4;
            cached_layouts.push_back(std::move(layout));
        }
    }
    timer.restart();
    for (int i = 0; i < iterations; ++i) {
        QImage image(width, height, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        painter.setFont(draw_font);
        for (const auto& layout : cached_layouts) layout->draw(&painter, QPointF(0, 0));
    }
    const qint64 qt_draw_total_us = timer.nsecsElapsed() / 1000;

    const QImage qt_image = render_qt(lines, width, height, family, px);

    // 上下拼接对比图：上 HarfBuzz/FreeType，下 QTextLayout。
    const int label_height = 22;
    QImage combined(width, height * 2 + label_height * 2 + 8,
                    QImage::Format_ARGB32_Premultiplied);
    combined.fill(QColor(246, 244, 240));
    {
        QPainter painter(&combined);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        QFont label_font(family);
        label_font.setPixelSize(12);
        painter.setFont(label_font);
        painter.setPen(QColor(90, 86, 80));
        painter.drawText(8, 16, QStringLiteral("HarfBuzz + FreeType"));
        painter.drawImage(0, label_height, ft_image);
        painter.drawText(8, height + label_height * 2 + 4, QStringLiteral("QTextLayout"));
        painter.drawImage(0, height + label_height * 2 + 8, qt_image);
    }
    if (!combined.save(output)) {
        std::fprintf(stderr, "cannot save %s\n", output.toUtf8().constData());
        return 2;
    }

    const double cold_ms = stats.cold_us / 1000.0;
    const double warm_ms = stats.warm_total_us / 1000.0 / iterations;
    const double qt_ms = qt_total_us / 1000.0 / iterations;
    const QFontInfo info{QFont(family)};
    std::printf("font:        %s (index %d)\n", found.path.c_str(), found.index);
    std::printf("qt family:   %s\n", info.family().toUtf8().constData());
    std::printf("size:        %d px, hinting: %s\n", px,
                hinting == 1 ? "normal" : (hinting == 2 ? "none" : "light"));
    std::printf("glyph cache: %d entries, %lld KiB, hits %d / misses %d\n",
                stats.cache_entries, stats.cache_bytes / 1024, stats.cache_hits,
                stats.cache_misses);
    std::printf("cold render: %.3f ms\n", cold_ms);
    std::printf("shape only:  %.3f ms/iter (%d iters)\n",
                shape_total_us / 1000.0 / iterations, iterations);
    std::printf("warm render: %.3f ms/iter (%d iters)\n", warm_ms, iterations);
    std::printf("qtextlayout: %.3f ms/iter (%d iters)\n", qt_ms, iterations);
    std::printf("qt draw only: %.3f ms/iter (%d iters)\n",
                qt_draw_total_us / 1000.0 / iterations, iterations);
    std::printf("saved:       %s\n", output.toUtf8().constData());
    return 0;
}
