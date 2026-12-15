#include "main_window.h"

#include "app_paths.h"
#include "screen_fit.h"
#include "detail_documents.h"
#include "services/app_limits.h"
#include "mingli_view.h"
#include "mingli_tables.h"
#include "pillar_strip.h"
#include "info_rows.h"
#include "info_strip.h"
#include "native_text_view.h"
#include "jinkou_view.h"
#include "tool_button.h"
#include "message_dialog.h"
#include "text_input_dialog.h"
#include "native_button_row.h"
#include "native_menu.h"
#include "native_list.h"
#include "native_tab_view.h"
#include "native_combo_box.h"

#include "nav_indicator.h"

#if defined(QIMEN_WAYLAND_VULKAN)
#include "wayland_vulkan_backdrop.h"
#endif
#include "software_backdrop.h"

#include "text_shadow.h"

#include <QApplication>
#include <stdexcept>
#include <utility>
#include <QAbstractItemView>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QButtonGroup>
#include <QDateTime>
#include <QAbstractSpinBox>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QDebug>
#include <QSettings>
#include <QShortcut>
#include <QResizeEvent>
#include <QShowEvent>
#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QPainter>
#include <QLabel>
#include <QPixmap>
#include <QLayoutItem>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
#include <QScrollBar>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QSpinBox>
#include <QSplitter>
#include <QSplitterHandle>
#include <QStringList>
#include <QPlainTextEdit>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QWindow>

#include <array>
#include <string>

#include "board_widget.h"
#include "session_controller.h"
#include "theme.h"
#include "time_selector.h"
#include "chuanren_dialog.h"
#include "detail_dialog.h"
#include "help_dialog.h"
#include "term_dialog.h"
#include "xinpan_dialog.h"

#include "qimen/constants/names.h"
#include "qimen/content/data.h"
#include "qimen/engine/bazi.h"
#include "qimen/engine/shanxiang.h"
#include "qimen/constants/wuxing.h"
#include "theme/wuxing_lookup.h"
#include "qimen/utf8.h"

namespace {

void set_panel_color(QWidget* widget, const QColor& color) {
    if (!widget) return;
    widget->setAutoFillBackground(true);
    QPalette palette = widget->palette();
    palette.setColor(QPalette::Window, color);
    widget->setPalette(palette);
}

void unify_spin_box(QSpinBox* spin) {
    if (!spin) return;
    if (auto* edit = spin->findChild<QLineEdit*>()) {
        edit->setFrame(false);
        edit->setAutoFillBackground(false);
        // 与 NativeComboBox 的左侧文字缩进对齐；右侧由箭头区自然让出。
        edit->setTextMargins(9, 0, 2, 0);
    }
}

class CardFrame : public QFrame {
public:
    using QFrame::QFrame;

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::instance().card());
        painter.drawRoundedRect(QRectF(rect()).adjusted(0, 0, -1, -1), 12, 12);
    }
};

// QSplitter 默认 handle 在透明/原生背景窗口里可能完全不绘制，
// 露出黑色底；这里用主题 Window 色填充，并画 1px 分隔线。
class ThemedSplitterHandle : public QSplitterHandle {
public:
    ThemedSplitterHandle(Qt::Orientation orientation, QSplitter* parent)
        : QSplitterHandle(orientation, parent) {
        connect(&Theme::instance(), &Theme::changed, this, [this] { update(); });
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect(), Theme::instance().window());
        painter.setPen(Theme::instance().border());
        if (orientation() == Qt::Horizontal) {
            const int x = width() / 2;
            painter.drawLine(x, 0, x, qMax(0, height() - 1));
        } else {
            const int y = height() / 2;
            painter.drawLine(0, y, qMax(0, width() - 1), y);
        }
    }
};

class ThemedSplitter : public QSplitter {
public:
    explicit ThemedSplitter(Qt::Orientation orientation, QWidget* parent = nullptr)
        : QSplitter(orientation, parent) {}

protected:
    QSplitterHandle* createHandle() override {
        return new ThemedSplitterHandle(orientation(), this);
    }
};

// 四柱干支自绘：QLabel 无法加文字阴影（Qt 不提供 text-shadow），
// 改为自绘双遍——先画正下方偏移的半透明墨色，再画原色。
class PillarChars : public QWidget {
public:
    PillarChars(const QStringList& chars, const QList<QColor>& colors, QWidget* parent,
                int pixel_size = 28)
        : QWidget(parent), chars_(chars), colors_(colors) {
        font_ = Theme::instance().uiFont(pixel_size, QFont::DemiBold);
        const QFontMetricsF fm(font_);
        setFixedSize(int(pixel_size * 1.7),
                     static_cast<int>(fm.height() * chars.size() + pixel_size * 0.43));
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        painter.setFont(font_);
        const QFontMetricsF fm(font_);
        const qreal line_h = fm.height() + 2.0;
        const Theme& theme = Theme::instance();
        for (int i = 0; i < chars_.size(); ++i) {
            const QString& ch = chars_.at(i);
            const qreal w = fm.horizontalAdvance(ch);
            const qreal x = (width() - w) / 2.0;
            const qreal baseline = 6.0 + fm.ascent() + i * line_h;
            const int px = painter.font().pixelSize();
            textshadow::drawText(painter, QPointF(x, baseline), ch,
                                 colors_.value(i, theme.textPrimary()),
                                 theme.textShadowBlur(px), theme.textShadowAlpha(px),
                                 theme.textShadowOffset(px));
        }
    }

private:
    QStringList chars_;
    QList<QColor> colors_;
    QFont font_;
};

// 导航图标：20pt 逻辑网格、统一线宽与圆头笔触，按设备像素比光栅化，
// 避免 HiDPI/Wayland 分数缩放下 20px 位图被放大发虚。
QPixmap panIconPixmap(qimen::PanType type, bool selected, qreal dpr) {
    const qreal scale = dpr > 0.0 ? dpr : 1.0;
    const int pixels = qRound(20.0 * scale);
    QPixmap pm(pixels, pixels);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(scale, scale);
    const QColor color =
        selected ? Theme::instance().textPrimary() : Theme::instance().textSecondary();
    p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    switch (type) {
        case qimen::PanType::Shi:
            p.drawEllipse(QRectF(3.5, 3.5, 13.0, 13.0));
            p.drawLine(QPointF(10.0, 10.0), QPointF(10.0, 6.4));
            p.drawLine(QPointF(10.0, 10.0), QPointF(13.1, 11.4));
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            p.drawEllipse(QPointF(10.0, 10.0), 1.1, 1.1);
            break;
        case qimen::PanType::Ke:
            p.drawLine(QPointF(5.2, 4.0), QPointF(14.8, 4.0));
            p.drawLine(QPointF(5.2, 16.0), QPointF(14.8, 16.0));
            p.drawPolyline(QPolygonF{QPointF(5.8, 4.6), QPointF(10.0, 10.0),
                                     QPointF(5.8, 15.4)});
            p.drawPolyline(QPolygonF{QPointF(14.2, 4.6), QPointF(10.0, 10.0),
                                     QPointF(14.2, 15.4)});
            break;
        case qimen::PanType::Xin:
            p.drawRoundedRect(QRectF(4.0, 4.0, 12.0, 12.0), 2.6, 2.6);
            p.drawLine(QPointF(4.0, 10.0), QPointF(16.0, 10.0));
            p.drawLine(QPointF(10.0, 4.0), QPointF(10.0, 16.0));
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            p.drawEllipse(QPointF(10.0, 10.0), 1.2, 1.2);
            break;
        case qimen::PanType::ShanXiang:
            p.drawPolyline(QPolygonF{QPointF(3.0, 16.0), QPointF(7.4, 6.6),
                                     QPointF(10.8, 11.0), QPointF(13.2, 7.4),
                                     QPointF(17.0, 16.0)});
            p.drawLine(QPointF(4.6, 16.0), QPointF(15.4, 16.0));
            break;
        case qimen::PanType::ChuanRen:
            p.drawLine(QPointF(4.0, 5.4), QPointF(16.0, 5.4));
            p.drawEllipse(QPointF(10.0, 10.0), 2.2, 2.2);
            p.drawLine(QPointF(4.0, 14.6), QPointF(16.0, 14.6));
            break;
        case qimen::PanType::MingLi:
            p.drawEllipse(QRectF(7.8, 3.4, 4.4, 4.4));
            p.drawArc(QRectF(4.6, 9.6, 10.8, 10.0), 25 * 16, 130 * 16);
            break;
    }
    pm.setDevicePixelRatio(scale);
    return pm;
}

QString panTypeName(qimen::PanType type) {
    return QString::fromUtf8(qimen::pan_type_display_name(type).data(),
                             static_cast<int>(qimen::pan_type_display_name(type).size()));
}

}  // namespace

MainWindow::MainWindow(bool software_backdrop, QWidget* parent)
    : QMainWindow(parent), software_backdrop_(software_backdrop) {
    controller_ = new SessionController(this);
    history_ = HistoryStore::load();
    buildUi();

    connect(controller_, &SessionController::chartChanged, this, &MainWindow::refreshChart);
    connect(controller_, &SessionController::selectionChanged, this,
            &MainWindow::onSelectionChanged);
    connect(controller_, &SessionController::notice, this, &MainWindow::onNotice);

    nav_->setCurrentRow(0);
    auto* save_shortcut = new QShortcut(QKeySequence::Save, this);
    connect(save_shortcut, &QShortcut::activated, this, &MainWindow::saveHistory);

    resize(1440, 920);
    const QSize collision_minimum = collisionFreeMinimumSize();
    if (!collision_minimum.isEmpty()) setMinimumSize(collision_minimum);
    setWindowTitle(QStringLiteral("阴盘奇门遁甲"));

    QSettings settings(qimen::paths::settingsFile(), QSettings::IniFormat);
    const int saved_theme =
        qBound(0, settings.value(QStringLiteral("theme"),
                                 std::to_underlying(Theme::instance().mode())).toInt(), 2);
    // 默认 Auto：跟随系统 dark/light，分别落到暗夜黑/象牙白。
    if (settings.contains(QStringLiteral("scheme"))) {
        settings.remove(QStringLiteral("scheme"));
    }
    if (saved_theme != std::to_underlying(Theme::instance().mode())) {
        Theme::instance().setMode(static_cast<Theme::Mode>(saved_theme));
    }
    const QByteArray geometry = settings.value(QStringLiteral("geometry")).toByteArray();
    if (!geometry.isEmpty()) restoreGeometry(geometry);
    if (splitter_) {
        const QByteArray state = settings.value(QStringLiteral("splitter")).toByteArray();
        if (!state.isEmpty()) splitter_->restoreState(state);
    }
    fitToScreen();
}

void MainWindow::fitToScreen() {
    // 离屏截图/冒烟测试保持固定尺寸，避免受虚拟屏幕尺寸影响。
    if (QGuiApplication::platformName() == QStringLiteral("offscreen")) return;

    QScreen* screen = QGuiApplication::screenAt(geometry().center());
    if (screen == nullptr) screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) return;
    const QRect available = screen->availableGeometry();
    if (available.width() <= 0 || available.height() <= 0) return;

    QSize current = size();
    if (mini_mode_) {
        // Mini 的宽度由顶栏内容决定；高度给 680，屏幕逻辑高不足时按 cap 收缩。
        int needed = 720;
        if (top_bar_ && top_bar_->layout()) {
            top_bar_->layout()->activate();
            needed = qMax(needed, top_bar_->layout()->sizeHint().width() + 24);
        }
        current = QSize(needed, 680);
    }
    // 元素碰撞检测：顶栏、信息条、侧栏与盘面容器的 layout 最小尺寸，
    // 就是所有可见元素互不重叠所需的尺寸；不再写死 1200×700。
    QSize desired_minimum = collisionFreeMinimumSize();
    if (desired_minimum.isEmpty()) {
        desired_minimum = mini_mode_ ? QSize(600, 560) : QSize(1200, 700);
    }

    // 给标题栏与任务栏留余量，避免 125%/150% 缩放下逻辑分辨率不足时溢出。
    // 最小尺寸也被 cap 钳住，避免 target.expandedTo(minimumSize()) 又把窗口顶出屏幕。
    const qimen::ui::WindowFit fit =
        qimen::ui::fit_window_to_available(current, desired_minimum, available);
    setMinimumSize(fit.minimum);
    if (windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen)) return;
    if (fit.size != size()) resize(fit.size);

    // 记忆尺寸/位置可能来自更大的屏幕；越界时重新居中。
    const QRect frame = geometry();
    if (frame.left() < available.left() || frame.top() < available.top() ||
        frame.right() > available.right() || frame.bottom() > available.bottom()) {
        move(available.center() - rect().center());
    }
}

QSize MainWindow::collisionFreeMinimumSize() const {
    QSize required;
    // 顶栏直接参与碰撞检测：分钟下拉与命理性别框曾在 1200 宽时被压到重叠。
    if (top_bar_ && top_bar_->layout()) {
        required.setWidth(qMax(required.width(),
                               top_bar_->layout()->minimumSize().width()));
    }
    if (centralWidget() && centralWidget()->layout()) {
        const QSize central = centralWidget()->layout()->minimumSize();
        required.setWidth(qMax(required.width(), central.width()));
        required.setHeight(qMax(required.height(), central.height()));
    }
    if (info_strip_) {
        required.setWidth(qMax(required.width(),
                               info_strip_->minimumWidthForNoCollision()));
    }
    return required;
}

