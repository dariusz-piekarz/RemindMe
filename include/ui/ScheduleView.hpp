#pragma once

#include <QWidget>

class ScheduleManager;
class QCalendarWidget;
class QTableWidget;
class QTabWidget;
class QPushButton;

class ScheduleView final : public QWidget
{
    Q_OBJECT

public:
    explicit ScheduleView(
        ScheduleManager &manager,
        QWidget *parent = nullptr
    );

signals:
    void scheduleChanged();

private:
    void setupUi();
    void setupConnections();
    void refresh();
    void refreshCalendar();
    void updateCalendarEntries();

    void addEntry();
    void editSelectedEntry();
    void removeSelectedEntry();

    ScheduleManager &m_manager;
    QTableWidget *m_table = nullptr;
    QTableWidget *m_calendarEntries = nullptr;
    QCalendarWidget *m_calendar = nullptr;
    QTabWidget *m_tabs = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_removeButton = nullptr;
};
