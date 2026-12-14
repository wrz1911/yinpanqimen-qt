#pragma once

#if defined(QIMEN_HAS_VARLINK)

#include <QObject>

#include <memory>

class MainWindow;

// Linux 单实例：sd-varlink + sd-event，Unix socket 路径由 XDG_RUNTIME_DIR 决定。
class InstanceServer : public QObject {
    Q_OBJECT
public:
    explicit InstanceServer(MainWindow* window);
    ~InstanceServer() override;

    bool listen();
    static bool isSocketActivated();
    static bool activateExisting();
    void activate();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

#endif
