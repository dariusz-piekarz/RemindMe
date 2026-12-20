#pragma once

#include "models/TravelTrip.hpp"

#include <QDialog>

class QDateEdit;
class QLineEdit;
class QTextEdit;

class TravelTripDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit TravelTripDialog(QWidget *parent = nullptr);

    void setTrip(const TravelTrip &trip);

    [[nodiscard]]
    TravelTrip trip() const;

private:
    void setupUi();

    QLineEdit *m_nameEdit = nullptr;
    QDateEdit *m_startDateEdit = nullptr;
    QDateEdit *m_endDateEdit = nullptr;
    QTextEdit *m_noteEdit = nullptr;
    TravelTrip m_trip;
};
