#pragma once

#include "models/Exercise.hpp"

#include <QDialog>

class QLineEdit;
class QTextEdit;
class QSpinBox;
class QCheckBox;

class ExerciseDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit ExerciseDialog(
        QWidget *parent = nullptr
    );

    void setExercise(const Exercise &exercise);

    [[nodiscard]]
    Exercise exercise() const;

private:
    void setupUi();

    QLineEdit *m_nameEdit = nullptr;
    QTextEdit *m_descriptionEdit = nullptr;
    QSpinBox *m_durationSpin = nullptr;
    QCheckBox *m_enabledCheck = nullptr;

    Exercise m_exercise;
};