#pragma once

#include "models/ScheduleEntry.hpp"

#include <QDialog>

class QCheckBox;
class QColorDialog;
class QDateTimeEdit;
class QLineEdit;
class QTextEdit;
class QPushButton;

class ScheduleDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit ScheduleDialog(QWidget *parent = nullptr);

    void setEntry(const ScheduleEntry &entry);

    [[nodiscard]]
    ScheduleEntry entry() const;

private:
    void setupUi();

    QLineEdit *m_titleEdit = nullptr;
    QTextEdit *m_noteEdit = nullptr;
    QDateTimeEdit *m_dateTimeEdit = nullptr;
    QCheckBox *m_enabledCheck = nullptr;
    QPushButton *m_colorButton = nullptr;
    QColor m_color;

    ScheduleEntry m_entry;
};
