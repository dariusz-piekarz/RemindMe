#pragma once

#include "models/TravelTrip.hpp"

#include <QDialog>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;

class TravelExpenseDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit TravelExpenseDialog(QWidget *parent = nullptr);

    void setExpense(const TravelExpense &expense);

    [[nodiscard]]
    TravelExpense expense() const;

private:
    void setupUi();

    QComboBox *m_categoryCombo = nullptr;
    QLineEdit *m_descriptionEdit = nullptr;
    QDoubleSpinBox *m_amountSpin = nullptr;
    QComboBox *m_currencyCombo = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    TravelExpense m_expense;
};
