#pragma once

#include "core/ExerciseManager.hpp"
#include "core/ScheduleManager.hpp"
#include "core/ScheduleScheduler.hpp"
#include "services/ExerciseRepository.hpp"
#include "services/ScheduleRepository.hpp"
#include "core/ReminderScheduler.hpp"
#include "core/AutostartManager.hpp"

#include <QMainWindow>

class QStackedWidget;
class QPushButton;
class QSystemTrayIcon;
class QCloseEvent;
class QTranslator;
class DashboardView;
class ScheduleView;
class SettingsView;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupUi();
    void setupConnections();
    void applyStyle(bool darkMode);
    void loadLanguage();
    void handleThemeChanged(bool darkMode);
    void handleLanguageChanged(const QString &language);
    ExerciseManager m_exerciseManager;
    ExerciseRepository m_exerciseRepository;

    void saveExercises();
    void saveSchedule();
    ReminderScheduler m_scheduler;
    ScheduleScheduler m_scheduleScheduler;
    ScheduleManager m_scheduleManager;
    ScheduleRepository m_scheduleRepository;
    AutostartManager m_autostartManager;

    void handleReminder();
    void handleScheduleReminder(
        const QUuid &id,
        const QString &title,
        const QString &note
    );
    void showTrayMessage(const QString &message);
    void handleComplete();
    void handleSnooze();
    void handlePause(bool paused);
    void handleIntervalChanged(int minutes);
    void handleExerciseCountChanged(int count);
    void updateDashboard();
    void setupTray();

    QSystemTrayIcon *m_trayIcon = nullptr;
    bool m_quitting = false;
    bool m_darkMode = true;
    QString m_language = "pl";
    int m_intervalMinutes = 60;
    int m_exerciseCount = 2;
    QTranslator *m_translator = nullptr;

    QStackedWidget *m_pages = nullptr;
    DashboardView *m_dashboardView = nullptr;
    ScheduleView *m_scheduleView = nullptr;
    SettingsView *m_settingsView = nullptr;

    QPushButton *m_dashboardButton = nullptr;
    QPushButton *m_exercisesButton = nullptr;
    QPushButton *m_scheduleButton = nullptr;
    QPushButton *m_settingsButton = nullptr;
    QPushButton *m_closeButton = nullptr;
};