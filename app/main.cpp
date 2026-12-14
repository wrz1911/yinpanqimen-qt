#include <QApplication>
#include <QGuiApplication>
#include <QDateTime>
#include <QIcon>
#include <QTimer>

#if defined(QIMEN_HAS_DBUS)
#include "instance_server.h"
#endif
#include "app_paths.h"
#include "main_window.h"
#include "theme.h"

int main(int argc, char** argv) {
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
    // 开发参数 --theme 需在窗口构造前生效，否则自绘/内联样式会沿用旧主题。
    for (int i = 1; i + 1 < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) != QStringLiteral("--theme")) continue;
        const QString mode = QString::fromLocal8Bit(argv[i + 1]);
        if (mode == QStringLiteral("dark")) Theme::instance().setMode(Theme::Mode::Dark);
        else if (mode == QStringLiteral("light")) Theme::instance().setMode(Theme::Mode::Light);
    }
    // 截图模式不复用实例；正常启动时第二个实例只激活已有窗口。
    bool screenshot_mode = false;
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--screenshot")) {
            screenshot_mode = true;
            break;
        }
    }
#if defined(QIMEN_HAS_DBUS)
    if (!screenshot_mode && InstanceServer::activateExisting()) return 0;
#endif

    MainWindow window;
    window.show();

#if defined(QIMEN_HAS_DBUS)
    InstanceServer instance_server(&window);
    if (!screenshot_mode) instance_server.listen();
#endif

    // 开发期离屏验收：--screenshot <path> 抓一张窗口图后退出
    QString screenshot;
    QSize window_size;
    int pan_index = 0;
    int selected_palace = 0;
    int tab_index = -1;
    int ring_index = -1;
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
        } else if (arg == QStringLiteral("--size")) {
            const QStringList parts = QString::fromLocal8Bit(argv[i + 1]).split(QLatin1Char('x'));
            if (parts.size() == 2) window_size = QSize(parts[0].toInt(), parts[1].toInt());
        } else if (arg == QStringLiteral("--theme")) {
            const QString mode = QString::fromLocal8Bit(argv[i + 1]);
            if (mode == QStringLiteral("dark")) Theme::instance().setMode(Theme::Mode::Dark);
            else if (mode == QStringLiteral("light")) Theme::instance().setMode(Theme::Mode::Light);
        }
    }
    if (window_size.isValid()) window.resize(window_size);
    window.selectPanType(pan_index);
    if (!birth_text.isEmpty()) {
        const QDateTime birth = QDateTime::fromString(birth_text, QStringLiteral("yyyy-MM-dd HH:mm"));
        if (birth.isValid()) window.selectMingLiTime(birth);
    }
    if (yun_index >= 0) window.selectMingLiDayun(yun_index);
    for (int i = 1; i + 1 < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--mini")) window.setMiniMode(true);
    }
    // 默认启动即 Mini；--screenshot 开发截图保持完整窗口，便于回归比对。
    if (screenshot.isEmpty()) window.setMiniMode(true);
    window.selectPalace(selected_palace);
    if (ring_index >= 0) window.selectRing(ring_index);
    if (show_life) window.selectLifeStage(true);
    if (deities_mask >= 0) window.selectDeities(deities_mask);
    if (tab_index >= 0) window.selectTab(tab_index);
    if (!screenshot.isEmpty()) {
        QTimer::singleShot(600, &window, [&window, screenshot] {
            window.grab().save(screenshot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