void MainWindow::applyCollisionMinimumSize() {
    const QSize required = collisionFreeMinimumSize();
    if (required.isEmpty()) return;

    QSize minimum = required;
    QScreen* screen = QGuiApplication::screenAt(geometry().center());
    if (screen == nullptr) screen = QGuiApplication::primaryScreen();
    if (screen) {
        const QRect available = screen->availableGeometry();
        if (available.width() > 0 && available.height() > 0) {
            // 与 fitToScreen 相同：屏幕不够大时不能让最小尺寸越出可用区。
            minimum = qimen::ui::fit_window_to_available(
                          size(), required, available).minimum;
        }
    }
    if (minimumSize() != minimum) setMinimumSize(minimum);
    if (windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen)) return;
    const QSize target(qMax(width(), minimum.width()),
                       qMax(height(), minimum.height()));
    if (target != size()) resize(target);
}

void MainWindow::selectPanType(int index) {
    if (nav_ && index >= 0 && index < nav_->count()) nav_->setCurrentRow(index);
}

void MainWindow::selectPalace(int palace) {
    if (palace < 1 || palace > 9 || palace == 5) return;
    controller_->setSelectedPalace(palace);
    board_->setSelectedPalace(palace);
    refreshDetail();
}

void MainWindow::selectMingLiTime(const QDateTime& time) {
    if (!time.isValid()) return;
    controller_->setMingLiTime(time);
    refreshChart();
}

void MainWindow::selectMingLiDayun(int index) {
    ml_dayun_ = std::clamp(index, 0, 9);
    refreshPanPanel();
}

void MainWindow::selectDeities(int mask) {
    const bool show_earth = (mask & 1) != 0;
    const bool show_human = (mask & 2) != 0;
    if (earth_button_) {
        const QSignalBlocker blocker(earth_button_);
        earth_button_->setChecked(show_earth);
    }
    if (human_button_) {
        const QSignalBlocker blocker(human_button_);
        human_button_->setChecked(show_human);
    }
    board_->setShowEarthDeities(show_earth);
    board_->setShowHumanDeities(show_human);
}

void MainWindow::selectLifeStage(bool show) {
    if (life_button_) {
        const QSignalBlocker blocker(life_button_);
        life_button_->setChecked(show);
    }
    board_->setShowLifeStage(show);
}

void MainWindow::selectRing(int mode) {
    BoardWidget::RingMode ring = BoardWidget::RingMode::None;
    switch (mode) {
        case 1: ring = BoardWidget::RingMode::TianMenDiHu; break;
        case 2: ring = BoardWidget::RingMode::GeneralYear; break;
        case 3: ring = BoardWidget::RingMode::GeneralMonth; break;
        case 4: ring = BoardWidget::RingMode::GeneralDay; break;
        case 5: ring = BoardWidget::RingMode::GeneralHour; break;
        case 6: ring = BoardWidget::RingMode::XuanNv; break;
        case 7: ring = BoardWidget::RingMode::ChuanRen; break;
        default: break;
    }
    board_->setRingMode(ring);
}

void MainWindow::selectTab(int index) {
    if (!tabs_ || index < 0 || index >= tabs_->count()) return;
    if (!tabs_->isTabVisible(index)) return;
    tabs_->setCurrentIndex(index);
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* outer = new QVBoxLayout(central);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    outer->addWidget(buildTopBar());

    splitter_ = new ThemedSplitter(Qt::Horizontal, central);
    splitter_->setChildrenCollapsible(false);
    splitter_->setHandleWidth(6);
    splitter_->addWidget(buildNav());

    auto* center = new QWidget(splitter_);
    auto* center_layout = new QVBoxLayout(center);
    center_layout->setContentsMargins(0, 0, 0, 0);
    center_layout->setSpacing(0);
    center_layout->addWidget(buildInfoStrip());

    notice_ = new QLabel(center);
    notice_->setObjectName(QStringLiteral("notice"));
    notice_->setWordWrap(true);
    notice_->setVisible(false);
    center_layout->addWidget(notice_);

    QWidget* board_host = nullptr;
    bool native_wayland = false;
#if defined(QIMEN_WAYLAND_VULKAN)
    // --screenshot/--theme-dump 是开发工具，用软件背景；正常 GUI 只允许
    // 原生 Wayland + Vulkan，失败不回退 XWayland/软件背景。
    if (!software_backdrop_) {
        native_wayland = true;
        if (!WaylandVulkanBackdrop::available()) {
            throw std::runtime_error(
                "Wayland 原生 Vulkan 背景不可用；项目只支持原生 Wayland，不回退 XWayland");
        }
    }
#endif
    board_host = new SoftwareBackdrop(center);
    board_host->setObjectName(QStringLiteral("boardHost"));
    board_host_ = board_host;
    if (!native_wayland) set_panel_color(board_host, Theme::instance().surface());
    auto* board_host_layout = new QVBoxLayout(board_host);
    board_host_layout->setContentsMargins(8, 6, 8, 18);
    board_host_layout->setSpacing(0);
    board_ = new BoardWidget(board_host);
    board_->setRingMode(BoardWidget::RingMode::None);
    // 背景由 WaylandVulkanBackdrop 或 SoftwareBackdrop 承担，盘面透明叠在上面。
    board_->setOpaqueBackground(false);
    auto* board_row = new QHBoxLayout;
    board_row->setContentsMargins(0, 0, 0, 0);
    board_row->setSpacing(6);
    board_row->addWidget(board_, 1);
    board_row->addWidget(buildToolColumn(), 0, Qt::AlignVCenter);
    board_host_layout->addLayout(board_row, 1);
    center_layout->addWidget(board_host, 1);

#if defined(QIMEN_WAYLAND_VULKAN)
    if (native_wayland) {
        setAttribute(Qt::WA_TranslucentBackground);
        central->setAttribute(Qt::WA_TranslucentBackground);
        central->setAutoFillBackground(false);
        if (splitter_) splitter_->setAttribute(Qt::WA_TranslucentBackground);
        if (center) {
            center->setAttribute(Qt::WA_TranslucentBackground);
            center->setAutoFillBackground(false);
        }
        wayland_backdrop_ = new WaylandVulkanBackdrop(board_host);
    }
#endif

    connect(board_, &BoardWidget::palaceClicked, this, &MainWindow::onPalaceClicked);
    connect(board_, &BoardWidget::palaceDoubleClicked, this, &MainWindow::onPalaceDoubleClicked);
    connect(board_, &BoardWidget::palaceFocused, this, &MainWindow::onPalaceFocused);
    connect(board_, &BoardWidget::selectionCleared, this, &MainWindow::onSelectionCleared);
    connect(board_, &BoardWidget::palaceRightClicked, this, &MainWindow::onPalaceRightClicked);
    connect(&Theme::instance(), &Theme::changed, this, [this] {
        // 主题切换会连发 changed；合并到下一轮事件循环。
        if (theme_refresh_pending_) return;
        theme_refresh_pending_ = true;
        QTimer::singleShot(0, this, [this] {
            theme_refresh_pending_ = false;
            // 面板背景由 QPalette 承担；切换主题必须重新写入 Window 色，
            // 否则 topBar/navPanel/sidePanel 会保留旧主题颜色。
            if (top_bar_) set_panel_color(top_bar_, Theme::instance().window());
            if (info_strip_) set_panel_color(info_strip_, Theme::instance().window());
            if (nav_panel_) set_panel_color(nav_panel_, Theme::instance().window());
            if (side_panel_) set_panel_color(side_panel_, Theme::instance().window());
            if (board_host_) set_panel_color(board_host_, Theme::instance().surface());
            if (nav_) {
                refreshNavIcons();
                nav_->viewport()->update();
            }
            applyToolButtonStyles();
            if (subcharts_) {
                subcharts_->viewport()->update();
                refreshSubcharts();
            }
            refreshInfoStrip();
            refreshPanPanel();
            refreshDetail();
        });
    });

    splitter_->addWidget(center);
    splitter_->addWidget(buildSidePanel());
    splitter_->setStretchFactor(0, 0);
    splitter_->setStretchFactor(1, 1);
    splitter_->setStretchFactor(2, 0);
    splitter_->setSizes({184, 800, 380});

    outer->addWidget(splitter_, 1);
    updateResponsiveNav();
}

QWidget* MainWindow::buildTopBar() {
    auto* bar = new QFrame(this);
    bar->setFrameShape(QFrame::NoFrame);
    bar->setFixedHeight(56);
    bar->setObjectName(QStringLiteral("topBar"));
    top_bar_ = bar;
    set_panel_color(bar, Theme::instance().window());

    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(16, 8, 12, 8);
    layout->setSpacing(8);

    time_selector_ = new TimeSelector(bar);
    time_selector_->setAccessibleName(QStringLiteral("排盘时间"));
    time_selector_->setDateTime(controller_->time());
    time_selector_->setMinimumWidth(time_selector_->sizeHint().width());
    connect(time_selector_, &TimeSelector::dateTimeChanged, this, &MainWindow::onTimeChanged);
    layout->addWidget(time_selector_);

    ml_time_selector_ = new TimeSelector(bar);
    ml_time_selector_->setAccessibleName(QStringLiteral("出生时间"));
    ml_time_selector_->setDateTime(controller_->mingLiTime());
    ml_time_selector_->setMinimumWidth(ml_time_selector_->sizeHint().width());
    ml_time_selector_->setVisible(false);
    connect(ml_time_selector_, &TimeSelector::dateTimeChanged, this, [this] {
        controller_->setMingLiTime(ml_time_selector_->dateTime());
        refreshChart();
    });
    layout->addWidget(ml_time_selector_);

    custom_ju_ = new NativeComboBox(bar);
    for (const auto& option : qimen::names::kCustomJuOptions) {
        custom_ju_->addItem(QString::fromUtf8(option.data(), static_cast<int>(option.size())));
    }
    custom_ju_->setAccessibleName(QStringLiteral("自选局"));
    custom_ju_->setToolTip(QStringLiteral("自选局：自动或指定局数"));
    custom_ju_->setFixedSize(76, 30);
    connect(custom_ju_, &NativeComboBox::currentIndexChanged, this, &MainWindow::onCustomJuChanged);
    layout->addWidget(custom_ju_);

    pan_options_ = new QWidget(bar);
    auto* pan_options = new QHBoxLayout(pan_options_);
    pan_options->setContentsMargins(0, 0, 0, 0);
    pan_options->setSpacing(6);

    degree_label_ = new QLabel(QStringLiteral("向角度"), pan_options_);
    degree_label_->setProperty("role", "muted");
    degree_label_->setFont(Theme::instance().uiFont(12));
    pan_options->addWidget(degree_label_);

    degree_spin_ = new QSpinBox(pan_options_);
    degree_spin_->setAccessibleName(QStringLiteral("山向角度"));
    degree_spin_->setFont(Theme::instance().uiFont(13));
    degree_spin_->setRange(0, 359);
    degree_spin_->setSuffix(QStringLiteral("°"));
    degree_spin_->setFixedSize(78, 30);
    degree_spin_->setToolTip(QStringLiteral("山向：向角度"));
    pan_options->addWidget(degree_spin_);
    unify_spin_box(degree_spin_);

    sx_year_label_ = new QLabel(QStringLiteral("年份"), pan_options_);
    sx_year_label_->setProperty("role", "muted");
    sx_year_label_->setFont(Theme::instance().uiFont(12));
    pan_options->addWidget(sx_year_label_);

    sx_year_spin_ = new QSpinBox(pan_options_);
    sx_year_spin_->setAccessibleName(QStringLiteral("山向年份"));
    sx_year_spin_->setFont(Theme::instance().uiFont(13));
    sx_year_spin_->setRange(app::limits::kMinYear, app::limits::kMaxYear);
    sx_year_spin_->setValue(QDate::currentDate().year());
    sx_year_spin_->setFixedSize(76, 30);
    sx_year_spin_->setToolTip(QStringLiteral("山向：年份（决定虚拟时柱）"));
    pan_options->addWidget(sx_year_spin_);
    unify_spin_box(sx_year_spin_);

    sx_summary_ = new QLabel(pan_options_);
    sx_summary_->setFont(Theme::instance().uiFont(13));
    sx_summary_->setProperty("role", "accent");
    sx_summary_->setAccessibleName(QStringLiteral("山向当前山名与局数"));
    pan_options->addWidget(sx_summary_);

    shi_ke_combo_ = new NativeComboBox(pan_options_);
    shi_ke_combo_->setAccessibleName(QStringLiteral("穿壬起课类型"));
    shi_ke_combo_->addItems({QStringLiteral("时家"), QStringLiteral("刻家")});
    shi_ke_combo_->setFixedSize(76, 30);
    shi_ke_combo_->setToolTip(QStringLiteral("穿壬：时家 / 刻家"));
    pan_options->addWidget(shi_ke_combo_);

    gui_ren_combo_ = new NativeComboBox(pan_options_);
    gui_ren_combo_->setAccessibleName(QStringLiteral("穿壬贵人"));
    gui_ren_combo_->addItems({QStringLiteral("阳贵"), QStringLiteral("阴贵")});
    gui_ren_combo_->setFixedSize(76, 30);
    gui_ren_combo_->setToolTip(QStringLiteral("穿壬：贵人求法"));
    pan_options->addWidget(gui_ren_combo_);

    zi_ju_combo_ = new NativeComboBox(pan_options_);
    zi_ju_combo_->setAccessibleName(QStringLiteral("穿壬自选局"));
    for (const auto& option : qimen::names::kCustomJuOptions) {
        zi_ju_combo_->addItem(QString::fromUtf8(option.data(), static_cast<int>(option.size())));
    }
    zi_ju_combo_->setFixedSize(76, 30);
    zi_ju_combo_->setToolTip(QStringLiteral("穿壬：自选局"));
    pan_options->addWidget(zi_ju_combo_);

    gender_combo_ = new NativeComboBox(pan_options_);
    gender_combo_->setAccessibleName(QStringLiteral("命理性别"));
    gender_combo_->addItems({QStringLiteral("乾造"), QStringLiteral("坤造")});
    gender_combo_->setFixedSize(76, 30);
    gender_combo_->setToolTip(QStringLiteral("命理：性别"));
    pan_options->addWidget(gender_combo_);

    name_edit_ = new QLineEdit(pan_options_);
    name_edit_->setAccessibleName(QStringLiteral("姓名"));
    name_edit_->setFont(Theme::instance().uiFont(13));
    name_edit_->setPlaceholderText(QStringLiteral("姓名（可空）"));
    name_edit_->setFixedSize(112, 30);
    pan_options->addWidget(name_edit_);

    cr_params_ = new QPushButton(QStringLiteral("起课参数"), pan_options_);
    cr_params_->setFixedHeight(30);
    cr_params_->setAccessibleName(QStringLiteral("穿壬起课参数"));
    pan_options->addWidget(cr_params_);
    connect(cr_params_, &QPushButton::clicked, this, &MainWindow::openChuanRenParams);


    layout->addWidget(pan_options_);
    pan_options_->setVisible(false);

    connect(degree_spin_, &QSpinBox::valueChanged, this, [this](int value) {
        controller_->setShanXiangDegree(value);
        refreshChart();
    });
    connect(sx_year_spin_, &QSpinBox::valueChanged, this, [this](int value) {
        controller_->setShanXiangYear(value);
        refreshChart();
    });
    connect(shi_ke_combo_, &NativeComboBox::currentTextChanged, this, [this](const QString& text) {
        controller_->setShiKe(text);
        refreshChart();
    });
    connect(gui_ren_combo_, &NativeComboBox::currentTextChanged, this, [this](const QString& text) {
        controller_->setGuiRen(text);
        refreshChart();
    });
    connect(zi_ju_combo_, &NativeComboBox::currentTextChanged, this, [this](const QString& text) {
        controller_->setZiJu(text);
        refreshChart();
    });
    connect(gender_combo_, &NativeComboBox::currentTextChanged, this, [this](const QString& text) {
        controller_->setGender(text);
        refreshChart();
    });
    connect(name_edit_, &QLineEdit::textChanged, this, [this](const QString& text) {
        controller_->setName(text);
        refreshChart();
    });
    auto addButton = [&](const QString& text, auto slot) {
        auto* button = new QPushButton(text, bar);
        button->setFixedHeight(30);
        connect(button, &QPushButton::clicked, this, slot);
        layout->addWidget(button);
        return button;
    };
    step_back_ = addButton(QStringLiteral("上局"), &MainWindow::onStepBack);
    step_forward_ = addButton(QStringLiteral("下局"), &MainWindow::onStepForward);
    now_button_ = addButton(QStringLiteral("此刻"), &MainWindow::onNow);
    now_button_->setProperty("role", "primary");  // 主操作：朱砂实心
    step_back_->setAccessibleName(QStringLiteral("上局"));
    step_forward_->setAccessibleName(QStringLiteral("下局"));
    now_button_->setAccessibleName(QStringLiteral("此刻"));

    // 右侧固定操作组：保存 / 导出 / 导入 / 历史；主题切换移到左下用户菜单。
    layout->addStretch(1);
    save_button_ = addButton(QStringLiteral("保存"), &MainWindow::saveHistory);
    export_button_ = addButton(QStringLiteral("导出"), &MainWindow::exportArchive);
    import_button_ = addButton(QStringLiteral("导入"), &MainWindow::importArchive);
    history_button_ = addButton(QStringLiteral("历史"), &MainWindow::openHistory);
    save_button_->setAccessibleName(QStringLiteral("保存当前盘到历史"));
    export_button_->setAccessibleName(QStringLiteral("导出当前盘"));
    import_button_->setAccessibleName(QStringLiteral("导入盘"));
    history_button_->setAccessibleName(QStringLiteral("历史记录"));

    return bar;
}

