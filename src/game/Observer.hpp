#pragma once

class Observer {
public:
    virtual ~Observer() = default;
    virtual void update(int score, int health) = 0;
};

class ScoreObserver final : public Observer {
public:
    void update(int score, int) override { score_ = score; }
    int score() const { return score_; }

private:
    int score_ = 0;
};

class HealthObserver final : public Observer {
public:
    void update(int, int health) override { health_ = health; }
    int health() const { return health_; }

private:
    int health_ = 100;
};
