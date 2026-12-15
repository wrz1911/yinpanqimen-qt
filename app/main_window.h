// 阴盘奇门遁甲 · Qt Widgets 应用
// 主窗口
#pragma once

#include <QGridLayout>
#include <QMainWindow>
#include <QPixmap>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QList>

#include "history_store.h"

#include <string>

#include "qimen/types.h"

class BoardWidget;
class QButtonGroup;
class NativeComboBox;
class QFrame;
class QCloseEvent;
class QEvent;
class QKeyEvent;
class QShowEvent;
class QDateTime;
class QSplitter;
class QLineEdit;
class QSpinBox;
class QLabel;
class NativeList;
class NativeTabView;
class MingLiView;
class PillarStrip;
class InfoRows;
class InfoStrip;
class NativeTextView;
class JinKouView;
class QPushButton;
class QToolButton;
class QWindow;
class QUrl;
class QHBoxLayout;
class SessionController;
class TimeSelector;

class NavIndicator;
class ToolButton;
class WaylandVulkanBackdrop;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(bool software_backdrop = false, QWidget* parent = nullptr);
    ~MainWindow() override;

    // 正常 Wayland 路径必须在事件循环前成功接管原生 Vulkan；失败即抛异常。
    void attachWaylandBackdrop();

    void selectPanType(int index);
    void selectPalace(int palace);
    void selectTab(int index);
    void selectRing(int mode);
    void selectLifeStage(bool show);
    void selectDeities(int mask);
    void selectMingLiTime(const QDateTime& time);
    void selectMingLiDayun(int index);
    // Mini 模式：双击中宫切换。只保留顶栏（输入框）、信息栏、盘面与工具列，
    // 隐藏导航与右侧面板；盘面固定用 MINI（预览）渲染比例。
    void setMiniMode(bool on);
    // 诊断/截图运行：关闭时不写主题、几何与分隔条，避免污染用户设置。
    void setTransient(bool transient);
    void applyMiniMode(bool on);
    void animatePageIn(QWidget* page);
    void updateNavIndicator();
    void applyMiniMargins();

