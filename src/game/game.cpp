#include "game/game.h"
#include "core/track.h"

#include <algorithm>
#include <cmath>

namespace phase {

namespace {

constexpr std::array<Gate, maxGates> originalCourse{{
    {480, 15, 40}, {780, 82, 39}, {1080, 145, 38}, {1380, 210, 37},
    {1650, 272, 36}, {1920, 336, 35}, {2190, 42, 34},
    {2460, 354, 34}, {2730, 295, 33}, {3000, 235, 32}, {3270, 170, 31},
    {3510, 104, 30}, {3750, 40, 30}, {3990, 334, 29},
    {4230, 77, 29}, {4470, 155, 28}, {4710, 232, 28}, {4920, 309, 27},
    {5130, 28, 27}, {5340, 108, 26}, {5520, 191, 26}, {5700, 267, 25},
    {5880, 342, 25}, {6060, 264, 25}, {6240, 176, 24}, {6420, 86, 24},
    {6600, 357, 23}, {6780, 260, 23}, {6960, 164, 22}
}};

template<std::size_t N>
constexpr Level makeLevel(const char* name, const char* surface, int seconds, float period,
                          int first, int interval, double wide, double narrow,
                          const std::array<int, N>& angles) {
    static_assert(N <= 29);
    Level level{name, surface, seconds * ticksPerSecond, period, N, {}};
    for (unsigned i = 0; i < N; ++i)
        level.gates[i] = {first + static_cast<int>(i) * interval, static_cast<double>(angles[i]),
                         wide + (narrow - wide) * i / (N - 1)};
    return level;
}

constexpr Level makeExpandedLevel(const char* name, const char* surface, int seconds, float period,
                                  int first, int interval, double wide, double narrow) {
    Level level{name, surface, seconds * ticksPerSecond, period, 29, {}};
    for (unsigned i = 0; i < level.gateCount; ++i)
        level.gates[i] = {first + static_cast<int>(i) * interval, 0, wide + (narrow-wide) * i / 28};
    return level;
}


}

const std::array<Level, levelCount> authoredLevels{{
    {"CYLINDER", "TUNNEL.TXT", 60 * ticksPerSecond, 48, originalCourse.size(), originalCourse},
    makeLevel("ELLIPSE", "ELLIPSE.TXT", 45, 54, 420, 230, 36, 24,
              std::array{25, 106, 192, 278, 350, 260, 172, 82, 355, 88, 178,
                         267, 349, 255, 158, 66, 330, 229, 135, 40, 305}),
    makeLevel("TWISTED SQUARE", "SQUARE.TXT", 50, 64, 420, 235, 34, 22,
              std::array{340, 250, 159, 57, 310, 202, 103, 1, 260, 151, 41,
                         285, 22, 126, 236, 344, 98, 210, 324, 76, 195, 309, 64}),
    makeLevel("IRIS ROSETTE", "IRIS.TXT", 55, 60, 420, 235, 32, 21,
              std::array{28, 121, 218, 321, 76, 199, 313, 72, 196, 320, 90, 215,
                         348, 224, 96, 330, 211, 82, 309, 187, 56, 283, 154, 19, 248, 112}),
    makeLevel("HELICAL CORE", "HELIX.TXT", 60, 56, 420, 233, 30, 20,
              std::array{333, 218, 93, 330, 195, 65, 297, 161, 17, 242, 101, 320,
                         183, 41, 254, 113, 326, 176, 27, 235, 86, 294, 143, 351,
                         139, 280, 71, 220, 14}),
    makeLevel("SERPENT GALLERY", "SERPENT.TXT", 55, 52, 420, 230, 32, 23,
              std::array{20, 110, 140, 220, 55, 175, 290, 35, 165, 225, 60,
                         285, 135, 45, 290, 170, 50, 290, 170, 50, 0, 155,
                         55, 270, 215, 135}),
    makeLevel("CRYSTAL FOLDS", "CRYSTAL.TXT", 60, 96, 420, 233, 31, 22,
              std::array{330, 210, 90, 225, 200, 80, 40, 185, 60, 30, 155,
                         45, 145, 110, 15, 105, 50, 340, 70, 340, 150, 40,
                         250, 105, 300, 210, 90, 225, 325}),
    makeLevel("KNOT LABYRINTH", "KNOT.TXT", 65, 120, 480, 250, 30, 21,
              std::array{10, 150, 210, 10, 180, 315, 45, 230, 75, 140, 70,
                         220, 155, 75, 205, 50, 295, 25, 260, 135, 55, 165,
                         65, 240, 350, 205, 70, 140, 30}),
    makeExpandedLevel("TRIANGULAR PRISM", "TRIANGLE.TXT", 62, 84, 480, 242, 29.0, 20.0),
    makeExpandedLevel("PENTAGON VAULT", "PENTAGON.TXT", 63, 90, 486, 246, 28.67, 19.74),
    makeExpandedLevel("SUPERELLIPSE", "LAME.TXT", 65, 94, 492, 254, 28.33, 19.48),
    makeExpandedLevel("HEXAGON MAZE", "HEXAGON.TXT", 66, 98, 498, 258, 28.0, 19.21),
    makeExpandedLevel("DIAMOND TWIST", "DIAMOND.TXT", 67, 104, 504, 262, 27.67, 18.95),
    makeExpandedLevel("CASSINI OVAL", "CASSINI.TXT", 69, 108, 510, 271, 27.33, 18.69),
    makeExpandedLevel("SQUIRCLE", "SQUIRCLE.TXT", 70, 112, 516, 275, 27.0, 18.43),
    makeExpandedLevel("TREFOIL FLOWER", "TREFOIL.TXT", 71, 116, 522, 279, 26.67, 18.17),
    makeExpandedLevel("OCTAGON SPIRAL", "OCTAGON.TXT", 73, 120, 528, 287, 26.33, 17.9),
    makeExpandedLevel("ASTROID VAULT", "ASTROID.TXT", 74, 126, 534, 291, 26.0, 17.64),
    makeExpandedLevel("PENTAFOLIUM", "PETAL5.TXT", 75, 130, 540, 295, 25.67, 17.38),
    makeExpandedLevel("SIXFOLD ROSE", "ROSE6.TXT", 77, 134, 546, 304, 25.33, 17.12),
    makeExpandedLevel("LISSAJOUS TUBE", "LISSA.TXT", 78, 140, 552, 308, 25.0, 16.86),
    makeExpandedLevel("GEAR GALLERY", "GEAR.TXT", 79, 144, 558, 312, 24.67, 16.6),
    makeExpandedLevel("HELICAL FLUTES", "FLUTED.TXT", 81, 148, 564, 320, 24.33, 16.33),
    makeExpandedLevel("DODECAGON", "POLY12.TXT", 82, 152, 570, 324, 24.0, 16.07),
    makeExpandedLevel("SEVEN POINT STAR", "STAR7.TXT", 83, 158, 576, 328, 23.67, 15.81),
    makeExpandedLevel("ACCORDION", "BELLOWS.TXT", 85, 162, 582, 337, 23.33, 15.55),
    makeExpandedLevel("EIGHTFOLD ROSE", "ROSE8.TXT", 86, 166, 588, 341, 23.0, 15.29),
    makeExpandedLevel("FOURIER CROWN", "FOURIER.TXT", 87, 172, 594, 345, 22.67, 15.02),
    makeExpandedLevel("SUPERFORMULA", "SUPER.TXT", 89, 176, 600, 353, 22.33, 14.76),
    makeExpandedLevel("HARMONIC KNOT", "FINAL.TXT", 90, 180, 606, 357, 22.0, 14.5)
}};

const std::array<Level,levelCount> levels=[] {
    auto result=authoredLevels;
    for (unsigned index=0;index<levelCount;++index) {
        auto& level=result[index];
        level.duration=courseTicks(index);
        level.gateCount=30+2*index;
        for (unsigned gate=0;gate<level.gateCount;++gate) {
            const double progress=static_cast<double>(gate)/(level.gateCount-1);
            level.gates[gate]={static_cast<int>(std::floor((3+(courseSeconds(index)-4)*progress)*ticksPerSecond+.5)),
                               0,40-.3*index-6*progress};
        }
    }
    return result;
}();

double wrapAngle(double angle) {
    angle = std::fmod(angle, 360.0);
    return angle < 0 ? angle + 360.0 : angle;
}

double angleDelta(double from, double to) {
    return wrapAngle(to - from + 180.0) - 180.0;
}

bool clearsGate(double start, double end, double crossing, const Gate& gate) {
    const double atGate = start + angleDelta(start, end) * crossing;
    return std::abs(angleDelta(gate.angle, atGate)) <= gate.halfGap - shipHalfWidth + 1e-9;
}

double requiredSpeedForLevel(unsigned index) {
    const auto ratio = speedRatio(index);
    return static_cast<double>(ratio.numerator) / ratio.denominator;
}

double validationSpeedForLevel(unsigned index) {
    return std::min(4.0, std::ceil((requiredSpeedForLevel(index) + .15) * 4 - 1e-9) / 4);
}

double Game::requiredAverageSpeed() const { return requiredSpeedForLevel(level_); }

int Game::timeLimitTicks() const {
    const auto ratio = speedRatio(level_);
    return (level().duration * ratio.denominator + ratio.numerator - 1) / ratio.numerator;
}

void Game::act(Action action) {
    if (action==Action::Pause || action==Action::Help) mouseTurn_=0;
    if (action == Action::PreviousLevel || action == Action::NextLevel) {
        const unsigned offset = action == Action::NextLevel ? 1 : levelCount - 1;
        level_ = (level_ + offset) % levelCount;
        bankedScore_ = 0;
        resetAttempt(State::Ready);
        return;
    }
    if (action == Action::Help) {
        help_ = !help_;
        return;
    }
    if (help_) {
        if (action == Action::Pause) help_ = false;
        return;
    }
    if (action == Action::Pause || state_ == State::Paused) {
        if (state_ == State::Running) state_ = State::Paused;
        else if (state_ == State::Paused) state_ = State::Running;
        return;
    }
    if (state_ == State::Complete) {
        if (campaignComplete()) {
            level_ = 0;
            bankedScore_ = 0;
        } else {
            bankedScore_ += levelScore();
            ++level_;
        }
    }
    if (state_ != State::Running) resetAttempt(State::Running);
}

void Game::resetAttempt(State next) {
    // Launch keeps the ready preview; regenerating a map reproduces its
    // session layout. Pause/resume never calls this path.
    if (next == State::Ready || state_ != State::Ready) generateCourse();
    state_ = next;
    help_ = false;
    tick_ = 0;
    elapsedTicks_ = 0;
    failureReason_ = FailureReason::None;
    angle_ = 0;
    mouseTurn_ = 0;
    passed_ = 0;
    ringScore_ = 0;
    impactMiss_ = 0;
    speedQuarters_ = 4;
    throttleDirection_ = 0;
    throttleRepeat_ = 0;
    remainder_ = 0;
}

void Game::suspend() {
    mouseTurn_=0;
    if (state_ == State::Running) state_ = State::Paused;
}

void Game::selectLevel(unsigned level) {
    level_=std::min(level,levelCount-1);
    bankedScore_=0;
    resetAttempt(State::Ready);
}

void Game::mouseMotion(double degrees) {
    if (state_==State::Running && !help_ && std::isfinite(degrees))
        mouseTurn_=std::clamp(mouseTurn_+degrees,-90.0,90.0);
}

void Game::wheelSpeed(int notches) {
    if (state_==State::Running && !help_)
        speedQuarters_=std::clamp(speedQuarters_+std::clamp(notches,-16,16),1,16);
}

void Game::advance(std::uint64_t elapsedNs, int steering, int throttle) {
    if (state_ != State::Running || help_) return;

    constexpr std::uint64_t nsPerSecond = 1000000000;
    remainder_ += std::min(elapsedNs, nsPerSecond / 4) * ticksPerSecond;
    while (remainder_ >= nsPerSecond && state_ == State::Running) {
        remainder_ -= nsPerSecond;
        step(steering, throttle);
    }
}

void Game::step(int steering, int throttle) {
    throttle = std::clamp(throttle, -1, 1);
    if (!throttle || throttle != throttleDirection_) throttleRepeat_ = 0;
    throttleDirection_ = throttle;
    if (throttle) {
        // Change once on press, then every 125 ms while held. This is driven by
        // simulation time, independent of OS key repeat or rendering frequency.
        if (throttleRepeat_ == 0) speedQuarters_ = std::clamp(speedQuarters_ + throttle, 1, 16);
        throttleRepeat_ = (throttleRepeat_ + 1) % (ticksPerSecond / 8);
    }
    const double turn = steering ? std::clamp(steering, -1, 1) * degreesPerTick :
                                  std::clamp(mouseTurn_,-degreesPerTick,degreesPerTick);
    if (steering) mouseTurn_=0;
    const double untilFinish = (level().duration - tick_) / speed();
    const double untilDeadline = timeLimitTicks() - elapsedTicks_;
    const double fraction = std::min({1.0, untilFinish, untilDeadline});
    const bool finishing = untilFinish <= fraction;
    const double nextTick = finishing ? level().duration : tick_ + speed() * fraction;
    while (passed_ < level().gateCount && level().gates[passed_].tick <= nextTick) {
        const auto& gate = level().gates[passed_];
        const double crossing = (gate.tick - tick_) / speed();
        const double atGate = wrapAngle(angle_ + turn * crossing);
        if (!clearsGate(atGate, atGate, 1, gate)) {
            if (!steering) mouseTurn_-=turn*crossing;
            angle_ = atGate;
            tick_ = gate.tick;
            elapsedTicks_ += crossing;
            impactMiss_ = std::abs(angleDelta(gate.angle,atGate)) - (gate.halfGap-shipHalfWidth);
            failureReason_ = FailureReason::Collision;
            state_ = State::Failed;
            return;
        }
        ringScore_ += pointsPerRing * speedQuarters_ / 4;
        ++passed_;
    }
    angle_ = wrapAngle(angle_ + turn * fraction);
    if (!steering) mouseTurn_-=turn*fraction;
    tick_ = nextTick;
    elapsedTicks_ += fraction;
    // Reaching the finish exactly at the deadline succeeds. A collision at the
    // same instant was already resolved above and still fails the attempt.
    if (finishing) state_ = State::Complete;
    else if (untilDeadline <= fraction) {
        elapsedTicks_ = timeLimitTicks();
        failureReason_ = FailureReason::TimeLimit;
        state_ = State::Failed;
    }
}

}
