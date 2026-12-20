#pragma once

#include "models/ScheduleEntry.hpp"

#include <QObject>
#include <QTimer>
#include <QVector>

class ScheduleScheduler final : public QObject
{
    Q_OBJECT

public:
    explicit ScheduleScheduler(QObject *parent = nullptr);

    void start();
    void stop();
    void setEntries(const QVector<ScheduleEntry> &entries);

signals:
    void scheduleDue(
        const QUuid &id,
        const QString &title,
        const QString &note
    );

private:
    void scheduleNext();

    QTimer m_timer;
    QVector<ScheduleEntry> m_entries;
    bool m_running = false;
};
