#include "bridge/AppController.hpp"
#include "caronte/data/caronte_repository.hpp"
#include "caronte/data/database.hpp"

#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QWindow>
#include <QtQml>

#include <iostream>

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Caronte"));
    app.setApplicationName(QStringLiteral("Caronte"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    // Icono nativo de ventana y barra de tareas en Windows (RUI-01)
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/caronte.png")));

    // Estilo Basic para controlar al 100 % la estetica de modo claro y modo oscuro (RUI-02)
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Caronte - Gestion de cuentas personales (Local-First)"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption dbOption(
        QStringList{QStringLiteral("d"), QStringLiteral("db")},
        QStringLiteral("Ruta personalizada a la base de datos SQLite."),
        QStringLiteral("path")
    );
    parser.addOption(dbOption);
    parser.process(app);

    QString dbPath = parser.value(dbOption);
    if (dbPath.isEmpty()) {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dataDir);
        dbPath = QDir(dataDir).filePath(QStringLiteral("caronte.db"));
    }

    try {
        caronte::Database db(dbPath.toStdString());
        db.initialize_schema();
        caronte::CaronteRepository repo(db);
        caronte::ui::AppController controller(db, repo);

        // Exponer el controlador C++ como singleton QML: `App`
        qmlRegisterSingletonInstance("Caronte.UI", 1, 0, "App", &controller);

        QQmlApplicationEngine engine;
        QObject::connect(
            &engine,
            &QQmlApplicationEngine::objectCreationFailed,
            &app,
            []() { QCoreApplication::exit(-1); },
            Qt::QueuedConnection
        );
        engine.loadFromModule("Caronte.UI", "Main");

        // Asegurar ventana visible en primer plano incluso si se lanza desde un proceso sin consola (RUI-01)
        for (QObject* obj : engine.rootObjects()) {
            if (auto* w = qobject_cast<QWindow*>(obj)) {
                w->showNormal();
                w->raise();
                w->requestActivate();
            }
        }

        return app.exec();
    } catch (const std::exception& ex) {
        std::cerr << "Error fatal iniciando Caronte: " << ex.what() << '\n';
        return 1;
    }
}
