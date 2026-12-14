#pragma once

#include <QAbstractScrollArea>
#include <QPair>
#include <QString>
#include <QTextLayout>
#include <QVector>

#include <memory>
#include <vector>

#include "native_document.h"

// 纯 C++ 文本视图：UiDocument -> QTextLayout -> QPainter。
class NativeTextView : public QAbstractScrollArea {
    Q_OBJECT
public:
    explicit NativeTextView(QWidget* parent = nullptr);

    void setDocument(UiDocument document);
    const UiDocument& document() const { return document_; }

    // 内容四周留白；对话框用 18–24px，侧栏用 8px。
    void setContentMargin(int px);
    int contentMargin() const { return content_margin_; }

signals:
    void linkActivated(const QString& href);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    struct LinkRange {
        int start = 0;
        int length = 0;
        QString href;
    };
    struct BlockLayout {
        std::unique_ptr<QTextLayout> layout;
        qreal y = 0;
        qreal height = 0;
        int indent = 0;
        QVector<LinkRange> links;
    };

    void rebuild();
    void updateScrollRange();

    UiDocument document_;
    std::vector<BlockLayout> blocks_;
    int content_height_ = 0;
    int content_margin_ = 8;
};
