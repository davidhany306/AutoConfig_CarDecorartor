#include "game/GameController.hpp"
#include "controllers/ConfiguratorController.hpp"

#include <QFile>

#include <algorithm>

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmsystem.h>
#endif

GameController::GameController(const ConfiguratorController& configurator, QObject* parent)
    : QObject(parent), configurator_(configurator) {
    game_.attach(score_);
    game_.attach(health_);
    log(tr("Game attached ScoreObserver and HealthObserver."));

    timer_.setInterval(20);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &GameController::tick);
#ifdef Q_OS_WIN
    QFile loop(QStringLiteral(":/autoconfig/assets/game/drive-loop.wav"));
    if (loop.open(QIODevice::ReadOnly)) {
        music_ = loop.readAll();
    }
#endif
}

GameController::~GameController() {
    leave();
}

bool GameController::enter() {
    const auto* configured = configurator_.confirmedVehicle();
    if (!configured) {
        return false;
    }
    active_ = true;
    if (sessionRevision_ != configurator_.checkoutRevision()) {
        sessionRevision_ = configurator_.checkoutRevision();
        log(tr("Test Drive loaded the confirmed vehicle."));
        profile_ = driveProfile(*configured);
        const auto& data = configured->data();
        const auto& model = configured->model();
        const auto* paint = findPaint(data.paint);
        QStringList features;
        QStringList upgrades;
        for (const auto& id : data.features) {
            features.append(QString::fromUtf8(findFeature(id)->details.name));
        }
        if (configured->hasFeature("performance")) upgrades.append(tr("Performance Package · faster acceleration"));
        if (configured->hasFeature("wheels")) upgrades.append(tr("Sports Wheels · quicker steering"));
        if (configured->hasFeature("carbon")) upgrades.append(tr("Carbon Fiber · lower simulated weight and fuel use"));
        if (profile_.gps) upgrades.append(tr("GPS Navigation · upcoming traffic and obstacles"));
        if (profile_.audio) upgrades.append(tr("Premium Audio · optional soundtrack"));
        vehicle_ = {
            {"id", QString::fromStdString(data.model)}, {"name", QString::fromUtf8(model.name)},
            {"horsepower", model.horsepower}, {"topSpeed", model.topSpeedMph},
            {"paint", QString::fromUtf8(paint->name)},
            {"color", QString::fromUtf8(data.paint == "factory" ? factorySwatch(data.model) : paint->swatch)},
            {"features", features}, {"upgrades", upgrades}, {"gps", profile_.gps},
            {"audio", profile_.audio && !music_.isEmpty()}, {"wheels", configured->hasFeature("wheels")}
        };
        audioEnabled_ = false;
        simulation_.reset(profile_);
        status_ = RunStatus::Ready;
        publish();
        emit audioChanged();
        emit vehicleChanged();
        emit statusChanged();
        emit frameChanged();
    }
    return true;
}

void GameController::leave() {
    pause();
    active_ = false;
    clearInput();
    timer_.stop();
    syncAudio();
}

void GameController::start() {
    if (active_ && (status_ == RunStatus::Ready || status_ == RunStatus::Paused)
        && configurator_.checkoutRevision() == sessionRevision_) {
        status_ = RunStatus::Running;
        frameClock_.start();
        timer_.start();
        emit statusChanged();
        syncAudio();
    }
}

void GameController::togglePause() {
    if (status_ == RunStatus::Running) {
        pause();
    } else if (status_ == RunStatus::Paused) {
        start();
    }
}

void GameController::pause() {
    clearInput();
    if (status_ == RunStatus::Running) {
        status_ = RunStatus::Paused;
        timer_.stop();
        emit statusChanged();
        syncAudio();
    }
}

void GameController::restart() {
    if (active_) {
        simulation_.reset(profile_);
        clearInput();
        log(tr("Run restarted. GameManager kept the high score."));
        status_ = RunStatus::Ready;
        publish();
        emit frameChanged();
        start();
    }
}

