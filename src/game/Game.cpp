#include "game/Game.hpp"
#include "game/GameManager.hpp"

#include <algorithm>

void Game::attach(Observer& observer) {
    if (std::find(observers_.begin(), observers_.end(), &observer) == observers_.end()) {
        observers_.push_back(&observer);
        observer.update(score_, health_);
    }
}

void Game::detach(Observer& observer) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), &observer), observers_.end());
}

bool Game::updateReadings(int score, int health) {
    if (score == score_ && health == health_) {
        return false;
    }
    if (score != score_) {
        GameManager::getInstance().recordScore(score);
    }
    score_ = score;
    health_ = health;
    notify();
    return true;
}

void Game::notify() {
    for (Observer* observer : observers_) {
        observer->update(score_, health_);
    }
}

int Game::highScore() const {
    return GameManager::getInstance().highScore();
}
