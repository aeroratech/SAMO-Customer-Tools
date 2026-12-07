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
#include <QtGui/QIcon>
#include <QtGui/QScreen>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQuickControls2/QQuickStyle>
#include <QtWidgets/QApplication>

#include "core/ApplicationController.h"
#include "ui/WindowGeometry.h"

Q_LOGGING_CATEGORY(SmokeTestLog, "Tests.SmokeWorkflow")

static bool verifyWindowLayout(QQuickWindow* window, bool connectPage)
{
    if (!window || window->flags().testFlag(Qt::FramelessWindowHint)) {
        return false;
    }
    if (window->icon().isNull()) {
        qCWarning(SmokeTestLog) << "Application window icon failed to load from resources";
        return false;
    }
    const QRectF client(0, 0, window->width(), window->height());
    QRectF previous;
    for (const auto& name :
         {QStringLiteral("pageArea"), QStringLiteral("navigationBar"), QStringLiteral("applicationStatusBar")}) {
        const auto item = window->findChild<QQuickItem*>(name);
        if (!item) {
            qCWarning(SmokeTestLog) << "Missing layout item" << name;
            return false;
        }
        const QRectF bounds(item->mapToScene(QPointF()), QSizeF(item->width(), item->height()));
        if (bounds.isEmpty() || !client.adjusted(-1, -1, 1, 1).contains(bounds) ||
            (!previous.isNull() && previous.bottom() > bounds.top() + 1)) {
            qCWarning(SmokeTestLog) << "Layout item outside client or overlapping" << name << bounds << client
                                    << previous;
            return false;
        }
        previous = bounds;
    }
    const auto navigation = window->findChild<QQuickItem*>(QStringLiteral("navigationBar"));
    for (const auto child : navigation->findChildren<QQuickItem*>()) {
        if (child->isVisible() && child->property("primary").isValid()) {
            const QRectF bounds(child->mapToScene(QPointF()), QSizeF(child->width(), child->height()));
            if (!client.adjusted(-1, -1, 1, 1).contains(bounds)) {
                qCWarning(SmokeTestLog) << "Navigation action outside client" << child->property("text") << bounds
                                        << client;
                return false;
            }
        }
    }
    if (connectPage) {
        const auto pageArea = window->findChild<QQuickItem*>(QStringLiteral("pageArea"));
        const QRectF viewport(pageArea->mapToScene(QPointF()), QSizeF(pageArea->width(), pageArea->height()));
        for (const auto& name :
             {QStringLiteral("connectTitle"), QStringLiteral("connectionInstruction"), QStringLiteral("deviceSelector"),
              QStringLiteral("connectionStatus"), QStringLiteral("connectionActions")}) {
            const auto item = window->findChild<QQuickItem*>(name);
            if (!item) {
                return false;
            }
            if (!item->isVisible()) {
                continue;
            }
            const QRectF bounds(item->mapToScene(QPointF()), QSizeF(item->width(), item->height()));
            if (bounds.isEmpty() || !viewport.adjusted(-1, -1, 1, 1).contains(bounds)) {
                qCWarning(SmokeTestLog) << "Connection content requires scrolling" << name << bounds << viewport;
                return false;
            }
        }
        const auto illustration = window->findChild<QQuickItem*>(QStringLiteral("connectionIllustration"));
        const auto title = window->findChild<QQuickItem*>(QStringLiteral("connectTitle"));
        const auto artwork = window->findChild<QQuickItem*>(QStringLiteral("connectionArtwork"));
        if (!artwork || artwork->property("status").toInt() != 1 ||
            artwork->property("sourceSize").toSize().isEmpty()) {
            qCWarning(SmokeTestLog) << "Connection artwork failed to load from application resources";
            return false;
        }
        if (!illustration || !title ||
            illustration->mapToScene(QPointF(0, illustration->height())).y() > title->mapToScene(QPointF()).y()) {
            return false;
        }
    } else {
        const auto pageArea = window->findChild<QQuickItem*>(QStringLiteral("pageArea"));
        const auto screenSize =
            window->screen() ? window->screen()->size() * window->screen()->devicePixelRatio() : QSize();
        const bool qualifiedDisplay = screenSize.width() >= 1920 && screenSize.height() >= 1080;
        if ((window->height() >= 700 || qualifiedDisplay) && pageArea->property("currentIndex").toInt() == 1) {
            const QRectF viewport(pageArea->mapToScene(QPointF()), QSizeF(pageArea->width(), pageArea->height()));
            for (const auto& name : {QStringLiteral("collectionTitle"), QStringLiteral("collectionStages"),
                                     QStringLiteral("collectionProgress"), QStringLiteral("collectionArchive")}) {
                const auto item = window->findChild<QQuickItem*>(name);
                if (!item) {
                    return false;
                }
                if (!item->isVisible()) {
                    continue;
                }
                const QRectF bounds(item->mapToScene(QPointF()), QSizeF(item->width(), item->height()));
                if (bounds.isEmpty() || !viewport.adjusted(-1, -1, 1, 1).contains(bounds)) {
                    qCWarning(SmokeTestLog) << "Collection content outside viewport" << name << bounds << viewport;
                    return false;
                }
            }
        }
        if (pageArea->property("currentIndex").toInt() == 2) {
            const auto support = window->findChild<QQuickItem*>(QStringLiteral("supportPage"));
            const auto scrollBar = window->findChild<QQuickItem*>(QStringLiteral("supportScrollBar"));
            if (!support || !scrollBar) {
                return false;
            }
            if (support->property("contentHeight").toReal() <= support->property("availableHeight").toReal() &&
                scrollBar->isVisible()) {
                qCWarning(SmokeTestLog) << "Support scrollbar visible when content fits";
                return false;
            }
        }
        const auto consent = window->findChild<QQuickItem*>(QStringLiteral("sharingConsent"));
        const auto area = window->findChild<QQuickItem*>(QStringLiteral("pageArea"));
        if (consent && consent->hasActiveFocus() && area) {
            const QRectF viewport(area->mapToScene(QPointF()), QSizeF(area->width(), area->height()));
            const QRectF checkbox(consent->mapToScene(QPointF()), QSizeF(consent->width(), consent->height()));
            if (!viewport.adjusted(-1, -1, 1, 1).contains(checkbox)) {
                qCWarning(SmokeTestLog) << "Focused consent outside viewport" << checkbox << viewport;
                return false;
            }
        }
    }
    return true;
}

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
    app.setWindowIcon(QIcon(QStringLiteral(":/resources/icons/samo-customer-tools.png")));
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(
        {QStringLiteral("reduce-motion"), QStringLiteral("Start with instructional and progress animations reduced.")});
    parser.addOption(
        {QStringLiteral("demo"),
         QStringLiteral("Use clearly marked synthetic devices and diagnostics; no hardware or email access.")});
    parser.addOption(
        {QStringLiteral("smoke-workflow"), QStringLiteral("Exercise all three demo pages during smoke testing.")});
    parser.addOption(
        {QStringLiteral("smoke-compact"), QStringLiteral("Use the minimum window size during smoke testing.")});
    parser.addOption({QStringLiteral("smoke-qualified-display"),
                      QStringLiteral("Run display qualification only on physical screens of at least 1920 x 1080.")});
    parser.addOption(
        {QStringLiteral("smoke-maximized"), QStringLiteral("Use the screen work area during smoke testing.")});
    parser.addOption(
        {QStringLiteral("smoke-test"), QStringLiteral("Check QML startup or run a bounded demo workflow, then exit.")});
    parser.addOption({QStringLiteral("smoke-start-delay-ms"),
                      QStringLiteral("Delay demo smoke startup to test slow CI runners."),
                      QStringLiteral("milliseconds"), QStringLiteral("0")});
    parser.addOption({QStringLiteral("screenshot"), QStringLiteral("Save a development screenshot before exiting."),
                      QStringLiteral("path")});
    parser.process(app);
    qInstallMessageHandler(localLog);
    if (parser.isSet(QStringLiteral("smoke-qualified-display"))) {
        if (!parser.isSet(QStringLiteral("smoke-test")) || !app.primaryScreen()) {
            return 3;
        }
        const auto screen = app.primaryScreen();
        const auto physicalSize = screen->size() * screen->devicePixelRatio();
        qCInfo(SmokeTestLog) << "Display qualification screen" << physicalSize << "logical size" << screen->size()
                             << "device pixel ratio" << screen->devicePixelRatio();
        if (physicalSize.width() < 1920 || physicalSize.height() < 1080) {
            qCInfo(SmokeTestLog) << "Skipping display qualification: physical display is below the 1080p minimum";
            return 77;
        }
    }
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
    // Resolve the SAMO qmldir embedded under RESOURCE_PREFIX, including installed builds.
    engine.addImportPath(QStringLiteral("qrc:/"));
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
    auto mainWindow = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (mainWindow && parser.isSet(QStringLiteral("smoke-compact"))) {
        mainWindow->resize(720, 560);
    }
    if (mainWindow && parser.isSet(QStringLiteral("reduce-motion"))) {
        mainWindow->setProperty("reducedMotion", true);
    }
    WindowGeometry::install(mainWindow);
    if (mainWindow && parser.isSet(QStringLiteral("smoke-maximized")) && mainWindow->screen()) {
        // Use the available area even when a development display has no window manager.
        mainWindow->setGeometry(mainWindow->screen()->availableGeometry());
        mainWindow->showMaximized();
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
        if (exitCode == 0 && controller.page() == 0 && !verifyWindowLayout(mainWindow, true)) {
            exitCode = 6;
        }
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
                if (!verifyWindowLayout(qobject_cast<QQuickWindow*>(engine.rootObjects().first()), true)) {
                    finishSmoke(6);
                    return;
                }
                controller.next();
                controller.collectLogs();
                workflowStep = 1;
            } else if (workflowStep == 1 && controller.busy()) {
                if (!verifyWindowLayout(mainWindow, false)) {
                    finishSmoke(6);
                    return;
                }
                const auto root = engine.rootObjects().first();
                if (root->property("reducedMotion").toBool()) {
                    const auto sweep = root->findChild<QObject*>(QStringLiteral("progressSweep"));
                    if (!sweep || sweep->property("running").toBool()) {
                        finishSmoke(6);
                        return;
                    }
                }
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
                if (!verifyWindowLayout(qobject_cast<QQuickWindow*>(engine.rootObjects().first()), false)) {
                    finishSmoke(6);
                    return;
                }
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
                if (const auto checkbox = qobject_cast<QQuickItem*>(consent)) {
                    checkbox->forceActiveFocus(Qt::TabFocusReason);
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
                if (!verifyWindowLayout(qobject_cast<QQuickWindow*>(engine.rootObjects().first()), false)) {
                    finishSmoke(6);
                    return;
                }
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
