#pragma once

#include "core/ExerciseManager.hpp"
#include "core/ScheduleManager.hpp"
#include "core/PortalManager.hpp"
#include "core/PortalScheduler.hpp"
#include "core/TravelManager.hpp"
#include "core/ScheduleScheduler.hpp"
#include "services/ExerciseRepository.hpp"
#include "services/ScheduleRepository.hpp"
#include "services/PortalRepository.hpp"
#include "services/PortalChecker.hpp"
#include "services/TravelRepository.hpp"
#include "core/ReminderScheduler.hpp"
#include "core/AutostartManager.hpp"

#include <QMainWindow>

class QStackedWidget;
class QPushButton;
class QSystemTrayIcon;
class QCloseEvent;
class QTranslator;
class QWidget;
class DashboardView;
class ScheduleView;
class PortalsView;
class TravelView;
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
    void ensureTravelView();
    void releaseTravelView();
    void applyStyle(bool darkMode);
    void loadLanguage();
    void handleThemeChanged(bool darkMode);
    void handleLanguageChanged(const QString &language);
    ExerciseManager m_exerciseManager;
    ExerciseRepository m_exerciseRepository;

    void saveExercises();
    void saveSchedule();
    void savePortals();
    void saveTravel();
    ReminderScheduler m_scheduler;
    ScheduleScheduler m_scheduleScheduler;
    ScheduleManager m_scheduleManager;
    ScheduleRepository m_scheduleRepository;
    PortalManager m_portalManager;
    PortalRepository m_portalRepository;
    PortalScheduler m_portalScheduler;
    PortalChecker m_portalChecker;
    TravelManager m_travelManager;
    TravelRepository m_travelRepository;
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
    bool m_travelLoaded = false;
    bool m_darkMode = true;
    QString m_language = "pl";
    int m_intervalMinutes = 60;
    int m_exerciseCount = 2;
    QTranslator *m_translator = nullptr;

    QStackedWidget *m_pages = nullptr;
    DashboardView *m_dashboardView = nullptr;
    ScheduleView *m_scheduleView = nullptr;
    PortalsView *m_portalsView = nullptr;
    TravelView *m_travelView = nullptr;
    QWidget *m_travelPlaceholder = nullptr;
    SettingsView *m_settingsView = nullptr;

    QPushButton *m_dashboardButton = nullptr;
    QPushButton *m_exercisesButton = nullptr;
    QPushButton *m_scheduleButton = nullptr;
    QPushButton *m_portalsButton = nullptr;
    QPushButton *m_travelButton = nullptr;
    QPushButton *m_settingsButton = nullptr;
    QPushButton *m_closeButton = nullptr;
};