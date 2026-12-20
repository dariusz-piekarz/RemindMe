#pragma once

#include <QWidget>
#include <QDateTime>

class QPushButton;
class QLabel;

class DashboardView final : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardView(QWidget *parent = nullptr);

    void setReminderPaused(bool paused);
    void setNextReminder(const QDateTime &dateTime);
    void setActiveExerciseCount(int count);
    void setIntervalMinutes(int minutes);

signals:
    void completeRequested();
    void snoozeRequested();
    void pauseRequested(bool paused);

private:
    void setupUi();
    void setupConnections();

    QPushButton *m_completeButton = nullptr;
    QPushButton *m_snoozeButton = nullptr;
    QPushButton *m_pauseButton = nullptr;
    QLabel *m_nextReminderValue = nullptr;
    QLabel *m_nextReminderDescription = nullptr;
    QLabel *m_exerciseCountValue = nullptr;
    QLabel *m_intervalValue = nullptr;
    bool m_reminderPaused = false;
};