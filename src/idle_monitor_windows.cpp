
#include "idle_monitor.h"

#include <QTimer>
#include <QString>
#include <QDebug>
#include <windows.h>
#include <shellapi.h>

IdleMonitor::IdleMonitor(QObject *parent)
    : QObject(parent)
{
    timer_ = new QTimer(this);
    timer_->setInterval(250);

    connect(timer_, &QTimer::timeout, this, [this] {
        LASTINPUTINFO info{};
        info.cbSize = sizeof(LASTINPUTINFO);

        if (!GetLastInputInfo(&info))
            return;

        HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
        wchar_t name[256]{};
        const bool unlocked = desktop && GetUserObjectInformationW(desktop, UOI_NAME, name, sizeof(name), nullptr)
            && QString::fromWCharArray(name).compare("Default", Qt::CaseInsensitive) == 0;
        if (desktop) CloseDesktop(desktop);
        if (!unlocked) {
            if (isIdle_) { isIdle_ = false; emit resumed(); }
            return;
        }
        const DWORD elapsed = GetTickCount() - info.dwTime;
        const bool idle = timeout_ > 0 &&
                          elapsed >= static_cast<DWORD>(timeout_);

        if (idle && !isIdle_) {
            isIdle_ = true;
            qInfo() << "Windows idle timeout reached:" << elapsed << "ms";
            emit idled();
        } else if (!idle && isIdle_) {
            isIdle_ = false;
            emit resumed();
        }
    });

    timer_->start();
}

IdleMonitor::~IdleMonitor() = default;

bool IdleMonitor::available() const
{
    return true;
}

bool IdleMonitor::activationInhibited() const
{
    QUERY_USER_NOTIFICATION_STATE state;
    if (FAILED(SHQueryUserNotificationState(&state)))
        return false;
    return state == QUNS_BUSY || state == QUNS_RUNNING_D3D_FULL_SCREEN ||
           state == QUNS_PRESENTATION_MODE;
}

void IdleMonitor::setTimeout(int milliseconds)
{
    timeout_ = milliseconds;
    isIdle_ = false;
}