private slots:
    void onPanTypeChanged(int row);
    void onTimeChanged();
    void onCustomJuChanged(int index);
    void onStepBack();
    void onStepForward();
    void onNow();
    void onResetXin();
    void openXinPanDialog();
    void openChuanRenParams();
    void openJinKouHelp();
    void openXuanNvHelp();
    void onTheme();
    void onPalaceClicked(int palace);
    void onPanViewAnchor(const QUrl& url);
    void onPalaceDoubleClicked(int palace);
    void onPalaceRightClicked(int palace, const QPoint& pos);
    void onSelectionChanged(int palace);
    void onPalaceFocused(int palace);
    void onSelectionCleared();
    void onNotice(const QString& text);
    void openHistory();
    void saveHistory();
    void openSettings();
    void exportArchive();
    bool importArchive();
    void exportHistory();
    bool importHistory();

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildUi();
    QWidget* buildTopBar();
    QWidget* buildInfoStrip();
    QWidget* buildSidePanel();
    QWidget* buildToolColumn();
    QWidget* buildNav();
    void refreshChart();
    void refreshInfoStrip();
    void refreshPillars();
    void refreshSubcharts();
    void refreshPanPanel();
    void refreshChuanRenDetail();
    void refreshJinKouPanel();
    void refreshDetail();
    void fitToScreen();
    QSize collisionFreeMinimumSize() const;
    void applyCollisionMinimumSize();
    int subchartIconSize() const;
    void resetViewForPanType();
    void syncPanUi();
    void updateResponsiveNav();
    void refreshNavIcons();
    void scheduleScreenRefresh();
    void applyTabOrder(qimen::PanType type);
    void applyToolButtonStyles();
    void clearRingButtons();
    void applyHistoryEntry(const HistoryEntry& entry);
    void rememberCurrent();
    HistoryEntry makeCurrentEntry() const;
    QTimer* subchart_refresh_timer_ = nullptr;

    SessionController* controller_ = nullptr;
    BoardWidget* board_ = nullptr;
    TimeSelector* time_selector_ = nullptr;
    TimeSelector* ml_time_selector_ = nullptr;
    NativeComboBox* custom_ju_ = nullptr;
    QWidget* pan_options_ = nullptr;
    QSpinBox* degree_spin_ = nullptr;
    QSpinBox* sx_year_spin_ = nullptr;
    QLabel* sx_summary_ = nullptr;
    QLabel* degree_label_ = nullptr;
    QLabel* sx_year_label_ = nullptr;
    NativeComboBox* shi_ke_combo_ = nullptr;
    NativeComboBox* gui_ren_combo_ = nullptr;
    NativeComboBox* zi_ju_combo_ = nullptr;
    NativeComboBox* gender_combo_ = nullptr;
    QLineEdit* name_edit_ = nullptr;
    QWidget* tool_column_ = nullptr;
    QWidget* side_panel_ = nullptr;
    QWidget* nav_panel_ = nullptr;
    QWidget* board_host_ = nullptr;
    InfoStrip* info_strip_ = nullptr;
    QWidget* top_bar_ = nullptr;
    NavIndicator* nav_indicator_ = nullptr;
    bool theme_refresh_pending_ = false;
    InfoRows* info_left_rows_ = nullptr;
    InfoRows* info_right_rows_ = nullptr;
    QByteArray pre_mini_geometry_;
    bool mini_mode_ = false;
    bool software_backdrop_ = false;
    bool transient_ = false;
    bool mode_transitions_ready_ = false;
    bool mode_switch_animating_ = false;
    int mode_fade_pending_ = 0;
    bool screen_refresh_pending_ = false;
    bool window_screen_filter_installed_ = false;
    QButtonGroup* ring_group_ = nullptr;

    ToolButton* ring_tianmen_ = nullptr;
    ToolButton* ring_year_ = nullptr;
    ToolButton* ring_month_ = nullptr;
    ToolButton* ring_day_ = nullptr;
    ToolButton* ring_hour_ = nullptr;
    ToolButton* ring_xuannv_ = nullptr;
    ToolButton* earth_button_ = nullptr;
    ToolButton* human_button_ = nullptr;
    QLabel* general_section_ = nullptr;
    QWidget* general_grid_ = nullptr;
    QLabel* deity_section_ = nullptr;
    ToolButton* life_button_ = nullptr;
    NativeList* nav_ = nullptr;
    QSplitter* splitter_ = nullptr;
    QList<HistoryEntry> history_;
    bool nav_collapsed_ = false;
    NativeTabView* tabs_ = nullptr;
    QWidget* detail_scroll_ = nullptr;
    QWidget* legend_placeholder_ = nullptr;
    QWidget* jinkou_page_ = nullptr;
    NativeTextView* detail_view_ = nullptr;
    NativeTextView* legend_view_ = nullptr;
    MingLiView* pan_view_ = nullptr;
    NativeTextView* chuanren_view_ = nullptr;
    QFrame* chuanren_card_ = nullptr;
    JinKouView* jinkou_view_ = nullptr;
    NativeComboBox* jinkou_jiang_ = nullptr;
    NativeList* subcharts_ = nullptr;
    QLabel* notice_ = nullptr;
    int ml_dayun_ = -1;
    int ml_year_ = 0;
    int ml_month_ = 0;
    int ml_day_ = 0;

    PillarStrip* pillar_strip_ = nullptr;
    QPushButton* step_back_ = nullptr;
    QPushButton* step_forward_ = nullptr;
    QPushButton* now_button_ = nullptr;
    QPushButton* reset_button_ = nullptr;
    QPushButton* xin_edit_ = nullptr;
    QPushButton* cr_params_ = nullptr;
    QPushButton* jinkou_help_ = nullptr;
    QPushButton* save_button_ = nullptr;
    QPushButton* export_button_ = nullptr;
    QPushButton* import_button_ = nullptr;
    QPushButton* history_button_ = nullptr;
    QToolButton* user_button_ = nullptr;
    WaylandVulkanBackdrop* wayland_backdrop_ = nullptr;
};
