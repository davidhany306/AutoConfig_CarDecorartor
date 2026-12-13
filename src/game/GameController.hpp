#pragma once
#include "game/DriveSimulation.hpp"
#include "game/Game.hpp"

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class ConfiguratorController;

class GameController final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap vehicle READ vehicle NOTIFY vehicleChanged)
    Q_PROPERTY(QVariantList traffic READ traffic NOTIFY frameChanged)
    Q_PROPERTY(double playerX READ playerX NOTIFY frameChanged)
    Q_PROPERTY(double roadOffset READ roadOffset NOTIFY frameChanged)
    Q_PROPERTY(double impact READ impact NOTIFY frameChanged)
    Q_PROPERTY(int elapsed READ elapsed NOTIFY frameChanged)
    Q_PROPERTY(int speed READ speed NOTIFY telemetryChanged)
    Q_PROPERTY(int fuel READ fuel NOTIFY telemetryChanged)
    Q_PROPERTY(int health READ health NOTIFY telemetryChanged)
    Q_PROPERTY(int score READ score NOTIFY telemetryChanged)
    Q_PROPERTY(int highScore READ highScore NOTIFY telemetryChanged)
    Q_PROPERTY(int distance READ distance NOTIFY telemetryChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString navigation READ navigation NOTIFY frameChanged)
    Q_PROPERTY(QStringList trace READ trace NOTIFY traceChanged)
    Q_PROPERTY(bool audioEnabled READ audioEnabled NOTIFY audioChanged)

public:
    explicit GameController(const ConfiguratorController& configurator, QObject* parent = nullptr);
    ~GameController() override;

    QVariantMap vehicle() const { return vehicle_; }
    QVariantList traffic() const;
    double playerX() const { return simulation_.x(); }
    double roadOffset() const { return simulation_.roadOffset(); }
    double impact() const { return simulation_.impact(); }
    int elapsed() const { return int(simulation_.elapsed()); }
    int speed() const { return readings_.speedMph; }
    int fuel() const { return readings_.fuelPercent; }
    int health() const { return health_.health(); }
    int score() const { return score_.score(); }
    int highScore() const { return game_.highScore(); }
    int distance() const { return readings_.distanceMeters; }
    QString status() const;
    QString navigation() const;
    QStringList trace() const { return trace_; }
    bool audioEnabled() const { return audioEnabled_; }

    Q_INVOKABLE bool enter();
    Q_INVOKABLE void leave();
    Q_INVOKABLE void start();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void restart();
    Q_INVOKABLE bool handleKey(int key, bool pressed, bool autoRepeat);
    Q_INVOKABLE void toggleAudio();
    Q_INVOKABLE void clearInput() { input_ = {}; }

signals:
    void frameChanged();
    void telemetryChanged();
    void statusChanged();
    void vehicleChanged();
    void traceChanged();
    void audioChanged();

private:
    enum class RunStatus { Ready, Running, Paused, Finished };
    void tick();
    void publish();
    void log(const QString& message);
    void syncAudio();

    const ConfiguratorController& configurator_;
    ScoreObserver score_;
    HealthObserver health_;
    Game game_;
    TelemetrySnapshot readings_;
    DriveSimulation simulation_;
    DriveProfile profile_;
    DriveInput input_;
    RunStatus status_ = RunStatus::Ready;
    bool active_ = false;
    unsigned sessionRevision_ = 0;
    QVariantMap vehicle_;
    QStringList trace_;
    QTimer timer_;
    QElapsedTimer frameClock_;
    bool audioEnabled_ = false;
    bool audioPlaying_ = false;
    QByteArray music_;
};
