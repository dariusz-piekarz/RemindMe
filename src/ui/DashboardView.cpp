#include "ui/DashboardView.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QFrame *createCard(
    const QString &title,
    const QString &value,
    const QString &description,
    QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName("dashboardCard");

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(10);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("cardTitle");

    auto *valueLabel = new QLabel(value, card);
    valueLabel->setObjectName("cardValue");

    auto *descriptionLabel = new QLabel(description, card);
    descriptionLabel->setObjectName("cardDescription");
    descriptionLabel->setWordWrap(true);

    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel);
    layout->addWidget(descriptionLabel);
    layout->addStretch();

    return card;
}

QLabel *cardValue(QFrame *card)
{
    return card->findChild<QLabel *>("cardValue");
}

QLabel *cardDescription(QFrame *card)
{
    return card->findChild<QLabel *>("cardDescription");
}

}

DashboardView::DashboardView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setupConnections();
}

void DashboardView::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 32, 32, 32);
    mainLayout->setSpacing(24);

    auto *title = new QLabel(tr("Dashboard"), this);
    title->setObjectName("pageTitle");

    auto *subtitle = new QLabel(
        tr("Przegląd przypomnień i aktywności"),
        this
    );
    subtitle->setObjectName("pageSubtitle");

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    auto *cardsLayout = new QGridLayout();
    cardsLayout->setSpacing(16);

    auto *nextReminderCard = createCard(
            tr("Następne przypomnienie"),
            "--:--",
            tr("Pozostało około 45 minut"),
            this
        );

    cardsLayout->addWidget(
        nextReminderCard,
        0, 0
    );

    m_nextReminderValue = cardValue(nextReminderCard);
    m_nextReminderDescription =
        cardDescription(nextReminderCard);

    auto *exerciseCountCard = createCard(
            tr("Dzisiejsze ćwiczenia"),
            "0",
            tr("Aktywne ćwiczenia w bazie"),
            this
        );

    cardsLayout->addWidget(
        exerciseCountCard,
        0, 1
    );

    m_exerciseCountValue = cardValue(exerciseCountCard);

    cardsLayout->addWidget(
        createCard(
            tr("Status"),
            tr("Aktywne"),
            tr("Przypomnienia są włączone"),
            this
        ),
        1, 0
    );

    auto *intervalCard = createCard(
            tr("Interwał"),
            tr("60 minut"),
            tr("Częstotliwość przypomnień"),
            this
        );

    cardsLayout->addWidget(
        intervalCard,
        1, 1
    );

    m_intervalValue = cardValue(intervalCard);

    mainLayout->addLayout(cardsLayout);

    auto *actionsLayout = new QHBoxLayout();
    actionsLayout->setSpacing(12);

    m_completeButton = new QPushButton(
        tr("Wykonane"), this
    );

    m_snoozeButton = new QPushButton(
        tr("Odłóż 10 minut"), this
    );

    m_pauseButton = new QPushButton(
        tr("Wstrzymaj"), this
    );

    m_completeButton->setObjectName("primaryButton");

    actionsLayout->addWidget(m_completeButton);
    actionsLayout->addWidget(m_snoozeButton);
    actionsLayout->addWidget(m_pauseButton);
    actionsLayout->addStretch();

    mainLayout->addLayout(actionsLayout);
    mainLayout->addStretch();
}

void DashboardView::setNextReminder(
    const QDateTime &dateTime)
{
    if (!dateTime.isValid()) {
        m_nextReminderValue->setText("--:--");
        m_nextReminderDescription->setText(
            tr("Brak zaplanowanego przypomnienia")
        );
        return;
    }

    m_nextReminderValue->setText(
        dateTime.toLocalTime().toString("HH:mm")
    );

    const qint64 minutes =
        QDateTime::currentDateTime().secsTo(dateTime) / 60;

    m_nextReminderDescription->setText(
        tr("Pozostało %1 min").arg(
            qMax<qint64>(0, minutes)
        )
    );
}

void DashboardView::setActiveExerciseCount(int count)
{
    m_exerciseCountValue->setText(
        tr("%1 ćwiczeń").arg(count)
    );
}

void DashboardView::setIntervalMinutes(int minutes)
{
    m_intervalValue->setText(
        tr("%1 minut").arg(minutes)
    );
}

void DashboardView::setupConnections()
{
    connect(
        m_completeButton,
        &QPushButton::clicked,
        this,
        &DashboardView::completeRequested
    );

    connect(
        m_snoozeButton,
        &QPushButton::clicked,
        this,
        &DashboardView::snoozeRequested
    );

    connect(
        m_pauseButton,
        &QPushButton::clicked,
        this,
        [this]() {
            m_reminderPaused = !m_reminderPaused;
            setReminderPaused(m_reminderPaused);
            emit pauseRequested(m_reminderPaused);
        }
    );
}

void DashboardView::setReminderPaused(bool paused)
{
    m_reminderPaused = paused;
    m_pauseButton->setText(
        paused
            ? tr("Wznów przypomnienia")
            : tr("Wstrzymaj")
    );
}