#include "ui/MainWindow.hpp"
#include <QCoreApplication>
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("RemindMe");
    QCoreApplication::setApplicationName("RemindMe");
    MainWindow window;
    window.show();

    return app.exec();
}
