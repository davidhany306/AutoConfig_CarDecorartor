#pragma once
#include "models/Configuration.hpp"

#include <random>
#include <vector>

struct DriveProfile {
    double topSpeed = 155;
    double acceleration = 32;
    double handling = .61;
    double fuelMultiplier = 1;
    bool gps = false;
    bool audio = false;
};

DriveProfile driveProfile(const Configuration& vehicle);

struct TelemetrySnapshot {
    int speedMph = 0;
    int fuelPercent = 100;
    int healthPercent = 100;
    int score = 0;
    int distanceMeters = 0;
};

struct DriveInput {
    bool throttle = false;
    bool brake = false;
    bool left = false;
    bool right = false;
};

struct RoadObject {
    int lane;
    double y;
    double x;
    int paint;
    bool obstacle;
    bool counted = false;
};

class DriveSimulation {
public:
    static constexpr double PlayerY = .81;
    static constexpr int Lanes = 4;
    explicit DriveSimulation(unsigned seed = 2026) : random_(seed) {}

    void reset(DriveProfile profile);
    bool step(double seconds, const DriveInput& input);
    TelemetrySnapshot telemetry() const;
    bool over() const { return health_ <= 0 || fuel_ <= 0; }
    double x() const { return x_; }
    double elapsed() const { return elapsed_; }
    double roadOffset() const { return roadOffset_; }
    double impact() const { return impact_; }
    const std::vector<RoadObject>& traffic() const { return traffic_; }

private:
    void spawn();
    DriveProfile profile_;
    std::mt19937 random_;
    std::vector<RoadObject> traffic_;
    double speed_ = 0;
    double fuel_ = 100;
    int health_ = 100;
    int passes_ = 0;
    double distance_ = 0;
    double elapsed_ = 0;
    double x_ = .375;
    double roadOffset_ = 0;
    double nextTraffic_ = .9;
    double impact_ = 0;
};