QWidget* MainWindow::buildNav() {
    nav_ = new NativeList(this);
    nav_->setAccessibleName(QStringLiteral("盘型导航"));
    nav_->setIconSize(QSize(20, 20));
    nav_->setRowHeight(44);
    nav_->setFixedWidth(184);
    nav_->setSelectionPill(false);

    struct Item {
        qimen::PanType type;
        const char* text;
    };
    const std::array<Item, 6> items = {{
        {qimen::PanType::Shi, "时盘"},
        {qimen::PanType::Ke, "刻盘"},
        {qimen::PanType::Xin, "心盘"},
        {qimen::PanType::ShanXiang, "山向"},
        {qimen::PanType::ChuanRen, "穿壬"},
        {qimen::PanType::MingLi, "命理"},
    }};

    for (const auto& item : items) {
        const QString full = QString::fromUtf8(item.text);
        const int row = nav_->addItem(
            full + QStringLiteral("  %1").arg(std::to_underlying(item.type)),
            panIconPixmap(item.type, false, nav_->devicePixelRatioF()));
        nav_->setItemData(row, Qt::UserRole, std::to_underlying(item.type));
        nav_->setItemData(row, Qt::UserRole + 1, full);
        nav_->setItemToolTip(row, full + QStringLiteral("（快捷键 %1）")
                                      .arg(std::to_underlying(item.type)));
    }

    connect(nav_, &NativeList::currentRowChanged, this, &MainWindow::onPanTypeChanged);

    nav_indicator_ = new NavIndicator(nav_->viewport());
    nav_indicator_->setGeometry(nav_->viewport()->rect());
    nav_indicator_->raise();
    connect(nav_, &NativeList::currentRowChanged, this, [this](int) {
        updateNavIndicator();
        refreshNavIcons();
    });
    connect(nav_->verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this](int) { updateNavIndicator(); });
    QTimer::singleShot(0, this, &MainWindow::updateNavIndicator);

    auto* panel = new QWidget(this);
    panel->setObjectName(QStringLiteral("navPanel"));
    nav_panel_ = panel;
    set_panel_color(panel, Theme::instance().window());
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(nav_, 1);

    // 导航与账号区之间不再画硬线，用留白分层。
    layout->addSpacing(6);

    user_button_ = new QToolButton(panel);
    user_button_->setObjectName(QStringLiteral("userArea"));
    user_button_->setProperty("flat", true);
    user_button_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    user_button_->setText(QStringLiteral("⚙  设置"));
    user_button_->setToolTip(QStringLiteral("设置：主题、字体、历史"));
    user_button_->setAccessibleName(QStringLiteral("设置"));
    user_button_->setFixedHeight(56);
    connect(user_button_, &QToolButton::clicked, this, &MainWindow::openSettings);
    // 左键打开设置；右键保留主题切换与关于。
    user_button_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(user_button_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        auto* menu = new NativeMenu(user_button_);
        menu->addItem(QStringLiteral("主题切换"), [this] { onTheme(); });
        menu->addSeparator();
        menu->addItem(QStringLiteral("关于"), [this] {
            MessageDialog::about(this, QStringLiteral("关于"),
                                 QStringLiteral("阴盘奇门遁甲 · Qt/C++ 版\n"
                                                "六盘型排盘 · 本地离线 · MIT"));
        });
        menu->popupAt(user_button_->mapToGlobal(pos));
    });
    layout->addWidget(user_button_);
    return panel;
}

QWidget* MainWindow::buildToolColumn() {
    tool_column_ = new QWidget(this);
    tool_column_->setFixedWidth(110);
    auto* layout = new QVBoxLayout(tool_column_);
    layout->setContentsMargins(4, 8, 4, 8);
    layout->setSpacing(5);
    layout->setAlignment(Qt::AlignVCenter);

    ring_group_ = new QButtonGroup(this);
    ring_group_->setExclusive(false);

    auto addSection = [&](const QString& text) {
        auto* label = new QLabel(text, tool_column_);
        label->setProperty("role", "muted");
        label->setFont(Theme::instance().uiFont(11));
        label->setContentsMargins(0, 4, 0, 2);
        layout->addWidget(label);
        return label;
    };
    auto makeButton = [&](const QString& text) {
        auto* button = new ToolButton(text, tool_column_);
        button->setAccessibleName(text);
        button->setCheckable(true);
        button->setFixedSize(100, 30);
        return button;
    };
    auto bindRing = [&](ToolButton* button, BoardWidget::RingMode mode) {
        ring_group_->addButton(button);
        connect(button, &QToolButton::clicked, this, [this, button, mode](bool checked) {
            if (checked) {
                // 外圈互锁：同一时刻只允许一种外圈。
                for (auto* other : ring_group_->buttons()) {
                    if (other == button || !other->isChecked()) continue;
                    const QSignalBlocker blocker(other);
                    other->setChecked(false);
                }
                board_->setRingMode(mode);
            } else {
                board_->setRingMode(BoardWidget::RingMode::None);
            }
        });
        return button;
    };
    auto addRing = [&](const QString& text, BoardWidget::RingMode mode) {
        auto* button = makeButton(text);
        layout->addWidget(button);
        bindRing(button, mode);
        return button;
    };

    addSection(QStringLiteral("盘面工具"));
    ring_tianmen_ = addRing(QStringLiteral("天门地户"), BoardWidget::RingMode::TianMenDiHu);

    life_button_ = makeButton(QStringLiteral("长生状态"));
    layout->addWidget(life_button_);
    connect(life_button_, &QToolButton::toggled, this, [this](bool on) {
        board_->setShowLifeStage(on);
    });

    xin_reset_button_ = new ToolButton(QStringLiteral("清除布盘"), tool_column_);
    xin_reset_button_->setAccessibleName(QStringLiteral("清除布盘"));
    xin_reset_button_->setToolTip(QStringLiteral("清除心盘的手工布盘与推算结果"));
    xin_reset_button_->setFixedSize(100, 30);
    xin_reset_button_->setVisible(false);
    layout->addWidget(xin_reset_button_);
    connect(xin_reset_button_, &QAbstractButton::clicked, this, &MainWindow::onResetXin);

    general_section_ = addSection(QStringLiteral("神将"));
    general_grid_ = new QWidget(tool_column_);
    auto* general_layout = new QGridLayout(general_grid_);
    general_layout->setContentsMargins(0, 0, 0, 0);
    general_layout->setSpacing(5);
    layout->addWidget(general_grid_);
    auto addGeneral = [&](const QString& text, BoardWidget::RingMode mode, int row, int col) {
        auto* button = makeButton(text);
        button->setFixedSize(47, 30);
        general_layout->addWidget(button, row, col);
        bindRing(button, mode);
        return button;
    };
    ring_year_ = addGeneral(QStringLiteral("年"), BoardWidget::RingMode::GeneralYear, 0, 0);
    ring_month_ = addGeneral(QStringLiteral("月"), BoardWidget::RingMode::GeneralMonth, 0, 1);
    ring_day_ = addGeneral(QStringLiteral("日"), BoardWidget::RingMode::GeneralDay, 1, 0);
    ring_hour_ = addGeneral(QStringLiteral("时"), BoardWidget::RingMode::GeneralHour, 1, 1);

    deity_section_ = addSection(QStringLiteral("八神 · 诀"));
    ring_xuannv_ = addRing(QStringLiteral("玄女十六诀"), BoardWidget::RingMode::XuanNv);
    ring_xuannv_->setToolTip(QStringLiteral("左键：显示/隐藏玄女十六诀；右键：说明"));
    ring_xuannv_->setAccessibleName(QStringLiteral("玄女十六诀：左键切换，右键说明"));
    // 右键说明复用按钮本身；左键仍由 addRing 的 checked 逻辑切换外圈。
    ring_xuannv_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ring_xuannv_, &QWidget::customContextMenuRequested, this,
            [this](const QPoint&) { openXuanNvHelp(); });
    earth_button_ = makeButton(QStringLiteral("地八神"));
    layout->addWidget(earth_button_);
    connect(earth_button_, &QToolButton::toggled, this, [this](bool on) {
        board_->setShowEarthDeities(on);
    });
    human_button_ = makeButton(QStringLiteral("人八神"));
    layout->addWidget(human_button_);
    connect(human_button_, &QToolButton::toggled, this, [this](bool on) {
        board_->setShowHumanDeities(on);
    });

    layout->addStretch(1);
    applyToolButtonStyles();
    return tool_column_;
}

QWidget* MainWindow::buildInfoStrip() {
    auto* strip = new InfoStrip(this);
    strip->setObjectName(QStringLiteral("infoStrip"));
    info_strip_ = strip;
    set_panel_color(strip, Theme::instance().window());
    info_left_rows_ = strip->leftRows();
    pillar_strip_ = strip->pillars();
    info_right_rows_ = strip->rightRows();

    return strip;
}

