#include "mingli_view.h"

#include "theme.h"

#include <QAbstractTableModel>
#include <QHeaderView>
#include <QLabel>
#include <QStringList>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QTextCharFormat>
#include <QTextLayout>
#include <QTimer>
#include <QVBoxLayout>

#include <memory>
#include <vector>

namespace {
constexpr qreal kDefaultPad = 2.0;

struct LinkRange {
    int start = 0;
    int length = 0;
    QString href;
};

struct LayoutBlock {
    std::unique_ptr<QTextLayout> layout;
    qreal y = 0;
    qreal height = 0;
    int indent = 0;
    QVector<LinkRange> links;
};

struct CellLayout {
    std::vector<LayoutBlock> blocks;
    qreal height = 0;
    qreal pad_x = kDefaultPad;
    qreal pad_y = kDefaultPad;
};

CellLayout layout_cell(const MingLiCell& cell, qreal width, int base_px, qreal pad_x,
                       qreal pad_y) {
    CellLayout result;
    result.pad_x = pad_x;
    result.pad_y = pad_y;
    qreal cursor_y = 0;
    const qreal available = qMax(20.0, width - pad_x * 2);
    for (const auto& block : cell.content.blocks) {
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

        auto layout = std::make_unique<QTextLayout>(text, Theme::instance().uiFont(base_px));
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
        if (height <= 0.0) height = Theme::instance().uiFont(base_px).pixelSize() * 1.3;
        cursor_y = block_top + height + block.spacing_after;

        LayoutBlock out;
        out.layout = std::move(layout);
        out.y = block_top;
        out.height = height;
        out.indent = block.indent;
        out.links = links;
        result.blocks.push_back(std::move(out));
        result.height = cursor_y;
    }
    if (result.blocks.empty()) {
        result.height = Theme::instance().uiFont(base_px).pixelSize() * 1.3;
    }
    return result;
}

// 只提供行列/跨度；内容绘制完全交给 delegate。
class MingLiModel : public QAbstractTableModel {
public:
    explicit MingLiModel(MingLiTable table, QObject* parent = nullptr)
        : QAbstractTableModel(parent), table_(std::move(table)) {}

    int rowCount(const QModelIndex& = {}) const override { return table_.rows.size(); }
    int columnCount(const QModelIndex& = {}) const override { return table_.columns; }

    // delegate 负责绘制；这里保留纯文本角色，供屏幕阅读器/自动化/复制使用。
    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || (role != Qt::DisplayRole && role != Qt::AccessibleTextRole)) {
            return {};
        }
        const MingLiCell* cell = cellAt(index.row(), index.column());
        if (!cell) return {};
        QStringList lines;
        for (const auto& block : cell->content.blocks) {
            QString line;
            for (const auto& run : block.runs) line += run.text;
            lines.append(line);
        }
        return lines.join(QLatin1Char('\n'));
    }

    const MingLiTable& table() const { return table_; }
    const MingLiCell* cellAt(int row, int column) const {
        if (row < 0 || row >= table_.rows.size()) return nullptr;
        const auto& cells = table_.rows[static_cast<int>(row)];
        if (column < 0 || column >= cells.size()) return nullptr;
        return &cells[static_cast<int>(column)];
    }

private:
    MingLiTable table_;
};

// QTextLayout 单元格绘制：五行色/加粗/链接/选中顶线，均由 delegate 直接绘制。
class MingLiDelegate : public QStyledItemDelegate {
public:
    explicit MingLiDelegate(const MingLiTable& table, QObject* parent = nullptr)
        : QStyledItemDelegate(parent), table_(table) {}

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        auto* model = dynamic_cast<MingLiModel*>(const_cast<QAbstractItemModel*>(index.model()));
        if (!model) return;
        const MingLiCell* cell = model->cellAt(index.row(), index.column());
        if (!cell) return;

        const qreal pad_x = qMax(1.0, table_.pad_x);
        const qreal pad_y = qMax(1.0, table_.pad_y);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setRenderHint(QPainter::TextAntialiasing, true);

        if (cell->selected) {
            QColor wash = Theme::instance().theme();
            wash.setAlphaF(0.04);
            painter->fillRect(option.rect, wash);
            painter->setPen(QPen(Theme::instance().theme(), 1.5));
            painter->drawLine(option.rect.topLeft(), option.rect.topRight());
        }

