#pragma once

class GameManager final {
public:
    static GameManager& getInstance();
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    int highScore() const { return highScore_; }
    void recordScore(int score);

private:
    GameManager() = default;
    int highScore_ = 0;
};