QWidget* MainWindow::buildSidePanel() {
    auto* panel = new QFrame(this);
    panel->setFrameShape(QFrame::NoFrame);
    panel->setMinimumWidth(300);
    panel->setMaximumWidth(900);
    panel->setObjectName(QStringLiteral("sidePanel"));
    side_panel_ = panel;
    set_panel_color(panel, Theme::instance().window());

    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* title = new QLabel(QStringLiteral("盘面信息"), panel);
    title->setFont(Theme::instance().titleFont(20, QFont::DemiBold));
    title->setContentsMargins(18, 14, 16, 8);
    layout->addWidget(title);

    tabs_ = new NativeTabView(panel);
    tabs_->setAccessibleName(QStringLiteral("盘面信息页"));

    // 详情页用卡片/Expander，不把图例做成独立页签。
    auto* detail_scroll = new QScrollArea(tabs_);
    detail_scroll_ = detail_scroll;
    detail_scroll->setWidgetResizable(true);
    detail_scroll->setFrameShape(QFrame::NoFrame);
    detail_scroll->setAutoFillBackground(false);
    {
        QPalette palette = detail_scroll->palette();
        palette.setColor(QPalette::Base, Qt::transparent);
        palette.setColor(QPalette::Window, Qt::transparent);
        detail_scroll->setPalette(palette);
        detail_scroll->viewport()->setAutoFillBackground(false);
        QPalette viewport = detail_scroll->viewport()->palette();
        viewport.setColor(QPalette::Base, Qt::transparent);
        detail_scroll->viewport()->setPalette(viewport);
    }
    auto* detail_page = new QWidget(detail_scroll);
    auto* detail_layout = new QVBoxLayout(detail_page);
    detail_layout->setContentsMargins(12, 4, 12, 16);
    detail_layout->setSpacing(16);

    auto makeCard = [&](const QString& title, QWidget* body) {
        auto* card = new CardFrame(detail_page);
        card->setObjectName(QStringLiteral("infoCard"));
        auto* card_layout = new QVBoxLayout(card);
        card_layout->setContentsMargins(16, 10, 16, 14);
        card_layout->setSpacing(8);
        auto* heading = new QToolButton(card);
        heading->setObjectName(QStringLiteral("cardTitle"));
        heading->setProperty("flat", true);
        heading->setText(QStringLiteral("▼  ") + title);
        heading->setCheckable(true);
        heading->setChecked(true);
        heading->setToolButtonStyle(Qt::ToolButtonTextOnly);
        heading->setAccessibleName(title);
        card_layout->addWidget(heading);
        card_layout->addWidget(body);
        connect(heading, &QToolButton::toggled, body, [body, heading, title](bool on) {
            if (on) {
                const int target = qMax(body->sizeHint().height(), body->minimumHeight());
                body->setVisible(true);
                body->setMaximumHeight(0);
                auto* anim = new QPropertyAnimation(body, "maximumHeight", body);
                anim->setDuration(190);
                anim->setEasingCurve(QEasingCurve::OutCubic);
                anim->setStartValue(0);
                anim->setEndValue(target);
                connect(anim, &QPropertyAnimation::finished, body, [body] {
                    body->setMaximumHeight(QWIDGETSIZE_MAX);
                });
                anim->start(QAbstractAnimation::DeleteWhenStopped);
            } else {
                auto* anim = new QPropertyAnimation(body, "maximumHeight", body);
                anim->setDuration(160);
                anim->setEasingCurve(QEasingCurve::InCubic);
                anim->setStartValue(body->height());
                anim->setEndValue(0);
                connect(anim, &QPropertyAnimation::finished, body, [body] {
                    body->setVisible(false);
                    body->setMaximumHeight(QWIDGETSIZE_MAX);
                });
                anim->start(QAbstractAnimation::DeleteWhenStopped);
            }
            heading->setText((on ? QStringLiteral("▼  ") : QStringLiteral("▶  ")) + title);
        });
        return card;
    };

    detail_view_ = new NativeTextView(detail_page);
    detail_view_->setAccessibleName(QStringLiteral("宫位详情"));
    detail_view_->setContentMargin(12);
    detail_view_->setMinimumHeight(120);
    connect(detail_view_, &NativeTextView::linkActivated, this, [this](const QString& href) {
        onPanViewAnchor(QUrl(href));
    });
    detail_layout->addWidget(makeCard(QStringLiteral("宫位详情"), detail_view_));

    legend_view_ = new NativeTextView(detail_page);
    legend_view_->setAccessibleName(QStringLiteral("图例"));
    legend_view_->setContentMargin(12);
    legend_view_->setMinimumHeight(80);
    legend_view_->setDocument(build_legend_document());
    detail_layout->addWidget(makeCard(QStringLiteral("图例"), legend_view_));

    chuanren_view_ = new NativeTextView(detail_page);
    chuanren_view_->setAccessibleName(QStringLiteral("四课三传"));
    chuanren_view_->setContentMargin(12);
    chuanren_view_->setMinimumHeight(80);
    chuanren_card_ = makeCard(QStringLiteral("四课三传"), chuanren_view_);
    chuanren_card_->setVisible(false);
    // 四课三传是穿壬的主信息，放在宫位详情下方、图例上方，避免默认要滚到底部。
    detail_layout->insertWidget(1, chuanren_card_);

    detail_layout->addStretch(1);
    detail_scroll->setWidget(detail_page);

    subcharts_ = new NativeList(tabs_);
    subcharts_->setMode(NativeList::Mode::Grid);
    subcharts_->setSelectionEnabled(false);
    subcharts_->setAccessibleName(QStringLiteral("副盘缩略图"));
    subcharts_->setIconSize(QSize(300, 300));
    subcharts_->setGridSize(QSize(326, 356));
    subcharts_->setSpacing(6);

    // 副盘尺寸随侧栏宽度变化：拖动分隔条后防抖重渲染，切回副盘页时也检查。
    subchart_refresh_timer_ = new QTimer(this);
    subchart_refresh_timer_->setSingleShot(true);
    subchart_refresh_timer_->setInterval(120);
    connect(subchart_refresh_timer_, &QTimer::timeout, this, &MainWindow::refreshSubcharts);
    connect(splitter_, &QSplitter::splitterMoved, this, [this] {
        if (!subcharts_ || !subcharts_->isVisible()) return;
        subchart_refresh_timer_->start();
    });
    connect(tabs_, &NativeTabView::currentChanged, this, [this] {
        if (!subcharts_ || tabs_->currentWidget() != subcharts_) return;
        // 切到副盘页时布局可能尚未完成，延迟到布局稳定后按实际宽度重渲染。
        subchart_refresh_timer_->start();
    });

    connect(tabs_, &NativeTabView::currentChanged, this, [this](int index) {
        if (tabs_) animatePageIn(tabs_->widget(index));
    });

    pan_view_ = new MingLiView(tabs_);
    connect(pan_view_, &MingLiView::linkActivated, this, [this](const QString& href) {
        onPanViewAnchor(QUrl(href));
    });

    auto* jinkou_page = new QWidget(tabs_);
    auto* jinkou_layout = new QVBoxLayout(jinkou_page);
    jinkou_layout->setContentsMargins(0, 0, 0, 0);
    jinkou_layout->setSpacing(6);

    auto* jinkou_head = new QHBoxLayout;
    auto* jinkou_label = new QLabel(QStringLiteral("排盘方法"), jinkou_page);
    jinkou_label->setProperty("role", "muted");
    jinkou_head->addWidget(jinkou_label);
    jinkou_jiang_ = new NativeComboBox(jinkou_page);
    jinkou_jiang_->addItems({QStringLiteral("中气换将"), QStringLiteral("交节换将")});
    jinkou_jiang_->setAccessibleName(QStringLiteral("金口诀换将口径"));
    connect(jinkou_jiang_, &NativeComboBox::currentIndexChanged, this, [this](int index) {
        controller_->setJiangMode(index);
        refreshChart();
    });
    jinkou_head->addWidget(jinkou_jiang_);
    jinkou_help_ = new QPushButton(QStringLiteral("说明"), jinkou_page);
    jinkou_help_->setAccessibleName(QStringLiteral("金口诀说明"));
    jinkou_help_->setFixedHeight(26);
    connect(jinkou_help_, &QPushButton::clicked, this, &MainWindow::openJinKouHelp);
    jinkou_head->addWidget(jinkou_help_);
    jinkou_head->addStretch(1);
    jinkou_layout->addLayout(jinkou_head);

    jinkou_view_ = new JinKouView(jinkou_page);
    connect(jinkou_view_, &JinKouView::houseClicked, this, [this](int index) {
        controller_->setJinKouDiFen(index);
        refreshChart();
    });
    jinkou_layout->addWidget(jinkou_view_, 1);

    legend_placeholder_ = new QWidget(tabs_);
    jinkou_page_ = jinkou_page;
    tabs_->addTab(detail_scroll, QStringLiteral("详情"));
    tabs_->addTab(legend_placeholder_, QStringLiteral("图例"));  // 占位，保持初始索引
    tabs_->addTab(subcharts_, QStringLiteral("副盘"));
    tabs_->addTab(pan_view_, QStringLiteral("盘型"));
    tabs_->addTab(jinkou_page, QStringLiteral("金口诀"));
    for (int i = 0; i < tabs_->count(); ++i) tabs_->setTabVisible(i, i == 0);
    tabs_->setTabText(3, QStringLiteral("盘型"));
    layout->addWidget(tabs_, 1);

    refreshDetail();
    return panel;
}

void MainWindow::refreshChart() {
    board_->setChart(controller_->chart());
    board_->setSelectedPalace(controller_->selectedPalace());
    refreshInfoStrip();
    refreshSubcharts();
    refreshPanPanel();
    refreshChuanRenDetail();
    refreshJinKouPanel();
    refreshDetail();
    if (board_) board_->animateContentIn();
}

void MainWindow::refreshJinKouPanel() {
    if (!jinkou_view_) return;
    const auto& chart = controller_->chart();
    if ((chart.pan_type != qimen::PanType::Shi &&
         chart.pan_type != qimen::PanType::Xin) ||
        !chart.jin_kou) {
        jinkou_view_->setPan(nullptr);
        return;
    }
    jinkou_view_->setPan(&*chart.jin_kou);
}

void MainWindow::refreshChuanRenDetail() {
    if (!chuanren_view_) return;
    const auto& chart = controller_->chart();
    if (chart.pan_type != qimen::PanType::ChuanRen || !chart.chuan_ren) {
        chuanren_view_->setDocument({});
        return;
    }
    const auto& c = *chart.chuan_ren;
    const auto& theme = Theme::instance();
    UiDocument document;
    const auto add_line = [&](const QString& text, const QColor& color, qreal before = 0) {
        UiBlock block;
        block.spacing_before = before;
        UiRun run;
        run.text = text;
        run.color = color;
        block.runs.append(run);
        document.blocks.append(block);
    };

    add_line(QStringLiteral("贵人 %1　用神 %2　年命 %3")
                 .arg(QString::fromStdString(c.gui_ren),
                      QString::fromStdString(c.yong_shen),
                      QString::fromStdString(c.nian_ming)),
             theme.textTertiary());
    add_line(QStringLiteral("三传四课"), theme.gold(), 8);
    const std::array<QString, 4> labels = {QStringLiteral("初传"), QStringLiteral("中传"),
                                           QStringLiteral("末传"), QStringLiteral("四课")};
    for (int i = 1; i <= 4; ++i) {
        add_line(QStringLiteral("%1：%2 %3")
                     .arg(labels[static_cast<std::size_t>(i - 1)],
                          QString::fromStdString(c.san_chuan_stems[static_cast<std::size_t>(i)]),
                          QString::fromStdString(c.san_chuan_branches[static_cast<std::size_t>(i)])),
                 theme.textPrimary());
    }
    chuanren_view_->setDocument(document);
}

void MainWindow::refreshPanPanel() {
    if (!pan_view_) return;
    const auto& chart = controller_->chart();
    if (chuanren_card_) chuanren_card_->setVisible(chart.pan_type == qimen::PanType::ChuanRen);
    if (chart.pan_type == qimen::PanType::ChuanRen && chart.chuan_ren) {
        refreshChuanRenDetail();
        if (pan_view_) pan_view_->clear();
        return;
    }

    if (chart.pan_type == qimen::PanType::MingLi && chart.ming_li) {
        pan_view_->setTables(
            build_mingli_tables(chart, ml_dayun_, ml_year_, ml_month_, ml_day_));
        if (auto* bar = pan_view_->verticalScrollBar()) bar->setValue(0);
        if (auto* bar = pan_view_->horizontalScrollBar()) bar->setValue(0);
        QTimer::singleShot(0, this, [this] {
            if (!pan_view_) return;
            if (auto* bar = pan_view_->verticalScrollBar()) bar->setValue(0);
            if (auto* bar = pan_view_->horizontalScrollBar()) bar->setValue(0);
        });
        return;
    }

    pan_view_->clear();
}

int MainWindow::subchartIconSize() const {
    if (!subcharts_) return 300;
    int width = subcharts_->viewport()->width();
    if (width <= 0) width = subcharts_->width();
    if (width < 140) return 300;  // 布局尚未就绪
    return std::clamp(width - 44, 220, 540);
}

