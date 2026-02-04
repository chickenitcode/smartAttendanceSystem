#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QLibraryInfo>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    
    QCoreApplication::addLibraryPath(QLibraryInfo::path(QLibraryInfo::PluginsPath));
    QCoreApplication::addLibraryPath(QCoreApplication::applicationDirPath() + "/plugins");

    MainWindow window;
    window.show();

    return app.exec();
}
