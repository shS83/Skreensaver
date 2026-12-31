#pragma once
#include <QObject>
#include <cstdint>

#include <QTimer>
struct xcb_connection_t;

struct wl_display;
struct wl_registry;
struct wl_seat;
struct ext_idle_notifier_v1;
struct ext_idle_notification_v1;
class QSocketNotifier;

class IdleMonitor : public QObject {
    Q_OBJECT
public:
    explicit IdleMonitor(QObject *parent);
    ~IdleMonitor() override;
    bool available() const;
    bool activationInhibited() const;
    void setTimeout(int milliseconds);

signals:
    void idled();
    void resumed();
    void availabilityChanged();

private:
    static void globalAdded(void *, wl_registry *, uint32_t, const char *, uint32_t);
    static void globalRemoved(void *, wl_registry *, uint32_t);
    void updateSubscription();

    wl_display *display_ = nullptr;
    wl_registry *registry_ = nullptr;
    wl_seat *seat_ = nullptr;
    ext_idle_notifier_v1 *notifier_ = nullptr;
    ext_idle_notification_v1 *notification_ = nullptr;
    QSocketNotifier *socket_ = nullptr;
    uint32_t seatName_ = 0;
    uint32_t notifierName_ = 0;
    bool connected_ = false;

    int timeout_ = 0;
    QTimer *timer_ = nullptr;
    bool isIdle_ = false;
#ifndef Q_OS_WIN
    bool nativeReady() const;
    void pollIdle();
    void acceptSample(bool valid, quint64 milliseconds);
    xcb_connection_t *xcb_ = nullptr;
    uint32_t root_ = 0;
    bool fallbackReady_ = false;
    bool pending_ = false;
#endif
};
