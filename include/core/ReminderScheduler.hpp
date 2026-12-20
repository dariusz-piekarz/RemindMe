#pragma once

#include <QObject>
#include <QTimer>
#include <QDateTime>

class ReminderScheduler final : public QObject
{
    Q_OBJECT

public:
    explicit ReminderScheduler(QObject *parent = nullptr);

    void start();
    void stop();
    void snooze(int minutes);
    void setPaused(bool paused);
    void setIntervalMinutes(int minutes);

    [[nodiscard]]
    bool isRunning() const noexcept;

    [[nodiscard]]
    bool isPaused() const noexcept;

    [[nodiscard]]
    QDateTime nextReminderAt() const;

signals:
    void reminderDue();

private:
    void scheduleNext();

    QTimer m_timer;
    QDateTime m_nextReminder;
    bool m_running = false;
    bool m_paused = false;
    int m_intervalMinutes = 60;
};