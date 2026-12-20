#pragma once

#include "models/TravelTrip.hpp"

#include <QDialog>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;

class PhotoPopup final : public QDialog
{
    Q_OBJECT

public:
    explicit PhotoPopup(QWidget *parent = nullptr);

    void setPhoto(const TravelPhoto &photo);

    [[nodiscard]]
    TravelPhoto photo() const;

private:
    void setupUi();

    QLabel *m_imageLabel = nullptr;
    QPlainTextEdit *m_noteEdit = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QDoubleSpinBox *m_amountSpin = nullptr;
    QComboBox *m_currencyCombo = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    TravelPhoto m_photo;
};
