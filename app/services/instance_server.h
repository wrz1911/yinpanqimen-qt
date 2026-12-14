#pragma once

#if defined(QIMEN_HAS_DBUS)

#include <QObject>

class MainWindow;

// Linux 单实例：通过会话 D-Bus 注册服务，第二个实例调用 activate() 后退出。
class InstanceServer : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.wrz1911.yinpanqimen.Instance")
public:
    explicit InstanceServer(MainWindow* window);

    bool listen();
    static bool activateExisting();

public slots:
    void activate();

private:
    MainWindow* window_ = nullptr;
};

#endif
