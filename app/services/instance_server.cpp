#include "instance_server.h"

#if defined(QIMEN_HAS_VARLINK)

#include "main_window.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSocketNotifier>
#include <QStandardPaths>
#include <QString>

#include <systemd/sd-event.h>
#include <systemd/sd-varlink-idl.h>
#include <systemd/sd-varlink.h>

#include <cerrno>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr auto kMethod = "com.wrz1911.yinpanqimen.Instance.Activate";
constexpr auto kSocketName = "instance.varlink";
constexpr auto kInterfaceIdl =
    "interface com.wrz1911.yinpanqimen.Instance\n"
    "method Activate() -> ()\n";
constexpr auto kRuntimeSubdir = "yinpanqimen";

QString socketDirectory() {
    QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtime.isEmpty()) {
        runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    }
    if (runtime.isEmpty()) return {};
    return runtime + QLatin1Char('/') + QLatin1String(kRuntimeSubdir);
}

QString socketPath() {
    const QString dir = socketDirectory();
    return dir.isEmpty() ? QString() : dir + QLatin1Char('/') + QLatin1String(kSocketName);
}

bool ensureSocketDirectory(const QString& dir) {
    if (dir.isEmpty()) return false;
    if (!QDir().mkpath(dir)) return false;
    const QByteArray native = QFile::encodeName(dir);
    return ::chmod(native.constData(), 0700) == 0;
}

bool socketIsStale(const QString& path) {
    sd_varlink* link = nullptr;
    const QByteArray address = QFile::encodeName(path);
    if (sd_varlink_connect_address(&link, address.constData()) >= 0) {
        sd_varlink_close_unref(link);
        return false;
    }
    return errno == ECONNREFUSED;
}

void activateWindow(MainWindow* window) {
    if (!window) return;
    window->showNormal();
    window->raise();
    window->activateWindow();
}

}  // namespace

struct InstanceServer::Impl {
    MainWindow* window = nullptr;
    InstanceServer* owner = nullptr;
    sd_varlink_server* server = nullptr;
    sd_varlink_interface* interface = nullptr;
    sd_event* event = nullptr;
    QSocketNotifier* notifier = nullptr;
    QString socket_path;
    bool self_bound = false;

    static int onActivate(sd_varlink* link, sd_json_variant*,
                          sd_varlink_method_flags_t, void* userdata) {
        auto* self = static_cast<Impl*>(userdata);
        if (self) activateWindow(self->window);
        return sd_varlink_reply(link, nullptr);
    }

    int listen() {
        // INHERIT_USERDATA 让 method 回调收到 server 的 userdata；
        // 否则 onActivate 收到的 self 为空，只能回复成功而不会激活窗口。
        const auto flags = static_cast<sd_varlink_server_flags_t>(
            SD_VARLINK_SERVER_MYSELF_ONLY | SD_VARLINK_SERVER_INHERIT_USERDATA);
        if (sd_varlink_server_new(&server, flags) < 0) {
            return -1;
        }
        sd_varlink_server_set_info(server, "wrz1911", "YinPanQiMen", "0.1",
                                   "https://github.com/wrz1911/yinpanqimen-qt");
        sd_varlink_server_set_userdata(server, this);
        if (sd_varlink_server_bind_method(server, kMethod, onActivate) < 0) {
            return -1;
        }
        if (sd_varlink_idl_parse(kInterfaceIdl, nullptr, nullptr, &interface) < 0) {
            return -1;
        }
        if (sd_varlink_server_add_interface(server, interface) < 0) {
            return -1;
        }

        int count = sd_varlink_server_listen_auto(server);
        if (count < 0) return count;
        if (count == 0) {
            const QString dir = socketDirectory();
            socket_path = socketPath();
            if (socket_path.isEmpty() || !ensureSocketDirectory(dir)) return -1;
            const QByteArray path = QFile::encodeName(socket_path);
            if (::access(path.constData(), F_OK) == 0 && socketIsStale(socket_path)) {
                ::unlink(path.constData());
            }
            if (sd_varlink_server_listen_address(server, path.constData(), 0600) < 0) {
                return -1;
            }
            self_bound = true;
        }

        if (sd_event_new(&event) < 0) return -1;
        if (sd_varlink_server_attach_event(server, event, 0) < 0) return -1;
        const int fd = sd_event_get_fd(event);
        if (fd < 0) return -1;
        notifier = new QSocketNotifier(fd, QSocketNotifier::Read, owner);
        QObject::connect(notifier, &QSocketNotifier::activated, owner, [this] {
            // sd_event_run 只处理一个事件；循环清空当前可读数据，避免饿死主循环。
            while (sd_event_run(event, 0) > 0) {
            }
        });
        return 0;
    }

    void cleanup() {
        if (notifier) {
            notifier->setEnabled(false);
            delete notifier;
            notifier = nullptr;
        }
        if (server) {
            sd_varlink_server_detach_event(server);
            sd_varlink_server_unref(server);
            server = nullptr;
        }
        if (event) {
            sd_event_unref(event);
            event = nullptr;
        }
        if (interface) {
            sd_varlink_interface_free(interface);
            interface = nullptr;
        }
        if (self_bound && !socket_path.isEmpty()) {
            const QByteArray path = QFile::encodeName(socket_path);
            ::unlink(path.constData());
        }
        self_bound = false;
    }
};

InstanceServer::InstanceServer(MainWindow* window)
    : QObject(window), impl_(std::make_unique<Impl>()) {
    impl_->window = window;
    impl_->owner = this;
}

InstanceServer::~InstanceServer() {
    impl_->cleanup();
}

bool InstanceServer::listen() {
    if (impl_->server) return true;
    if (impl_->listen() < 0) {
        std::fprintf(stderr, "instance: sd-varlink listen failed\n");
        impl_->cleanup();
        return false;
    }
    return true;
}

bool InstanceServer::isSocketActivated() {
    const QByteArray fds = qgetenv("LISTEN_FDS");
    const QByteArray pid = qgetenv("LISTEN_PID");
    if (fds.isEmpty() || pid.isEmpty()) return false;
    bool ok = false;
    const qlonglong listen_pid = pid.toLongLong(&ok);
    return ok && listen_pid == static_cast<qlonglong>(::getpid()) &&
           fds.toInt() > 0;
}

bool InstanceServer::activateExisting() {
    const QString path = socketPath();
    if (path.isEmpty()) return false;
    const QByteArray address = QFile::encodeName(path);
    sd_varlink* link = nullptr;
    if (sd_varlink_connect_address(&link, address.constData()) < 0) return false;
    sd_varlink_set_relative_timeout(link, 5000000);
    const char* error = nullptr;
    const int result = sd_varlink_call(link, kMethod, nullptr, nullptr, &error);
    sd_varlink_close_unref(link);
    return result >= 0 && error == nullptr;
}

void InstanceServer::activate() {
    activateWindow(impl_->window);
}

#endif
