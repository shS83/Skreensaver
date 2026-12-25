#include "idle_monitor.h"
#include "idle-notify-client.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QGuiApplication>
#include <QScopeGuard>
#include <QSocketNotifier>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <xcb/xcb.h>

namespace {
bool activeXWaylandWindowIsFullscreen() {
    if (qEnvironmentVariableIsEmpty("DISPLAY"))
        return false;

    int screenNumber = 0;
    auto *connection = xcb_connect(nullptr, &screenNumber);
    const auto disconnect = qScopeGuard([connection] { xcb_disconnect(connection); });
    if (xcb_connection_has_error(connection))
        return false;

    auto screen = xcb_setup_roots_iterator(xcb_get_setup(connection));
    for (int i = 0; i < screenNumber && screen.rem; ++i)
        xcb_screen_next(&screen);
    if (!screen.rem)
        return false;

    const auto atom = [connection](const char *name) -> xcb_atom_t {
        const auto request = xcb_intern_atom(connection, true, std::strlen(name), name);
        auto *reply = xcb_intern_atom_reply(connection, request, nullptr);
        const auto release = qScopeGuard([reply] { std::free(reply); });
        return reply ? reply->atom : xcb_atom_t(XCB_ATOM_NONE);
    };
    const auto activeAtom = atom("_NET_ACTIVE_WINDOW");
    const auto stateAtom = atom("_NET_WM_STATE");
    const auto fullscreenAtom = atom("_NET_WM_STATE_FULLSCREEN");
    if (!activeAtom || !stateAtom || !fullscreenAtom)
        return false;

    const auto activeRequest = xcb_get_property(connection, false, screen.data->root,
                                                activeAtom, XCB_ATOM_WINDOW, 0, 1);
    auto *active = xcb_get_property_reply(connection, activeRequest, nullptr);
    const auto releaseActive = qScopeGuard([active] { std::free(active); });
    if (!active || active->format != 32 || active->value_len != 1)
        return false;

    const auto window = *static_cast<const xcb_window_t *>(xcb_get_property_value(active));
    if (window == XCB_WINDOW_NONE)
        return false;

    const auto stateRequest = xcb_get_property(connection, false, window,
                                               stateAtom, XCB_ATOM_ATOM, 0, 64);
    auto *state = xcb_get_property_reply(connection, stateRequest, nullptr);
    const auto releaseState = qScopeGuard([state] { std::free(state); });
    if (!state || state->format != 32)
        return false;

    const auto *flags = static_cast<const xcb_atom_t *>(xcb_get_property_value(state));
    return std::find(flags, flags + state->value_len, fullscreenAtom) != flags + state->value_len;
}
}

IdleMonitor::IdleMonitor(QObject *parent) : QObject(parent) {
    if (!QGuiApplication::platformName().startsWith("wayland"))
        return;
    display_ = wl_display_connect(nullptr);
    if (!display_)
        return;

    registry_ = wl_display_get_registry(display_);
    static const wl_registry_listener registryListener{globalAdded, globalRemoved};
    wl_registry_add_listener(registry_, &registryListener, this);
    connected_ = wl_display_roundtrip(display_) >= 0;
    if (!connected_)
        return;

    socket_ = new QSocketNotifier(wl_display_get_fd(display_), QSocketNotifier::Read, this);
    connect(socket_, &QSocketNotifier::activated, this, [this] {
        if (wl_display_dispatch(display_) < 0) {
            connected_ = false;
            socket_->setEnabled(false);
            emit availabilityChanged();
        }
    });
}

IdleMonitor::~IdleMonitor() {
    if (socket_)
        socket_->setEnabled(false);
    if (notification_)
        ext_idle_notification_v1_destroy(notification_);
    if (notifier_)
        ext_idle_notifier_v1_destroy(notifier_);
    if (seat_)
        wl_seat_destroy(seat_);
    if (registry_)
        wl_registry_destroy(registry_);
    if (display_)
        wl_display_disconnect(display_);
}

bool IdleMonitor::available() const {
    return connected_ && notifier_ && seat_;
}

bool IdleMonitor::activationInhibited() const {
    constexpr auto policyService = "org.kde.Solid.PowerManagement.PolicyAgent";
    constexpr auto policyPath = "/org/kde/Solid/PowerManagement/PolicyAgent";
    constexpr uint changeScreenSettings = 4;
    auto call = QDBusMessage::createMethodCall(policyService, policyPath, policyService, "HasInhibition");
    call << changeScreenSettings;
    const QDBusReply<bool> reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 500);
    return (reply.isValid() && reply.value()) || activeXWaylandWindowIsFullscreen();
}

void IdleMonitor::setTimeout(int milliseconds) {
    timeout_ = milliseconds;
    updateSubscription();
}

void IdleMonitor::updateSubscription() {
    if (notification_) {
        ext_idle_notification_v1_destroy(notification_);
        notification_ = nullptr;
    }
    if (available() && timeout_ > 0) {
        notification_ = ext_idle_notifier_v1_get_idle_notification(notifier_, timeout_, seat_);
        static const ext_idle_notification_v1_listener idleListener{
            [](void *data, ext_idle_notification_v1 *) { emit static_cast<IdleMonitor *>(data)->idled(); },
            [](void *data, ext_idle_notification_v1 *) { emit static_cast<IdleMonitor *>(data)->resumed(); }
        };
        if (notification_)
            ext_idle_notification_v1_add_listener(notification_, &idleListener, this);
    }
    if (connected_ && wl_display_flush(display_) < 0 && errno != EAGAIN) {
        connected_ = false;
        socket_->setEnabled(false);
        emit availabilityChanged();
    }
}

void IdleMonitor::globalAdded(void *data, wl_registry *registry, uint32_t name,
                              const char *interface, uint32_t) {
    auto &self = *static_cast<IdleMonitor *>(data);
    const bool wasAvailable = self.available();
    if (!self.seat_ && std::strcmp(interface, wl_seat_interface.name) == 0) {
        self.seat_ = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
        self.seatName_ = name;
    } else if (!self.notifier_ && std::strcmp(interface, ext_idle_notifier_v1_interface.name) == 0) {
        self.notifier_ = static_cast<ext_idle_notifier_v1 *>(
            wl_registry_bind(registry, name, &ext_idle_notifier_v1_interface, 1));
        self.notifierName_ = name;
    }
    if (!wasAvailable && self.available()) {
        self.updateSubscription();
        emit self.availabilityChanged();
    }
}

void IdleMonitor::globalRemoved(void *data, wl_registry *, uint32_t name) {
    auto &self = *static_cast<IdleMonitor *>(data);
    if (self.seat_ && name == self.seatName_) {
        wl_seat_destroy(self.seat_);
        self.seat_ = nullptr;
    } else if (self.notifier_ && name == self.notifierName_) {
        ext_idle_notifier_v1_destroy(self.notifier_);
        self.notifier_ = nullptr;
    } else {
        return;
    }
    self.updateSubscription();
    emit self.availabilityChanged();
}
