#include "ui/ScheduleView.hpp"

#include "core/ScheduleManager.hpp"
#include "ui/ScheduleDialog.hpp"

#include <QHBoxLayout>
#include <QCalendarWidget>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextCharFormat>
#include <QVBoxLayout>

ScheduleView::ScheduleView(
    ScheduleManager &manager,
    QWidget *parent)
    : QWidget(parent),
      m_manager(manager)
{
    setupUi();
    setupConnections();
    refresh();
}

void ScheduleView::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(20);

    auto *title = new QLabel(tr("Harmonogram"), this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    m_tabs = new QTabWidget(this);

    auto *listPage = new QWidget(m_tabs);
    auto *listLayout = new QVBoxLayout(listPage);
    listLayout->setContentsMargins(0, 0, 0, 0);

    m_table = new QTableWidget(listPage);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({
        tr("Nazwa"),
        tr("Data i godzina"),
        tr("Notatka"),
        tr("Aktywne")
    });
    m_table->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_table->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_table->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    listLayout->addWidget(m_table);
    m_tabs->addTab(listPage, tr("Lista"));

    auto *calendarPage = new QWidget(m_tabs);
    auto *calendarLayout = new QVBoxLayout(calendarPage);
    calendarLayout->setContentsMargins(0, 0, 0, 0);

    m_calendar = new QCalendarWidget(calendarPage);
    m_calendar->setGridVisible(true);
    m_calendar->setFirstDayOfWeek(Qt::Monday);

    m_calendarEntries = new QTableWidget(calendarPage);
    m_calendarEntries->setColumnCount(3);
    m_calendarEntries->setHorizontalHeaderLabels({
        tr("Nazwa"),
        tr("Godzina"),
        tr("Notatka")
    });
    m_calendarEntries->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_calendarEntries->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_calendarEntries->verticalHeader()->setVisible(false);
    m_calendarEntries->horizontalHeader()
        ->setStretchLastSection(true);

    calendarLayout->addWidget(m_calendar);
    calendarLayout->addWidget(m_calendarEntries);
    m_tabs->addTab(calendarPage, tr("Kalendarz"));

    layout->addWidget(m_tabs);

    auto *buttonsLayout = new QHBoxLayout();

    m_addButton = new QPushButton(
        tr("Dodaj przypomnienie"), this
    );
    m_addButton->setObjectName("primaryButton");
    m_editButton = new QPushButton(tr("Edytuj"), this);
    m_removeButton = new QPushButton(tr("Usuń"), this);

    buttonsLayout->addWidget(m_addButton);
    buttonsLayout->addWidget(m_editButton);
    buttonsLayout->addWidget(m_removeButton);
    buttonsLayout->addStretch();

    layout->addLayout(buttonsLayout);
}

void ScheduleView::setupConnections()
{
    connect(
        m_addButton,
        &QPushButton::clicked,
        this,
        &ScheduleView::addEntry
    );

    connect(
        m_editButton,
        &QPushButton::clicked,
        this,
        &ScheduleView::editSelectedEntry
    );

    connect(
        m_removeButton,
        &QPushButton::clicked,
        this,
        &ScheduleView::removeSelectedEntry
    );

    connect(
        m_calendar,
        &QCalendarWidget::selectionChanged,
        this,
        &ScheduleView::updateCalendarEntries
    );
}

void ScheduleView::refresh()
{
    m_table->setRowCount(0);

    for (const auto &entry : m_manager.entries()) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *titleItem = new QTableWidgetItem(entry.title);
        titleItem->setData(Qt::UserRole, entry.id.toString());

        m_table->setItem(row, 0, titleItem);
        m_table->setItem(
            row,
            1,
            new QTableWidgetItem(
                entry.dateTime.toString("dd.MM.yyyy HH:mm")
            )
        );
        m_table->setItem(row, 2, new QTableWidgetItem(entry.note));
        m_table->setItem(
            row,
            3,
            new QTableWidgetItem(
                entry.enabled ? tr("Tak") : tr("Nie")
            )
        );
    }

    m_table->resizeColumnsToContents();
    refreshCalendar();
}

void ScheduleView::refreshCalendar()
{
    const QDate first =
        m_calendar->yearShown() > 0
            ? QDate(m_calendar->yearShown(),
                    m_calendar->monthShown(), 1)
            : QDate::currentDate();

    const QDate last =
        first.addMonths(1).addDays(-1);

    for (QDate date = first; date <= last; date = date.addDays(1)) {
        m_calendar->setDateTextFormat(
            date,
            QTextCharFormat()
        );
    }

    for (const auto &entry : m_manager.entries()) {
        const QDate date = entry.dateTime.date();
        QTextCharFormat format =
            m_calendar->dateTextFormat(date);

        format.setBackground(entry.color);
        format.setForeground(
            entry.color.lightness() < 128
                ? QColor("#FFFFFF")
                : QColor("#20252B")
        );

        m_calendar->setDateTextFormat(date, format);
    }

    updateCalendarEntries();
}

void ScheduleView::updateCalendarEntries()
{
    m_calendarEntries->setRowCount(0);

    const QDate selected = m_calendar->selectedDate();

    for (const auto &entry : m_manager.entries()) {
        if (entry.dateTime.date() != selected) {
            continue;
        }

        const int row = m_calendarEntries->rowCount();
        m_calendarEntries->insertRow(row);

        auto *titleItem =
            new QTableWidgetItem(entry.title);
        titleItem->setBackground(entry.color);

        m_calendarEntries->setItem(row, 0, titleItem);
        m_calendarEntries->setItem(
            row,
            1,
            new QTableWidgetItem(
                entry.dateTime.toString("HH:mm")
            )
        );
        m_calendarEntries->setItem(
            row,
            2,
            new QTableWidgetItem(entry.note)
        );
    }

    m_calendarEntries->resizeColumnsToContents();
}

void ScheduleView::addEntry()
{
    ScheduleDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_manager.addEntry(dialog.entry());
    refresh();
    emit scheduleChanged();
}

void ScheduleView::editSelectedEntry()
{
    const int row = m_table->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid id(
        m_table->item(row, 0)->data(Qt::UserRole).toString()
    );

    const ScheduleEntry *entry = m_manager.entryForId(id);

    if (!entry) {
        return;
    }

    ScheduleDialog dialog(this);
    dialog.setEntry(*entry);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (m_manager.updateEntry(dialog.entry())) {
        refresh();
        emit scheduleChanged();
    }
}

void ScheduleView::removeSelectedEntry()
{
    const int row = m_table->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid id(
        m_table->item(row, 0)->data(Qt::UserRole).toString()
    );

    const auto answer = QMessageBox::question(
        this,
        tr("Usuwanie przypomnienia"),
        tr("Czy na pewno usunąć zaznaczone przypomnienie?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes) {
        return;
    }

    if (m_manager.removeEntry(id)) {
        refresh();
        emit scheduleChanged();
    }
}
