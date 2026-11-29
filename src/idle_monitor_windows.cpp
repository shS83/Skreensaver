
#include "idle_monitor.h"

#include <QTimer>
#include <windows.h>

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

        const DWORD elapsed = GetTickCount() - info.dwTime;
        const bool idle = timeout_ > 0 &&
                          elapsed >= static_cast<DWORD>(timeout_);

        if (idle && !isIdle_) {
            isIdle_ = true;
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

void IdleMonitor::setTimeout(int milliseconds)
{
    timeout_ = milliseconds;
    isIdle_ = false;
}
