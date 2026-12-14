#include "native_tab_view.h"

#include <QStackedLayout>
#include <QVBoxLayout>

#include "native_tab_bar.h"

NativeTabView::NativeTabView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    bar_ = new NativeTabBar(this);
    layout->addWidget(bar_);
    host_ = new QWidget(this);
    stack_ = new QStackedLayout(host_);
    stack_->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(host_, 1);
    connect(bar_, &NativeTabBar::tabClicked, this, &NativeTabView::setCurrentIndex);
}

int NativeTabView::addTab(QWidget* page, const QString& title) {
    if (!page) return -1;
    const int index = static_cast<int>(pages_.size());
    pages_.append(Page{page, title, true});
    order_.append(index);
    stack_->addWidget(page);
    if (current_ < 0) {
        current_ = index;
        stack_->setCurrentIndex(index);
        refreshBar();
        emit currentChanged(index);
    } else {
        refreshBar();
    }
    return index;
}

void NativeTabView::setTabText(int index, const QString& title) {
    if (index < 0 || index >= pages_.size()) return;
    pages_[index].title = title;
    refreshBar();
}

void NativeTabView::setTabVisible(int index, bool visible) {
    if (index < 0 || index >= pages_.size()) return;
    if (pages_[index].visible == visible) return;
    pages_[index].visible = visible;
    if (!visible && current_ == index) {
        for (int i = 0; i < pages_.size(); ++i) {
            if (pages_[i].visible) {
                setCurrentIndex(i);
                return;
            }
        }
    }
    refreshBar();
}

bool NativeTabView::isTabVisible(int index) const {
    if (index < 0 || index >= pages_.size()) return false;
    return pages_[index].visible;
}

void NativeTabView::moveTab(int from, int to) {
    const int position = order_.indexOf(from);
    if (position < 0 || to < 0 || to >= order_.size()) return;
    if (position == to) return;
    const int page = order_.takeAt(position);
    order_.insert(to, page);
    refreshBar();
}

int NativeTabView::count() const {
    return static_cast<int>(pages_.size());
}

QWidget* NativeTabView::widget(int index) const {
    if (index < 0 || index >= pages_.size()) return nullptr;
    return pages_[index].widget;
}

int NativeTabView::indexOf(QWidget* page) const {
    for (int i = 0; i < pages_.size(); ++i) {
        if (pages_[i].widget == page) return i;
    }
    return -1;
}

int NativeTabView::currentIndex() const {
    return current_;
}

void NativeTabView::setCurrentIndex(int index) {
    if (index < 0 || index >= pages_.size()) return;
    const bool changed = current_ != index;
    current_ = index;
    stack_->setCurrentIndex(index);
    bar_->setCurrentPage(index);
    if (changed) emit currentChanged(index);
}

QWidget* NativeTabView::currentWidget() const {
    if (current_ < 0 || current_ >= pages_.size()) return nullptr;
    return pages_[current_].widget;
}

void NativeTabView::setCurrentWidget(QWidget* page) {
    const int index = indexOf(page);
    if (index >= 0) setCurrentIndex(index);
}

void NativeTabView::refreshBar() {
    QVector<NativeTabBar::Item> items;
    items.reserve(order_.size());
    for (const int page : order_) {
        items.append(NativeTabBar::Item{page, pages_[page].title, pages_[page].visible});
    }
    bar_->setItems(items);
    bar_->setCurrentPage(current_);
}
