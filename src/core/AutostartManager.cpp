#include "core/AutostartManager.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

namespace {

constexpr auto runKey =
    "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";

QString executableCommand()
{
    return QString("\"%1\"").arg(
        QDir::toNativeSeparators(
            QCoreApplication::applicationFilePath()
        )
    );
}

}

bool AutostartManager::isEnabled() const
{
    QSettings settings(runKey, QSettings::NativeFormat);
    return settings.contains("RemindMe");
}

bool AutostartManager::setEnabled(bool enabled)
{
    QSettings settings(runKey, QSettings::NativeFormat);

    if (enabled) {
        settings.setValue("RemindMe", executableCommand());
    } else {
        settings.remove("RemindMe");
    }

    settings.sync();
    return settings.status() == QSettings::NoError;
}

void AutostartManager::ensureEnabledOnFirstRun()
{
    QSettings settings("RemindMe", "RemindMe");

    if (settings.contains("autostartInitialized")) {
        return;
    }

    setEnabled(true);
    settings.setValue("autostartInitialized", true);
    settings.sync();
}
