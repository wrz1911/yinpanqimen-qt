#include <QApplication>
#include <QChronoTimer>
#include <QGuiApplication>
#include <QDateTime>
#include <QIcon>
#include <QStyleHints>
#include <QTimer>

#include <cstdio>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#if defined(__linux__) && defined(__has_include)
#if __has_include(<stacktrace>)
#include <stacktrace>
#define QIMEN_HAS_STACKTRACE 1
#endif
#endif

#if defined(QIMEN_HAS_VARLINK)
#include "instance_server.h"
#include <systemd/sd-daemon.h>
#endif
#include "arch/cpu_features.h"
#include "app_paths.h"
#include "headless.h"
#include "main_window.h"
#include "theme.h"

int main(int argc, char** argv) {
    try {
    // 无头引擎调试：必须在创建 QApplication / 初始化 Qt 之前分流；
    // 与 --screenshot 的离屏/软件背景路径无关。
    if (qimen::headless::is_invocation(argc, argv)) {
        return qimen::headless::run(argc, argv);
    }
    qimen::arch::verify_cpu_features();
    // X11/xcb 支持已移除；在 QApplication 初始化前直接拒绝强制 xcb。
    if (qEnvironmentVariable("QT_QPA_PLATFORM") == QLatin1String("xcb")) {
        throw std::runtime_error(
            "YinPanQiMen 仅支持原生 Wayland；X11/xcb 已移除，不回退 XWayland");
    }
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("YinPanQiMen"));
    QApplication::setApplicationDisplayName(QStringLiteral("阴盘奇门遁甲"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app.png")));
    QApplication::setOrganizationName(QStringLiteral("DiTianTai"));
    QApplication::setOrganizationDomain(QStringLiteral("github.com/wrz1911"));
    QGuiApplication::setDesktopFileName(QStringLiteral("com.wrz1911.yinpanqimen"));
    // 配置/历史统一放到 <文档>/奇门；旧 QSettings 首次迁移过去。
    qimen::paths::migrateLegacySettings();
    Theme::instance().initialize();
    // 开发参数 --theme 先记下，窗口构造后统一覆盖（构造会读取 settings 主题）。
    std::optional<Theme::Mode> theme_override;
    for (int i = 1; i + 1 < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) != QStringLiteral("--theme")) continue;
        const QString mode = QString::fromLocal8Bit(argv[i + 1]);
        if (mode == QStringLiteral("dark")) theme_override = Theme::Mode::Dark;
        else if (mode == QStringLiteral("light")) theme_override = Theme::Mode::Light;
    }
    // 截图模式不复用实例；正常启动时第二个实例只激活已有窗口。
    bool screenshot_mode = false;
    bool theme_dump = false;
    bool force_full = false;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QStringLiteral("--screenshot")) screenshot_mode = true;
        if (arg == QStringLiteral("--theme-dump")) theme_dump = true;
        if (arg == QStringLiteral("--full")) force_full = true;
    }
    // 截图/主题导出是开发工具，固定走软件背景；正常 GUI 不允许软件回退。
    const bool software_backdrop = screenshot_mode || theme_dump;
#if defined(Q_OS_LINUX)
    if (!software_backdrop &&
        QGuiApplication::platformName() != QLatin1String("wayland")) {
        throw std::runtime_error(
            "YinPanQiMen 仅支持原生 Wayland；当前平台不是 Wayland，不回退 XWayland");
    }
#endif
#if defined(QIMEN_HAS_VARLINK)
    if (!screenshot_mode && !theme_dump && !InstanceServer::isSocketActivated() &&
        InstanceServer::activateExisting()) {
        return 0;
    }
#endif

    MainWindow window(software_backdrop);
    window.setTransient(screenshot_mode || theme_dump);
    if (theme_override) Theme::instance().setMode(*theme_override);
    window.show();
    window.attachWaylandBackdrop();

    if (theme_dump) {
        const Theme& theme = Theme::instance();
        const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
        const char* scheme_name = scheme == Qt::ColorScheme::Dark
                                      ? "dark"
                                      : (scheme == Qt::ColorScheme::Light ? "light" : "unknown");
        std::printf("platform=%s dpr=%.3f colorScheme=%s mode=%d\n",
                    QGuiApplication::platformName().toUtf8().constData(),
                    window.devicePixelRatioF(), scheme_name,
                    std::to_underlying(theme.mode()));
        std::printf("window=%s surface=%s card=%s subtle=%s border=%s\n",
                    theme.window().name().toUtf8().constData(),
                    theme.surface().name().toUtf8().constData(),
                    theme.card().name().toUtf8().constData(),
                    theme.surfaceSubtle().name().toUtf8().constData(),
                    theme.border().name().toUtf8().constData());
        std::printf("text=%s text2=%s text3=%s gold=%s accent=%s\n",
                    theme.textPrimary().name().toUtf8().constData(),
                    theme.textSecondary().name().toUtf8().constData(),
                    theme.textTertiary().name().toUtf8().constData(),
                    theme.gold().name().toUtf8().constData(),
                    theme.theme().name().toUtf8().constData());
        std::printf("font=%s\n", QApplication::font().family().toUtf8().constData());
        return 0;
    }

