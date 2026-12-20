#pragma once

#include <QWidget>
#include <QString>

class QComboBox;
class QCheckBox;
class QSpinBox;

class SettingsView final : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsView(
        bool autostartEnabled,
        bool darkMode,
        const QString &language,
        int intervalMinutes,
        int exerciseCount,
        QWidget *parent = nullptr
    );

signals:
    void autostartChanged(bool enabled);
    void themeChanged(bool darkMode);
    void languageChanged(const QString &language);
    void intervalChanged(int minutes);
    void exerciseCountChanged(int count);

private:
    void setupUi(
        bool autostartEnabled,
        bool darkMode,
        const QString &language,
        int intervalMinutes,
        int exerciseCount
    );

    QCheckBox *m_autostartCheck = nullptr;
    QCheckBox *m_darkModeCheck = nullptr;
    QComboBox *m_languageCombo = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QSpinBox *m_exerciseCountSpin = nullptr;
};
