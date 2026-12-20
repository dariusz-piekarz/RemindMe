#include "ui/MainWindow.hpp"
#include "ui/DashboardView.hpp"
#include "ui/ExercisesView.hpp"
#include "ui/ScheduleView.hpp"
#include "ui/PortalsView.hpp"
#include "ui/TravelView.hpp"
#include "ui/SettingsView.hpp"
#include "core/ExerciseSelector.hpp"

#include <QMessageBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QStyle>
#include <QFile>
#include <QDebug>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QCloseEvent>
#include <QApplication>
#include <QCoreApplication>
#include <QProcess>
#include <QSettings>
#include <QStyle>
#include <QTranslator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("RemindMe"));
    resize(1000, 650);
    setMinimumSize(760, 480);

    QSettings settings("RemindMe", "RemindMe");
    m_darkMode =
        settings.value("darkMode", true).toBool();
    m_language =
        settings.value("language", "pl").toString();
    m_intervalMinutes =
        settings.value("intervalMinutes", 60).toInt();
    m_exerciseCount =
        settings.value("exerciseCount", 2).toInt();

    loadLanguage();
    const auto exercises = m_exerciseRepository.load();

    for (const auto &exercise : exercises) {
        m_exerciseManager.addExercise(exercise);
    }

    const auto scheduleEntries =
        m_scheduleRepository.load();

    for (const auto &entry : scheduleEntries) {
        m_scheduleManager.addEntry(entry);
    }

    const auto portalSources =
        m_portalRepository.load();

    for (const auto &source : portalSources) {
        m_portalManager.addSource(source);
    }

    m_autostartManager.ensureEnabledOnFirstRun();

    setupUi();
    setupConnections();
    applyStyle(m_darkMode);
    setupTray();

    connect(
        &m_scheduler,
        &ReminderScheduler::reminderDue,
        this,
        &MainWindow::handleReminder
    );

    connect(
        &m_scheduleScheduler,
        &ScheduleScheduler::scheduleDue,
        this,
        &MainWindow::handleScheduleReminder
    );

    connect(
        &m_portalScheduler,
        &PortalScheduler::checkDue,
        this,
        [this]() {
            m_portalChecker.check(
                m_portalManager.sources()
            );
        }
    );

    connect(
        &m_portalChecker,
        &PortalChecker::matchFound,
        this,
        [this](const QString &portalName,
               const QString &searchPhrase) {
            showTrayMessage(
                tr("Portal %1: znaleziono „%2”.")
                    .arg(portalName)
                    .arg(searchPhrase)
            );
        }
    );

    m_scheduleScheduler.setEntries(
        m_scheduleManager.entries()
    );

    m_scheduler.setIntervalMinutes(m_intervalMinutes);
    m_scheduler.start();
    m_scheduleScheduler.start();
    m_portalScheduler.start();
    updateDashboard();
}

