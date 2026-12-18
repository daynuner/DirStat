#include "MainWindow.h"

#include <QApplication>
#include <QStyleHints>

namespace {

// Вызывается до setStyle: Fusion заменяет системную палитру своей светлой.
bool systemPrefersDark()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Unknown)
        return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#endif
    return QApplication::palette().color(QPalette::Window).lightness() < 128;
}

}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("QDirStat"));
    QApplication::setOrganizationName(QStringLiteral("QDirStat"));
    const bool prefersDark = systemPrefersDark();
    QApplication::setStyle(QStringLiteral("Fusion"));
    QApplication::setAttribute(Qt::AA_DontShowIconsInMenus);

    MainWindow window(prefersDark);
    window.show();
    if (const QStringList arguments = QApplication::arguments(); arguments.size() > 1)
        window.scan(arguments.at(1));
    return app.exec();
}
