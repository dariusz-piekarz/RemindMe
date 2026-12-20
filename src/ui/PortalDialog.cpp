#include "ui/PortalDialog.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

PortalDialog::PortalDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Portal"));
    setMinimumWidth(480);
    setupUi();
}

void PortalDialog::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    auto *form = new QFormLayout();
    form->setSpacing(12);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(
        tr("Np. Multikino")
    );

    m_urlEdit = new QLineEdit(this);
    m_urlEdit->setPlaceholderText(
        "https://example.com"
    );

    m_searchPhraseEdit = new QLineEdit(this);
    m_searchPhraseEdit->setPlaceholderText(
        tr("Np. While She Sleeps")
    );

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItem(tr("Filmy"), "Filmy");
    m_categoryCombo->addItem(tr("Książki"), "Książki");
    m_categoryCombo->addItem(tr("Koncerty"), "Koncerty");
    m_categoryCombo->addItem(tr("Ogłoszenia"), "Ogłoszenia");
    m_categoryCombo->addItem(
        tr("Komiksy / Manga"),
        "Komiksy / Manga"
    );
    m_categoryCombo->addItem(tr("Inne"), "Inne");

    m_enabledCheck = new QCheckBox(tr("Aktywne"), this);
    m_enabledCheck->setChecked(true);

    form->addRow(tr("Nazwa:"), m_nameEdit);
    form->addRow(tr("Adres URL:"), m_urlEdit);
    form->addRow(
        tr("Fraza wyszukiwania:"),
        m_searchPhraseEdit
    );
    form->addRow(tr("Kategoria:"), m_categoryCombo);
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
            const QString name =
                m_nameEdit->text().trimmed();
            const QString searchPhrase =
                m_searchPhraseEdit->text().trimmed();
            const QUrl url =
                QUrl::fromUserInput(
                    m_urlEdit->text().trimmed()
                );

            if (name.isEmpty()) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Nazwa portalu nie może być pusta.")
                );
                return;
            }

            if (!url.isValid() ||
                (url.scheme() != "http" &&
                 url.scheme() != "https")) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Podaj poprawny adres http lub https.")
                );
                return;
            }

            if (searchPhrase.isEmpty()) {
                QMessageBox::warning(
                    this,
                    tr("Błąd"),
                    tr("Podaj frazę wyszukiwania.")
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

void PortalDialog::setSource(const PortalSource &source)
{
    m_source = source;
    m_nameEdit->setText(source.name);
    m_urlEdit->setText(source.url);
    m_searchPhraseEdit->setText(source.searchPhrase);

    const int categoryIndex =
        m_categoryCombo->findData(source.category);

    m_categoryCombo->setCurrentIndex(
        categoryIndex >= 0 ? categoryIndex : 0
    );

    m_enabledCheck->setChecked(source.enabled);
}

PortalSource PortalDialog::source() const
{
    PortalSource result = m_source;
    result.name = m_nameEdit->text().trimmed();
    result.url = QUrl::fromUserInput(
        m_urlEdit->text().trimmed()
    ).toString();
    result.searchPhrase =
        m_searchPhraseEdit->text().trimmed();
    result.category =
        m_categoryCombo->currentData().toString();
    result.enabled = m_enabledCheck->isChecked();
    return result;
}
