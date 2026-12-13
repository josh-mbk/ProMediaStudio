#include "core/Registry.h"
#include "core/Version.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include <QApplication>
#include <QIcon>
#include <QSettings>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("ProMediaStudio");
    QApplication::setOrganizationName("ProMediaStudio");
    QApplication::setApplicationDisplayName("ProMedia Studio");
    QApplication::setApplicationVersion(PROMEDIA_VERSION);
    QApplication::setWindowIcon(QIcon(":/icons/promedia.png"));

    QSettings s;
    applyTheme(s.value("ui/highContrast", false).toBool(), s.value("ui/scale", 100).toInt());

    promedia::registerBuiltinTypes(promedia::Registry::instance());

    MainWindow window;
    window.show();
    return app.exec();
}
