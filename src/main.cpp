#include "appbackend.h"
#include "database.h"

#include <QFont>
#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

#include <exception>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FormacionCatolica"));
    app.setApplicationDisplayName(QStringLiteral("Formación católica"));
    app.setOrganizationName(QStringLiteral("FormacionCatolica"));
    app.setApplicationVersion(QStringLiteral("1.0"));
    app.setDesktopFileName(QStringLiteral("appFormacion_catolica"));
    app.setWindowIcon(QIcon(QStringLiteral(":/assets/programa_icon.jpeg")));

    QFont font(QStringLiteral("Noto Sans"));
    font.setPointSize(10);
    app.setFont(font);

    // Estil base de Qt Quick Controls; els controls es personalitzen a QML.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    try {
        database::init();
    } catch (const std::exception& error) {
        qCritical("No s'ha pogut inicialitzar la base de dades: %s", error.what());
        return 1;
    }

    // El backend s'ha de destruir després de l'engine QML perquè els
    // bindings de la interfície no quedin orfes en tancar l'aplicació.
    AppBackend backend;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return app.exec();
}