        CellLayout layout = layout_cell(*cell, option.rect.width(), table_.font_px, pad_x,
                                        pad_y);
        painter->save();
        painter->translate(option.rect.topLeft() + QPointF(pad_x, pad_y));
        for (const auto& block : layout.blocks) {
            block.layout->draw(painter, QPointF(0, 0));
        }
        painter->restore();

        QColor line = Theme::instance().border();
        line.setAlphaF(0.5);
        painter->setPen(QPen(line, 1.0));
        painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        auto* model = dynamic_cast<MingLiModel*>(const_cast<QAbstractItemModel*>(index.model()));
        if (!model) return QSize(option.rect.width(), 24);
        const MingLiCell* cell = model->cellAt(index.row(), index.column());
        if (!cell) return QSize(option.rect.width(), 24);
        const int width = option.rect.width() > 20 ? option.rect.width() : 200;
        CellLayout layout = layout_cell(*cell, width, table_.font_px,
                                        qMax(1.0, table_.pad_x), qMax(1.0, table_.pad_y));
        return QSize(option.rect.width(), qCeil(layout.height + 2 * table_.pad_y));
    }

    QString hrefAt(const QModelIndex& index, const QRect& rect, QPointF pos) const {
        auto* model = dynamic_cast<MingLiModel*>(const_cast<QAbstractItemModel*>(index.model()));
        if (!model) return {};
        const MingLiCell* cell = model->cellAt(index.row(), index.column());
        if (!cell) return {};
        // 有些单元格没有逐 run 链接，而是整格 link（例如流月/大运）；
        // 这种格子点击任意位置都应生效。
        if (!cell->link.isEmpty()) return cell->link;
        const qreal pad_x = qMax(1.0, table_.pad_x);
        const qreal pad_y = qMax(1.0, table_.pad_y);
        CellLayout layout = layout_cell(*cell, rect.width(), table_.font_px, pad_x, pad_y);
        const QPointF local = pos - rect.topLeft() - QPointF(pad_x, pad_y);
        for (const auto& block : layout.blocks) {
            if (local.y() < block.y || local.y() > block.y + block.height) continue;
            for (int i = 0; i < block.layout->lineCount(); ++i) {
                const QTextLine line = block.layout->lineAt(i);
                if (local.y() < line.y() || local.y() > line.y() + line.height()) continue;
                const int cursor = line.xToCursor(local.x() - block.indent);
                for (const auto& link : block.links) {
                    if (cursor >= link.start && cursor < link.start + link.length) {
                        return link.href;
                    }
                }
                return {};
            }
        }
        return {};
    }

private:
    const MingLiTable& table_;
};

} // namespace

MingLiView::MingLiView(QWidget* parent) : QScrollArea(parent) {
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QPalette surface = palette();
    surface.setColor(QPalette::Base, Qt::transparent);
    surface.setColor(QPalette::Window, Qt::transparent);
    setPalette(surface);
    setAutoFillBackground(false);
    content_ = new QWidget(this);
    content_->setAutoFillBackground(false);
    content_->setPalette(surface);
    layout_ = new QVBoxLayout(content_);
    layout_->setContentsMargins(6, 4, 6, 12);
    layout_->setSpacing(10);
    layout_->addStretch(1);
    setWidget(content_);
    connect(&Theme::instance(), &Theme::changed, this, [this] {
        for (auto* table : tables_) table->viewport()->update();
    });
}

void MingLiView::clear() {
    while (auto* item = layout_->takeAt(0)) {
        if (auto* widget = item->widget()) widget->deleteLater();
        delete item;
    }
    tables_.clear();
    layout_->addStretch(1);
}

