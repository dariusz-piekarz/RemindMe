#include "ui/MainWindow.hpp"

#include <QCoreApplication>
#include <QApplication>
#include <QLockFile>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName("RemindMe");
    QCoreApplication::setApplicationName("RemindMe");

    const QString lockPath =
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation
        ) + "/RemindMe.lock";

    QDir().mkpath(
        QFileInfo(lockPath).absolutePath()
    );

    QLockFile lockFile(lockPath);
    lockFile.setStaleLockTime(0);

    if (!lockFile.tryLock()) {
        return 0;
    }

    MainWindow window;
    window.show();

    return app.exec();
}