#if defined(QIMEN_HAS_VARLINK)
    InstanceServer instance_server(&window);
    if (!screenshot_mode) instance_server.listen();
#endif

    // 开发期离屏预览：--screenshot <path> 抓一张窗口图后退出；不是验收/测试手段，
    // 真实桌面验收见 tools/test_on_demand.sh desktop。
    QString screenshot;
    QSize window_size;
    int pan_index = 0;
    int selected_palace = 0;
    int tab_index = -1;
    int ring_index = -1;
    bool toggle_full = false;
    bool show_life = false;
    int deities_mask = -1;
    QString birth_text;
    int yun_index = -1;
    for (int i = 1; i + 1 < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QStringLiteral("--screenshot")) {
            screenshot = QString::fromLocal8Bit(argv[i + 1]);
        } else if (arg == QStringLiteral("--pan")) {
            pan_index = QString::fromLocal8Bit(argv[i + 1]).toInt() - 1;
        } else if (arg == QStringLiteral("--tab")) {
            tab_index = QString::fromLocal8Bit(argv[i + 1]).toInt();
        } else if (arg == QStringLiteral("--select")) {
            selected_palace = QString::fromLocal8Bit(argv[i + 1]).toInt();
        } else if (arg == QStringLiteral("--ring")) {
            ring_index = QString::fromLocal8Bit(argv[i + 1]).toInt();
        } else if (arg == QStringLiteral("--life")) {
            show_life = true;
        } else if (arg == QStringLiteral("--deities")) {
            deities_mask = QString::fromLocal8Bit(argv[i + 1]).toInt();
        } else if (arg == QStringLiteral("--birth")) {
            birth_text = QString::fromLocal8Bit(argv[i + 1]);
        } else if (arg == QStringLiteral("--yun")) {
            yun_index = QString::fromLocal8Bit(argv[i + 1]).toInt();
        } else if (arg == QStringLiteral("--toggle-full")) {
            toggle_full = true;
        } else if (arg == QStringLiteral("--size")) {
            const QStringList parts = QString::fromLocal8Bit(argv[i + 1]).split(QLatin1Char('x'));
            if (parts.size() == 2) window_size = QSize(parts[0].toInt(), parts[1].toInt());
        }
    }
    if (window_size.isValid()) window.resize(window_size);
    window.selectPanType(pan_index);
    if (!birth_text.isEmpty()) {
        const QDateTime birth = QDateTime::fromString(birth_text, QStringLiteral("yyyy-MM-dd HH:mm"));
        if (birth.isValid()) window.selectMingLiTime(birth);
    }
    if (yun_index >= 0) window.selectMingLiDayun(yun_index);
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QStringLiteral("--mini")) window.setMiniMode(true);
        if (arg == QStringLiteral("--toggle-full")) toggle_full = true;
    }
    // 默认启动即 Mini；--screenshot 开发截图保持完整窗口，便于回归比对。
    if (screenshot.isEmpty() && !force_full) window.setMiniMode(true);
    window.selectPalace(selected_palace);
    if (ring_index >= 0) window.selectRing(ring_index);
    if (show_life) window.selectLifeStage(true);
    if (deities_mask >= 0) window.selectDeities(deities_mask);
    if (tab_index >= 0) window.selectTab(tab_index);
    if (toggle_full) {
        QTimer::singleShot(100, &window, [&window] { window.setMiniMode(false); });
    }
    if (!screenshot.isEmpty()) {
        QTimer::singleShot(toggle_full ? 1200 : 600, &window, [&window, screenshot] {
            window.grab().save(screenshot);
            QCoreApplication::quit();
        });
    }

#if defined(QIMEN_HAS_VARLINK)
    // systemd Type=notify：所有初始化完成后才报告 READY；运行期发送 watchdog。
    QChronoTimer watchdog(std::chrono::seconds(10));
    watchdog.callOnTimeout([] { sd_notify(0, "WATCHDOG=1"); });
    watchdog.start();
    sd_notify(0, "READY=1");
#endif

    return app.exec();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "YinPanQiMen 致命错误: %s\n", e.what());
#if defined(QIMEN_HAS_STACKTRACE)
        std::fprintf(stderr, "%s\n",
                     std::to_string(std::stacktrace::current()).c_str());
#endif
        return 1;
    }
}
