#include "game/DriveSimulation.hpp"
#include "game/Game.hpp"
#include "game/GameManager.hpp"

#include <iostream>
#include <stdexcept>
#include <type_traits>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

void testObservers() {
    Game game;
    ScoreObserver score;
    HealthObserver health;
    game.attach(score);
    game.attach(health);
    require(score.score() == 0 && health.health() == 100, "initial readings");
    require(game.updateReadings(250, 72) && score.score() == 250 && health.health() == 72,
        "both observers receive the simulation readings");
    require(!game.updateReadings(250, 72), "unchanged score and health do not broadcast");
    game.detach(score);
    require(game.updateReadings(400, 44) && score.score() == 250 && health.health() == 44,
        "detached observer stops updating");
    game.updateReadings(0, 100);
    require(game.highScore() == 400 && health.health() == 100, "reset retains the best score");
}

void testHighScore() {
    static_assert(!std::is_copy_constructible_v<GameManager> && !std::is_copy_assignable_v<GameManager>);
    require(&GameManager::getInstance() == &GameManager::getInstance(), "singleton identity");
    Game anotherRun;
    require(anotherRun.highScore() == 400, "the high score is shared by runs");
    GameManager::getInstance().recordScore(20);
    require(anotherRun.highScore() == 400, "a smaller score never lowers the high score");
}

void testDrive() {
    Configuration corvette(*findModel("corvette"));
    Configuration mustang(*findModel("mustang"));
    Configuration m4(*findModel("m4"));
    const auto stock = driveProfile(corvette);
    require(stock.topSpeed == 194 && driveProfile(mustang).topSpeed == 155
        && driveProfile(m4).acceleration != driveProfile(mustang).acceleration
        && driveProfile(m4).handling != driveProfile(mustang).handling, "three distinct model profiles");
    for (const char* index : {"performance", "wheels", "carbon", "gps", "audio", "leather"}) {
        corvette.setFeature(index, true);
    }
    const auto upgraded = driveProfile(corvette);
    require(upgraded.acceleration > stock.acceleration && upgraded.handling > stock.handling
        && upgraded.fuelMultiplier < stock.fuelMultiplier && upgraded.gps && upgraded.audio, "upgrade effects");

    DriveSimulation simulation(7);
    simulation.reset(upgraded);
    for (int i = 0; i < 125; ++i) {
        simulation.step(.02, {true, false, false, true});
    }
    const auto accelerated = simulation.telemetry();
    require(accelerated.speedMph > 25 && accelerated.distanceMeters > 0 && accelerated.fuelPercent < 100
        && simulation.x() > .7, "acceleration, distance, fuel and steering");
    simulation.step(.05, {false, true, true, false});
    require(simulation.telemetry().speedMph < accelerated.speedMph, "brake reduces speed");

    // Stay in lane two until traffic strikes; the seeded simulation is repeatable.
    simulation.reset(upgraded);
    bool hit = false;
    for (int i = 0; i < 11000 && !simulation.over(); ++i) {
        hit = simulation.step(.02, {true, false, false, false}) || hit;
    }
    require(hit && simulation.telemetry().healthPercent == 0 && simulation.over(), "collisions drain health and end a run");
    simulation.reset(upgraded);
    const auto reset = simulation.telemetry();
    require(reset.speedMph == 0 && reset.fuelPercent == 100 && reset.healthPercent == 100
        && reset.score == 0 && reset.distanceMeters == 0 && simulation.traffic().empty()
        && corvette.hasFeature("wheels"), "restart clears run and keeps configuration");

    // Increase consumption in this test so fuel runs out before traffic arrives.
    auto fuelTestProfile = upgraded;
    fuelTestProfile.fuelMultiplier = 400;
    simulation.reset(fuelTestProfile);
    for (int i = 0; i < 40 && !simulation.over(); ++i) simulation.step(.05, {true, false, false, false});
    require(simulation.over() && simulation.telemetry().fuelPercent == 0 && simulation.telemetry().healthPercent == 100,
        "fuel depletion independently ends a run");
}
}

int main() {
    try {
        testObservers();
        testHighScore();
        testDrive();
        std::cout << "Observer, singleton, and test drive tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
