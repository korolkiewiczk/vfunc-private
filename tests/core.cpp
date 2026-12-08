#include "core/surface.h"
#include "core/track.h"
#include "game/game.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace phase;
int pilot(const Game& game);

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

void checkSpeed() {
    Game slow;
    check(slow.speed() == 1 && slow.progress() == 0 && slow.remainingSeconds() == 100, "default speed/time limit");
    slow.advance(100000000, 0, 1);
    check(slow.speed() == 1 && slow.ticks() == 0, "ready ignores throttle");
    slow.act(Action::Start);
    slow.advance(8333334, 0, -1);
    check(slow.speed() == .75 && slow.ticks() == .75, "first slow press/fractional distance");
    slow.advance(8333334, 0, -1);
    check(slow.speed() == .75 && slow.ticks() == 1.5, "held input does not repeat every frame");
    slow.advance(8333334, 0, 0);
    slow.advance(8333334, 0, -1);
    slow.advance(8333334, 0, 0);
    slow.advance(8333334, 0, -1);
    check(slow.speed() == .25 && slow.ticks() == 3.5, "quarter speed and repeat on new press");
    for (int i = 0; i < 10; ++i) slow.advance(250000000, 0, -1);
    check(slow.speed() == .25 && slow.ticks() == 78.5, "minimum speed with no lost fractional motion");
    slow.advance(100000000, 1, 0);
    check(slow.angle() == 24, "steering uses real time at low speed");
    const auto position = slow.ticks();
    slow.act(Action::Pause);
    slow.advance(250000000, 1, 1);
    check(slow.ticks() == position && slow.speed() == .25, "pause freezes throttle");
    slow.act(Action::Start);
    slow.act(Action::Help);
    slow.advance(250000000, 1, 1);
    check(slow.ticks() == position && slow.speed() == .25, "help freezes throttle");
    slow.act(Action::NextLevel);
    check(slow.speed() == 1 && slow.ticks() == 0, "course switch resets speed");

    Game whole, parts;
    whole.act(Action::Start);
    parts.act(Action::Start);
    for (int i = 0; i < 10; ++i) whole.advance(100000000, 1, 1);
    for (int i = 0; i < 1000; ++i) parts.advance(1000000, 1, 1);
    check(whole.ticks() == parts.ticks() && whole.speed() == parts.speed() &&
          whole.angle() == 240 && whole.angle() == parts.angle(), "throttle timestep partition and independent steering");
    whole.suspend();
    const auto heldSpeed = whole.speed();
    whole.advance(250000000, 0, -1);
    check(whole.speed() == heldSpeed, "focus pause freezes speed");

    Game fast;
    fast.act(Action::Start);
    int acceleratedPoints=0;
    for (int i = 0; i < 168; ++i) {
        const auto before=fast.passed();
        fast.advance(8333334,pilot(fast),1);
        acceleratedPoints+=static_cast<int>(fast.passed()-before)*static_cast<int>(100*fast.speed());
    }
    check(fast.speed() == 4 && fast.state() == State::Running, "upper speed limit");
    check(std::abs(fast.remainingSeconds()-98.6)<1e-8, "time budget counts real steps independently of speed");
    for (int i = 0; i < 1000 && fast.state()==State::Running; ++i) {
        const auto before=fast.passed();
        fast.advance(250000000,0,1);
        acceleratedPoints+=static_cast<int>(fast.passed()-before)*400;
    }
    check(fast.state() == State::Failed && fast.ticks() == fast.level().gates[fast.passed()].tick && fast.score() == acceleratedPoints,
          "accelerated fractional crossing scores once and stops at impact plane");
    fast.act(Action::Start);
    check(fast.speed() == 1 && fast.ticks() == 0, "retry resets speed");

    Game finish;
    finish.act(Action::Start);
    while (finish.passed() < finish.level().gateCount && finish.state() == State::Running) {
        const auto delta = angleDelta(finish.angle(), finish.level().gates[finish.passed()].angle);
        finish.advance(8333334, delta > 1 ? 1 : delta < -1 ? -1 : 0);
    }
    check(finish.state() == State::Running, "finish fixture passed all gates");
    for (int i = 0; i < 500 && finish.state() == State::Running; ++i) finish.advance(8333334, 0, 1);
    check(finish.state() == State::Complete && finish.ticks() == finish.level().duration &&
          finish.progress() == 1 && finish.remainingSeconds() > 0 && finish.score() == 3500,
          "accelerated finish preserves unspent time");
}

int pilot(const Game& game) {
    if (game.passed() == game.level().gateCount) return 0;
    const double delta = angleDelta(game.angle(), game.level().gates[game.passed()].angle);
    return delta > 1 ? 1 : delta < -1 ? -1 : 0;
}

