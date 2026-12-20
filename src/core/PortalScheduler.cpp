#include "core/PortalScheduler.hpp"

#include <chrono>

PortalScheduler::PortalScheduler(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);

    connect(
        &m_timer,
        &QTimer::timeout,
        this,
        [this]() {
            if (!m_running) {
                return;
            }

            emit checkDue();
            scheduleNext();
        }
    );
}

void PortalScheduler::start()
{
    if (m_running) {
        return;
    }

    m_running = true;
    scheduleNext();
}

void PortalScheduler::stop()
{
    m_running = false;
    m_timer.stop();
}

void PortalScheduler::scheduleNext()
{
    if (!m_running) {
        return;
    }

    m_timer.start(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::hours(12)
        )
    );
}
