// ============================================================================
// main.cpp -- punto de entrada. Arranca Qt Quick, crea el ViewModel y carga
// la vista QML kiosko embebida en recursos. La logica vive en aplicacion/
// (ControladorDeDoblaje), el dominio en dominio/ y los adaptadores en
// infraestructura/ detras de puertos/.
// ============================================================================
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "presentacion/VistaModeloDoblaje.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    VistaModeloDoblaje vistaModelo;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("vm", &vistaModelo);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) return 1;
    return app.exec();
}
