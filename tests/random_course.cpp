#include "game/game.h"
#include "core/surface.h"
#include "visibility.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace phase;
void check(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
bool sameGaps(const Level& a, const Level& b) {
    for (unsigned i=0; i<a.gateCount; ++i)
        if (a.gates[i].angle != b.gates[i].angle) return false;
    return true;
}
int steer(const Game& game, double target) {
    const auto delta = angleDelta(game.angle(), target);
    return delta > 1 ? 1 : delta < -1 ? -1 : 0;
}
int main(int argc, char** argv) {
    check(argc == 2, "assets argument required");
    std::array<Mesh, levelCount> meshes{};
    for (unsigned level=0; level<levelCount; ++level) {
        std::ifstream input(std::filesystem::path(argv[1]) / levels[level].surface);
        const std::string source{std::istreambuf_iterator<char>(input), {}};
        const auto mesh = sampleSurface(source, 48, 48);
        check(mesh.has_value(), "random course geometry");
        meshes[level] = *mesh;
    }
    bool seen[levelCount][maxGates][72]{};
    for (std::uint32_t seed=1; seed<=64; ++seed) {
        Game game(seed), repeat(seed);
        for (unsigned level=0; level<levelCount; ++level) {
            check(sameGaps(game.level(), repeat.level()), "same seed/actions reproduce course");
            const auto before = game.level();
            const auto revision = game.patternRevision();
            double previous = 0;
            for (unsigned gate=0; gate<before.gateCount; ++gate) {
                const auto& g = before.gates[gate];
                const auto& base = levels[level].gates[gate];
                check(g.tick == base.tick && g.halfGap == base.halfGap, "randomization changed gap-size progression or placement");
                check(g.angle >= 0 && g.angle < 360 && std::fmod(g.angle,5) == 0, "random angle range/grid");
                seen[level][gate][static_cast<unsigned>(g.angle/5)] = true;
                const int interval = g.tick - (gate ? before.gates[gate-1].tick : 0);
                check(std::abs(angleDelta(previous,g.angle)) / 240 + .19 < interval / (120*validationSpeedForLevel(level)),
                      "random gaps cannot be reached at campaign test speed");
                if (seed <= 4 && !visibility::fair(meshes[level], before, g, previous, validationSpeedForLevel(level), .2)) {
                    std::cerr<<"Visibility level "<<level+1<<" seed "<<seed<<" gate "<<gate<<" from "<<previous<<" to "<<g.angle<<" speed "<<validationSpeedForLevel(level)<<'\n';
                    check(false,"random gap hidden too long at course speed");
                }
                previous = g.angle;
            }
            game.act(Action::Start);
            repeat.act(Action::Start);
            check(game.patternRevision() == revision && sameGaps(game.level(),before), "launch changed ready preview");
            game.act(Action::Pause); repeat.act(Action::Pause);
            game.act(Action::Help); repeat.act(Action::Help);
            game.act(Action::Help); repeat.act(Action::Help);
            game.act(Action::Start); repeat.act(Action::Start);
            game.suspend(); repeat.suspend();
            game.act(Action::Start); repeat.act(Action::Start);
            check(game.patternRevision() == revision && sameGaps(game.level(),before), "pause/help/focus rerolled gaps");
            // Deliberately hit the first ring, then verify the real retry path.
            const double opposite = wrapAngle(before.gates[0].angle + 180);
            while (game.state() == State::Running) {
                const int steering = steer(game,opposite);
                game.advance(8333334,steering,1);
                repeat.advance(8333334,steering,1);
            }
            check(game.failureReason() == FailureReason::Collision, "retry fixture missed impact");
            game.act(Action::Start); repeat.act(Action::Start);
            check(game.patternRevision() > revision && sameGaps(game.level(),before), "retry must keep session gaps");
            check(sameGaps(game.level(),repeat.level()), "deterministic retry stream");
            unsigned changed = 0;
            for (unsigned gate=0; gate<before.gateCount; ++gate) {
                if (game.level().gates[gate].angle != before.gates[gate].angle) ++changed;
                check(game.level().gates[gate].halfGap == before.gates[gate].halfGap, "retry changed opening widths");
            }
            check(changed == 0, "retry changed session gaps");
            game.selectLevel((level+1)%levelCount); repeat.selectLevel((level+1)%levelCount);
            game.selectLevel(level); repeat.selectLevel(level);
            check(sameGaps(game.level(),before),"navigation must preserve per-map session gaps");
            game.act(Action::NextLevel); repeat.act(Action::NextLevel);
        }
    }
    for (unsigned level=0; level<levelCount; ++level)
        for (unsigned gate=0; gate<levels[level].gateCount; ++gate) {
            unsigned variants = 0;
            for (bool value : seen[level][gate]) if (value) ++variants;
            check(variants >= 2, "a ring has a fixed opening across seeds");
        }
    // Follow 16 genuinely different campaigns; test gameplay rather than RNG
    // bytes, and ensure the new patterns still meet all calculated deadlines.
    int expectedScore=0;
    for (unsigned i=0;i<levelCount;++i) expectedScore+=static_cast<int>(levels[i].gateCount*100*validationSpeedForLevel(i))+500;
    for (std::uint32_t seed=100; seed<116; ++seed) {
        Game game(seed);
        game.act(Action::Start);
        for (unsigned level=0; level<levelCount; ++level) {
            for (int tick=0; tick<=game.timeLimitTicks() && game.state()==State::Running; ++tick) {
                const int steering = game.passed()<game.level().gateCount ? steer(game,game.level().gates[game.passed()].angle) : 0;
                const double targetSpeed=validationSpeedForLevel(level);
                game.advance(8333334,steering,game.speed()<targetSpeed ? 1 : game.speed()>targetSpeed ? -1 : 0);
            }
            check(game.state()==State::Complete && game.passed()==game.level().gateCount, "random campaign failed or exceeded deadline");
            if (level+1==levelCount) check(game.score()==expectedScore, "random campaign score changed");
            game.act(Action::Start);
        }
    }
    for (std::uint32_t seed=200;seed<204;++seed) {
        Game game(seed);
        game.act(Action::Start);
        for (unsigned level=0;level<levelCount;++level) {
            unsigned following=0;
            double noticed=-1;
            for (int tick=0;tick<=game.timeLimitTicks() && game.state()==State::Running;++tick) {
                if (game.passed()!=following) { following=game.passed(); noticed=-1; }
                int steering=0;
                if (following<game.level().gateCount) {
                    const auto& gate=game.level().gates[following];
                    const double cameraZ=game.ticks()*trackSpeed/ticksPerSecond;
                    const double gateZ=4+gate.tick*trackSpeed/ticksPerSecond;
                    if (noticed<0 && tick%4==0 && gateZ-cameraZ<=35.5 &&
                        visibility::visible(meshes[level],game.level().surfacePeriod,cameraZ,gateZ,gate.angle,.9,level) &&
                        (visibility::visible(meshes[level],game.level().surfacePeriod,cameraZ,gateZ,gate.angle-gate.halfGap,.86,level) ||
                         visibility::visible(meshes[level],game.level().surfacePeriod,cameraZ,gateZ,gate.angle+gate.halfGap,.86,level)))
                        noticed=game.elapsedSeconds();
                    if (noticed>=0 && game.elapsedSeconds()-noticed>=.2) steering=steer(game,gate.angle);
                }
                const double target=validationSpeedForLevel(level);
                game.advance(8333334,steering,game.speed()<target ? 1 : game.speed()>target ? -1 : 0);
            }
            if (game.state()!=State::Complete) {
                std::cerr<<"Visible pilot: level "<<level+1<<" seed "<<seed<<" gate "<<game.passed()
                         <<" reason "<<static_cast<int>(game.failureReason())<<'\n';
                check(false,"a player reacting to visible gaps cannot clear course");
            }
            game.act(Action::Start);
        }
    }

}
