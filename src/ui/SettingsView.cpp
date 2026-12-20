#include "ui/SettingsView.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsView::SettingsView(
    bool autostartEnabled,
    bool darkMode,
    const QString &language,
    int intervalMinutes,
    int exerciseCount,
    QWidget *parent)
    : QWidget(parent)
{
    setupUi(
        autostartEnabled,
        darkMode,
        language,
        intervalMinutes,
        exerciseCount
    );
}

void SettingsView::setupUi(
    bool autostartEnabled,
    bool darkMode,
    const QString &language,
    int intervalMinutes,
    int exerciseCount)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(20);

    auto *title = new QLabel(tr("Ustawienia"), this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);

    m_autostartCheck = new QCheckBox(
        tr("Uruchamiaj RemindMe przy starcie Windows"),
        this
    );
    m_autostartCheck->setChecked(autostartEnabled);

    auto *description = new QLabel(
        tr(
            "Po włączeniu aplikacja uruchomi się automatycznie "
            "w tle i będzie dostępna z zasobnika systemowego."
        ),
        this
    );
    description->setWordWrap(true);

    layout->addWidget(m_autostartCheck);
    layout->addWidget(description);

    m_darkModeCheck = new QCheckBox(
        tr("Tryb ciemny"),
        this
    );
    m_darkModeCheck->setChecked(darkMode);
    layout->addWidget(m_darkModeCheck);

    auto *languageLabel = new QLabel(
        tr("Język:"),
        this
    );
    layout->addWidget(languageLabel);

    m_languageCombo = new QComboBox(this);
    m_languageCombo->addItem(tr("Polski"), "pl");
    m_languageCombo->addItem(tr("English"), "en");

    const int languageIndex =
        m_languageCombo->findData(language);

    m_languageCombo->setCurrentIndex(
        languageIndex >= 0 ? languageIndex : 0
    );

    layout->addWidget(m_languageCombo);

    auto *intervalLabel = new QLabel(
        tr("Interwał przypomnień (minuty):"),
        this
    );
    layout->addWidget(intervalLabel);

    m_intervalSpin = new QSpinBox(this);
    m_intervalSpin->setRange(1, 1440);
    m_intervalSpin->setValue(intervalMinutes);
    layout->addWidget(m_intervalSpin);

    auto *exerciseCountLabel = new QLabel(
        tr("Liczba ćwiczeń w przypomnieniu:"),
        this
    );
    layout->addWidget(exerciseCountLabel);

    m_exerciseCountSpin = new QSpinBox(this);
    m_exerciseCountSpin->setRange(1, 10);
    m_exerciseCountSpin->setValue(exerciseCount);
    layout->addWidget(m_exerciseCountSpin);

    layout->addStretch();

    connect(
        m_autostartCheck,
        &QCheckBox::toggled,
        this,
        &SettingsView::autostartChanged
    );

    connect(
        m_darkModeCheck,
        &QCheckBox::toggled,
        this,
        &SettingsView::themeChanged
    );

    connect(
        m_languageCombo,
        &QComboBox::currentIndexChanged,
        this,
        [this](int index) {
            emit languageChanged(
                m_languageCombo->itemData(index).toString()
            );

            connect(
                m_intervalSpin,
                qOverload<int>(&QSpinBox::valueChanged),
                this,
                &SettingsView::intervalChanged
            );

            connect(
                m_exerciseCountSpin,
                qOverload<int>(&QSpinBox::valueChanged),
                this,
                &SettingsView::exerciseCountChanged
            );
        }
    );
}