void MainWindow::setupUi()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Panel nawigacyjny
    auto *sidebar = new QWidget(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);

    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(16, 24, 16, 16);
    sidebarLayout->setSpacing(8);

    auto *appTitle = new QLabel(tr("RemindMe"), sidebar);
    appTitle->setObjectName("appTitle");

    m_dashboardButton = new QPushButton(tr("Dashboard"), sidebar);
    m_exercisesButton = new QPushButton(tr("Ćwiczenia"), sidebar);
    m_scheduleButton = new QPushButton(tr("Harmonogram"), sidebar);
    m_portalsButton = new QPushButton(tr("Portale"), sidebar);
    m_travelButton = new QPushButton(tr("Podróże"), sidebar);
    m_settingsButton = new QPushButton(tr("Ustawienia"), sidebar);
    m_closeButton = new QPushButton(tr("Zamknij"), sidebar);
    m_closeButton->setObjectName("closeButton");

    sidebarLayout->addWidget(appTitle);
    sidebarLayout->addSpacing(24);

    sidebarLayout->addWidget(m_dashboardButton);
    sidebarLayout->addWidget(m_exercisesButton);
    sidebarLayout->addWidget(m_scheduleButton);
    sidebarLayout->addWidget(m_portalsButton);
    sidebarLayout->addWidget(m_travelButton);

    sidebarLayout->addStretch();

    sidebarLayout->addWidget(m_settingsButton);
    sidebarLayout->addWidget(m_closeButton);

    // Obszar roboczy
    m_pages = new QStackedWidget(central);
    m_pages->setObjectName("pages");

    m_dashboardView = new DashboardView(m_pages);
    m_pages->addWidget(m_dashboardView);
    auto *exercisesView =
    new ExercisesView(m_exerciseManager, m_pages);

    connect(
        exercisesView,
        &ExercisesView::exercisesChanged,
        this,
        &MainWindow::saveExercises
    );

    m_pages->addWidget(exercisesView);

    m_scheduleView =
        new ScheduleView(m_scheduleManager, m_pages);

    connect(
        m_scheduleView,
        &ScheduleView::scheduleChanged,
        this,
        &MainWindow::saveSchedule
    );

    m_pages->addWidget(m_scheduleView);

    m_portalsView =
        new PortalsView(m_portalManager, m_pages);

    connect(
        m_portalsView,
        &PortalsView::portalsChanged,
        this,
        &MainWindow::savePortals
    );

    m_pages->addWidget(m_portalsView);

    m_travelPlaceholder =
        new QWidget(m_pages);
    m_pages->addWidget(m_travelPlaceholder);

    m_settingsView = new SettingsView(
        m_autostartManager.isEnabled(),
        m_darkMode,
        m_language,
        m_intervalMinutes,
        m_exerciseCount,
        m_pages
    );

    m_pages->addWidget(m_settingsView);

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(m_pages, 1);
}

void MainWindow::setupConnections()
{
    const auto navigate = [this](int index) {
        if (index == 4) {
            ensureTravelView();
        } else {
            releaseTravelView();
        }

        m_pages->setCurrentIndex(index);

        QPushButton *buttons[] = {
            m_dashboardButton,
            m_exercisesButton,
            m_scheduleButton,
            m_portalsButton,
            m_travelButton,
            m_settingsButton
        };

        for (int i = 0; i < 6; ++i) {
            buttons[i]->setProperty("active", i == index);

            buttons[i]->style()->unpolish(buttons[i]);
            buttons[i]->style()->polish(buttons[i]);
            buttons[i]->update();
        }
    };

    connect(m_dashboardButton, &QPushButton::clicked,
            this, [navigate]() { navigate(0); });

    connect(m_exercisesButton, &QPushButton::clicked,
            this, [navigate]() { navigate(1); });

    connect(m_scheduleButton, &QPushButton::clicked,
            this, [navigate]() { navigate(2); });

    connect(m_portalsButton, &QPushButton::clicked,
            this, [navigate]() { navigate(3); });

    connect(m_travelButton, &QPushButton::clicked,
            this, [navigate]() { navigate(4); });

    connect(m_settingsButton, &QPushButton::clicked,
            this, [navigate]() { navigate(5); });

    connect(
        m_closeButton,
        &QPushButton::clicked,
        this,
        [this]() {
            m_quitting = true;
            QApplication::quit();
        }
    );

    connect(
        m_dashboardView,
        &DashboardView::completeRequested,
        this,
        &MainWindow::handleComplete
    );

    connect(
        m_dashboardView,
        &DashboardView::snoozeRequested,
        this,
        &MainWindow::handleSnooze
    );

    connect(
        m_dashboardView,
        &DashboardView::pauseRequested,
        this,
        &MainWindow::handlePause
    );

    connect(
        m_settingsView,
        &SettingsView::autostartChanged,
        this,
        [this](bool enabled) {
            if (!m_autostartManager.setEnabled(enabled)) {
                qWarning() << "Nie udało się zmienić autostartu.";
            }
        }
    );

    connect(
        m_settingsView,
        &SettingsView::intervalChanged,
        this,
        &MainWindow::handleIntervalChanged
    );

    connect(
        m_settingsView,
        &SettingsView::exerciseCountChanged,
        this,
        &MainWindow::handleExerciseCountChanged
    );

    connect(
        m_settingsView,
        &SettingsView::themeChanged,
        this,
        &MainWindow::handleThemeChanged
    );

    connect(
        m_settingsView,
        &SettingsView::languageChanged,
        this,
        &MainWindow::handleLanguageChanged
    );

    navigate(0);
}