void MainWindow::refreshSubcharts() {
    if (!subcharts_) return;
    // 副盘页隐藏时不做无谓渲染；布局未完成（宽度过小）时交给防抖定时器重试。
    if (!subcharts_->isVisible()) return;
    if (subcharts_->viewport()->width() < 140) {
        if (subchart_refresh_timer_) subchart_refresh_timer_->start();
        return;
    }
    const auto pan = controller_->panType();
    const bool sx = pan == qimen::PanType::ShanXiang;
    const bool yixing = pan == qimen::PanType::Shi || pan == qimen::PanType::Ke ||
                        pan == qimen::PanType::Xin || pan == qimen::PanType::MingLi;
    if (!sx && !yixing) return;

    const QSignalBlocker blocker(subcharts_);
    subcharts_->clear();

    // 缩略盘随侧栏宽度自适应；按 devicePixelRatio 渲染，避免高缩放屏放大插值。
    const int icon = subchartIconSize();
    subcharts_->setIconSize(QSize(icon, icon));
    subcharts_->setGridSize(QSize(icon + 24, icon + 56));
    const qreal preview_dpr = subcharts_->devicePixelRatioF();
    const int preview_px = qMax(icon, qRound(icon * preview_dpr));

    if (sx) {
        const int year = controller_->shanXiangYear() > 0 ? controller_->shanXiangYear()
                                                          : controller_->time().date().year();
        const auto items = qimen::compute_shanxiang(controller_->shanXiangDegree(), year);
        for (std::size_t i = 0; i < items.size(); ++i) {
            const auto& item = items[i];
            qimen::ChartDataOptions options = controller_->options();
            options.pan_type = qimen::PanType::ShanXiang;
            options.shanxiang_variant = static_cast<int>(i);
            options.degree = controller_->shanXiangDegree();
            options.shanxiang_year = year;
            const auto chart_result = qimen::create_chart_data(options);
            const qimen::ChartData data = chart_result ? *chart_result : qimen::ChartData{};

            BoardWidget preview;
            preview.setPreviewMode(true);
            preview.setMinimumSize(0, 0);
            preview.resize(icon, icon);
            preview.setChart(data);
            preview.setShowThreePalaces(false);
            preview.setRingMode(BoardWidget::RingMode::None);
            QPixmap pixmap(preview_px, preview_px);
            pixmap.setDevicePixelRatio(preview_dpr);
            pixmap.fill(Theme::instance().surface());
            preview.render(&pixmap);

            const QString prefix = static_cast<int>(i) == controller_->shanXiangVariant()
                                       ? QStringLiteral("● ")
                                       : QStringLiteral("  ");
            const QString text = prefix + QStringLiteral("%1°  %2  %3")
                                     .arg(item.deg)
                                     .arg(QString::fromStdString(item.sx_name),
                                          QString::fromStdString(item.ju_label));
            const int row = subcharts_->addItem(text, pixmap);
            subcharts_->setItemData(row, Qt::UserRole, item.deg);
        }
        return;
    }

    for (int i = 1; i <= 7; ++i) {
        BoardWidget preview;
        preview.setPreviewMode(true);
        preview.setMinimumSize(0, 0);
        preview.resize(icon, icon);
        preview.setChart(controller_->chart());
        preview.setShowThreePalaces(false);
        preview.setRotation(i);
        preview.setRingMode(BoardWidget::RingMode::None);
        QPixmap pixmap(preview_px, preview_px);
        pixmap.setDevicePixelRatio(preview_dpr);
        pixmap.fill(Theme::instance().surface());
        preview.render(&pixmap);
        const int row = subcharts_->addItem(QStringLiteral("顺转 %1 宫").arg(i), pixmap);
        subcharts_->setItemData(row, Qt::UserRole, i);
    }
}

void MainWindow::refreshInfoStrip() {
    const auto& chart = controller_->chart();

    const auto plain = [](const QString& name, const QString& value) {
        return InfoItem{name, value, {}, {}};
    };
    const auto wuxing_value = [](const QString& name, const std::string& value) {
        InfoItem item;
        item.name = name;
        QList<QColor> colors;
        for (std::size_t k = 0; k < qimen::utf8::count(value); ++k) {
            const auto cp = qimen::utf8::at(value, k);
            const auto one = qimen::utf8::at_str(value, k);
            item.value += QString::fromUtf8(one.data(), static_cast<int>(one.size()));
            const auto wx = app::wuxing_lookup::of(cp);
            colors << (wx == qimen::WuXing::None ? Theme::instance().textPrimary()
                                                 : Theme::instance().wuxing(wx));
        }
        item.colors = colors;
        return item;
    };

    const QString solar = chart.effective_solar_text.empty()
                              ? QString::fromStdString(chart.solar_text)
                              : QString::fromStdString(chart.effective_solar_text);
    const QString jieqi = chart.jie_qi_text.empty() ? QStringLiteral("—")
                                                    : QString::fromStdString(chart.jie_qi_text);
    QString ju = QString::fromStdString(chart.ju_label());
    if (ju.isEmpty()) {
        ju = QStringLiteral("—");
    } else if (chart.is_custom_ju) {
        ju += QStringLiteral("（自选）");
    }

    QList<InfoItem> left;
    left << plain(QStringLiteral("公历"), solar);
    left << plain(QStringLiteral("农历"), QString::fromStdString(chart.lunar_text));
    left << plain(QStringLiteral("节气"), jieqi);
    left << plain(QStringLiteral("局数"), ju);
    left << wuxing_value(QStringLiteral("月将"), chart.moon_general);
    left[3].valueColor = Theme::instance().theme();
    info_left_rows_->setItems(left);

    QList<InfoItem> right;
    right << wuxing_value(QStringLiteral("旬首"), chart.xun_shou);
    right << plain(QStringLiteral("值符"), QString::fromStdString(chart.zhi_fu));
    right << plain(QStringLiteral("值使"), QString::fromStdString(chart.zhi_shi));
    right << wuxing_value(QStringLiteral("马星"), chart.ma_xing);
    right << wuxing_value(QStringLiteral("空亡"), chart.kong_wang);
    info_right_rows_->setItems(right);

    if (sx_summary_) {
        if (chart.shan_xiang) {
            QString summary = QString::fromStdString(chart.shan_xiang->mountain_name) +
                              QStringLiteral(" · ") +
                              QString::fromStdString(chart.ju_label());
            if (!chart.shan_xiang->huang_quan.empty()) {
                summary += QStringLiteral(" · 黄泉") +
                           QString::fromStdString(chart.shan_xiang->huang_quan);
            }
            sx_summary_->setText(summary);
        } else {
            sx_summary_->clear();
        }
    }

    refreshPillars();
    if (info_strip_) info_strip_->relayout();
}

void MainWindow::refreshPillars() {
    if (!pillar_strip_) return;

    const auto& chart = controller_->chart();
    QList<PillarData> pillars;
    for (int i = 0; i < chart.pillar_count(); ++i) {
        const QString label = i < static_cast<int>(chart.pillar_labels.size())
                                  ? QString::fromStdString(chart.pillar_labels[static_cast<std::size_t>(i)])
                                  : QStringLiteral("第%1柱").arg(i + 1);
        const std::string& gz = chart.pillars[static_cast<std::size_t>(i)];
        QString chars;
        QList<QColor> colors;
        const auto n = qimen::utf8::count(gz);
        for (std::size_t k = 0; k < n; ++k) {
            const auto cp = qimen::utf8::at(gz, k);
            const auto one = qimen::utf8::at_str(gz, k);
            const auto wx = app::wuxing_lookup::of(cp);
            chars += QString::fromUtf8(one.data(), static_cast<int>(one.size()));
            colors << (wx == qimen::WuXing::None ? Theme::instance().textPrimary()
                                                 : Theme::instance().wuxing(wx));
        }
        pillars.push_back({label, chars, colors});
    }
    pillar_strip_->setPillars(pillars);
}

void MainWindow::refreshDetail() {
    if (!detail_view_) return;
    const int selected = controller_->selectedPalace();
    detail_view_->setDocument(build_palace_detail(controller_->chart(), selected));
    if (legend_view_) legend_view_->setDocument(build_legend_document());
}

HistoryEntry MainWindow::makeCurrentEntry() const {
    HistoryEntry entry;
    entry.options = controller_->options();
    entry.xinpan_fill = controller_->xinPanFill();
    entry.xinpan_cells = controller_->xinPanCells();
    const auto& chart = controller_->chart();
    const QString time = QString::fromStdString(chart.solar_text);
    entry.title = panTypeName(controller_->panType()) + QStringLiteral(" · ") + time;
    entry.created_at = QDateTime::currentDateTime().toString(Qt::ISODate);
    return entry;
}

void MainWindow::rememberCurrent() {
    if (history_.size() >= 50) history_.resize(50);
    HistoryEntry entry = makeCurrentEntry();
    const QString signature = entry.signature();
    for (int i = 0; i < history_.size(); ++i) {
        if (history_[i].signature() != signature) continue;
        entry.favorite = history_[i].favorite;
        entry.note = history_[i].note;
        history_.removeAt(i);
        break;
    }
    history_.prepend(entry);
    while (history_.size() > 50) history_.removeLast();
    HistoryStore::save(history_);
}

void MainWindow::applyHistoryEntry(const HistoryEntry& entry) {
    controller_->applyOptions(entry.options);
    const bool has_xinpan_cells = [&] {
        for (const auto& cell : entry.xinpan_cells) {
            if (cell) return true;
        }
        return false;
    }();
    if (entry.xinpan_fill || has_xinpan_cells) {
        controller_->restoreXinPan(entry.xinpan_fill, entry.xinpan_cells);
    }

    const int pan = std::to_underlying(entry.options.pan_type);
    if (nav_ && pan >= 1 && pan <= 6) {
        const QSignalBlocker blocker(nav_);
        nav_->setCurrentRow(pan - 1);
    }
    if (time_selector_) {
        const QSignalBlocker blocker(time_selector_);
        time_selector_->setDateTime(controller_->time());
    }
    if (ml_time_selector_) {
        const QSignalBlocker blocker(ml_time_selector_);
        ml_time_selector_->setDateTime(controller_->mingLiTime());
    }
    if (custom_ju_) {
        const QSignalBlocker blocker(custom_ju_);
        custom_ju_->setCurrentIndex(controller_->customJuIndex());
    }
    if (degree_spin_) {
        const QSignalBlocker blocker(degree_spin_);
        degree_spin_->setValue(entry.options.degree);
    }
    if (sx_year_spin_) {
        const QSignalBlocker blocker(sx_year_spin_);
        const int year = entry.options.shanxiang_year > 0 ? entry.options.shanxiang_year
                                                          : entry.options.time.year;
        sx_year_spin_->setValue(year);
    }
    const auto setCombo = [](NativeComboBox* combo, const QString& text) {
        if (!combo) return;
        const int index = combo->findText(text);
        if (index >= 0) {
            const QSignalBlocker blocker(combo);
            combo->setCurrentIndex(index);
        }
    };
    setCombo(shi_ke_combo_, QString::fromStdString(entry.options.shi_ke));
    setCombo(gui_ren_combo_, QString::fromStdString(entry.options.gui_ren));
    setCombo(zi_ju_combo_, QString::fromStdString(entry.options.zi_ju));
    setCombo(gender_combo_, QString::fromStdString(entry.options.gender));
    if (name_edit_) {
        const QSignalBlocker blocker(name_edit_);
        name_edit_->setText(QString::fromStdString(entry.options.name.value_or("")));
    }
    if (jinkou_jiang_) {
        const QSignalBlocker blocker(jinkou_jiang_);
        jinkou_jiang_->setCurrentIndex(entry.options.jinkou_jiang_mode == 0 ? 0 : 1);
    }
    syncPanUi();
    refreshChart();
}

static void fadeInDialog(QWidget* dialog) {
    if (!dialog) return;
    dialog->setWindowOpacity(0.0);
    QTimer::singleShot(0, dialog, [dialog] {
        auto* anim = new QPropertyAnimation(dialog, "windowOpacity", dialog);
        anim->setDuration(150);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    });
}

void MainWindow::saveHistory() {
    HistoryEntry draft = makeCurrentEntry();
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("保存到历史"));
    auto* form = new QFormLayout(&dialog);
    auto* title_edit = new QLineEdit(draft.title, &dialog);
    title_edit->setAccessibleName(QStringLiteral("事项名称"));
    form->addRow(QStringLiteral("事项名称"), title_edit);
    auto* note_edit = new QPlainTextEdit(&dialog);
    note_edit->setAccessibleName(QStringLiteral("缘由或备注"));
    note_edit->setPlaceholderText(QStringLiteral("缘由 / 事项（可空）"));
    note_edit->setFixedHeight(90);
    form->addRow(QStringLiteral("备注"), note_edit);
    auto* buttons = new NativeButtonRow(&dialog);
    auto* save = buttons->addButton(QStringLiteral("保存"), NativeButtonRow::Role::Primary);
    auto* cancel = buttons->addButton(QStringLiteral("取消"));
    connect(save, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    form->addRow(buttons);
    if (dialog.exec() != QDialog::Accepted) return;
    const QString title = title_edit->text().trimmed().isEmpty() ? draft.title
                                                                 : title_edit->text().trimmed();
    HistoryEntry entry = makeCurrentEntry();
    entry.title = title;
    entry.note = note_edit->toPlainText();
    const QString signature = entry.signature();
    for (int i = 0; i < history_.size(); ++i) {
        if (history_[i].signature() == signature) {
            entry.favorite = history_[i].favorite;
            history_.removeAt(i);
            break;
        }
    }
    history_.prepend(entry);
    while (history_.size() > 50) history_.removeLast();
    HistoryStore::save(history_);
    onNotice(QStringLiteral("已保存到历史：%1").arg(entry.title));
}

