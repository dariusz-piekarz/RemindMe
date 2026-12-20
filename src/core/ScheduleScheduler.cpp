#include "core/ScheduleScheduler.hpp"

#include <QDateTime>

#include <algorithm>

ScheduleScheduler::ScheduleScheduler(QObject *parent)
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

            const QDateTime now = QDateTime::currentDateTime();

            for (auto &entry : m_entries) {
                if (entry.enabled &&
                    entry.dateTime <= now) {
                    entry.enabled = false;

                    emit scheduleDue(
                        entry.id,
                        entry.title,
                        entry.note
                    );
                }
            }

            scheduleNext();
        }
    );
}

void ScheduleScheduler::start()
{
    if (m_running) {
        return;
    }

    m_running = true;
    scheduleNext();
}

void ScheduleScheduler::stop()
{
    m_running = false;
    m_timer.stop();
}

void ScheduleScheduler::setEntries(
    const QVector<ScheduleEntry> &entries)
{
    m_entries = entries;

    if (m_running) {
        scheduleNext();
    }
}

void ScheduleScheduler::scheduleNext()
{
    if (!m_running) {
        return;
    }

    const QDateTime now = QDateTime::currentDateTime();

    auto next = std::min_element(
        m_entries.cbegin(),
        m_entries.cend(),
        [](const ScheduleEntry &left,
           const ScheduleEntry &right) {
            return left.dateTime < right.dateTime;
        }
    );

    while (next != m_entries.cend() &&
           (!next->enabled || next->dateTime <= now)) {
        if (next->enabled && next->dateTime <= now) {
            break;
        }

        ++next;
    }

    if (next == m_entries.cend()) {
        m_timer.stop();
        return;
    }

    m_timer.start(qMax<qint64>(
        0,
        now.msecsTo(next->dateTime)
    ));
}
