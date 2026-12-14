#include "instance_server.h"

#if defined(QIMEN_HAS_DBUS)

#include "main_window.h"

#include <QDBusConnection>
#include <QDBusMessage>

namespace {
constexpr auto kService = "com.wrz1911.yinpanqimen";
constexpr auto kPath = "/com/wrz1911/yinpanqimen";
constexpr auto kInterface = "com.wrz1911.yinpanqimen.Instance";
} // namespace

InstanceServer::InstanceServer(MainWindow* window) : QObject(window), window_(window) {}

bool InstanceServer::listen() {
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return false;
    if (!bus.registerService(QString::fromLatin1(kService))) return false;
    return bus.registerObject(QString::fromLatin1(kPath), this,
                              QDBusConnection::ExportAllSlots);
}

bool InstanceServer::activateExisting() {
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return false;
    const QDBusMessage call = QDBusMessage::createMethodCall(
        QString::fromLatin1(kService), QString::fromLatin1(kPath),
        QString::fromLatin1(kInterface), QStringLiteral("activate"));
    const QDBusMessage reply = bus.call(call, QDBus::Block, 300);
    return reply.type() == QDBusMessage::ReplyMessage;
}

void InstanceServer::activate() {
    if (!window_) return;
    window_->showNormal();
    window_->raise();
    window_->activateWindow();
}

#endif