void MainWindow::ensureTravelView()
{
    if (m_travelView) {
        return;
    }

    if (!m_travelLoaded) {
        const auto trips =
            m_travelRepository.load();

        for (const auto &trip : trips) {
            m_travelManager.addTrip(trip);
        }

        m_travelLoaded = true;
    }

    m_travelView =
        new TravelView(m_travelManager, m_pages);

    connect(
        m_travelView,
        &TravelView::travelChanged,
        this,
        &MainWindow::saveTravel
    );

    if (m_travelPlaceholder) {
        m_pages->removeWidget(m_travelPlaceholder);
        delete m_travelPlaceholder;
        m_travelPlaceholder = nullptr;
    }

    m_pages->insertWidget(4, m_travelView);
}

void MainWindow::releaseTravelView()
{
    if (!m_travelView) {
        return;
    }

    m_pages->removeWidget(m_travelView);
    delete m_travelView;
    m_travelView = nullptr;

    m_travelPlaceholder =
        new QWidget(m_pages);
    m_pages->insertWidget(4, m_travelPlaceholder);
}

void MainWindow::applyStyle(bool darkMode)
{
    QFile file(
        darkMode
            ? ":/styles/dark.qss"
            : ":/styles/light.qss"
    );

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << tr("Nie można załadować motywu.");
        return;
    }

    setStyleSheet(QString::fromUtf8(file.readAll()));
}

void MainWindow::loadLanguage()
{
    m_translator = new QTranslator(this);

    if (m_language == "en") {
        if (!m_translator->load(
                ":/i18n/remindme_en.qm")) {
            qWarning() << tr(
                "Nie można załadować tłumaczenia."
            );
        }
    }

    QCoreApplication::installTranslator(m_translator);
}

void MainWindow::handleThemeChanged(bool darkMode)
{
    m_darkMode = darkMode;

    QSettings settings("RemindMe", "RemindMe");
    settings.setValue("darkMode", darkMode);
    settings.sync();

    applyStyle(darkMode);
}

void MainWindow::handleLanguageChanged(
    const QString &language)
{
    QSettings settings("RemindMe", "RemindMe");
    settings.setValue("language", language);
    settings.sync();

    QProcess::startDetached(
        QCoreApplication::applicationFilePath(),
        {}
    );
    QApplication::quit();
}

void MainWindow::saveExercises()
{
    if (!m_exerciseRepository.save(
            m_exerciseManager.exercises())) {
        qWarning() << tr("Nie udało się zapisać ćwiczeń.");
    }

    updateDashboard();
}

void MainWindow::saveSchedule()
{
    if (!m_scheduleRepository.save(
            m_scheduleManager.entries())) {
        qWarning() << tr("Nie udało się zapisać harmonogramu.");
        return;
    }

    m_scheduleScheduler.setEntries(
        m_scheduleManager.entries()
    );
}

void MainWindow::savePortals()
{
    if (!m_portalRepository.save(
            m_portalManager.sources())) {
        qWarning() << tr("Nie udało się zapisać portali.");
    }

}

void MainWindow::saveTravel()
{
    if (!m_travelRepository.save(
            m_travelManager.trips())) {
        qWarning() << tr("Nie udało się zapisać podróży.");
    }
}

void MainWindow::handleReminder()
{
    ExerciseSelector selector;

    const auto selected = selector.select(
        m_exerciseManager.activeExercises(),
        m_exerciseCount
    );

    if (selected.isEmpty()) {
        return;
    }

    QString message = tr("Czas na ćwiczenia!\n\n");

    for (int i = 0; i < selected.size(); ++i) {
        message +=
            tr("%1. %2\n")
                .arg(i + 1)
                .arg(selected[i].name);
    }

    showTrayMessage(message);
    updateDashboard();
}