void MingLiView::setTables(const MingLiTableSet& tables) {
    clear();
    if (tables.tables.isEmpty() && tables.notes.isEmpty()) {
        updateTableHeights();
        return;
    }

    const auto add_text = [&](const QString& text, const QColor& color) {
        auto* label = new QLabel(text, content_);
        label->setWordWrap(true);
        QPalette palette = label->palette();
        palette.setColor(QPalette::WindowText, color);
        label->setPalette(palette);
        layout_->insertWidget(layout_->count() - 1, label);
    };

    bool notes_added = false;
    for (int table_index = 0; table_index < tables.tables.size(); ++table_index) {
        const auto& source = tables.tables[static_cast<int>(table_index)];
        if (!source.caption.isEmpty()) {
            add_text(source.caption, Theme::instance().gold());
        }

        auto* view = new QTableView(content_);
        auto* model = new MingLiModel(source, view);
        auto* delegate = new MingLiDelegate(model->table(), view);
        view->setModel(model);
        view->setItemDelegate(delegate);
        view->setAccessibleName(source.caption.isEmpty() ? QStringLiteral("命理表")
                                                         : source.caption);
        view->setShowGrid(false);
        view->setFrameShape(QFrame::NoFrame);
        view->setSelectionMode(QAbstractItemView::NoSelection);
        view->setEditTriggers(QAbstractItemView::NoEditTriggers);
        view->setFocusPolicy(Qt::NoFocus);
        view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setWordWrap(true);
        view->setAutoFillBackground(false);
        view->viewport()->setAutoFillBackground(false);
        view->horizontalHeader()->hide();
        view->verticalHeader()->hide();
        view->horizontalHeader()->setMinimumSectionSize(18);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        view->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        QPalette palette = view->palette();
        palette.setColor(QPalette::Base, Qt::transparent);
        palette.setColor(QPalette::Window, Qt::transparent);
        view->setPalette(palette);
        view->viewport()->installEventFilter(this);

        for (int r = 0; r < model->rowCount(); ++r) {
            for (int c = 0; c < model->columnCount(); ++c) {
                const auto& cells = source.rows[static_cast<int>(r)];
                if (c >= cells.size()) continue;
                const auto& cell = cells[static_cast<int>(c)];
                if (cell.row_span > 1 || cell.col_span > 1) {
                    view->setSpan(r, c, cell.row_span, cell.col_span);
                }
            }
        }

        layout_->insertWidget(layout_->count() - 1, view);
        tables_.append(view);

        if (!notes_added && table_index == 0) {
            for (const auto& note : tables.notes) add_text(note, Theme::instance().textTertiary());
            notes_added = true;
        }
    }

    if (!notes_added) {
        for (const auto& note : tables.notes) add_text(note, Theme::instance().textTertiary());
    }
    QTimer::singleShot(0, this, [this] { updateTableHeights(); });
    QTimer::singleShot(50, this, [this] { updateTableHeights(); });
}

void MingLiView::updateTableHeights() {
    if (content_ && viewport() && viewport()->width() > 0) {
        content_->setFixedWidth(viewport()->width());
    }
    for (auto* table : tables_) {
        auto* model = dynamic_cast<MingLiModel*>(table->model());
        if (!model) continue;
        if (QWidget* parent = table->parentWidget()) {
            // content_ 的布局左右各有边距；这里必须扣掉，否则 QTableView
            // 会比可用宽度宽 2×margin，最后一列被侧栏裁切。
            const QMargins margins = layout_->contentsMargins();
            const int target = parent->width() - margins.left() - margins.right();
            if (target > 0 && table->width() != target) table->setFixedWidth(target);
        }
        const int columns = model->columnCount();
        const qreal ratio = model->table().label_ratio;
        if (columns >= 5 && ratio > 0.0) {
            auto* header = table->horizontalHeader();
            header->setSectionResizeMode(QHeaderView::Stretch);
            header->setSectionResizeMode(0, QHeaderView::Fixed);
            table->setColumnWidth(0, qMax(32, int(table->viewport()->width() * ratio)));
        }
        table->resizeRowsToContents();
        const int height = table->verticalHeader()->length() + 2;
        if (height > 0 && table->height() != height) table->setFixedHeight(height);
    }
}

bool MingLiView::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() != QEvent::MouseButtonRelease) {
        return QScrollArea::eventFilter(watched, event);
    }
    auto* mouse = static_cast<QMouseEvent*>(event);
    for (auto* table : tables_) {
        if (table->viewport() != watched) continue;
        const QModelIndex index = table->indexAt(mouse->position().toPoint());
        if (!index.isValid()) return false;
        auto* delegate = dynamic_cast<MingLiDelegate*>(table->itemDelegate());
        if (!delegate) return false;
        const QString href =
            delegate->hrefAt(index, table->visualRect(index), mouse->position());
        if (!href.isEmpty()) {
            emit linkActivated(href);
            return true;
        }
        return false;
    }
    return QScrollArea::eventFilter(watched, event);
}

void MingLiView::resizeEvent(QResizeEvent* event) {
    QScrollArea::resizeEvent(event);
    if (content_ && viewport() && viewport()->width() > 0) {
        content_->setFixedWidth(viewport()->width());
    }
    QTimer::singleShot(0, this, [this] { updateTableHeights(); });
}
