#pragma once

#include <array>
#include <cstdint>
#include "game/pacing.h"

namespace phase {

inline constexpr int ticksPerSecond = simulationTicksPerSecond;
inline constexpr double degreesPerTick = 2.0;
inline constexpr double shipHalfWidth = 7.0;
inline constexpr double trackSpeed = 8.0;
inline constexpr int pointsPerRing = 100;
inline constexpr int completionBonus = 500;
inline constexpr unsigned maxGates = 96;

struct Gate {
    int tick;
    double angle;
    double halfGap;
};

struct Level {
    const char* name;
    const char* surface;
    int duration;
    float surfacePeriod;
    unsigned gateCount;
    std::array<Gate, maxGates> gates;
};

inline constexpr unsigned levelCount = 30;
extern const std::array<Level, levelCount> levels;
double requiredSpeedForLevel(unsigned index);
double validationSpeedForLevel(unsigned index);


enum class State { Ready, Running, Paused, Failed, Complete };
enum class FailureReason { None, Collision, TimeLimit };
enum class Action { Start, Pause, Help, PreviousLevel, NextLevel };

double wrapAngle(double angle);
double angleDelta(double from, double to);
bool clearsGate(double start, double end, double crossing, const Gate& gate);

class Game {
public:
    explicit Game(std::uint32_t seed = 8);
    std::uint64_t patternRevision() const { return patternRevision_; }
    void act(Action action);
    void suspend();
    void advance(std::uint64_t elapsedNs, int steering, int throttle = 0);
    void selectLevel(unsigned level);
    void mouseMotion(double degrees);
    void wheelSpeed(int notches);
    void clearMouseMotion() { mouseTurn_=0; }

    State state() const { return state_; }
    bool help() const { return help_; }
    double ticks() const { return tick_; }
    double speed() const { return speedQuarters_ * .25; }
    double progress() const { return tick_ / level().duration; }
    double requiredAverageSpeed() const;
    int timeLimitTicks() const;
    double timeLimitSeconds() const { return static_cast<double>(timeLimitTicks()) / ticksPerSecond; }
    double elapsedSeconds() const { return elapsedTicks_ / ticksPerSecond; }
    double remainingSeconds() const { return (timeLimitTicks() - elapsedTicks_) / ticksPerSecond; }
    // Fraction of the total budget gained/lost against the required pace.
    double scheduleBalance() const { return progress() - elapsedTicks_ / timeLimitTicks(); }
    bool timedOut() const { return failureReason_ == FailureReason::TimeLimit; }
    FailureReason failureReason() const { return failureReason_; }
    double impactMiss() const { return impactMiss_; }
    double angle() const { return angle_; }
    unsigned passed() const { return passed_; }
    unsigned levelIndex() const { return level_; }
    const Level& level() const { return course_; }
    bool campaignComplete() const { return state_ == State::Complete && level_ + 1 == levelCount; }
    int levelScore() const { return ringScore_ + (state_ == State::Complete ? completionBonus : 0); }
    int score() const { return bankedScore_ + levelScore(); }

private:
    void generateCourse();
    std::uint32_t randomBelow(std::uint32_t count);
    void step(int steering, int throttle);
    void resetAttempt(State next);

    Level course_{};
    std::uint32_t randomState_;
    std::uint64_t patternRevision_ = 0;
    State state_ = State::Ready;
    bool help_ = false;
    // Exact quarter-tick positions support 0.25x without losing distance.
    double tick_ = 0;
    double elapsedTicks_ = 0;
    FailureReason failureReason_ = FailureReason::None;
    int speedQuarters_ = 4;
    int throttleDirection_ = 0;
    int throttleRepeat_ = 0;
    double angle_ = 0;
    double mouseTurn_ = 0;
    unsigned passed_ = 0;
    unsigned level_ = 0;
    int bankedScore_ = 0;
    int ringScore_ = 0;
    std::uint32_t sessionSeed_ = 8;
    double impactMiss_ = 0;
    std::uint64_t remainder_ = 0;
};

}