bool GameController::handleKey(int key, bool pressed, bool autoRepeat) {
    if (!active_) {
        return false;
    }
    switch (key) {
    case Qt::Key_W: case Qt::Key_Up: if (status_ == RunStatus::Running) input_.throttle = pressed; break;
    case Qt::Key_S: case Qt::Key_Down: if (status_ == RunStatus::Running) input_.brake = pressed; break;
    case Qt::Key_A: case Qt::Key_Left: if (status_ == RunStatus::Running) input_.left = pressed; break;
    case Qt::Key_D: case Qt::Key_Right: if (status_ == RunStatus::Running) input_.right = pressed; break;
    case Qt::Key_Space: if (pressed && !autoRepeat) togglePause(); break;
    case Qt::Key_R: if (pressed && !autoRepeat) restart(); break;
    default: return false;
    }
    return true;
}

void GameController::tick() {
    if (configurator_.checkoutRevision() != sessionRevision_) {
        leave();
        return;
    }
    const bool collision = simulation_.step(frameClock_.restart() / 1000.0, input_);
    publish();
    if (collision) {
        log(tr("Collision detected · HealthObserver updated vehicle health to %1%").arg(health()));
    }
    if (simulation_.over()) {
        status_ = RunStatus::Finished;
        timer_.stop();
        clearInput();
        log(fuel() == 0 ? tr("Test drive ended · fuel depleted") : tr("Test drive ended · vehicle disabled"));
        emit statusChanged();
        syncAudio();
    }
    emit frameChanged();
}

void GameController::publish() {
    readings_ = simulation_.telemetry();
    const int previousHighScore = game_.highScore();
    if (game_.updateReadings(readings_.score, readings_.healthPercent)) {
        log(tr("Game::notify() · ScoreObserver %1 · HealthObserver %2%").arg(score()).arg(health()));
        if (game_.highScore() > previousHighScore) {
            log(tr("GameManager recorded a high score of %1.").arg(highScore()));
        }
    }
    emit telemetryChanged();
}

QString GameController::status() const {
    switch (status_) {
    case RunStatus::Ready: return QStringLiteral("ready");
    case RunStatus::Running: return QStringLiteral("running");
    case RunStatus::Paused: return QStringLiteral("paused");
    case RunStatus::Finished: return QStringLiteral("finished");
    }
    return {};
}

QVariantList GameController::traffic() const {
    QVariantList result;
    for (const auto& object : simulation_.traffic()) {
        result.append(QVariantMap{{"x", object.x}, {"y", object.y},
            {"paint", object.paint}, {"obstacle", object.obstacle}});
    }
    return result;
}

QString GameController::navigation() const {
    const RoadObject* closest = nullptr;
    for (const auto& target : simulation_.traffic()) {
        if (target.y < DriveSimulation::PlayerY
            && (!closest || target.y > closest->y)) {
            closest = &target;
        }
    }
    return closest ? tr("%1 in lane %2 · ~%3 m ahead")
        .arg(closest->obstacle ? tr("Roadworks") : tr("Traffic"))
        .arg(closest->lane + 1).arg(int((DriveSimulation::PlayerY - closest->y) * 120))
        : tr("Road ahead clear");
}

void GameController::log(const QString& message) {
    trace_.append(message);
    if (trace_.size() > 10) {
        trace_.removeFirst();
    }
    emit traceChanged();
}

void GameController::toggleAudio() {
    if (profile_.audio && !music_.isEmpty()) {
        audioEnabled_ = !audioEnabled_;
        emit audioChanged();
        syncAudio();
    }
}

void GameController::syncAudio() {
#ifdef Q_OS_WIN
    const bool shouldPlay = active_ && status_ == RunStatus::Running && audioEnabled_;
    if (shouldPlay != audioPlaying_) {
        if (shouldPlay) {
            audioPlaying_ = PlaySoundA(music_.constData(), nullptr, SND_MEMORY | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
        } else {
            PlaySoundA(nullptr, nullptr, 0);
            audioPlaying_ = false;
        }
    }
#endif
}
