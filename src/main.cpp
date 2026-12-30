#include "MainWindow.h"

#include <QApplication>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("ByteLens"));

    MainWindow window;
    window.show();
    const QString path = application.arguments().value(1);
    QTimer::singleShot(0, &window, [&window, path] { window.openAtStartup(path); });
    return application.exec();
}
