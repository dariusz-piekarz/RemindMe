#include "ui/ExercisesView.hpp"

#include "ui/ExerciseTableModel.hpp"
#include "ui/ExerciseDialog.hpp"
#include "core/ExerciseManager.hpp"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>


ExercisesView::ExercisesView(
    ExerciseManager &manager,
    QWidget *parent)
    : QWidget(parent),
      m_manager(manager)
{
    setupUi();
    setupConnections();
}


void ExercisesView::setupUi()
{
    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(20);

    auto *title = new QLabel(tr("Ćwiczenia"), this);
    title->setObjectName("pageTitle");

    layout->addWidget(title);

    // Model danych
    m_model = new ExerciseTableModel(m_manager, this);

    // Tabela ćwiczeń
    m_table = new QTableView(this);
    m_table->setModel(m_model);

    m_table->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    m_table->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setVisible(false);

    layout->addWidget(m_table);

    // Przyciski
    auto *buttonsLayout = new QHBoxLayout();

    m_addButton = new QPushButton(tr("Dodaj ćwiczenie"), this);
    m_addButton->setObjectName("primaryButton");

    m_editButton = new QPushButton(tr("Edytuj"), this);

    m_removeButton = new QPushButton(
        tr("Usuń zaznaczone"), this
    );

    buttonsLayout->addWidget(m_addButton);
    buttonsLayout->addWidget(m_editButton);
    buttonsLayout->addWidget(m_removeButton);
    buttonsLayout->addStretch();

    layout->addLayout(buttonsLayout);
}


void ExercisesView::setupConnections()
{
    connect(
        m_addButton,
        &QPushButton::clicked,
        this,
        &ExercisesView::addExercise
    );

    connect(
        m_editButton,
        &QPushButton::clicked,
        this,
        &ExercisesView::editSelectedExercise
    );

    connect(
        m_removeButton,
        &QPushButton::clicked,
        this,
        &ExercisesView::removeSelectedExercise
    );

    // Zapis po zmianie checkboxa "Aktywne"
    connect(
        m_model,
        &QAbstractItemModel::dataChanged,
        this,
        [this]() {
            emit exercisesChanged();
        }
    );
}


void ExercisesView::addExercise()
{
    ExerciseDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_manager.addExercise(dialog.exercise());

    m_model->refresh();

    emit exercisesChanged();
}


void ExercisesView::editSelectedExercise()
{
    const QModelIndex index = m_table->currentIndex();

    if (!index.isValid()) {
        return;
    }

    const auto &exercises = m_manager.exercises();

    if (index.row() < 0 ||
        index.row() >= exercises.size()) {
        return;
    }

    const Exercise selected = exercises[index.row()];

    ExerciseDialog dialog(this);
    dialog.setExercise(selected);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (m_manager.updateExercise(dialog.exercise())) {
        m_model->refresh();

        emit exercisesChanged();
    }
}


void ExercisesView::removeSelectedExercise()
{
    const QModelIndex index = m_table->currentIndex();

    if (!index.isValid()) {
        return;
    }

    const auto &exercises = m_manager.exercises();

    if (index.row() < 0 ||
        index.row() >= exercises.size()) {
        return;
    }

    const QUuid id = exercises[index.row()].id;

    const auto answer = QMessageBox::question(
        this,
        tr("Usuwanie ćwiczenia"),
        tr("Czy na pewno usunąć zaznaczone ćwiczenie?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes) {
        return;
    }

    if (m_manager.removeExercise(id)) {
        m_model->refresh();

        emit exercisesChanged();
    }
}