void checkTimeLimits() {
    Game limits;
    double previousLimit = 0;
    double previousSpeed = 0;
    for (unsigned index = 0; index < levelCount; ++index) {
        check(limits.requiredAverageSpeed() >= previousSpeed,
              "campaign deadlines tighten and required average speed rises");
        if (index==0) check(limits.requiredAverageSpeed()==.6,"first map permits .6x average");
        if (index==9) check(limits.requiredAverageSpeed()==1,"tenth map requires 1x average");
        if (index==19) check(limits.requiredAverageSpeed()==2,"twentieth map requires 2x average");
        if (index==29) check(limits.requiredAverageSpeed()==3,"last map requires 3x average");
        const double exactTicks = limits.level().duration / limits.requiredAverageSpeed();
        check(limits.timeLimitTicks() >= exactTicks - 1e-8 && limits.timeLimitTicks() < exactTicks + 1,
              "calculated deadline rounds up by less than one step");
        check(limits.timeLimitSeconds()>previousLimit && limits.timeLimitSeconds()<180,
              "campaign time budgets grow without requiring three-minute attempts");
        check(limits.level().gateCount==30+2*index,"each course adds two rings");
        check(limits.level().duration>=60*ticksPerSecond,"open tracks have at least sixty seconds at cruise speed");
        if (trackClosed(index))
            check(std::abs(limits.level().duration*trackSpeed/ticksPerSecond-trackLength(index))<1e-7,
                  "closed course finish is exactly one complete loop");
        previousLimit = limits.timeLimitSeconds();
        previousSpeed = limits.requiredAverageSpeed();
        limits.act(Action::NextLevel);
    }

    Game normal, boost;
    normal.act(Action::Start);
    boost.act(Action::Start);
    for (int i = 0; i < 10; ++i) {
        normal.advance(100000000, 0, 0);
        boost.advance(100000000, 0, 1);
    }
    check(normal.remainingSeconds() == 99 && boost.remainingSeconds() == 99 &&
          boost.ticks() > normal.ticks(), "acceleration changes distance, never countdown rate");
    const auto frozen = boost.remainingSeconds();
    boost.act(Action::Pause);
    boost.advance(250000000, 0, 1);
    boost.act(Action::Help);
    boost.advance(250000000, 0, 1);
    check(boost.remainingSeconds() == frozen, "pause and help freeze deadline");
    boost.act(Action::Help);
    boost.act(Action::Start);
    boost.suspend();
    boost.advance(250000000, 0, 1);
    check(boost.remainingSeconds() == frozen, "focus loss freezes deadline");
    boost.act(Action::NextLevel);
    check(boost.elapsedSeconds() == 0 && boost.remainingSeconds() == boost.timeLimitSeconds(),
          "map navigation replenishes calculated budget");

    // Twenty seconds near 1x then .5x reaches the sixty-second course at
    // the hundred-second deadline. Two .75x transition steps preserve the
    // exact boundary; shift both throttle presses one step either way.
    for (int scenario = 0; scenario < 3; ++scenario) {
        Game boundary;
        boundary.act(Action::Start);
        for (int tick = 0; tick < boundary.timeLimitTicks() && boundary.state() == State::Running; ++tick)
            boundary.advance(8333334, pilot(boundary),
                             tick==2400-scenario || tick==2402-scenario ? -1 : 0);
        if (scenario < 2) {
            check(boundary.state() == State::Complete && boundary.score() == 2450 &&
                  boundary.ticks() == 7200 && !boundary.timedOut(), "finish before or exactly at deadline succeeds");
            check(scenario == 0 ? boundary.remainingSeconds() > 0 : boundary.remainingSeconds() == 0,
                  "fractional finish time is preserved at deadline boundary");
        } else {
            check(boundary.state() == State::Failed && boundary.timedOut() &&
                  boundary.remainingSeconds() == 0 && boundary.ticks() == 7199.5 &&
                  boundary.passed() == 30 && boundary.score() == 1950,
                  "half tick short of finish times out without completion bonus");
            const auto stopped = boundary.ticks();
            boundary.advance(250000000, 1, 1);
            check(boundary.ticks() == stopped && boundary.remainingSeconds() == 0, "timeout stops simulation");
            boundary.act(Action::Start);
            check(boundary.state() == State::Running && boundary.failureReason() == FailureReason::None &&
                  boundary.speed() == 1 && boundary.elapsedSeconds() == 0 && boundary.remainingSeconds() == 100,
                  "retry clears timeout and resets clock");
        }
    }
    Game last;
    for (unsigned i = 1; i < levelCount; ++i) last.act(Action::NextLevel);
    last.act(Action::Start);
    for (int tick = 0; tick < last.timeLimitTicks() && last.state() == State::Running; ++tick)
        last.advance(8333334, pilot(last),tick==0 ? -1 : 0);
    check(last.state() == State::Failed && last.timedOut() && last.elapsedSeconds() == last.timeLimitSeconds() &&
          last.progress() < 1, "sustained slow flight still has a finite deadline");
}

