#include "native_text_view.h"

#include "theme.h"

#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextCharFormat>

NativeTextView::NativeTextView(QWidget* parent) : QAbstractScrollArea(parent) {
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::ClickFocus);
    connect(&Theme::instance(), &Theme::changed, this, [this] { rebuild(); });
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this] { viewport()->update(); });
}

void NativeTextView::setDocument(UiDocument document) {
    document_ = std::move(document);
    rebuild();
}

void NativeTextView::setContentMargin(int px) {
    content_margin_ = qBound(0, px, 64);
    rebuild();
}

void NativeTextView::rebuild() {
    blocks_.clear();
    const qreal margin = content_margin_;
    const qreal available = qMax(20.0, viewport()->width() - margin * 2);
    qreal cursor_y = margin;

    for (const auto& block : document_.blocks) {
        cursor_y += block.spacing_before;

        QString text;
        QVector<QTextLayout::FormatRange> formats;
        QVector<LinkRange> links;
        int position = 0;
        for (const auto& run : block.runs) {
            if (run.text.isEmpty()) continue;
            QTextCharFormat format;
            if (run.color.isValid()) format.setForeground(run.color);
            // 先设置字体：QTextCharFormat::setFont 会覆盖权重/下划线，
            // 因此 bold/underline 必须在字体之后写入。
            if (run.font_px > 0) {
                QFont font = Theme::instance().uiFont(run.font_px);
                format.setFont(font);
            }
            if (run.bold) format.setFontWeight(QFont::DemiBold);
            if (run.underline) format.setFontUnderline(true);
            QTextLayout::FormatRange range;
            range.start = position;
            range.length = static_cast<int>(run.text.size());
            range.format = format;
            formats.append(range);
            if (!run.link.isEmpty()) {
                links.append({position, static_cast<int>(run.text.size()), run.link});
            }
            text += run.text;
            position += run.text.size();
        }

        auto layout = std::make_unique<QTextLayout>(text, Theme::instance().uiFont(13));
        layout->setFormats(formats);

        const qreal block_top = cursor_y;
        qreal line_y = cursor_y;
        layout->beginLayout();
        forever {
            QTextLine line = layout->createLine();
            if (!line.isValid()) break;
            line.setLineWidth(qMax(20.0, available - block.indent));
            line.setPosition(QPointF(block.indent, line_y));
            line_y += line.height();
        }
        layout->endLayout();

        qreal height = line_y - block_top;
        if (height <= 0.0) height = Theme::instance().uiFont(13).pixelSize() * 1.4;
        cursor_y = block_top + height + block.spacing_after;

        BlockLayout block_layout;
        block_layout.layout = std::move(layout);
        block_layout.y = block_top;
        block_layout.height = height;
        block_layout.indent = block.indent;
        block_layout.links = links;
        blocks_.push_back(std::move(block_layout));
    }

    content_height_ = qCeil(cursor_y + margin);
    updateScrollRange();
    viewport()->update();
}

void NativeTextView::updateScrollRange() {
    auto* bar = verticalScrollBar();
    const int available = viewport()->height();
    bar->setRange(0, qMax(0, content_height_ - available));
    bar->setPageStep(qMax(1, available));
    bar->setSingleStep(qMax(1, 18));
    bar->setVisible(bar->maximum() > 0);
}

void NativeTextView::paintEvent(QPaintEvent*) {
    QPainter painter(viewport());
    painter.fillRect(viewport()->rect(), Theme::instance().card());
    const int offset = verticalScrollBar()->value();
    painter.translate(0, -offset);
    for (const auto& block : blocks_) {
        block.layout->draw(&painter, QPointF(content_margin_, 0));
    }
}

void NativeTextView::resizeEvent(QResizeEvent* event) {
    QAbstractScrollArea::resizeEvent(event);
    rebuild();
}

void NativeTextView::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const qreal y = event->position().y() + verticalScrollBar()->value();
        for (const auto& block : blocks_) {
            if (y < block.y || y > block.y + block.height) continue;
            for (int i = 0; i < block.layout->lineCount(); ++i) {
                const QTextLine line = block.layout->lineAt(i);
                if (y < line.y() || y > line.y() + line.height()) continue;
                const int cursor = line.xToCursor(
                    event->position().x() - content_margin_ - block.indent);
                for (const auto& link : block.links) {
                    if (cursor >= link.start && cursor < link.start + link.length) {
                        emit linkActivated(link.href);
                        return;
                    }
                }
                return;
            }
            return;
        }
    }
    QAbstractScrollArea::mouseReleaseEvent(event);
}
