#include "game/game.h"
#include "game/gap_options.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace phase {
namespace {

int turnLimit(unsigned level, unsigned gate, int candidate) {
    const int visible = gapTurnLimits[level][gate][candidate];
    if (visible == 255) return -1;
    const auto& course = levels[level];
    const int interval = course.gates[gate].tick - (gate ? course.gates[gate-1].tick : 0);
    // Reserve 0.2 seconds for reaction at this course's validation speed.
    const int reachable = static_cast<int>(std::floor(interval * 2.0 / validationSpeedForLevel(level) - 48));
    return std::min(visible, reachable);
}

bool reachable(unsigned level, unsigned gate, double from, int candidate) {
    return std::abs(angleDelta(from, candidate * 5.0)) <= turnLimit(level, gate, candidate);
}

}

Game::Game(std::uint32_t seed) : randomState_(seed ? seed : 0x6d2b79f5u) {
    generateCourse();
}

std::uint32_t Game::randomBelow(std::uint32_t count) {
    const std::uint32_t threshold = (0u - count) % count;
    std::uint32_t value;
    do {
        value = randomState_;
        value ^= value << 13;
        value ^= value >> 17;
        value ^= value << 5;
        randomState_ = value;
    } while (value < threshold);
    return value % count;
}

void Game::generateCourse() {
    const Level previous = course_;
    const bool retry = generatedLevel_ == level_;
    course_ = levels[level_];
    ++patternRevision_;
    generatedLevel_ = level_;

    // Look ahead through the entire course. A locally valid random choice
    // must also admit a valid continuation through all remaining rings.
    std::array<std::array<bool, gapAngleCount>, maxGates> viable{};
    for (int gate = static_cast<int>(course_.gateCount) - 1; gate >= 0; --gate) {
        for (int candidate = 0; candidate < gapAngleCount; ++candidate) {
            if (turnLimit(level_, gate, candidate) < 0) continue;
            if (gate + 1 == static_cast<int>(course_.gateCount)) {
                viable[gate][candidate] = true;
                continue;
            }
            for (int next = 0; next < gapAngleCount; ++next) {
                if (viable[gate+1][next] && reachable(level_, gate+1, candidate * 5.0, next)) {
                    viable[gate][candidate] = true;
                    break;
                }
            }
        }
    }
    double from = 0;
    for (unsigned gate = 0; gate < course_.gateCount; ++gate) {
        std::array<int, gapAngleCount> choices{};
        unsigned count = 0;
        for (int candidate = 0; candidate < gapAngleCount; ++candidate)
            if (viable[gate][candidate] && reachable(level_, gate, from, candidate)) choices[count++] = candidate;
        // The bundled tables are checked for a complete path on every course.
        // Retain the authored course if future edited assets invalidate them.
        assert(count && "No viable random course; regenerate gap options");
        if (!count) { course_ = levels[level_]; return; }
        if (retry && count > 1) {
            for (unsigned i = 0; i < count; ++i) {
                if (choices[i] * 5.0 == previous.gates[gate].angle) {
                    choices[i] = choices[--count];
                    break;
                }
            }
        }
        from = choices[randomBelow(count)] * 5.0;
        course_.gates[gate].angle = from;
    }
}

}