void MainWindow::openHistory() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("历史记录"));
    dialog.setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
    dialog.resize(560, 600);
    if (history_button_) {
        const QPoint anchor = history_button_->mapToGlobal(QPoint(0, history_button_->height() + 4));
        dialog.move(anchor - QPoint(460, 0));
    }
    auto* layout = new QVBoxLayout(&dialog);

    auto* filter_row = new QHBoxLayout;
    auto* filter_label = new QLabel(QStringLiteral("盘型"), &dialog);
    filter_label->setProperty("role", "muted");
    auto* filter = new NativeComboBox(&dialog);
    filter->setAccessibleName(QStringLiteral("历史盘型筛选"));
    filter->addItem(QStringLiteral("全部"), 0);
    const std::array<std::pair<const char*, qimen::PanType>, 6> modes = {{
        {"时盘", qimen::PanType::Shi}, {"刻盘", qimen::PanType::Ke},
        {"心盘", qimen::PanType::Xin}, {"山向", qimen::PanType::ShanXiang},
        {"穿壬", qimen::PanType::ChuanRen}, {"命理", qimen::PanType::MingLi},
    }};
    for (const auto& [label, type] : modes) {
        filter->addItem(QString::fromUtf8(label), std::to_underlying(type));
    }
    filter_row->addWidget(filter_label);
    filter_row->addWidget(filter);
    filter_row->addStretch(1);
    layout->addLayout(filter_row);

    auto* list = new NativeList(&dialog);
    list->setRowHeight(36);
    list->setAccessibleName(QStringLiteral("历史记录列表"));
    layout->addWidget(list, 1);
    QList<int> visible_indices;

    auto* buttons = new QHBoxLayout;
    auto* open = new QPushButton(QStringLiteral("打开"), &dialog);
    auto* favorite = new QPushButton(QStringLiteral("收藏"), &dialog);
    auto* note = new QPushButton(QStringLiteral("备注"), &dialog);
    auto* remove = new QPushButton(QStringLiteral("删除"), &dialog);
    auto* clear = new QPushButton(QStringLiteral("清空全部"), &dialog);
    clear->setAccessibleName(QStringLiteral("清空历史"));
    auto* export_button = new QPushButton(QStringLiteral("导出历史"), &dialog);
    auto* import_button = new QPushButton(QStringLiteral("导入历史"), &dialog);
    auto* close = new QPushButton(QStringLiteral("关闭"), &dialog);
    for (auto* b : {open, favorite, note, remove, clear, export_button, import_button, close}) {
        buttons->addWidget(b);
    }
    layout->addLayout(buttons);

    auto rebuild = [&] {
        list->clear();
        visible_indices.clear();
        const int mode = filter->currentData().toInt();
        for (int i = 0; i < history_.size(); ++i) {
            const auto& entry = history_[i];
            if (mode != 0 && std::to_underlying(entry.options.pan_type) != mode) continue;
            visible_indices.push_back(i);
            const int row = list->addItem(
                (entry.favorite ? QStringLiteral("★ ") : QStringLiteral("  ")) + entry.title +
                QStringLiteral("  ·  ") + entry.created_at +
                (entry.note.isEmpty() ? QString() : QStringLiteral("  ·  ") + entry.note));
            list->setItemToolTip(row, entry.note);
        }
        // PC 逻辑：清空作用域跟随盘型筛选；按钮文字显式给出范围。
        clear->setText(mode == 0 ? QStringLiteral("清空全部")
                                 : QStringLiteral("清空") + filter->currentText());
        clear->setEnabled(!visible_indices.isEmpty());
    };
    rebuild();

    auto currentIndex = [&]() {
        const int row = list->currentRow();
        return row >= 0 && row < visible_indices.size() ? visible_indices[row] : -1;
    };
    auto openCurrent = [&] {
        const int index = currentIndex();
        if (index < 0) return;
        applyHistoryEntry(history_[index]);
        HistoryStore::save(history_);
        dialog.accept();
    };
    connect(filter, &NativeComboBox::currentIndexChanged, &dialog, [&] { rebuild(); });
    connect(list, &NativeList::itemDoubleClicked, &dialog, [&](int) { openCurrent(); });
    connect(open, &QPushButton::clicked, &dialog, openCurrent);
    connect(favorite, &QPushButton::clicked, &dialog, [&] {
        const int index = currentIndex();
        if (index < 0) return;
        history_[index].favorite = !history_[index].favorite;
        HistoryStore::save(history_);
        rebuild();
    });
    connect(note, &QPushButton::clicked, &dialog, [&] {
        const int index = currentIndex();
        if (index < 0) return;
        const auto text = TextInputDialog::getMultiLineText(
            &dialog, QStringLiteral("备注"), QStringLiteral("记录说明："), history_[index].note);
        if (!text) return;
        history_[index].note = *text;
        HistoryStore::save(history_);
        rebuild();
    });
    connect(remove, &QPushButton::clicked, &dialog, [&] {
        const int index = currentIndex();
        if (index < 0) return;
        history_.removeAt(index);
        HistoryStore::save(history_);
        rebuild();
    });
    connect(clear, &QPushButton::clicked, &dialog, [&] {
        const int mode = filter->currentData().toInt();
        const int count = static_cast<int>(visible_indices.size());
        if (count == 0) return;
        const QString body =
            mode == 0
                ? QStringLiteral("确定清空全部 %1 条历史记录？").arg(count)
                : QStringLiteral("确定清空「%1」的 %2 条历史记录？其他盘型保留。")
                      .arg(filter->currentText())
                      .arg(count);
        if (!MessageDialog::question(&dialog, QStringLiteral("清空历史"), body)) return;
        if (mode == 0) {
            history_.clear();
        } else {
            history_.removeIf([mode](const HistoryEntry& entry) {
                return std::to_underlying(entry.options.pan_type) == mode;
            });
        }
        HistoryStore::save(history_);
        rebuild();
    });
    connect(export_button, &QPushButton::clicked, &dialog, [&] { exportHistory(); });
    connect(import_button, &QPushButton::clicked, &dialog, [&] {
        if (importHistory()) rebuild();
    });
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    qimen::ui::fit_dialog_to_screen(&dialog, QSize(560, 600));
    fadeInDialog(&dialog);
    dialog.exec();
}

void MainWindow::exportHistory() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出历史"),
        QDir(qimen::paths::exportDir()).filePath(QStringLiteral("qimen-history.json")),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return;
    QJsonArray entries;
    for (const auto& entry : history_) entries.push_back(entry.toJson());
    QJsonObject root;
    root["version"] = 1;
    root["entries"] = entries;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0 ||
        !file.commit()) {
        MessageDialog::warning(this, QStringLiteral("导出失败"), file.errorString());
    }
}

bool MainWindow::importHistory() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入历史"), qimen::paths::exportDir(),
        QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        MessageDialog::warning(this, QStringLiteral("导入失败"), file.errorString());
        return false;
    }
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        MessageDialog::warning(this, QStringLiteral("导入失败"), QStringLiteral("不是有效的历史文件。"));
        return false;
    }
    const auto arr = doc.object().value("entries").toArray();
    if (arr.isEmpty() && doc.object().value("entries").isUndefined()) {
        MessageDialog::warning(this, QStringLiteral("导入失败"), QStringLiteral("文件里没有历史记录。"));
        return false;
    }
    QList<HistoryEntry> imported;
    for (const auto& value : arr) {
        if (!value.isObject()) continue;
        if (auto entry = HistoryEntry::fromJson(value.toObject())) imported.push_back(*entry);
    }
    if (imported.isEmpty()) {
        MessageDialog::warning(this, QStringLiteral("导入失败"), QStringLiteral("没有可导入的记录。"));
        return false;
    }
    for (auto& entry : imported) {
        bool replaced = false;
        for (int i = 0; i < history_.size(); ++i) {
            if (history_[i].signature() != entry.signature()) continue;
            entry.favorite = history_[i].favorite;
            history_.removeAt(i);
            replaced = true;
            break;
        }
        Q_UNUSED(replaced);
        history_.prepend(entry);
    }
    while (history_.size() > 50) history_.removeLast();
    HistoryStore::save(history_);
    return true;
}

void MainWindow::openSettings() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("设置"));
    dialog.resize(460, 240);
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* theme = new NativeComboBox(&dialog);
    theme->addItems({QStringLiteral("跟随系统"), QStringLiteral("象牙白"),
                     QStringLiteral("暗夜黑")});
    theme->setCurrentIndex(std::to_underlying(Theme::instance().mode()));
    form->addRow(QStringLiteral("主题"), theme);

    auto* settings_path = new QLabel(qimen::paths::settingsFile(), &dialog);
    settings_path->setWordWrap(true);
    settings_path->setProperty("role", "muted");
    form->addRow(QStringLiteral("配置文件"), settings_path);
    auto* path = new QLabel(HistoryStore::filePath(), &dialog);
    path->setWordWrap(true);
    path->setProperty("role", "muted");
    form->addRow(QStringLiteral("历史文件"), path);
    layout->addLayout(form);
    layout->addWidget(new QLabel(QStringLiteral("窗口尺寸、分隔位置会随关闭自动保存。"), &dialog));
    layout->addStretch(1);

    auto* buttons = new NativeButtonRow(&dialog);
    auto* ok = buttons->addButton(QStringLiteral("确定"), NativeButtonRow::Role::Primary);
    auto* cancel = buttons->addButton(QStringLiteral("取消"));
    connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    qimen::ui::fit_dialog_to_screen(&dialog, QSize(460, 240));
    fadeInDialog(&dialog);
    if (dialog.exec() == QDialog::Accepted) {
        setUpdatesEnabled(false);
        Theme::instance().setMode(static_cast<Theme::Mode>(theme->currentIndex()));
        setUpdatesEnabled(true);
        QSettings settings(qimen::paths::settingsFile(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("theme"),
                          std::to_underlying(Theme::instance().mode()));
    }
}

void MainWindow::exportArchive() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出存档"),
        QDir(qimen::paths::exportDir()).filePath(QStringLiteral("chart.qimen")),
        QStringLiteral("奇门存档 (*.qimen);;JSON (*.json)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        MessageDialog::warning(this, QStringLiteral("导出失败"), file.errorString());
        return;
    }
    file.write(QJsonDocument(makeCurrentEntry().toJson()).toJson(QJsonDocument::Indented));
    file.close();
}

