#include <memory>

#include <QtCore/QCommandLineParser>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QLoggingCategory>
#include <QtCore/QMutex>
#include <QtCore/QMutexLocker>
#include <QtCore/QStandardPaths>
#include <QtCore/QTemporaryDir>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtQuickControls2/QQuickStyle>
#include <QtWidgets/QApplication>

#include "core/ApplicationController.h"

Q_LOGGING_CATEGORY(SmokeTestLog, "Tests.SmokeWorkflow")

static void localLog(QtMsgType type, const QMessageLogContext&, const QString& message)
{
    static QMutex mutex;
    QMutexLocker locker(&mutex);
    const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    const auto path = dir + QStringLiteral("/application.log");
    if (QFileInfo(path).size() > 1024 * 1024) {
        QFile::remove(path + QStringLiteral(".1"));
        QFile::rename(path, path + QStringLiteral(".1"));
    }
    QFile file(path);
    if (file.open(QIODevice::Append)) {
        file.write((QDateTime::currentDateTimeUtc().toString(Qt::ISODate) + QStringLiteral(" [%1] ").arg(int(type)) +
                    message + QLatin1Char('\n'))
                       .toUtf8());
    }
    fprintf(stderr, "%s\n", qPrintable(message));
    if (type == QtFatalMsg) {
        abort();
    }
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("AeroraTech"));
    app.setApplicationName(QStringLiteral("SAMO Customer Tools"));
    app.setApplicationVersion(QStringLiteral(SAMO_VERSION));
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(
        {QStringLiteral("demo"),
         QStringLiteral("Use clearly marked synthetic devices and diagnostics; no hardware or email access.")});
    parser.addOption(
        {QStringLiteral("smoke-workflow"), QStringLiteral("Exercise all three demo pages during smoke testing.")});
    parser.addOption(
        {QStringLiteral("smoke-test"), QStringLiteral("Check QML startup or run a bounded demo workflow, then exit.")});
    parser.addOption({QStringLiteral("smoke-start-delay-ms"),
                      QStringLiteral("Delay demo smoke startup to test slow CI runners."),
                      QStringLiteral("milliseconds"), QStringLiteral("0")});
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("Save a development screenshot before exiting."),
                      QStringLiteral("path")});
    parser.process(app);
    qInstallMessageHandler(localLog);
    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    std::unique_ptr<QTemporaryDir> smokeOutput;
    if (parser.isSet(QStringLiteral("smoke-workflow"))) {
        smokeOutput = std::make_unique<QTemporaryDir>();
    }
    ApplicationController controller(parser.isSet(QStringLiteral("demo")),
                                     QCoreApplication::applicationDirPath() + QStringLiteral("/config"),
                                     smokeOutput ? smokeOutput->path() : QString());
    qmlRegisterSingletonInstance("SAMO.Backend", 1, 0, "AppController", &controller);
    QQmlApplicationEngine engine;
    const QUrl url(QStringLiteral("qrc:/SAMO/qml/Main.qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &app,
        [url](QObject* object, const QUrl& objectUrl) {
            if (!object && url == objectUrl) {
                QCoreApplication::exit(1);
            }
        },
        Qt::QueuedConnection);
    engine.load(url);
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    controller.start();
    QTimer workflow;
    int workflowStep = 0;
    const bool smokeMode = parser.isSet(QStringLiteral("smoke-test")) || parser.isSet(QStringLiteral("screenshot"));
    bool smokeFinished = false;
    const auto finishSmoke = [&](int exitCode) {
        if (smokeFinished) {
            return;
        }
        smokeFinished = true;
        workflow.stop();
        if (exitCode == 0 && parser.isSet(QStringLiteral("screenshot"))) {
            auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
            if (!window || !window->grabWindow().save(parser.value(QStringLiteral("screenshot")))) {
                exitCode = 2;
            }
        }
        if (exitCode != 0) {
            qCWarning(SmokeTestLog) << "Smoke workflow failed with exit code" << exitCode << "at step" << workflowStep
                                    << "page" << controller.page() << "collection state" << controller.collectionState()
                                    << "operation" << controller.operation();
        }
        app.exit(exitCode);
    };
    if (parser.isSet(QStringLiteral("smoke-workflow"))) {
        if (!parser.isSet(QStringLiteral("demo"))) {
            return 3;
        }
        workflow.setInterval(100);
        QObject::connect(&workflow, &QTimer::timeout, &app, [&] {
            if (workflowStep == 0 && controller.canNext()) {
                controller.next();
                controller.collectLogs();
                workflowStep = 1;
            } else if (workflowStep == 1 && controller.busy()) {
                controller.back();
                auto dialog =
                    engine.rootObjects().first()->findChild<QObject*>(QStringLiteral("cancelOperationDialog"));
                if (!dialog || !QMetaObject::invokeMethod(dialog, "accept")) {
                    finishSmoke(4);
                    return;
                }
                workflowStep = 2;
            } else if (workflowStep == 2 && !controller.busy() && controller.page() == 0 && controller.canNext()) {
                controller.next();
                controller.collectLogs();
                workflowStep = 3;
            } else if (workflowStep == 3 && controller.hasArchive()) {
                controller.next();
                controller.setCustomerEmail(QStringLiteral("demo@example.com"));
                workflowStep = 4;
            } else if (workflowStep == 4) {
                const auto root = engine.rootObjects().first();
                const auto consent = root->findChild<QObject*>(QStringLiteral("sharingConsent"));
                const auto draft = root->findChild<QObject*>(QStringLiteral("createEmailDraft"));
                const auto versionLabel = root->findChild<QObject*>(QStringLiteral("applicationVersion"));
                if (!consent || !draft || !versionLabel ||
                    versionLabel->property("text").toString() != QStringLiteral("v") + app.applicationVersion() ||
                    consent->property("checked").toBool() || draft->property("enabled").toBool()) {
                    finishSmoke(5);
                    return;
                }
                controller.setSharingConsent(true);
                workflowStep = 5;
            } else if (workflowStep == 5) {
                const auto root = engine.rootObjects().first();
                const auto consent = root->findChild<QObject*>(QStringLiteral("sharingConsent"));
                const auto draft = root->findChild<QObject*>(QStringLiteral("createEmailDraft"));
                if (!consent || !draft || !consent->property("checked").toBool() ||
                    !draft->property("enabled").toBool() || controller.emailState() != QStringLiteral("Ready")) {
                    finishSmoke(5);
                    return;
                }
                controller.setSharingConsent(false);
                workflowStep = 6;
            } else if (workflowStep == 6) {
                const auto root = engine.rootObjects().first();
                const auto draft = root->findChild<QObject*>(QStringLiteral("createEmailDraft"));
                if (!draft || draft->property("enabled").toBool()) {
                    finishSmoke(5);
                    return;
                }
                workflowStep = 7;
                workflow.stop();
                if (smokeMode) {
                    finishSmoke(0);
                }
            }
        });
        bool delayValid = false;
        const int startDelay = parser.value(QStringLiteral("smoke-start-delay-ms")).toInt(&delayValid);
        if (!delayValid || startDelay < 0 || startDelay > 10000) {
            return 2;
        }
        QTimer::singleShot(startDelay, &workflow, [&workflow] { workflow.start(); });
    }
    if (smokeMode) {
        if (parser.isSet(QStringLiteral("smoke-workflow"))) {
            QTimer::singleShot(15000, &app, [&] { finishSmoke(3); });
        } else {
            QTimer::singleShot(2200, &app, [&] { finishSmoke(0); });
        }
    }
    return app.exec();
}
