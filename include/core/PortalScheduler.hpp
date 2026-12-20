#pragma once

#include <QObject>
#include <QTimer>

class PortalScheduler final : public QObject
{
    Q_OBJECT

public:
    explicit PortalScheduler(QObject *parent = nullptr);

    void start();
    void stop();

signals:
    void checkDue();

private:
    void scheduleNext();

    QTimer m_timer;
    bool m_running = false;
};
