// Explicit, unpackaged SDL integration test. Progress storage is isolated in
// memory; this test never touches the player's real save.
#define SDL_MAIN_HANDLED
#include "../src/platform/main.cpp"
#undef main
#include <iostream>

namespace phase {
Progress testProgress;
unsigned testSaves=0;
Progress loadProgress() { return testProgress; }
bool saveProgress(const Progress& value) { testProgress=value; ++testSaves; return true; }
}
void check(bool condition,const char* message) {
    if (!condition) { std::cerr<<message<<'\n'; std::exit(1); }
}
void key(App& app,SDL_Scancode code,SDL_Keymod modifiers=SDL_KMOD_NONE) {
    SDL_Event event{};
    event.type=SDL_EVENT_KEY_DOWN;
    event.key.scancode=code;
    event.key.mod=modifiers;
    SDL_AppEvent(&app,&event);
    event.type=SDL_EVENT_KEY_UP;
    SDL_AppEvent(&app,&event);
}
int main() {
    SDL_SetMainReady();
    testProgress.recordCompletion(3);
    void* state=nullptr;
    check(SDL_AppInit(&state,0,nullptr)==SDL_APP_CONTINUE,"SDL application initializes");
    auto& app=*static_cast<App*>(state);
    app.focused=true;
    check(app.game.levelIndex()==3 && app.mouseEnabled,"saved map four loads and mouse starts enabled");
    key(app,SDL_SCANCODE_LEFT);
    check(app.game.levelIndex()==2,"left arrow selects earlier completed map");
    key(app,SDL_SCANCODE_RIGHT);
    key(app,SDL_SCANCODE_RIGHT);
    check(app.game.levelIndex()==3,"right arrow returns up to saved milestone");
    key(app,SDL_SCANCODE_M);
    check(app.game.levelIndex()==3,"plain M does not skip a course");
    key(app,SDL_SCANCODE_M,SDL_KMOD_CTRL);
    check(app.game.levelIndex()==4 && app.game.state()==State::Ready,
          "Ctrl+M bypasses the saved milestone on the ready screen");
    key(app,SDL_SCANCODE_N,SDL_KMOD_CTRL);
    check(app.game.levelIndex()==3,"Ctrl+N returns to the preceding map");
    app.game.selectLevel(levelCount-1);
    key(app,SDL_SCANCODE_M,SDL_KMOD_CTRL);
    check(app.game.levelIndex()==0,"Ctrl+M wraps from last map to first");
    key(app,SDL_SCANCODE_N,SDL_KMOD_CTRL);
    check(app.game.levelIndex()==levelCount-1,"Ctrl+N wraps from first map to last");
    check(testProgress.completed()==4 && testSaves==0,"cheat selection alone never alters saved progress");
    app.game.selectLevel(3);
    key(app,SDL_SCANCODE_F3);
    check(!app.mouseEnabled,"F3 switches mouse off");
    key(app,SDL_SCANCODE_RETURN);
    check(app.game.state()==State::Running,"selected map launches");
    SDL_Event wheel{};
    wheel.type=SDL_EVENT_MOUSE_WHEEL;
    wheel.wheel.integer_y=1;
    SDL_AppEvent(&app,&wheel);
    check(app.game.speed()==1.25,"SDL wheel up accelerates even with mouse steering off");
    wheel.wheel.direction=SDL_MOUSEWHEEL_FLIPPED;
    SDL_AppEvent(&app,&wheel);
    check(app.game.speed()==1,"natural-scroll direction is normalized");
    wheel.wheel.integer_y=0;
    wheel.wheel.y=.5f;
    SDL_AppEvent(&app,&wheel);
    check(app.game.speed()==1,"fractional wheel events wait for SDL's accumulated notch");
    SDL_Event motion{};
    motion.type=SDL_EVENT_MOUSE_MOTION;
    motion.motion.xrel=20;
    SDL_AppEvent(&app,&motion);
    app.game.advance(8333334,0);
    check(app.game.angle()==0,"disabled mouse events do not steer");
    key(app,SDL_SCANCODE_F3);
    SDL_AppEvent(&app,&motion);
    app.game.advance(8333334,0);
    check(app.game.angle()>0,"enabled relative mouse events steer the ship");
    key(app,SDL_SCANCODE_ESCAPE);
    check(app.game.state()==State::Paused && !SDL_GetWindowRelativeMouseMode(app.window),
          "pause releases the captured cursor");
    key(app,SDL_SCANCODE_M,SDL_KMOD_CTRL);
    check(app.game.levelIndex()==4 && app.game.state()==State::Ready && app.game.ticks()==0,
          "Ctrl+M also resets and skips a paused attempt");

    // Simulate clearing the following stage through the application's normal
    // tick path and verify that the completion callback persists the milestone.
    app.game.selectLevel(4);
    app.action(Action::Start);
    auto now=app.clock;
    for (int step=0;step<15000 && app.game.state()==State::Running;++step) {
        const auto& game=app.game;
        const double delta=game.passed()<game.level().gateCount ?
            angleDelta(game.angle(),game.level().gates[game.passed()].angle) : 0;
        app.keys[SDL_SCANCODE_LEFT]=delta<-1;
        app.keys[SDL_SCANCODE_RIGHT]=delta>1;
        now+=8333334;
        app.tick(now);
    }
    check(app.game.state()==State::Complete && testSaves==1 && testProgress.completed()==5,
          "course clear triggers exactly one persistent milestone update");
    SDL_AppQuit(state,SDL_APP_SUCCESS);
    SDL_Quit();
    return 0;
}
