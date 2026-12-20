#include "ui/ScheduleDialog.hpp"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDateTimeEdit>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QColorDialog>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

ScheduleDialog::ScheduleDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Pozycja harmonogramu"));
    setMinimumWidth(480);
    setupUi();
}

void ScheduleDialog::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    auto *form = new QFormLayout();
    form->setSpacing(12);

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setPlaceholderText(
        tr("Np. Spotkanie z lekarzem")
    );

    m_noteEdit = new QTextEdit(this);
    m_noteEdit->setPlaceholderText(
        tr("Dodatkowe informacje lub notatka")
    );
    m_noteEdit->setFixedHeight(120);

    m_dateTimeEdit = new QDateTimeEdit(this);
    m_dateTimeEdit->setCalendarPopup(true);
    m_dateTimeEdit->setDisplayFormat("dd.MM.yyyy HH:mm");
    m_dateTimeEdit->setDateTime(
        QDateTime::currentDateTime().addSecs(3600)
    );

    m_enabledCheck = new QCheckBox(tr("Aktywne"), this);
    m_enabledCheck->setChecked(true);

    m_color = QColor("#60CDFF");
    m_colorButton = new QPushButton(tr("Wybierz kolor"), this);
    m_colorButton->setStyleSheet(
        QString("background-color: %1;").arg(m_color.name())
    );

    form->addRow(tr("Nazwa:"), m_titleEdit);
    form->addRow(tr("Notatka:"), m_noteEdit);
    form->addRow(tr("Data i godzina:"), m_dateTimeEdit);
    form->addRow("", m_enabledCheck);
    form->addRow(tr("Kolor:"), m_colorButton);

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
            if (m_titleEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Nazwa przypomnienia nie może być pusta.")
                );

                connect(
                    m_colorButton,
                    &QPushButton::clicked,
                    this,
                    [this]() {
                        const QColor selected =
                            QColorDialog::getColor(
                                m_color,
                                this,
                                tr("Wybierz kolor przypomnienia")
                            );

                        if (!selected.isValid()) {
                            return;
                        }

                        m_color = selected;
                        m_colorButton->setStyleSheet(
                            QString("background-color: %1;")
                                .arg(m_color.name())
                        );
                    }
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

void ScheduleDialog::setEntry(const ScheduleEntry &entry)
{
    m_entry = entry;
    m_titleEdit->setText(entry.title);
    m_noteEdit->setPlainText(entry.note);
    m_dateTimeEdit->setDateTime(entry.dateTime);
    m_enabledCheck->setChecked(entry.enabled);
    m_color = entry.color.isValid()
        ? entry.color
        : QColor("#60CDFF");
    m_colorButton->setStyleSheet(
        QString("background-color: %1;")
            .arg(m_color.name())
    );
}

ScheduleEntry ScheduleDialog::entry() const
{
    ScheduleEntry result = m_entry;
    result.title = m_titleEdit->text().trimmed();
    result.note = m_noteEdit->toPlainText().trimmed();
    result.dateTime = m_dateTimeEdit->dateTime();
    result.enabled = m_enabledCheck->isChecked();
    result.color = m_color;
    return result;
}