bool MainWindow::importArchive() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入存档"), qimen::paths::exportDir(),
        QStringLiteral("奇门存档 (*.qimen);;JSON (*.json);;所有文件 (*)"));
    if (path.isEmpty()) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        MessageDialog::warning(this, QStringLiteral("导入失败"), file.errorString());
        return false;
    }
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        MessageDialog::warning(this, QStringLiteral("导入失败"),
                             QStringLiteral("文件不是有效的 .qimen 存档。"));
        return false;
    }
    auto entry = HistoryEntry::fromJson(doc.object());
    if (!entry) {
        MessageDialog::warning(this, QStringLiteral("导入失败"),
                             QStringLiteral("存档版本或字段不可识别。"));
        return false;
    }
    applyHistoryEntry(*entry);
    return true;
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    updateResponsiveNav();
    if (mini_mode_) applyMiniMargins();  // 留白随窗口宽度变化
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);
    QWindow* handle = windowHandle();
    if (!handle || window_screen_filter_installed_) return;
    window_screen_filter_installed_ = true;
    handle->installEventFilter(this);
    connect(handle, &QWindow::screenChanged, this, [this](QScreen*) {
        scheduleScreenRefresh();
    });
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == windowHandle() &&
        (event->type() == QEvent::DevicePixelRatioChange ||
         event->type() == QEvent::ScreenChangeInternal)) {
        scheduleScreenRefresh();
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::scheduleScreenRefresh() {
    if (screen_refresh_pending_) return;
    screen_refresh_pending_ = true;
    QTimer::singleShot(0, this, [this] {
        screen_refresh_pending_ = false;
        // 跨屏或改缩放后，按新 DPR 重建位图缓存并重新适配窗口。
        refreshNavIcons();
        refreshSubcharts();
        fitToScreen();
        updateResponsiveNav();
    });
}

void MainWindow::updateNavIndicator() {
    if (!nav_ || !nav_indicator_) return;
    nav_indicator_->setGeometry(nav_->viewport()->rect());
    const int row = nav_->currentRow();
    const QRect r = row >= 0 ? nav_->itemRect(row) : QRect();
    if (r.isEmpty()) {
        nav_indicator_->hide();
        return;
    }
    nav_indicator_->show();
    nav_indicator_->setTarget(r.center().y(), qMin(18, qMax(10, r.height() - 12)),
                              r.height() - 8, nav_->viewport()->width());
    nav_indicator_->raise();
}

void MainWindow::refreshNavIcons() {
    if (!nav_) return;
    const int current = nav_->currentRow();
    const qreal dpr = nav_->devicePixelRatioF();
    for (int i = 0; i < nav_->count(); ++i) {
        const int pan = nav_->itemData(i, Qt::UserRole).toInt();
        nav_->setItemIcon(
            i, panIconPixmap(static_cast<qimen::PanType>(pan), i == current, dpr));
    }
}

void MainWindow::updateResponsiveNav() {
    if (!nav_) return;
    const bool collapsed = width() < 1200;
    if (collapsed != nav_collapsed_ || nav_->width() != (collapsed ? 56 : 184)) {
        nav_collapsed_ = collapsed;
        nav_->setFixedWidth(collapsed ? 56 : 184);
        nav_->setCompact(collapsed);
        for (int i = 0; i < nav_->count(); ++i) {
            const QString full = nav_->itemData(i, Qt::UserRole + 1).toString();
            const int number = nav_->itemData(i, Qt::UserRole).toInt();
            nav_->setItemText(i, collapsed ? full.left(1)
                                           : full + QStringLiteral("  %1").arg(number));
        }
        if (user_button_) {
            user_button_->setText(collapsed ? QStringLiteral("⚙")
                                            : QStringLiteral("⚙  设置"));
        }
    }

    updateNavIndicator();
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    QWidget* focus = QApplication::focusWidget();
    const bool editing =
        qobject_cast<QLineEdit*>(focus) || qobject_cast<QAbstractSpinBox*>(focus) ||
        qobject_cast<NativeComboBox*>(focus) || qobject_cast<NativeTextView*>(focus);
    const bool item_view = qobject_cast<QAbstractItemView*>(focus) != nullptr;

    // Mini 模式下 Esc 退出（优先于其他处理）。
    if (mini_mode_ && event->key() == Qt::Key_Escape) {
        setMiniMode(false);
        return;
    }

    // 与 JS 一致：Ctrl+H 打开历史；文本/下拉控件内不劫持按键。
    if (!editing && (event->modifiers() & Qt::ControlModifier) != 0 &&
        event->key() == Qt::Key_H) {
        openHistory();
        return;
    }

    if (!editing && event->modifiers() == Qt::NoModifier) {
        // 1–6 切换盘型；方向键前后一个时辰（刻盘一个刻）。
        if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_6) {
            selectPanType(event->key() - Qt::Key_1);
            return;
        }
        if (!item_view && (event->key() == Qt::Key_Left || event->key() == Qt::Key_Up)) {
            onStepBack();
            return;
        }
        if (!item_view && (event->key() == Qt::Key_Right || event->key() == Qt::Key_Down)) {
            onStepForward();
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::attachWaylandBackdrop() {
#if defined(QIMEN_WAYLAND_VULKAN)
    if (software_backdrop_) return;
    if (!wayland_backdrop_->attach()) {
        throw std::runtime_error(
            "Wayland 原生 Vulkan 背景初始化失败；项目拒绝回退 XWayland/软件背景");
    }
    auto* software = static_cast<SoftwareBackdrop*>(board_host_);
    if (software) software->setPaintEnabled(false);
    qInfo("Wayland 原生 Vulkan 背景已启用（wl_subsurface + Vulkan swapchain）");
#endif
}

MainWindow::~MainWindow() {
#if defined(QIMEN_WAYLAND_VULKAN)
    delete wayland_backdrop_;
    wayland_backdrop_ = nullptr;
#endif
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!transient_) {
        QSettings settings(qimen::paths::settingsFile(), QSettings::IniFormat);
        settings.setValue(QStringLiteral("theme"), std::to_underlying(Theme::instance().mode()));
        settings.setValue(QStringLiteral("geometry"), saveGeometry());
        if (splitter_) settings.setValue(QStringLiteral("splitter"), splitter_->saveState());
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::setTransient(bool transient) {
    transient_ = transient;
}

void MainWindow::onPanTypeChanged(int row) {
    if (row < 0 || row > 5) return;

    const auto type = qimen::pan_type_from_value(row + 1);
    resetViewForPanType();
    controller_->setPanType(type);
    syncPanUi();

    // 命理页仍可左右拖动，但保底 480px：12 列流月低于这个宽度会挤成一条线。
    if (side_panel_) side_panel_->setMinimumWidth(type == qimen::PanType::MingLi ? 360 : 300);
    if (splitter_) {
        const auto sizes = splitter_->sizes();
        if (sizes.size() == 3 && type == qimen::PanType::MingLi && sizes[2] < 380) {
            const int total = sizes[0] + sizes[1] + sizes[2];
            splitter_->setSizes({sizes[0], std::max(360, total - sizes[0] - 420), 420});
        }
    }

    onNotice(QString());

    refreshChart();
    applyCollisionMinimumSize();
}

void MainWindow::clearRingButtons() {
    for (auto* button : ring_group_->buttons()) {
        const QSignalBlocker blocker(button);
        button->setChecked(false);
    }
    if (board_) board_->setRingMode(BoardWidget::RingMode::None);
}

void MainWindow::applyToolButtonStyles() {
    // 选中态用五行/金色强调；胶囊按钮自绘淡底。
    if (earth_button_) {
        earth_button_->setAccent(Theme::instance().wuxing(qimen::WuXing::Earth));
    }
    if (human_button_) {
        human_button_->setAccent(Theme::instance().wuxing(qimen::WuXing::Water));
    }
    if (ring_xuannv_) {
        ring_xuannv_->setAccent(Theme::instance().gold());
    }
}

void MainWindow::applyTabOrder(qimen::PanType type) {
    if (!tabs_) return;
    auto moveTo = [this](QWidget* widget, int target) {
        const int index = tabs_->indexOf(widget);
        if (index >= 0 && index != target) tabs_->moveTab(index, target);
    };
    if (type == qimen::PanType::MingLi) {
        moveTo(pan_view_, 0);       // 命理
        moveTo(subcharts_, 1);      // 移星换斗
        moveTo(detail_scroll_, 2);  // 详情
        return;
    }
    moveTo(detail_scroll_, 0);
    moveTo(legend_placeholder_, 1);
    moveTo(subcharts_, 2);
    moveTo(pan_view_, 3);
    moveTo(jinkou_page_, 4);
}

void MainWindow::syncPanUi() {
    const auto type = controller_->panType();
    applyTabOrder(type);
    const bool uses_time = type == qimen::PanType::Shi || type == qimen::PanType::Ke ||
                           type == qimen::PanType::ChuanRen || type == qimen::PanType::MingLi;
    time_selector_->setVisible(uses_time && type != qimen::PanType::MingLi);
    ml_time_selector_->setVisible(type == qimen::PanType::MingLi);
    if (type == qimen::PanType::MingLi) {
        const QSignalBlocker blocker(ml_time_selector_);
        ml_time_selector_->setDateTime(controller_->mingLiTime());
    }
    custom_ju_->setVisible(type == qimen::PanType::Shi || type == qimen::PanType::Ke);

    const bool sx = type == qimen::PanType::ShanXiang;
    const bool cr = type == qimen::PanType::ChuanRen;
    const bool ml = type == qimen::PanType::MingLi;
    pan_options_->setVisible(sx || cr || ml);
    if (jinkou_jiang_) {
        jinkou_jiang_->setVisible(type == qimen::PanType::Shi ||
                                  type == qimen::PanType::Xin);
        const QSignalBlocker blocker(jinkou_jiang_);
        jinkou_jiang_->setCurrentIndex(controller_->options().jinkou_jiang_mode == 0 ? 0 : 1);
    }
    if (tabs_) {
        const bool yixing = type == qimen::PanType::Shi || type == qimen::PanType::Ke ||
                            type == qimen::PanType::Xin || type == qimen::PanType::MingLi;
        const int yixing_index = tabs_->indexOf(subcharts_);
        const int pan_index = tabs_->indexOf(pan_view_);
        const int jinkou_index = tabs_->indexOf(jinkou_page_);
        if (yixing_index >= 0) tabs_->setTabVisible(yixing_index, sx || yixing);
        // 「盘型」页在普通盘型下是空页，直接隐藏；只有命理用它显示命理信息。
        // 穿壬的四课三传放在详情卡片里，也不显示此页。
        if (pan_index >= 0) tabs_->setTabVisible(pan_index, ml);
        if (jinkou_index >= 0) {
            tabs_->setTabVisible(jinkou_index,
                                 type == qimen::PanType::Shi || type == qimen::PanType::Xin);
        }
        if (yixing_index >= 0) {
            tabs_->setTabText(yixing_index, sx ? QStringLiteral("向角度选局")
                                               : QStringLiteral("移星换斗"));
        }
        if (pan_index >= 0) {
            tabs_->setTabText(pan_index, ml ? QStringLiteral("命理") : QStringLiteral("盘型"));
        }
        if (chuanren_card_) chuanren_card_->setVisible(cr);
        if (sx) tabs_->setCurrentWidget(subcharts_);
        else if (ml) tabs_->setCurrentWidget(pan_view_);
        else if (cr || tabs_->currentWidget() == subcharts_ ||
                 tabs_->currentWidget() == pan_view_ ||
                 tabs_->currentWidget() == jinkou_page_)
            tabs_->setCurrentIndex(tabs_->indexOf(detail_scroll_));
    }
    if (sx) {
        const int year = controller_->shanXiangYear() > 0 ? controller_->shanXiangYear()
                                                          : time_selector_->dateTime().date().year();
        const QSignalBlocker blocker(sx_year_spin_);
        sx_year_spin_->setValue(year);
    }
    const bool xin = type == qimen::PanType::Xin;
    const bool shi = type == qimen::PanType::Shi;
    const bool generals = shi || xin || ml;
    const bool deity_group = shi || xin || cr;
    const bool di_ren = shi || cr;
    const bool xuan_nv = shi || xin;
    tool_column_->setVisible(!sx);
    ring_tianmen_->setVisible(!sx && !cr);
    ring_year_->setVisible(generals);
    ring_month_->setVisible(generals);
    ring_day_->setVisible(generals);
    ring_hour_->setVisible(generals);
    ring_xuannv_->setVisible(xuan_nv);
    // 穿壬十二位是盘型自带外圈，不是工具开关。
    if (cr) {
        board_->setRingMode(BoardWidget::RingMode::ChuanRen);
    } else if (board_->ringMode() == BoardWidget::RingMode::ChuanRen) {
        board_->setRingMode(BoardWidget::RingMode::None);
    }
    general_section_->setVisible(generals);
    deity_section_->setVisible(deity_group);
    earth_button_->setVisible(di_ren);
    human_button_->setVisible(di_ren);
    life_button_->setVisible(!sx);

    degree_label_->setVisible(sx);
    sx_year_label_->setVisible(sx);
    degree_spin_->setVisible(sx);
    sx_year_spin_->setVisible(sx);
    sx_summary_->setVisible(sx);
    shi_ke_combo_->setVisible(false);
    gui_ren_combo_->setVisible(false);
    zi_ju_combo_->setVisible(false);
    cr_params_->setVisible(cr);
    gender_combo_->setVisible(ml);
    name_edit_->setVisible(ml);

    const bool show_steps = type != qimen::PanType::Xin && type != qimen::PanType::ShanXiang;
    step_back_->setVisible(show_steps);
    step_forward_->setVisible(show_steps);
    now_button_->setVisible(show_steps);
    if (xin_reset_button_) {
        xin_reset_button_->setVisible(type == qimen::PanType::Xin);
    }
    if (board_) board_->animateContentIn();
    updateResponsiveNav();
    applyCollisionMinimumSize();
}

void MainWindow::resetViewForPanType() {
    board_->setRingMode(BoardWidget::RingMode::None);
    board_->setShowLifeStage(false);
    board_->setShowThreePalaces(true);
    board_->setShowEarthDeities(false);
    board_->setShowHumanDeities(false);
    clearRingButtons();
    if (life_button_) life_button_->setChecked(false);
    if (earth_button_) earth_button_->setChecked(false);
    if (human_button_) human_button_->setChecked(false);
    board_->setSelectedPalace(0);
    {
        const QSignalBlocker blocker(custom_ju_);
        custom_ju_->setCurrentIndex(0);
    }
    controller_->setCustomJuIndex(0);
    controller_->setShanXiangVariant(6);
    ml_dayun_ = -1;
    ml_year_ = 0;
    ml_month_ = 0;
    ml_day_ = 0;
    controller_->setSelectedPalace(0);
}

void MainWindow::onTimeChanged() {
    controller_->setTime(time_selector_->dateTime());
    refreshChart();
}

void MainWindow::onCustomJuChanged(int index) {
    controller_->setCustomJuIndex(index);
    refreshChart();
}

void MainWindow::onStepBack() {
    controller_->stepTime(-1);
    const QSignalBlocker b(time_selector_);
    const QSignalBlocker bm(ml_time_selector_);
    time_selector_->setDateTime(controller_->time());
    ml_time_selector_->setDateTime(controller_->mingLiTime());
    refreshChart();
}

void MainWindow::onStepForward() {
    controller_->stepTime(1);
    const QSignalBlocker b(time_selector_);
    const QSignalBlocker bm(ml_time_selector_);
    time_selector_->setDateTime(controller_->time());
    ml_time_selector_->setDateTime(controller_->mingLiTime());
    refreshChart();
}

void MainWindow::onNow() {
    controller_->goNow();
    const QSignalBlocker b(time_selector_);
    const QSignalBlocker bm(ml_time_selector_);
    time_selector_->setDateTime(controller_->time());
    ml_time_selector_->setDateTime(controller_->mingLiTime());
    refreshChart();
}

void MainWindow::onResetXin() {
    controller_->clearXinPan();
    refreshChart();
}

void MainWindow::openJinKouHelp() {
    HelpDialog dialog(QStringLiteral("金口诀说明"), QStringLiteral(":/help/jinkou.txt"), this);
    dialog.exec();
}

void MainWindow::openXuanNvHelp() {
    HelpDialog dialog(QStringLiteral("玄女十六字诀说明"), QStringLiteral(":/help/xuannv.txt"), this);
    dialog.exec();
}

void MainWindow::openChuanRenParams() {
    ChuanRenDialog dialog(controller_->options(), this);
    if (dialog.exec() != QDialog::Accepted) return;
    controller_->setChuanRenParams(QString::fromStdString(dialog.yongShen()),
                                  QString::fromStdString(dialog.guiRen()),
                                  QString::fromStdString(dialog.nianMing()),
                                  QString::fromStdString(dialog.shiKe()),
                                  QString::fromStdString(dialog.ziJu()));
    refreshChart();
}

void MainWindow::openXinPanDialog() {
    const int palace = controller_->selectedPalace() >= 1
                           ? controller_->selectedPalace()
                           : 1;
    XinPanDialog dialog(controller_->chart(), palace, this);
    const int result = dialog.exec();
    if (result == QDialog::Accepted && dialog.result()) {
        controller_->setXinPanFill(*dialog.result());
    } else {
        // 点「关闭」也保留已选的符号；这里落成单宫手动编辑。
        const auto cell = dialog.cell();
        const bool has_any = !cell.deity.empty() || !cell.heaven_text().empty() ||
                             !cell.earth_text().empty() || !cell.star.empty() ||
                             !cell.gate.empty();
        if (has_any) controller_->setXinPanCell(palace, cell);
    }
    refreshChart();
}

void MainWindow::onTheme() {
    // 具体刷新（导航图标/副盘/面板/命理/详情）统一由 Theme::changed
    // 合并到下一轮事件循环，避免切换过程中重复重绘。
    Theme::instance().cycleMode();
}

void MainWindow::onPanViewAnchor(const QUrl& url) {
    const QString target = url.toString();
    if (target.startsWith(QStringLiteral("term:"))) {
        const QString key = QUrl::fromPercentEncoding(target.mid(5).toUtf8());
        TermTipDialog dialog(key, this);
        dialog.exec();
        return;
    }
    if (target.startsWith(QStringLiteral("dy:"))) {
        ml_dayun_ = target.mid(3).toInt();
        ml_year_ = 0;
        ml_month_ = 0;
        ml_day_ = 0;
    } else if (target.startsWith(QStringLiteral("ln:"))) {
        ml_year_ = target.mid(3).toInt();
        ml_month_ = 0;
        ml_day_ = 0;
    } else if (target.startsWith(QStringLiteral("yue:"))) {
        ml_month_ = target.mid(4).toInt();
        ml_day_ = 0;
    } else if (target.startsWith(QStringLiteral("ri:"))) {
        const QStringList parts = target.mid(3).split(QLatin1Char('-'));
        if (parts.size() == 3) ml_day_ = parts[2].toInt();
    } else if (target == QStringLiteral("reset")) {
        ml_dayun_ = -1;
        ml_year_ = 0;
        ml_month_ = 0;
        ml_day_ = 0;
    }
    refreshPanPanel();
}

void MainWindow::onPalaceFocused(int palace) {
    controller_->setSelectedPalace(palace);
    refreshDetail();
}

void MainWindow::onSelectionCleared() {
    controller_->setSelectedPalace(0);
    refreshDetail();
}

void MainWindow::onPalaceClicked(int palace) {
    if (palace == 5) return;
    if (controller_->panType() == qimen::PanType::Xin) {
        controller_->setSelectedPalace(palace);
        board_->setSelectedPalace(palace);
        openXinPanDialog();
        return;
    }
    const int next = controller_->selectedPalace() == palace ? 0 : palace;
    controller_->setSelectedPalace(next);
    board_->setSelectedPalace(next);
    refreshDetail();
}

void MainWindow::onSelectionChanged(int palace) {
    board_->setSelectedPalace(palace);
    refreshDetail();
}

void MainWindow::onPalaceDoubleClicked(int palace) {
    // 中宫没有内容，双击它作为 Mini 模式的开关。
    if (palace == 5) {
        setMiniMode(!mini_mode_);
        return;
    }
    // 宫位解释统一走右键；双击不额外绑定动作。
    (void)palace;
}

void MainWindow::setMiniMode(bool on) {
    if (mini_mode_ == on) return;
    // 首次（启动即 Mini）直接应用，不播动画。
    if (!mode_transitions_ready_ || !isVisible()) {
        applyMiniMode(on);
        mode_transitions_ready_ = true;
        return;
    }
    if (mode_switch_animating_) return;
    auto* central = centralWidget();
    if (!central) {
        applyMiniMode(on);
        return;
    }
    // 内容先淡出，完全透明后再换布局/尺寸，最后淡入；不抓整窗，避免旧帧几何错位。
    mode_switch_animating_ = true;
    auto* effect = new QGraphicsOpacityEffect(central);
    effect->setOpacity(1.0);
    central->setGraphicsEffect(effect);
    auto* fade_out = new QPropertyAnimation(effect, "opacity", central);
    fade_out->setDuration(90);
    fade_out->setStartValue(1.0);
    fade_out->setEndValue(0.0);
    fade_out->setEasingCurve(QEasingCurve::InCubic);
    connect(fade_out, &QPropertyAnimation::finished, this, [this, on, central] {
        applyMiniMode(on);
        central->setGraphicsEffect(nullptr);

        // 分层错峰：顶栏/信息栏先出现，盘面随后，工具列最后。
        QList<QPair<QWidget*, int>> sections = {
            {top_bar_, 0}, {info_strip_, 0}, {board_, 40}, {tool_column_, 80}};
        if (nav_panel_ && nav_panel_->isVisible()) sections.append({nav_panel_, 20});
        if (side_panel_ && side_panel_->isVisible()) sections.append({side_panel_, 60});
        mode_fade_pending_ = 0;
        for (const auto& section : sections) {
            QWidget* widget = section.first;
            if (!widget || !widget->isVisible()) continue;
            auto* section_effect = new QGraphicsOpacityEffect(widget);
            section_effect->setOpacity(0.0);
            widget->setGraphicsEffect(section_effect);
            auto* anim = new QPropertyAnimation(section_effect, "opacity", widget);
            anim->setDuration(200);
            anim->setStartValue(0.0);
            anim->setEndValue(1.0);
            anim->setEasingCurve(QEasingCurve::OutCubic);
            ++mode_fade_pending_;
            connect(anim, &QPropertyAnimation::finished, this, [this, widget] {
                widget->setGraphicsEffect(nullptr);
                if (--mode_fade_pending_ <= 0) {
                    mode_fade_pending_ = 0;
                    mode_switch_animating_ = false;
                }
            });
            const int delay = section.second;
            QTimer::singleShot(delay, this, [anim] {
                anim->start(QAbstractAnimation::DeleteWhenStopped);
            });
        }
        if (mode_fade_pending_ == 0) mode_switch_animating_ = false;
        // 盘面轻微缩放，与盘面的淡入对齐。
        QTimer::singleShot(40, this, [this] { board_->playEntranceScale(); });
    });
    fade_out->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::applyMiniMode(bool on) {
    mini_mode_ = on;

    // 两侧栏与顶栏右侧的文件操作在小窗里放不下，Mini 下隐藏。
    if (nav_panel_) nav_panel_->setVisible(!on);
    if (side_panel_) side_panel_->setVisible(!on);
    for (auto* button : {save_button_, export_button_, import_button_, history_button_}) {
        if (button) button->setVisible(!on);
    }

    // 盘面固定 MINI 渲染：元素按 600 基准放大，外圈与符号更紧凑。
    board_->setPreviewMode(on);

    // 信息栏在 Mini 下保持字号，只压缩上下边距并重新排四柱比例。
    if (info_strip_) info_strip_->setCompact(on);
    // 融合：顶栏底边线去掉，两块共用同一底色，视觉上成为一整条信息带。
    for (QWidget* frame : {top_bar_, static_cast<QWidget*>(info_strip_)}) {
        if (frame == nullptr) continue;
        frame->setProperty("mini", on ? QStringLiteral("true") : QStringLiteral("false"));
        frame->style()->unpolish(frame);
        frame->style()->polish(frame);
    }
    // Mini 下顶栏只保留日期输入：隐藏标题与盘型名、压缩高度，
    // 时间选择器放宽最小宽度（否则分钟/自选局被挤掉）。
    for (auto* selector : {time_selector_, ml_time_selector_}) {
        if (!selector) continue;
        // Mini 下也不能压到内部固定宽度以下，否则年/月/日/时/分会互相挤。
        selector->setMinimumWidth(selector->sizeHint().width());
    }
    if (top_bar_) top_bar_->setFixedHeight(on ? 44 : 56);
    if (top_bar_) {
        if (auto* layout = qobject_cast<QHBoxLayout*>(top_bar_->layout())) {
            layout->setContentsMargins(on ? 10 : 16, on ? 5 : 8, on ? 10 : 12, on ? 5 : 8);
            layout->setSpacing(on ? 6 : 8);
        }
    }
    // 工具列整体压窄，给盘面腾宽度；说明入口合并到玄女按钮右键。
    if (tool_column_) {
        tool_column_->setFixedWidth(on ? 96 : 110);
        if (auto* layout = qobject_cast<QVBoxLayout*>(tool_column_->layout())) {
            layout->setSpacing(on ? 2 : 4);
            layout->setContentsMargins(0, on ? 4 : 8, 0, on ? 4 : 8);
        }
        for (auto* button : tool_column_->findChildren<ToolButton*>()) {
            if (general_grid_ && general_grid_->isAncestorOf(button)) continue;
            button->setFixedSize(on ? 86 : 100, on ? 26 : 30);
        }
        if (general_grid_) {
            for (auto* button : general_grid_->findChildren<ToolButton*>()) {
                button->setFixedSize(on ? 41 : 47, on ? 26 : 30);
            }
        }
    }

    if (on) {
        pre_mini_geometry_ = saveGeometry();
    } else if (!pre_mini_geometry_.isEmpty()) {
        restoreGeometry(pre_mini_geometry_);
        pre_mini_geometry_.clear();
    }
    refreshPillars();  // 四柱字号随模式变化，需重建
    applyMiniMargins();
    // Mini/全窗尺寸都由当前屏幕的可用逻辑区域决定：1.5 倍缩放时逻辑高可能只有
    // 720（1080p），最小窗口与顶栏必须随屏幕收缩，而不是写死 1200×700/680 高。
    fitToScreen();
    updateResponsiveNav();
    if (!on && splitter_) {
        const int total = splitter_->width();
        const bool narrow = width() < 1200;
        const int nav = narrow ? 56 : 184;
        splitter_->setSizes({nav, qMax(320, total - nav - 380), 380});
    }
    applyCollisionMinimumSize();
    // 提示放到窗口标题，不占布局空间（小窗里每一行都宝贵）。
    onNotice(QString());
    setWindowTitle(on ? QStringLiteral("阴盘奇门遁甲 · 双击中宫启用完整模式，或按 Esc")
                      : QStringLiteral("阴盘奇门遁甲"));
}

void MainWindow::animatePageIn(QWidget* page) {
    if (!page) return;
    auto* effect = new QGraphicsOpacityEffect(page);
    effect->setOpacity(0.0);
    page->setGraphicsEffect(effect);
    auto* anim = new QPropertyAnimation(effect, "opacity", page);
    anim->setDuration(170);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve(QEasingCurve::OutCubic));
    connect(anim, &QPropertyAnimation::finished, page, [page] {
        page->setGraphicsEffect(nullptr);
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}


// Mini 模式下给盘面区左右留白，让「盘面 + 工具列」居中靠拢而不是工具列贴窗口右缘。
void MainWindow::applyMiniMargins() {
    if (!board_host_) return;
    auto* layout = qobject_cast<QVBoxLayout*>(board_host_->layout());
    if (layout == nullptr) return;
    const int side = mini_mode_ ? 8 : 8;
    layout->setContentsMargins(side, mini_mode_ ? 4 : 6, side, mini_mode_ ? 8 : 18);
}

void MainWindow::onPalaceRightClicked(int palace, const QPoint& pos) {
    if (palace == 5) return;
    if (controller_->panType() == qimen::PanType::Xin) {
        // 右键作用在鼠标所在宫：同一宫再次右键关闭；
        // 换到另一宫时先选中该宫，再把三宫标记移过去。
        const bool same_palace = controller_->selectedPalace() == palace;
        const bool mark_on = board_->showThreePalaces();
        if (same_palace && mark_on) {
            board_->setShowThreePalaces(false);
            onNotice(QStringLiteral("三宫标记：关"));
            return;
        }

        controller_->setSelectedPalace(palace);
        board_->setSelectedPalace(palace);
        board_->setShowThreePalaces(true);
        refreshDetail();
        onNotice(QStringLiteral("三宫标记：宫内本/先/后"));
        return;
    }

    // 其它盘型：右键直接打开本宫解释；左键只负责选中/三宫标记。
    (void)pos;
    controller_->setSelectedPalace(palace);
    board_->setSelectedPalace(palace);
    refreshDetail();
    DetailDialog dialog(controller_->chart(), palace, this);
    dialog.exec();
}

void MainWindow::onNotice(const QString& text) {
    if (!notice_) return;
    notice_->setText(text);
    notice_->setVisible(!text.isEmpty());
}
