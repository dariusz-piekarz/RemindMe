#include "ui/ExerciseDialog.hpp"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QVBoxLayout>

ExerciseDialog::ExerciseDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Ćwiczenie"));
    setMinimumWidth(420);

    setupUi();
}

void ExerciseDialog::setupUi()
{
    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    auto *form = new QFormLayout();
    form->setSpacing(12);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(tr("Np. Przysiady"));

    m_descriptionEdit = new QTextEdit(this);
    m_descriptionEdit->setPlaceholderText(
        tr("Opis sposobu wykonania ćwiczenia")
    );
    m_descriptionEdit->setFixedHeight(100);

    m_durationSpin = new QSpinBox(this);
    m_durationSpin->setRange(1, 3600);
    m_durationSpin->setValue(60);
    m_durationSpin->setSuffix(" s");

    m_enabledCheck = new QCheckBox(tr("Aktywne"), this);
    m_enabledCheck->setChecked(true);

    form->addRow(tr("Nazwa:"), m_nameEdit);
    form->addRow(tr("Opis:"), m_descriptionEdit);
    form->addRow(tr("Czas trwania:"), m_durationSpin);
    form->addRow("", m_enabledCheck);

    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok |
        QDialogButtonBox::Cancel,
        this
    );

    buttons->button(QDialogButtonBox::Ok)
        ->setText(tr("Zapisz"));

    buttons->button(QDialogButtonBox::Cancel)
        ->setText(tr("Anuluj"));

    connect(
        buttons,
        &QDialogButtonBox::accepted,
        this,
        [this]() {
            if (m_nameEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Nazwa ćwiczenia nie może być pusta.")
                );
                return;
            }

            accept();
        }
    );

    connect(
        buttons,
        &QDialogButtonBox::rejected,
        this,
        &QDialog::reject
    );

    layout->addWidget(buttons);
}

void ExerciseDialog::setExercise(
    const Exercise &exercise)
{
    m_exercise = exercise;

    m_nameEdit->setText(exercise.name);
    m_descriptionEdit->setPlainText(exercise.description);
    m_durationSpin->setValue(exercise.durationSeconds);
    m_enabledCheck->setChecked(exercise.enabled);
}

Exercise ExerciseDialog::exercise() const
{
    Exercise result = m_exercise;

    result.name = m_nameEdit->text().trimmed();
    result.description =
        m_descriptionEdit->toPlainText().trimmed();

    result.durationSeconds = m_durationSpin->value();
    result.enabled = m_enabledCheck->isChecked();

    return result;
}