#include "ui/TravelTripDialog.hpp"

#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

TravelTripDialog::TravelTripDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Wycieczka"));
    setMinimumWidth(480);
    setupUi();
}

void TravelTripDialog::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    auto *form = new QFormLayout();
    form->setSpacing(12);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(
        tr("Np. Sardynia 2026")
    );

    m_startDateEdit = new QDateEdit(this);
    m_startDateEdit->setCalendarPopup(true);
    m_startDateEdit->setDate(QDate::currentDate());

    m_endDateEdit = new QDateEdit(this);
    m_endDateEdit->setCalendarPopup(true);
    m_endDateEdit->setDate(QDate::currentDate());

    m_noteEdit = new QTextEdit(this);
    m_noteEdit->setPlaceholderText(
        tr("Opis wycieczki")
    );
    m_noteEdit->setFixedHeight(120);

    form->addRow(tr("Nazwa:"), m_nameEdit);
    form->addRow(tr("Data rozpoczęcia:"), m_startDateEdit);
    form->addRow(tr("Data zakończenia:"), m_endDateEdit);
    form->addRow(tr("Opis:"), m_noteEdit);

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
                    tr("Nazwa wycieczki nie może być pusta.")
                );
                return;
            }

            if (m_endDateEdit->date() <
                m_startDateEdit->date()) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Data zakończenia nie może być wcześniejsza.")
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

void TravelTripDialog::setTrip(const TravelTrip &trip)
{
    m_trip = trip;
    m_nameEdit->setText(trip.name);
    m_startDateEdit->setDate(trip.startDate);
    m_endDateEdit->setDate(trip.endDate);
    m_noteEdit->setPlainText(trip.note);
}

TravelTrip TravelTripDialog::trip() const
{
    TravelTrip result = m_trip;
    result.name = m_nameEdit->text().trimmed();
    result.startDate = m_startDateEdit->date();
    result.endDate = m_endDateEdit->date();
    result.note = m_noteEdit->toPlainText().trimmed();
    return result;
}
