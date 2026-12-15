#include "screen_fit.h"

#include <QGuiApplication>
#include <QScreen>
#include <QWidget>

namespace qimen::ui {
namespace {

constexpr int kHorizontalReserve = 24;
constexpr int kVerticalReserve = 48;

QSize available_cap(const QRect& available) {
    return {qMax(320, available.width() - kHorizontalReserve),
            qMax(240, available.height() - kVerticalReserve)};
}

}  // namespace

WindowFit fit_window_to_available(const QSize& current, const QSize& minimum,
                                  const QRect& available) {
    if (available.width() <= 0 || available.height() <= 0) {
        return {minimum, current};
    }
    const QSize cap = available_cap(available);
    const QSize clamped_min(qMin(minimum.width(), cap.width()),
                            qMin(minimum.height(), cap.height()));
    QSize target = current.boundedTo(cap).expandedTo(clamped_min);
    return {clamped_min, target};
}

QSize fit_dialog_size(const QSize& preferred, const QRect& available) {
    if (available.width() <= 0 || available.height() <= 0) return preferred;
    return preferred.boundedTo(available_cap(available));
}

void fit_dialog_to_available(QWidget* dialog, const QSize& preferred,
                             const QRect& available) {
    if (!dialog) return;
    dialog->resize(fit_dialog_size(preferred, available));
}

void fit_dialog_to_screen(QWidget* dialog, const QSize& preferred) {
    if (!dialog) return;
    const QScreen* screen = dialog->screen();
    if (!screen) screen = QGuiApplication::primaryScreen();
    if (!screen) return;
    fit_dialog_to_available(dialog, preferred, screen->availableGeometry());
}

}  // namespace qimen::ui
