#include "ui/ExerciseTableModel.hpp"

#include "core/ExerciseManager.hpp"

ExerciseTableModel::ExerciseTableModel(
    ExerciseManager &manager,
    QObject *parent)
    : QAbstractTableModel(parent),
      m_manager(manager)
{
}

int ExerciseTableModel::rowCount(
    const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return m_manager.exercises().size();
}

int ExerciseTableModel::columnCount(
    const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return 3;
}

QVariant ExerciseTableModel::data(
    const QModelIndex &index,
    int role) const
{
    if (!index.isValid()) {
        return {};
    }

    const auto &exercises = m_manager.exercises();

    if (index.row() >= exercises.size()) {
        return {};
    }

    const auto &exercise = exercises[index.row()];

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case 0:
            return exercise.name;
        case 1:
            return exercise.durationSeconds;
        case 2:
            return {};
        }
    }

    if (role == Qt::CheckStateRole &&
        index.column() == 2) {
        return exercise.enabled
            ? Qt::Checked
            : Qt::Unchecked;
    }

    return {};
}

QVariant ExerciseTableModel::headerData(
    int section,
    Qt::Orientation orientation,
    int role) const
{
    if (orientation != Qt::Horizontal ||
        role != Qt::DisplayRole) {
        return {};
    }

    switch (section) {
    case 0:
        return tr("Ćwiczenie");
    case 1:
        return tr("Czas (s)");
    case 2:
        return tr("Aktywne");
    }

    return {};
}

Qt::ItemFlags ExerciseTableModel::flags(
    const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    auto flags = Qt::ItemIsEnabled |
                 Qt::ItemIsSelectable;

    if (index.column() == 2) {
        flags |= Qt::ItemIsUserCheckable;
    }

    return flags;
}

bool ExerciseTableModel::setData(
    const QModelIndex &index,
    const QVariant &value,
    int role)
{
    if (!index.isValid() ||
        index.column() != 2 ||
        role != Qt::CheckStateRole) {
        return false;
    }

    const auto &exercises = m_manager.exercises();

    if (index.row() >= exercises.size()) {
        return false;
    }

    const auto &exercise = exercises[index.row()];

    const bool enabled =
        value.toInt() == Qt::Checked;

    if (!m_manager.setExerciseEnabled(
            exercise.id, enabled)) {
        return false;
    }

    emit dataChanged(index, index, {role});

    return true;
}

void ExerciseTableModel::refresh()
{
    beginResetModel();
    endResetModel();
}