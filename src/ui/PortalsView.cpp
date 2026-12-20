#include "ui/PortalsView.hpp"

#include "core/PortalManager.hpp"
#include "ui/PortalDialog.hpp"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

PortalsView::PortalsView(
    PortalManager &manager,
    QWidget *parent)
    : QWidget(parent),
      m_manager(manager)
{
    setupUi();
    setupConnections();
    refresh();
}

void PortalsView::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(20);

    auto *title = new QLabel(tr("Portale"), this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    auto *filterLayout = new QHBoxLayout();
    auto *filterLabel = new QLabel(
        tr("Kategoria:"),
        this
    );

    m_categoryFilter = new QComboBox(this);
    m_categoryFilter->addItem(tr("Wszystkie"), "");
    m_categoryFilter->addItem(tr("Filmy"), "Filmy");
    m_categoryFilter->addItem(tr("Książki"), "Książki");
    m_categoryFilter->addItem(tr("Koncerty"), "Koncerty");
    m_categoryFilter->addItem(tr("Ogłoszenia"), "Ogłoszenia");
    m_categoryFilter->addItem(
        tr("Komiksy / Manga"),
        "Komiksy / Manga"
    );
    m_categoryFilter->addItem(tr("Inne"), "Inne");

    filterLayout->addWidget(filterLabel);
    filterLayout->addWidget(m_categoryFilter);
    filterLayout->addStretch();
    layout->addLayout(filterLayout);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({
        tr("Nazwa"),
        tr("Kategoria"),
        tr("Adres URL"),
        tr("Fraza wyszukiwania"),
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
    m_table->horizontalHeader()
        ->setStretchLastSection(true);
    layout->addWidget(m_table);

    auto *buttonsLayout = new QHBoxLayout();

    m_addButton = new QPushButton(
        tr("Dodaj portal"), this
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

void PortalsView::setupConnections()
{
    connect(
        m_addButton,
        &QPushButton::clicked,
        this,
        &PortalsView::addSource
    );

    connect(
        m_editButton,
        &QPushButton::clicked,
        this,
        &PortalsView::editSelectedSource
    );

    connect(
        m_removeButton,
        &QPushButton::clicked,
        this,
        &PortalsView::removeSelectedSource
    );

    connect(
        m_categoryFilter,
        &QComboBox::currentIndexChanged,
        this,
        [this]() {
            refresh();
        }
    );
}

void PortalsView::refresh()
{
    m_table->setRowCount(0);
    const QString category =
        m_categoryFilter->currentData().toString();

    for (const auto &source : m_manager.sources()) {
        if (!category.isEmpty() &&
            source.category != category) {
            continue;
        }

        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto *nameItem =
            new QTableWidgetItem(source.name);
        nameItem->setData(Qt::UserRole, source.id.toString());

        m_table->setItem(row, 0, nameItem);
        m_table->setItem(
            row,
            1,
            new QTableWidgetItem(source.category)
        );
        m_table->setItem(
            row,
            2,
            new QTableWidgetItem(source.url)
        );
        m_table->setItem(
            row,
            3,
            new QTableWidgetItem(source.searchPhrase)
        );
        m_table->setItem(
            row,
            4,
            new QTableWidgetItem(
                source.enabled ? tr("Tak") : tr("Nie")
            )
        );
    }

    m_table->resizeColumnsToContents();
}

void PortalsView::addSource()
{
    PortalDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_manager.addSource(dialog.source());
    refresh();
    emit portalsChanged();
}

void PortalsView::editSelectedSource()
{
    const int row = m_table->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid id(
        m_table->item(row, 0)->data(Qt::UserRole).toString()
    );
    const PortalSource *source =
        m_manager.sourceForId(id);

    if (!source) {
        return;
    }

    PortalDialog dialog(this);
    dialog.setSource(*source);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (m_manager.updateSource(dialog.source())) {
        refresh();
        emit portalsChanged();
    }
}

void PortalsView::removeSelectedSource()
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
        tr("Usuwanie portalu"),
        tr("Czy na pewno usunąć zaznaczony portal?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes) {
        return;
    }

    if (m_manager.removeSource(id)) {
        refresh();
        emit portalsChanged();
    }
}