void MainWindow::handleScheduleReminder(
    const QUuid &id,
    const QString &title,
    const QString &note)
{
    m_scheduleManager.setEnabled(id, false);
    saveSchedule();

    QString message = title;

    if (!note.isEmpty()) {
        message += "\n\n" + note;
    }

    showTrayMessage(message);
}

void MainWindow::showTrayMessage(const QString &message)
{
    if (m_trayIcon && m_trayIcon->isVisible()) {
        m_trayIcon->showMessage(
            tr("RemindMe"),
            message,
            QSystemTrayIcon::Information,
            10000
        );
        return;
    }

    QMessageBox::information(
        this,
        "RemindMe",
        message
    );
}

void MainWindow::handleComplete()
{
    showTrayMessage(
        tr("Ćwiczenie oznaczono jako wykonane.")
    );
}

void MainWindow::handleSnooze()
{
    m_scheduler.snooze(10);
    updateDashboard();
    showTrayMessage(
        tr("Przypomnienie odłożono na 10 minut.")
    );
}

void MainWindow::handlePause(bool paused)
{
    m_scheduler.setPaused(paused);
    m_dashboardView->setReminderPaused(paused);
    updateDashboard();

    showTrayMessage(
        paused
            ? tr("Przypomnienia ćwiczeń zostały wstrzymane.")
            : tr("Przypomnienia ćwiczeń zostały wznowione.")
    );
}

void MainWindow::handleIntervalChanged(int minutes)
{
    m_intervalMinutes = qBound(1, minutes, 1440);
    m_scheduler.setIntervalMinutes(m_intervalMinutes);

    QSettings settings("RemindMe", "RemindMe");
    settings.setValue("intervalMinutes", m_intervalMinutes);
    settings.sync();

    updateDashboard();
}

void MainWindow::handleExerciseCountChanged(int count)
{
    m_exerciseCount = qBound(1, count, 10);

    QSettings settings("RemindMe", "RemindMe");
    settings.setValue("exerciseCount", m_exerciseCount);
    settings.sync();
}

void MainWindow::updateDashboard()
{
    m_dashboardView->setNextReminder(
        m_scheduler.nextReminderAt()
    );
    m_dashboardView->setActiveExerciseCount(
        m_exerciseManager.activeExercises().size()
    );
    m_dashboardView->setIntervalMinutes(
        m_intervalMinutes
    );
}

void MainWindow::setupTray()
{
    m_trayIcon = new QSystemTrayIcon(this);

    // Tymczasowa ikona aplikacji
    m_trayIcon->setIcon(
        style()->standardIcon(QStyle::SP_ComputerIcon)
    );

    m_trayIcon->setToolTip(tr("RemindMe"));

    auto *menu = new QMenu(this);

    auto *openAction = menu->addAction(tr("Otwórz RemindMe"));
    auto *quitAction = menu->addAction(tr("Zakończ"));

    // Otwieranie głównego okna
    connect(
        openAction,
        &QAction::triggered,
        this,
        [this]() {
            showNormal();
            raise();
            activateWindow();
        }
    );

    // Zamykanie całej aplikacji
    connect(
        quitAction,
        &QAction::triggered,
        this,
        [this]() {
            m_quitting = true;
            QApplication::quit();
        }
    );

    m_trayIcon->setContextMenu(menu);
    m_trayIcon->show();

    // Dwuklik ikony przywraca okno
    connect(
        m_trayIcon,
        &QSystemTrayIcon::activated,
        this,
        [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::DoubleClick) {
                showNormal();
                raise();
                activateWindow();
            }
        }
    );
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_quitting && m_trayIcon &&
        m_trayIcon->isVisible())
    {
        hide();
        event->ignore();
        return;
    }

    QMainWindow::closeEvent(event);
}