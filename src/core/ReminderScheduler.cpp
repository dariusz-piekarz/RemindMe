#include "core/ReminderScheduler.hpp"

#include <QDateTime>

#include <chrono>

ReminderScheduler::ReminderScheduler(QObject *parent)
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

            emit reminderDue();
            scheduleNext();
        }
    );
}

void ReminderScheduler::start()
{
    if (m_running) {
        return;
    }

    m_running = true;
    m_paused = false;
    scheduleNext();
}

void ReminderScheduler::stop()
{
    m_running = false;
    m_paused = false;
    m_timer.stop();
}

void ReminderScheduler::snooze(int minutes)
{
    if (!m_running || minutes <= 0) {
        return;
    }

    m_paused = false;
    m_nextReminder =
        QDateTime::currentDateTime().addSecs(minutes * 60);
    m_timer.start(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::minutes(minutes)
        )
    );
}

void ReminderScheduler::setPaused(bool paused)
{
    if (!m_running) {
        return;
    }

    m_paused = paused;

    if (m_paused) {
        m_timer.stop();
        m_nextReminder = {};
    } else {
        scheduleNext();
    }
}

void ReminderScheduler::setIntervalMinutes(int minutes)
{
    m_intervalMinutes = qBound(1, minutes, 1440);

    if (m_running && !m_paused) {
        scheduleNext();
    }
}

bool ReminderScheduler::isRunning() const noexcept
{
    return m_running;
}

bool ReminderScheduler::isPaused() const noexcept
{
    return m_paused;
}

QDateTime ReminderScheduler::nextReminderAt() const
{
    return m_nextReminder;
}

void ReminderScheduler::scheduleNext()
{
    if (!m_running || m_paused) {
        return;
    }

    m_nextReminder =
        QDateTime::currentDateTime().addSecs(
            m_intervalMinutes * 60
        );

    m_timer.start(
        std::chrono::minutes(m_intervalMinutes)
    );
}