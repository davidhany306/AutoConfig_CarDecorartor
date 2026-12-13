#pragma once

#include "game/Observer.hpp"
#include <vector>

// The previous driving simulation supplies readings. Game publishes score and health.
class Game final {
public:
    // Subscribers must detach before destruction. update() only reads the notification.
    void attach(Observer& observer);
    void detach(Observer& observer);
    bool updateReadings(int score, int health);
    int highScore() const;

private:
    void notify();
    std::vector<Observer*> observers_;
    int score_ = 0;
    int health_ = 100;
};
