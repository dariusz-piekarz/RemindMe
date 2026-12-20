#pragma once

#include <QWidget>

class ExerciseManager;
class ExerciseTableModel;
class QTableView;
class QPushButton;

class ExercisesView final : public QWidget
{
    Q_OBJECT

public:
    explicit ExercisesView(
        ExerciseManager &manager,
        QWidget *parent = nullptr
    );

signals:
    void exercisesChanged();

private:
    void setupUi();
    void setupConnections();

    void addExercise();
    void editSelectedExercise();
    void removeSelectedExercise();

    ExerciseManager &m_manager;

    ExerciseTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;

    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_removeButton = nullptr;
};