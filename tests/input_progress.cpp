#include "game/game.h"
#include "game/progress.h"
#include "game/config.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace phase;
void check(bool condition,const char* message) {
    if (!condition) { std::cerr<<message<<'\n'; std::exit(1); }
}
void steps(Game& game,int count,int keyboard=0) {
    for (int i=0;i<count;++i) game.advance(8333334,keyboard);
}
int main() {
    for (int quarters : {1,4,6,16}) {
        Game scored(42);
        scored.act(Action::Start);
        scored.wheelSpeed(quarters-4);
        while (scored.passed()<2 && scored.state()==State::Running) {
            const double delta=angleDelta(scored.angle(),scored.level().gates[scored.passed()].angle);
            scored.advance(8333334,delta>1 ? 1 : delta<-1 ? -1 : 0);
        }
        check(scored.passed()==2 && scored.levelScore()==2*25*quarters,"gate points use exact crossing speed including .25x and 1.5x");
        scored.wheelSpeed(4);
        check(scored.levelScore()==2*25*quarters,"changing speed never reprices earlier gates");
    }
    Config config;
    config.followCamera=true; config.mouse=false; config.sound=false; config.fullscreen=true; config.drawMode=3;
    config.records[5]={5000,45678,2}; config.tutorialComplete=true;
    const auto decoded=Config::decode(config.encode());
    check(decoded.followCamera && !decoded.mouse && !decoded.sound && decoded.fullscreen && decoded.drawMode==3 &&
          decoded.tutorialComplete && decoded.records[5].score==5000 && decoded.records[5].timeMs==45678 && decoded.records[5].medal==2,"configuration and records survive restart");
    const auto invalid=Config::decode("VFUNC_CONFIG_1\nmouse 3\ndraw_mode 99\nrecord 50 1 1 1\nrecord 0 -1 1 3\nrecord 1 9999999999999999999999 1 3\n");
    check(invalid.mouse && invalid.drawMode==0 && invalid.records[0].medal==0,"invalid settings and records ignored safely");
    check(!Config::decode("").tutorialComplete,"removing config restores tutorial");
    for (int quarters:{4,6,7}) {
        Game run(13); run.selectLevel(9); run.act(Action::Start); run.wheelSpeed(quarters-4);
        while(run.state()==State::Running) {
            const double delta=run.passed()<run.level().gateCount ? angleDelta(run.angle(),run.level().gates[run.passed()].angle) : 0;
            run.advance(8333334,delta>1 ? 1 : delta<-1 ? -1 : 0);
        }
        check(run.state()==State::Complete,"medal fixture clears");
        check(Config::medalFor(run)==static_cast<unsigned>(quarters==4 ? 1 : quarters==6 ? 2 : 3),"bronze silver gold speed thresholds");
        config.record(run);
        check(config.records[9].medal==static_cast<unsigned>(quarters==4 ? 1 : quarters==6 ? 2 : 3) && config.records[9].score==run.levelScore() && config.tutorialComplete,"record improvement and tutorial completion");
    }
    check(config.records[9].score==8900 && config.records[9].timeMs==64857 && config.records[9].medal==3,"best score and time are retained independently");
    Game incomplete;
    config.record(incomplete);
    check(config.records[9].score==8900,"incomplete attempts cannot overwrite records");
    check(Config::medalThreshold(9,125)==6625 && Config::medalThreshold(9,150)==7950,"medals use percentages of nominal points including clear bonus");
    for (unsigned level=0;level<levelCount;++level) {
        const int maximum=static_cast<int>(levels[level].gateCount)*400+500;
        check(Config::medalThreshold(level,150)<=maximum,"gold is never above the maximum score");
        if (level>=26) {
            check(Config::medalThreshold(level,150)==maximum,"last four maps award gold at maximum speed");
            // Verify an actual complete max-speed run earns gold, across layouts.
            for (unsigned seed=1;seed<=16;++seed) {
                Game runner(seed); runner.selectLevel(level); runner.act(Action::Start); runner.wheelSpeed(12);
                while(runner.state()==State::Running) {
                    const double delta=runner.passed()<runner.level().gateCount ? angleDelta(runner.angle(),runner.level().gates[runner.passed()].angle) : 0;
                    runner.advance(8333334,delta>1 ? 1 : delta<-1 ? -1 : 0);
                }
                check(runner.state()==State::Complete && runner.levelScore()==maximum && Config::medalFor(runner)==3,"late-map 4x pilot can actually earn gold");
            }
        }
    }
    Game wheel;
    wheel.wheelSpeed(1);
    check(wheel.speed()==1,"wheel does not alter ready-screen speed");
    wheel.act(Action::Start);
    wheel.wheelSpeed(1);
    check(wheel.speed()==1.25 && wheel.ticks()==0,"one wheel notch adds .25x without advancing time");
    wheel.wheelSpeed(-2);
    check(wheel.speed()==.75,"multiple downward notches slow down exactly");
    wheel.wheelSpeed(1000);
    check(wheel.speed()==4,"wheel respects maximum speed");
    wheel.wheelSpeed(-1000);
    check(wheel.speed()==.25,"wheel respects minimum speed");
    wheel.act(Action::Pause);
    wheel.wheelSpeed(2);
    check(wheel.speed()==.25,"pause ignores the wheel");
    wheel.act(Action::Start);
    wheel.act(Action::Help);
    wheel.wheelSpeed(2);
    check(wheel.speed()==.25,"help ignores the wheel");
    Progress progress;
    check(progress.startLevel()==0 && progress.completed()==0,"new player starts at map one");
    check(progress.recordCompletion(3) && progress.completed()==4 && progress.startLevel()==4,
          "clearing map four resumes map five");
    check(!progress.recordCompletion(1) && progress.startLevel()==4,"replaying earlier maps never lowers progress");
    const auto restored=Progress::decode(progress.encode());
    check(restored.completed()==4 && restored.startLevel()==4,"saved progress round trip");
    check(!progress.recordCompletion(levelCount),"invalid completion is ignored");
    for (const auto* bytes:{"", "VFUNC_PROGRESS_1\n31\n", "VFUNC_PROGRESS_1\n-1\n",
                           "VFUNC_PROGRESS_1\n4junk\n", "VFUNC_PROGRESS_1\n4", "VFUNC_PROGRESS_2\n4\n"})
        check(Progress::decode(bytes).completed()==0,"corrupt or unsupported saves fall back to map one");
    check(Progress::decode(std::string(1000,'9')).completed()==0,"oversized saves are ignored");
    progress.recordCompletion(levelCount-1);
    check(Progress::decode(progress.encode()).startLevel()==levelCount-1,"last course can be resumed");

    Game selected;
    selected.act(Action::Start);
    selected.act(Action::Help);
    selected.selectLevel(restored.startLevel());
    check(selected.state()==State::Ready && selected.levelIndex()==4 && !selected.help() &&
          selected.score()==0 && selected.ticks()==0 && selected.speed()==1,"restoring a map starts a clean ready state");
    selected.selectLevel(999);
    check(selected.levelIndex()==levelCount-1,"invalid map selection is bounded");

    Game mouse;
    mouse.mouseMotion(40);
    mouse.act(Action::Start);
    steps(mouse,1);
    check(mouse.angle()==0,"ready screen motion never leaks into play");
    mouse.mouseMotion(7.5);
    steps(mouse,1);
    check(mouse.angle()==2,"mouse steering respects keyboard turn speed");
    steps(mouse,9);
    check(mouse.angle()==7.5,"fractional mouse motion is consumed exactly and stops");
    mouse.mouseMotion(-.25);
    steps(mouse,1);
    check(mouse.angle()==7.25,"small mouse movement remains precise");
    mouse.mouseMotion(50);
    steps(mouse,1,-1);
    steps(mouse,5);
    check(mouse.angle()==5.25,"keyboard input takes precedence and clears queued mouse movement");
    mouse.mouseMotion(20);
    mouse.suspend();
    mouse.mouseMotion(50);
    mouse.act(Action::Start);
    steps(mouse,2);
    check(mouse.angle()==5.25,"focus pause clears motion and ignores paused mouse input");
    mouse.mouseMotion(20);
    mouse.act(Action::Help);
    mouse.mouseMotion(10);
    mouse.act(Action::Help);
    steps(mouse,2);
    check(mouse.angle()==5.25,"help does not leave a stale steering command");
    mouse.mouseMotion(20);
    mouse.clearMouseMotion();
    steps(mouse,2);
    check(mouse.angle()==5.25,"turning mouse control off drops pending movement");
    mouse.mouseMotion(std::numeric_limits<double>::quiet_NaN());
    steps(mouse,1);
    check(mouse.angle()==5.25,"invalid input cannot corrupt orientation");

    Game whole,parts;
    whole.act(Action::Start); parts.act(Action::Start);
    whole.mouseMotion(30); parts.mouseMotion(30);
    whole.advance(250000000,0);
    for (int i=0;i<250;++i) parts.advance(1000000,0);
    check(whole.angle()==parts.angle() && whole.ticks()==parts.ticks(),"mouse steering is independent of frame partitioning");
    Game collision;
    collision.act(Action::Start);
    for (int i=0;i<1000 && collision.state()==State::Running;++i) {
        const auto opposite=wrapAngle(collision.level().gates[0].angle+180);
        collision.mouseMotion(angleDelta(collision.angle(),opposite));
        steps(collision,1);
    }
    check(collision.failureReason()==FailureReason::Collision && collision.passed()==0 &&
          collision.ticks()==collision.level().gates[0].tick,"mouse steering still collides at the exact ring plane");
}
