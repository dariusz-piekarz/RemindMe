#include "ui/TravelExpenseDialog.hpp"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

TravelExpenseDialog::TravelExpenseDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Koszt wycieczki"));
    setMinimumWidth(440);
    setupUi();
}

void TravelExpenseDialog::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    auto *form = new QFormLayout();
    form->setSpacing(12);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({
        tr("Hotel"),
        tr("Wynajem auta"),
        tr("Transport"),
        tr("Jedzenie"),
        tr("Bilety"),
        tr("Inne")
    });

    m_descriptionEdit = new QLineEdit(this);
    m_descriptionEdit->setPlaceholderText(
        tr("Np. Hotel nad morzem")
    );

    m_amountSpin = new QDoubleSpinBox(this);
    m_amountSpin->setRange(0.01, 1000000.0);
    m_amountSpin->setDecimals(2);
    m_amountSpin->setValue(1.0);

    m_currencyCombo = new QComboBox(this);
    m_currencyCombo->addItems({
        "PLN",
        "EUR",
        "USD",
        "GBP",
        "CHF"
    });

    m_dateEdit = new QDateEdit(this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDate(QDate::currentDate());

    form->addRow(tr("Kategoria:"), m_categoryCombo);
    form->addRow(tr("Opis:"), m_descriptionEdit);
    form->addRow(tr("Kwota:"), m_amountSpin);
    form->addRow(tr("Waluta:"), m_currencyCombo);
    form->addRow(tr("Data:"), m_dateEdit);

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
            if (m_descriptionEdit->text().trimmed().isEmpty()) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Opis kosztu nie może być pusty.")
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

void TravelExpenseDialog::setExpense(
    const TravelExpense &expense)
{
    m_expense = expense;

    const int categoryIndex =
        m_categoryCombo->findText(expense.category);

    m_categoryCombo->setCurrentIndex(
        categoryIndex >= 0 ? categoryIndex : 0
    );

    m_descriptionEdit->setText(expense.description);
    m_amountSpin->setValue(expense.amount);

    const int currencyIndex =
        m_currencyCombo->findText(expense.currency);

    m_currencyCombo->setCurrentIndex(
        currencyIndex >= 0 ? currencyIndex : 0
    );

    m_dateEdit->setDate(expense.date);
}

TravelExpense TravelExpenseDialog::expense() const
{
    TravelExpense result = m_expense;
    result.category = m_categoryCombo->currentText();
    result.description =
        m_descriptionEdit->text().trimmed();
    result.amount = m_amountSpin->value();
    result.currency = m_currencyCombo->currentText();
    result.date = m_dateEdit->date();
    return result;
}
