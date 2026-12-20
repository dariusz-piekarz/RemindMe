#include "ui/PhotoPopup.hpp"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

PhotoPopup::PhotoPopup(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Zdjęcie"));
    resize(760, 620);
    setupUi();
}

void PhotoPopup::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(18);

    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumHeight(320);
    layout->addWidget(m_imageLabel);

    auto *form = new QFormLayout();
    form->setSpacing(12);

    m_noteEdit = new QPlainTextEdit(this);
    m_noteEdit->setPlaceholderText(
        tr("Notatka do zdjęcia")
    );
    m_noteEdit->setFixedHeight(90);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({
        tr("Hotel"),
        tr("Wynajem auta"),
        tr("Transport"),
        tr("Jedzenie"),
        tr("Bilety"),
        tr("Inne")
    });

    m_amountSpin = new QDoubleSpinBox(this);
    m_amountSpin->setRange(0.0, 1000000.0);
    m_amountSpin->setDecimals(2);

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

    form->addRow(tr("Notatka:"), m_noteEdit);
    form->addRow(tr("Kategoria kosztu:"), m_categoryCombo);
    form->addRow(tr("Kwota:"), m_amountSpin);
    form->addRow(tr("Waluta:"), m_currencyCombo);
    form->addRow(tr("Data kosztu:"), m_dateEdit);

    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Save |
        QDialogButtonBox::Cancel,
        this
    );

    connect(
        buttons,
        &QDialogButtonBox::accepted,
        this,
        &QDialog::accept
    );

    connect(
        buttons,
        &QDialogButtonBox::rejected,
        this,
        &QDialog::reject
    );

    layout->addWidget(buttons);
}

void PhotoPopup::setPhoto(const TravelPhoto &photo)
{
    m_photo = photo;

    const QPixmap pixmap(photo.filePath);

    if (!pixmap.isNull()) {
        m_imageLabel->setPixmap(
            pixmap.scaled(
                700,
                320,
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
            )
        );
    }

    m_noteEdit->setPlainText(photo.note);

    const int categoryIndex =
        m_categoryCombo->findText(photo.costCategory);

    m_categoryCombo->setCurrentIndex(
        categoryIndex >= 0 ? categoryIndex : 0
    );

    m_amountSpin->setValue(photo.costAmount);

    const int currencyIndex =
        m_currencyCombo->findText(photo.costCurrency);

    m_currencyCombo->setCurrentIndex(
        currencyIndex >= 0 ? currencyIndex : 0
    );

    m_dateEdit->setDate(
        photo.costDate.isValid()
            ? photo.costDate
            : QDate::currentDate()
    );
}

TravelPhoto PhotoPopup::photo() const
{
    TravelPhoto result = m_photo;
    result.note = m_noteEdit->toPlainText().trimmed();
    result.costCategory =
        m_categoryCombo->currentText();
    result.costAmount = m_amountSpin->value();
    result.costCurrency =
        m_currencyCombo->currentText();
    result.costDate = m_dateEdit->date();
    return result;
}