int main(int argc, char** argv) {
    checkSpeed();
    checkTimeLimits();
    check(argc == 2, "cylinder fixture missing");
    const std::filesystem::path assets(argv[1]);
    const auto read = [&](const char* name) {
        std::ifstream file(assets / name);
        return std::string{std::istreambuf_iterator<char>(file), {}};
    };
    const std::string cylinder = read(levels.front().surface);
    const auto mesh = sampleSurface(cylinder, 4, 2);
    check(mesh && mesh->vertices.size() == 15, "surface dimensions");
    const auto p = mesh->at(2, 3);
    check(std::abs(p.x) < 1e-10 && std::abs(p.y - 1) < 1e-10 && std::abs(p.z - 1) < 1e-10,
          "cylinder analytic sample");
    check(sampleSurface(cylinder, 1, 1)->vertices.size() == 4, "one-cell surface");
    check(!sampleSurface(cylinder, -1, 2) && !sampleSurface(cylinder, 129, 2), "mesh limits");
    for (const char* bad : {"1/0", "cos(t", "foo(t)", "t+", "1.2.3", "cos()", "cos(t))", "rnd(2)"}) {
        check(!sampleSurface(std::string("S\n-pi pi -1 1 4\n") + bad + "\nsin(t)\ns", 4, 2),
              "bad expression accepted");
    }

    const Gate wrap{0, 0, 22};
    check(clearsGate(345, 345, 1, wrap), "edge inclusive");
    check(!clearsGate(344.99, 344.99, 1, wrap), "edge outside");
    check(clearsGate(358, 2, .5, wrap), "wrap interpolation");
    check(!clearsGate(16, 14, .25, wrap) && clearsGate(16, 14, .75, wrap), "swept crossing");

    Game a, b;
    a.act(Action::Start);
    b.act(Action::Start);
    a.advance(100000000, 1);
    for (int i = 0; i < 10; ++i) b.advance(10000000, 1);
    check(a.ticks() == 12 && a.ticks() == b.ticks() && a.angle() == b.angle(), "timestep partition");
    a.act(Action::Pause);
    a.act(Action::Help);
    a.act(Action::Start);
    a.advance(100000000, 1);
    a.act(Action::Pause);
    check(a.state() == State::Paused && !a.help() && a.ticks() == 12, "help preserves pause");
    a.act(Action::Start);
    check(a.state() == State::Running, "resume");
    a.suspend();
    check(a.state() == State::Paused, "focus loss pauses");
    b.act(Action::Help);
    b.advance(100000000, 1);
    check(b.ticks() == 12 && b.state() == State::Running, "help freezes running game");

    Game idle;
    idle.act(Action::Start);
    for (int i = 0; i < 50; ++i) idle.advance(250000000, 0);
    check(idle.state() == State::Failed && idle.ticks() == levels.front().gates[idle.passed()].tick && idle.score() == static_cast<int>(idle.passed())*100,
          "failure at second ring, first ring scored once");
    idle.act(Action::Start);
    check(idle.state() == State::Running && idle.ticks() == 0 && idle.angle() == 0 && idle.score() == 0,
          "clean restart");

    idle.act(Action::Help);
    idle.act(Action::NextLevel);
    check(idle.levelIndex() == 1 && idle.state() == State::Ready && !idle.help(), "map skip closes help");
    idle.act(Action::Start);
    idle.act(Action::Pause);
    idle.act(Action::PreviousLevel);
    idle.act(Action::PreviousLevel);
    check(idle.levelIndex() == levelCount - 1 && idle.state() == State::Ready &&
          idle.ticks() == 0 && idle.angle() == 0 && idle.score() == 0, "previous wraps and resets paused run");
    idle.act(Action::NextLevel);
    check(idle.levelIndex() == 0 && idle.state() == State::Ready, "next wraps to first level");
    idle.act(Action::Start);
    for (int i = 0; i < 50; ++i) idle.advance(250000000, 0);
    check(idle.state() == State::Failed, "expected impact before map skip");
    idle.act(Action::NextLevel);
    check(idle.levelIndex() == 1 && idle.state() == State::Ready && idle.passed() == 0, "map skip after impact");

    std::array<Mesh, levelCount> shapes{};
    for (unsigned i = 0; i < levels.size(); ++i) {
        const auto shape = sampleSurface(read(levels[i].surface), 48, 48);
        check(shape.has_value(), "campaign surface failed to compile");
        shapes[i] = *shape;
        for (int row = 0; row <= 48; ++row) {
            check(std::abs(shape->at(row, 0).x - shape->at(row, 48).x) < 1e-6 &&
                  std::abs(shape->at(row, 0).y - shape->at(row, 48).y) < 1e-6, "angular seam");
        }
        for (int col = 0; col <= 48; ++col) {
            check(std::abs(shape->at(0, col).x - shape->at(48, col).x) < 1e-6 &&
                  std::abs(shape->at(0, col).y - shape->at(48, col).y) < 1e-6, "longitudinal seam");
        }
        check(levels[i].gates[levels[i].gateCount - 1].tick < levels[i].duration,
              "last gate is beyond finish");
    }
    for (unsigned level = 0; level < levelCount; ++level) {
        if (trackClosed(level)) {
            const auto first=trackFrame(level,0,levels[level].surfacePeriod);
            const auto last=trackFrame(level,trackLength(level),levels[level].surfacePeriod);
            const auto seam=first.center-last.center;
            check(dot(seam,seam)<1e-10 && dot(first.right,last.right)>.99999,
                  "closed centerline and transported frame must join at lap seam");
        }
        for (int step = 0; step < 1000; ++step) {
            const auto frame = trackFrame(level,step*2.0,levels[level].surfacePeriod);
            check(std::abs(dot(frame.forward,frame.right)) < 1e-8 &&
                  std::abs(dot(frame.down,frame.right)) < 1e-8 &&
                  std::abs(dot(frame.forward,frame.forward)-1) < 1e-8,
                  "spatial track frame must be orthonormal");
            const auto next=trackFrame(level,step*2.0+.01,levels[level].surfacePeriod);
            check(dot(frame.right,next.right)>.99,"transport frame must not flip at vertical tangents");
            const auto delta=next.center-frame.center;
            check(std::abs(std::sqrt(dot(delta,delta))-.01)<.0001,"flight must follow arc length");
        }
    }
    check(-shapes[1].at(0, 0).x > 1.1 && shapes[1].at(0, 36).y < .9, "ellipse axes");
    const auto radialX = [](const Mesh& shape, int row) {
        return (shape.at(row, 0).x - shape.at(row, 24).x) / 2;
    };
    check(std::abs(radialX(shapes[2], 0) - radialX(shapes[2], 6)) > .25, "square twists");
    check(std::abs(shapes[3].at(0, 0).x) - std::hypot(shapes[3].at(0, 6).x, shapes[3].at(0, 6).y) > .25,
          "iris lobes");
    const auto centerX = [&](int row) { return (shapes[4].at(row, 0).x + shapes[4].at(row, 24).x) / 2; };
    check(centerX(0) > .4 && centerX(24) < -.4, "helix displaces tunnel center");

    Game run;
    run.act(Action::Start);
    int campaignScore = 0, duration = 0;
    for (unsigned levelIndex = 0; levelIndex < levelCount; ++levelIndex) {
        check(run.levelIndex() == levelIndex && run.state() == State::Running &&
              run.ticks() == 0 && run.score() == campaignScore, "level transition");
        const auto& level = run.level();
        for (int tick = 0; tick <= run.timeLimitTicks() && run.state() == State::Running; ++tick) {
            int steering = 0;
            if (run.passed() < level.gateCount) {
                const double delta = angleDelta(run.angle(), level.gates[run.passed()].angle);
                steering = delta > 1 ? 1 : delta < -1 ? -1 : 0;
            }
            const double targetSpeed = validationSpeedForLevel(levelIndex);
            run.advance(8333334, steering, run.speed() < targetSpeed ? 1 : run.speed() > targetSpeed ? -1 : 0);
        }
        duration += level.duration;
        campaignScore += static_cast<int>(level.gateCount * pointsPerRing * validationSpeedForLevel(levelIndex)) + completionBonus;
        check(run.state() == State::Complete && run.ticks() == level.duration &&
              run.passed() == level.gateCount && run.score() == campaignScore, "complete a campaign level");
        check(run.campaignComplete() == (levelIndex == levelCount - 1), "final result only on last map");
        run.act(Action::Start);
    }
    check(duration == 751023 && campaignScore > 192000, "campaign length and maximum score");
    check(run.levelIndex() == 0 && run.ticks() == 0 && run.score() == 0 && run.state() == State::Running,
          "replay after campaign completion");
}
