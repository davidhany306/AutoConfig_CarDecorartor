#include "controllers/CarImageProvider.hpp"
#include "controllers/ConfiguratorController.hpp"
#include "controllers/StudioPhoto.hpp"
#include "game/GameController.hpp"

#include <QDebug>
#include <QGuiApplication>
#include <QEventLoop>
#include <QKeyEvent>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

namespace {
// Repeater delegates belong to the visual tree and can have a different QObject parent.
QQuickItem* findVisualItem(QQuickItem* item, const QString& name) {
    if (item->objectName() == name) {
        return item;
    }
    for (auto* child : item->childItems()) {
        if (auto* found = findVisualItem(child, name)) {
            return found;
        }
    }
    return nullptr;
}

bool verifyVehiclePreviews(CarImageProvider& images) {
    for (const auto* name : {"forged-wheel", "leather-grain", "speaker-mesh", "carbon-weave"}) {
        const QImage material(QStringLiteral(":/autoconfig/assets/cars/finishes/%1.png")
                                  .arg(QLatin1String(name)));
        if (material.isNull()) {
            qWarning() << "Missing preview material:" << name;
            return false;
        }
    }
    for (const QString model : {QStringLiteral("corvette"), QStringLiteral("mustang"), QStringLiteral("m4")}) {
        for (const QString view : {QStringLiteral("front"), QStringLiteral("side"), QStringLiteral("rear"),
                                  QStringLiteral("interior")}) {
            const auto prefix = model + "/" + view + "/";
            const auto studio = images.requestImage(prefix + "factory/-", nullptr, {});
            const auto black = images.requestImage(prefix + "black/-", nullptr, {});
            if (studio.width() < StudioPhoto::referenceWidth * 2 || black.isNull() || studio == black) {
                qWarning() << "Paint preview failed:" << prefix;
                return false;
            }
            const QStringList options = view == "interior"
                ? QStringList{"leather", "gps", "audio", "ambient"}
                : QStringList{"wheels", "sunroof", "carbon", "performance"};
            for (const auto& option : options) {
                const auto changed = images.requestImage(prefix + "black/" + option, nullptr, {});
                if (changed.isNull() || changed == black) {
                    qWarning() << "Option preview failed:" << prefix << option;
                    return false;
                }
            }
        }
    }
    return true;
}
}

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("AutoConfig"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    ConfiguratorController controller;
    GameController game(controller);
    const bool smokeTest = app.arguments().contains(QStringLiteral("--smoke-test"));
    bool qmlWarning = false;
    QQmlApplicationEngine engine;
    if (smokeTest) {
        QObject::connect(&engine, &QQmlEngine::warnings, &app,
                         [&qmlWarning](const auto&) { qmlWarning = true; });
    }
    auto* images = new CarImageProvider;
    engine.addImageProvider(QStringLiteral("cars"), images);
    if (smokeTest && !verifyVehiclePreviews(*images)) {
        return 1;
    }
    engine.setInitialProperties({{"controller", QVariant::fromValue(&controller)}, {"game", QVariant::fromValue(&game)}});
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/AutoConfigUi/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    if (smokeTest) {
        auto* root = engine.rootObjects().front();
        QTimer::singleShot(700, &app, [&app, &qmlWarning, root, &controller, &game] {
            auto* window = qobject_cast<QQuickWindow*>(root);
            const auto item = [window](const char* name) {
                return findVisualItem(window->contentItem(), QString::fromLatin1(name));
            };
            const auto click = [item](const char* name) {
                auto* button = item(name);
                return button && button->isVisible() && button->isEnabled()
                    && QMetaObject::invokeMethod(button, "clicked");
            };
            const auto textIs = [item](const char* name, const QString& text) {
                auto* label = item(name);
                return label && label->property("text").toString() == text;
            };
            const auto textHas = [item](const char* name, const QString& text) {
                auto* label = item(name);
                return label && label->property("text").toString().contains(text);
            };
            const auto stage = [root] { return root->property("stage").toInt(); };
            auto* sourceViewer = root->findChild<QObject*>(QStringLiteral("patternCodeViewer"));
            const auto verifySource = [sourceViewer, click, textHas](const char* pattern, const char* first,
                                                                    const char* second, const char* third = nullptr) {
                if (!sourceViewer || !click("openPatternCode")) {
                    return false;
                }
                const bool correct = sourceViewer->property("title").toString().startsWith(QString::fromLatin1(pattern))
                    && textHas("patternSourceText", QString::fromLatin1(first))
                    && click("patternSourceFile1") && textHas("patternSourceText", QString::fromLatin1(second))
                    && (!third || (click("patternSourceFile2") && textHas("patternSourceText", QString::fromLatin1(third))));
                return QMetaObject::invokeMethod(sourceViewer, "close") && correct;
            };
            auto* diagramViewer = root->findChild<QObject*>(QStringLiteral("patternDiagramViewer"));
            const auto verifyDiagram = [diagramViewer, item, click](const char* pattern, const char* filename) {
                if (!diagramViewer || !click("openPatternDiagram")) {
                    return false;
                }
                const auto* preview = item("patternDiagramImage");
                const bool loaded = preview && diagramViewer->property("diagramReady").toBool()
                    && diagramViewer->property("title").toString().startsWith(QString::fromLatin1(pattern))
                    && preview->property("source").toUrl().path().endsWith(QString::fromLatin1(filename));
                const bool zoomed = click("diagramZoomIn") && diagramViewer->property("zoomFactor").toDouble() > 1
                    && click("diagramFit") && diagramViewer->property("zoomFactor").toDouble() == 1;
                return QMetaObject::invokeMethod(diagramViewer, "close") && loaded && zoomed;
            };
            const bool factoryDiagramPassed = verifyDiagram("Factory Method", "factory-method.svg");
            const bool factoryCodePassed = verifySource("Factory Method", "CorvetteFactory", "class Car");

            const bool showroomPassed = stage() == 0 && !controller.hasVehicle()
                && textIs("showroomBasePrice", QStringLiteral("$70,000"))
                && textIs("showroomHorsepower", QStringLiteral("490 hp"))
                && textIs("showroomTopSpeed", QStringLiteral("194 mph"))
                && click("previousVehicle") && textIs("showroomVehicleName", QStringLiteral("BMW M4"))
                && click("nextVehicle") && textIs("showroomVehicleName", QStringLiteral("Chevrolet Corvette"))
                && item("factoryTraceText") && !item("factoryTraceText")->isVisible()
                && click("showroom-m4") && textIs("showroomBasePrice", QStringLiteral("$80,000"))
                && click("showroom-mustang") && textIs("showroomVehicleName", QStringLiteral("Ford Mustang"))
                && textIs("showroomBasePrice", QStringLiteral("$45,000"))
                && !controller.hasVehicle() && controller.factoryTrace().isEmpty();
            const bool factoryPassed = click("developerMode") && click("buildYourCar") && stage() == 1
                && controller.totalPrice() == 45'000 && controller.chain().size() == 1
                && controller.factoryTrace().value("factory").toString() == QStringLiteral("MustangFactory")
                && textHas("factoryTraceText", QStringLiteral("MustangFactory::createCar()"));

            const bool decoratorDiagramPassed = verifyDiagram("Decorator", "decorator.svg");
            const bool decoratorCodePassed = verifySource("Decorator", "CarDecorator::getCost",
                                                          "class CarDecorator", "class LeatherSeatsDecorator");
            const auto previewHas = [item](const QString& path) {
                auto* photo = item("liveVehiclePhoto");
                return photo && photo->property("source").toUrl().path().contains(path);
            };
            const bool studioPassed = click("category-Technology") && click("feature-gps")
                && click("category-Interior") && click("feature-leather") && click("paint-black")
                && controller.totalPrice() == 48'000
                && previewHas(QStringLiteral("/interior/black/gps,leather"))
                && click("view-rear") && previewHas(QStringLiteral("/rear/black/gps,leather"))
                && click("feature-leather") && controller.totalPrice() == 46'200
                && click("feature-leather") && controller.totalPrice() == 48'000
                && textHas("decoratorTraceText", QStringLiteral("LeatherSeatsDecorator"));

            const bool checkoutPassed = click("continueToCheckout") && stage() == 2 && controller.totalPrice() == 48'000
                && textHas("orderColor", QStringLiteral("Obsidian black"))
                && textIs("displayedPayable", QStringLiteral("$45,600.00"))
                && textHas("paymentTerms1", QStringLiteral("$2,200.00"))
                && textHas("paymentTerms2", QStringLiteral("$1,533.33"))
                && click("paymentMethod1") && textIs("displayedPayable", QStringLiteral("$52,800.00"))
                && click("paymentMethod2") && textIs("displayedPayable", QStringLiteral("$55,200.00"))
                && textHas("displayedMonthly", QStringLiteral("$1,533.33"))
                && textHas("strategyTraceText", QStringLiteral("BankFinancing"));
            const bool strategyDiagramPassed = verifyDiagram("Strategy", "strategy.svg");
            const bool diagramsPassed = factoryDiagramPassed && decoratorDiagramPassed && strategyDiagramPassed;
            const bool strategyCodePassed = verifySource("Strategy", "BankFinancing::calculatePayment",
                                                         "class PaymentStrategy");
            const bool codePassed = factoryCodePassed && decoratorCodePassed && strategyCodePassed;
            const bool resumePassed = click("backToCustomization") && stage() == 1
                && click("backToShowroom") && stage() == 0 && click("showroom-m4")
                && click("stage1") && stage() == 1 && controller.totalPrice() == 48'000
                && controller.paintId() == QStringLiteral("black") && controller.chain().size() == 3
                && click("stage2") && textIs("displayedPayable", QStringLiteral("$55,200.00"));
            auto* confirmation = root->findChild<QObject*>(QStringLiteral("configurationConfirmation"));
            const bool confirmPassed = !controller.testDriveAvailable() && click("confirmConfiguration") && confirmation
                && textIs("confirmedPayable", QStringLiteral("$55,200.00"))
                && controller.testDriveAvailable() && click("startTestDrive") && stage() == 3
                && game.vehicle().value("id").toString() == "mustang"
                && game.vehicle().value("paint").toString() == "Obsidian black"
                && game.vehicle().value("features").toStringList().contains(QStringLiteral("Leather Seats"))
                && game.vehicle().value("gps").toBool();
            const bool observerCode = verifySource("Observer Pattern", "class Game", "class Observer", "Game::notify");
            const bool singletonCode = click("openPatternCode") && click("singletonCode")
                && textHas("patternSourceText", QStringLiteral("class GameManager"))
                && QMetaObject::invokeMethod(sourceViewer, "close");
            const bool observerDiagram = verifyDiagram("Observer", "observer.svg");
            const bool singletonDiagram = click("openPatternDiagram") && click("alternateDriveDiagram")
                && diagramViewer->property("diagramReady").toBool()
                && item("patternDiagramImage")->property("source").toUrl().path().endsWith("singleton.svg")
                && QMetaObject::invokeMethod(diagramViewer, "close");
            const auto sendKey = [window](int key, bool pressed) {
                QKeyEvent event(pressed ? QEvent::KeyPress : QEvent::KeyRelease, key, Qt::NoModifier);
                QCoreApplication::sendEvent(window, &event);
            };
            const auto playFor = [](int milliseconds) {
                QEventLoop wait;
                QTimer::singleShot(milliseconds, &wait, &QEventLoop::quit);
                wait.exec();
            };
            const bool started = click("driveStartPause");
            sendKey(Qt::Key_W, true);
            sendKey(Qt::Key_Right, true);
            playFor(2050);
            sendKey(Qt::Key_W, false);
            sendKey(Qt::Key_Right, false);
            const bool moved = game.speed() > 12 && game.playerX() > .48 && game.distance() > 0
                && game.trace().join(" ").contains("Game attached ScoreObserver and HealthObserver");
            const int speedBeforeBrake = game.speed();
            sendKey(Qt::Key_S, true);
            playFor(170);
            sendKey(Qt::Key_S, false);
            const bool braked = game.speed() < speedBeforeBrake;
            sendKey(Qt::Key_Space, true);
            sendKey(Qt::Key_Space, false);
            const bool paused = game.status() == "paused";
            sendKey(Qt::Key_R, true);
            sendKey(Qt::Key_R, false);
            const bool restarted = game.status() == "running" && game.speed() == 0 && game.distance() == 0
                && game.vehicle().value("gps").toBool();
            const bool leftDrive = click("stage2") && game.status() == "paused";
            unsigned frames = 0;
            const auto connection = QObject::connect(&game, &GameController::frameChanged, [&frames] { ++frames; });
            playFor(110);
            QObject::disconnect(connection);
            const bool drivePassed = started && moved && braked && paused && restarted && leftDrive
                && frames == 0 && controller.totalPrice() == 48'000;
            const bool driveViewersPassed = observerCode && singletonCode && observerDiagram && singletonDiagram;
            if (!drivePassed || !driveViewersPassed) {
                qWarning() << "Test drive controls and viewers:" << started << moved << braked << paused
                    << restarted << leftDrive << frames << observerCode << singletonCode << observerDiagram << singletonDiagram;
            }
            auto* replace = root->findChild<QObject*>(QStringLiteral("replaceBuildDialog"));
            const bool replacePassed = click("stage0") && click("buildYourCar") && replace
                && replace->property("visible").toBool() && QMetaObject::invokeMethod(replace, "reject")
                && stage() == 0 && controller.totalPrice() == 48'000
                && click("buildYourCar") && QMetaObject::invokeMethod(replace, "accept")
                && stage() == 1 && controller.totalPrice() == 80'000 && controller.chain().size() == 1
                && controller.paintId() == QStringLiteral("factory") && controller.paymentMethod() == 0
                && controller.factoryTrace().value("factory").toString() == QStringLiteral("BMWFactory")
                && !controller.testDriveAvailable();
            auto* reset = root->findChild<QObject*>(QStringLiteral("resetBuildDialog"));
            const bool resetPassed = click("feature-wheels") && controller.totalPrice() == 82'000
                && click("resetConfiguration") && reset && QMetaObject::invokeMethod(reset, "accept")
                && controller.totalPrice() == 80'000 && controller.chain().size() == 1;
            const bool passed = !qmlWarning && showroomPassed && factoryPassed && studioPassed
                && checkoutPassed && resumePassed && confirmPassed && replacePassed && resetPassed && codePassed
                && diagramsPassed && drivePassed && driveViewersPassed;
            if (!passed) {
                qWarning() << "AutoConfig smoke check failed (showroom, factory, studio, checkout, resume, confirm, replace, reset, code, UML, warnings):"
                           << showroomPassed << factoryPassed << studioPassed << checkoutPassed << resumePassed
                           << confirmPassed << replacePassed << resetPassed << codePassed << diagramsPassed << qmlWarning;
            }
            app.exit(passed ? 0 : 1);
        });
    }
    return app.exec();
}
