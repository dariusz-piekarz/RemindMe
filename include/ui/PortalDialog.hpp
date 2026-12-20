#pragma once

#include "models/PortalSource.hpp"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;

class PortalDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit PortalDialog(QWidget *parent = nullptr);

    void setSource(const PortalSource &source);

    [[nodiscard]]
    PortalSource source() const;

private:
    void setupUi();

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_urlEdit = nullptr;
    QLineEdit *m_searchPhraseEdit = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QCheckBox *m_enabledCheck = nullptr;

    PortalSource m_source;
};
