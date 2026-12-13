#include "game/GameManager.hpp"

GameManager& GameManager::getInstance() {
    static GameManager manager;
    return manager;
}

void GameManager::recordScore(int score) {
    if (score > highScore_) {
        highScore_ = score;
    }
}
