#include "game/DriveSimulation.hpp"

#include <algorithm>
#include <cmath>

DriveProfile driveProfile(const Configuration& vehicle) {
    const auto& model = vehicle.model();
    DriveProfile result;
    result.topSpeed = model.topSpeedMph;
    result.acceleration = model.horsepower * .068;
    result.handling = vehicle.data().model == "m4" ? .66 : .61;
    if (vehicle.hasFeature("performance")) {
        result.acceleration *= 1.22;
    }
    if (vehicle.hasFeature("wheels")) {
        result.handling *= 1.26;
    }
    if (vehicle.hasFeature("carbon")) {
        result.acceleration *= 1.05;
        result.fuelMultiplier = .82;
    }
    result.gps = vehicle.hasFeature("gps");
    result.audio = vehicle.hasFeature("audio");
    return result;
}

void DriveSimulation::reset(DriveProfile profile) {
    profile_ = profile;
    traffic_.clear();
    speed_ = elapsed_ = distance_ = roadOffset_ = impact_ = 0;
    health_ = 100;
    fuel_ = 100;
    passes_ = 0;
    x_ = .375;
    nextTraffic_ = .9;
}

bool DriveSimulation::step(double seconds, const DriveInput& input) {
    if (over() || seconds <= 0) {
        return false;
    }
    const double dt = std::min(seconds, .05);
    elapsed_ += dt;
    const double throttle = input.throttle && !input.brake ? 1 : 0;
    const double load = speed_ / profile_.topSpeed;
    speed_ = std::clamp(speed_ + dt * (throttle * profile_.acceleration * (1 - .7 * load)
        - (input.brake ? 72 : (throttle ? 0 : 9 + speed_ * .035))), 0.0, profile_.topSpeed);
    const int steer = int(input.right) - int(input.left);
    x_ = std::clamp(x_ + steer * profile_.handling * dt * (.69 + .31 * load), .06, .94);
    distance_ += speed_ * .44704 * dt;
    fuel_ = std::max(0.0, fuel_ - dt * profile_.fuelMultiplier * (.17 + .72 * load + .3 * throttle));
    roadOffset_ = std::fmod(roadOffset_ + dt * speed_ * 2.55, 64.0);
    impact_ = std::max(0.0, impact_ - dt);
    nextTraffic_ -= dt;
    if (nextTraffic_ <= 0) {
        spawn();
        nextTraffic_ = std::max(.49, 1.44 - elapsed_ * .010) + (random_() % 30) * .01;
    }

    bool collision = false;
    for (auto& target : traffic_) {
        const double oldY = target.y;
        target.y += dt * (target.obstacle ? .18 + .54 * load
            : .13 + .40 * load + std::min(.14, elapsed_ * .002));
        if (impact_ == 0 && std::abs(target.y - PlayerY) < .09 && std::abs(x_ - target.x) < .105) {
            health_ = std::max(0, health_ - (target.obstacle ? 17 : 28));
            speed_ *= .55;
            impact_ = .95;
            target.counted = true;
            collision = true;
        }
        if (!target.counted && oldY <= PlayerY + .09 && target.y > PlayerY + .09) {
            if (speed_ > 35) {
                ++passes_;
            }
            target.counted = true;
        }
    }
    traffic_.erase(std::remove_if(traffic_.begin(), traffic_.end(),
        [](const RoadObject& target) { return target.y > 1.15; }), traffic_.end());
    return collision;
}

void DriveSimulation::spawn() {
    const int first = int(random_() % Lanes);
    for (int i = 0; i < Lanes; ++i) {
        const int lane = (first + i) % Lanes;
        if (std::none_of(traffic_.begin(), traffic_.end(), [lane](const auto& target) {
                return target.lane == lane && target.y < .22;
            })) {
            const double laneCenter = (lane + .5) / Lanes;
            const double offset = (int(random_() % 91) - 45) / 1000.0;
            traffic_.push_back({lane, -.12, laneCenter + offset, int(random_() % 5), random_() % 7 == 0});
            return;
        }
    }
}

TelemetrySnapshot DriveSimulation::telemetry() const {
    return {int(std::round(speed_)), int(std::ceil(fuel_)), health_,
            int(distance_ * .1) + passes_ * 30, int(distance_)};
}
