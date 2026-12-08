#include "render/scene.h"
#include "render/track_preview.h"
#include "visibility.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace phase;
using Frame = std::array<std::uint8_t, width * height>;
void check(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
Frame render(const Game& game, const Mesh& mesh, DrawMode mode) {
    Frame frame{};
    IndexedCanvas canvas(frame.data(), width);
    drawScene(canvas, game, mesh, buildRingShapes(game.level()), Controls::Windows, mode);
    return frame;
}
struct ShipProbe final : Canvas {
    Point nose{};
    bool found=false;
    void triangle(Point a,Point,Point,Color color) override {
        if (color==White) { nose=a; found=true; }
    }
    void smoothTriangle(Point,Point,Point,Color,float,float,float) override {}
    void rect(int,int,int,int,Color) override {}
};
int hazards(const Frame& frame) {
    int total = 0;
    for (int y = 27; y < 175; ++y)
        for (int x = 0; x < width; ++x) {
            const auto color = frame[y * width + x];
            if (color == Amber || color == AmberDark || color == AmberLight) ++total;
        }
    return total;
}
void save(const std::filesystem::path& path, const Frame& frame) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n320 200\n255\n";
    for (auto index : frame) {
        const auto color = palette[index];
        out.put(color.r); out.put(color.g); out.put(color.b);
    }
}
int main(int argc, char** argv) {
    check(argc == 3, "assets/output arguments required");
    // Check layout using the public text API, including the formerly missing
    // lowercase/punctuation and the longest existing panel labels.
    check(Canvas::textWidth("") == 0, "empty labels have zero width");
    check(Canvas::textWidth("CAMPAIGN CLEAR",2) <= 224, "longest heading fits panel");
    check(Canvas::textWidth("RETRIES KEEP THIS SESSION'S GAPS") <= 224,
          "tutorial text fits panel with proportional font");
    for (char digit='0';digit<='9';++digit)
        check(Canvas::textWidth(std::string(6,digit)) == Canvas::textWidth("000000"),
              "tabular scores and timers retain their width");
    check(Canvas::textWidth("SLOW DOWN BEFORE HARD TURNS") <= 216,
          "collision advice fits with panel side padding");
    check(Canvas::textWidth("MAP 2/30 ELLIPSE",.8f)<Canvas::textWidth("MAP 2/30 ELLIPSE"),
          "compact map caption uses smaller metrics");
    Frame alphabet{}; IndexedCanvas fontCanvas(alphabet.data(),width);
    for (int code=33;code<127;++code) {
        alphabet.fill(Void);
        const std::string label(1,static_cast<char>(code));
        fontCanvas.centered(40,label,White,2);
        int left=width,right=0;
        for (int y=0;y<height;++y) for (int x=0;x<width;++x)
            if (alphabet[y*width+x]!=Void) { left=std::min(left,x); right=std::max(right,x+1); }
        check(left<right,"all printable ASCII symbols have visible glyphs");
        check(std::abs(left-(width-right))<=3,"glyphs center within pixel rounding");
        check(right-left <= Canvas::textWidth(label,2),"measured text bounds contain ink");
    }
    alphabet.fill(Panel);
    fontCanvas.text(10,10,"PHASE RUNNER 0123456789",White,2);
    check(std::any_of(alphabet.begin(),alphabet.end(),[](auto p) {
        return p>=FontShade && p<FontShade+3;
    }),"filtered DOS glyphs use intermediate coverage shades");
    const auto read = [&](const char* name) {
        std::ifstream file(std::filesystem::path(argv[1]) / name);
        return std::string{std::istreambuf_iterator<char>(file), {}};
    };
    auto straight = sampleSurface(read("TUNNEL.TXT"), surfaceSides, surfaceRows);
    check(straight.has_value(), "straight fixture");
    auto bend = *straight;
    // The first gate is 36 units away. Put it behind a full-width corner.
    for (int row = 0; row <= bend.along; ++row) {
        const double z = row * 48.0 / bend.along;
        const double offset = z < 8 ? 0 : z < 16 ? z - 8 : z < 40 ? 8 : 48 - z;
        for (int col = 0; col <= bend.around; ++col)
            bend.vertices[row * (bend.around + 1) + col].x += offset;
    }
    Config following; following.followCamera=true;
    for (unsigned level=0;level<levelCount;++level) {
        const auto mesh=sampleSurface(read(levels[level].surface),surfaceSides,surfaceRows);
        check(mesh.has_value(),"camera test surface loads");
        Game flight(42); flight.selectLevel(level); flight.act(Action::Start);
        for (int quarter=0;quarter<4;++quarter) {
            for (int tick=0;tick<45;++tick) flight.advance(8333334,1);
            for (auto mode:{DrawMode::Smooth,DrawMode::Lit,DrawMode::Flat,DrawMode::Wireframe}) {
                ShipProbe probe;
                drawScene(probe,flight,*mesh,buildRingShapes(flight.level()),Controls::Windows,mode,0,true,&following);
                check(probe.found && std::abs(probe.nose.x-160)<.01 && std::abs(probe.nose.y-149)<.01,"follow camera anchors ship at bottom across angles, surfaces and Tab modes");
            }
            if (level==0 && quarter==0) {
                for (int follow=0;follow<2;++follow) {
                    Frame frame{}; IndexedCanvas target(frame.data(),width);
                    following.followCamera=follow;
                    drawScene(target,flight,*mesh,buildRingShapes(flight.level()),Controls::Windows,DrawMode::Smooth,0,true,&following);
                    save(std::filesystem::path(argv[2])/(follow ? "camera-follow.ppm" : "camera-fixed.ppm"),frame);
                }
            }
        }
    }
    Game game;
    game.act(Action::Start);
    for (auto mode : {DrawMode::Smooth, DrawMode::Lit, DrawMode::Flat, DrawMode::Wireframe}) {
        check(hazards(render(game, *straight, mode)) > 0, "straight gate must remain visible");
        check(hazards(render(game, bend, mode)) == 0, "gate leaked through a corner");
    }
    Game reroll(8);
    reroll.act(Action::Start);
    const auto initialShapes = buildRingShapes(reroll.level());
    const auto initialFrame = render(reroll,*straight,DrawMode::Lit);
    while (reroll.state() == State::Running) reroll.advance(250000000,0,1);
    reroll.act(Action::Start);
    const auto retryShapes = buildRingShapes(reroll.level());
    const auto retryFrame = render(reroll,*straight,DrawMode::Lit);
    check(initialShapes[0].gap == retryShapes[0].gap && initialFrame == retryFrame,
          "renderer must preserve this session's openings");
    save(std::filesystem::path(argv[2]) / "gaps-first.ppm",initialFrame);
    save(std::filesystem::path(argv[2]) / "gaps-retry.ppm",retryFrame);
    Game fontReady;
    Config fontConfig;
    fontConfig.tutorialComplete=true;
    Frame fontFrame{}; IndexedCanvas fontTarget(fontFrame.data(),width,true);
    const auto fontRings=buildRingShapes(fontReady.level());
    drawScene(fontTarget,fontReady,*straight,fontRings,Controls::Dos,DrawMode::Smooth,0,true,&fontConfig);
    TrackPreview fontPreview(true);
    fontPreview.drawIndexed(fontTarget,0,*straight,fontReady.level().surfacePeriod,0);
    save(std::filesystem::path(argv[2])/"font-ready-dos.ppm",fontFrame);
    fontReady.act(Action::Help);
    drawScene(fontTarget,fontReady,*straight,fontRings,Controls::Dos,DrawMode::Smooth,0,true,&fontConfig);
    save(std::filesystem::path(argv[2])/"font-help-dos.ppm",fontFrame);
    Config player;
    for (int page=1;page<=3;++page) {
        Frame frame{}; IndexedCanvas canvas(frame.data(),width);
        drawScene(canvas,game,*straight,buildRingShapes(game.level()),Controls::Windows,DrawMode::Smooth,1,true,&player,page);
        save(std::filesystem::path(argv[2]) / ("tutorial-"+std::to_string(page)+".ppm"),frame);
    }
    for (int quarters : {4,6,7}) {
        Game winner(13); winner.selectLevel(9); winner.act(Action::Start); winner.wheelSpeed(quarters-4);
        while(winner.state()==State::Running) {
            const double delta=winner.passed()<winner.level().gateCount ? angleDelta(winner.angle(),winner.level().gates[winner.passed()].angle) : 0;
            winner.advance(8333334,delta>1 ? 1 : delta<-1 ? -1 : 0);
        }
        check(winner.state()==State::Complete,"medal render fixture clears");
        player.record(winner);
        Frame frame{}; IndexedCanvas canvas(frame.data(),width);
        drawScene(canvas,winner,*straight,buildRingShapes(winner.level()),Controls::Windows,DrawMode::Smooth,1,true,&player);
        save(std::filesystem::path(argv[2]) / ("medal-"+std::to_string(Config::medalFor(winner))+".ppm"),frame);
        if (quarters==7) {
            std::array<Frame,4> modes{};
            for (int m=0;m<4;++m) {
                IndexedCanvas target(modes[m].data(),width);
                drawScene(target,winner,*straight,buildRingShapes(winner.level()),Controls::Windows,static_cast<DrawMode>(m),1,true,&player);
                save(std::filesystem::path(argv[2]) / ("medal-mode-"+std::to_string(m)+".ppm"),modes[m]);
            }
            for (int m=1;m<4;++m) {
                bool distinct=false;
                for (int y=84;y<140;++y) for (int x=48;x<101;++x)
                    distinct|=modes[m][y*width+x]!=modes[0][y*width+x];
                check(distinct,"medal responds to Tab shading mode");
            }
            for (int angle=0;angle<12;++angle) {
                Frame turn{}; IndexedCanvas target(turn.data(),width);
                drawScene(target,winner,*straight,buildRingShapes(winner.level()),Controls::Windows,DrawMode::Smooth,angle*.75,true,&player);
                for (int y=0;y<height;++y) for (int x=0;x<width;++x)
                    if (x<48 || x>100 || y<84 || y>140)
                        check(turn[y*width+x]==frame[y*width+x],"animated medal stays within its result-panel slot");
            }
        }
    }
    Game ready(13); ready.selectLevel(9);
    Frame recordFrame{}; IndexedCanvas recordCanvas(recordFrame.data(),width);
    drawScene(recordCanvas,ready,*straight,buildRingShapes(ready.level()),Controls::Windows,DrawMode::Smooth,1,true,&player);
    save(std::filesystem::path(argv[2]) / "map-record.ppm",recordFrame);
    Frame failure{}; IndexedCanvas failureCanvas(failure.data(),width);
    while(ready.state()!=State::Failed) {
        if(ready.state()==State::Ready) ready.act(Action::Start);
        ready.advance(250000000,0,1);
    }
    drawScene(failureCanvas,ready,*straight,buildRingShapes(ready.level()),Controls::Windows,DrawMode::Smooth,1,true,&player);
    save(std::filesystem::path(argv[2]) / "failure-detail.ppm",failure);
    const auto lit = render(game, *straight, DrawMode::Lit);
    const auto smooth = render(game, *straight, DrawMode::Smooth);
    const auto flat = render(game, *straight, DrawMode::Flat);
    const auto wire = render(game, *straight, DrawMode::Wireframe);
    check(lit != flat && flat != wire && wire != lit, "drawing modes must differ");
    check(smooth!=lit && smooth!=flat && smooth!=wire,"smooth shading must be a fourth distinct mode");
    save(std::filesystem::path(argv[2]) / "smooth-shading.ppm",smooth);
    const auto colored = [](const Frame& frame, int x, int w, Color color) {
        return std::count(frame.begin() + 193 * width + x,
                          frame.begin() + 193 * width + x + w, static_cast<std::uint8_t>(color));
    };
    check(colored(lit, 8, 56, Cyan) == 14, "default 1x speed gauge is one quarter full");
    check(colored(lit, 75, 170, Cyan) == 0, "distance gauge starts empty");
    check(colored(lit, 256, 56, Green) == 0 && colored(lit,256,56,Red)==0,
          "pace balance starts at zero with no colored bar");
    Game onPace;
    for (int i=0;i<9;++i) onPace.act(Action::NextLevel);
    onPace.act(Action::Start);
    for (int i=0;i<120;++i) onPace.advance(8333334,0);
    check(std::abs(onPace.scheduleBalance())<1e-10,"1x on map ten is exactly on required pace");
    const auto onPaceFrame=render(onPace,*straight,DrawMode::Lit);
    check(colored(onPaceFrame,256,56,Green)==0 && colored(onPaceFrame,256,56,Red)==0,
          "exact required pace has no bar");
    auto behind=onPace;
    for (int i=0;i<60;++i) behind.advance(8333334,0,i==0 ? -1 : 0);
    const auto behindFrame=render(behind,*straight,DrawMode::Lit);
    check(behind.scheduleBalance()<0 && colored(behindFrame,256,28,Red)>0 &&
          colored(behindFrame,284,28,Red)==0 && colored(behindFrame,256,56,Green)==0,
          "time deficit grows left from center in red");
    check(std::abs(behind.scheduleBalance()*behind.timeLimitSeconds()+.125)<1e-8,
          "half a second at .75x on a 1x course loses .125 seconds of budget");
    const auto frozenBalance=behind.scheduleBalance();
    behind.act(Action::Pause);
    behind.advance(250000000,0,1);
    check(behind.scheduleBalance()==frozenBalance,"pause freezes schedule balance");
    Game fastHud;
    fastHud.act(Action::Start);
    for (int i = 0; i < 168; ++i) {
        const double delta=angleDelta(fastHud.angle(),fastHud.level().gates[fastHud.passed()].angle);
        fastHud.advance(8333334,delta>1 ? 1 : delta<-1 ? -1 : 0,1);
    }
    const auto fastFrame = render(fastHud, *straight, DrawMode::Lit);
    check(colored(fastFrame, 8, 56, Cyan) == 56, "4x fills the speed gauge");
    check(colored(fastFrame, 75, 170, Cyan) > 0 && colored(fastFrame,284,28,Green)>0 &&
          colored(fastFrame,256,28,Green)==0 && colored(fastFrame,256,56,Red)==0,
          "time advantage grows right from center in green");
    save(std::filesystem::path(argv[2]) / "hud-speed-1x.ppm", lit);
    save(std::filesystem::path(argv[2]) / "hud-speed-4x.ppm", fastFrame);
    Game timeoutHud;
    timeoutHud.act(Action::Start);
    const int slowSequence[] = {-1, 0, -1, 0, -1, 0, 0, 1};
    Frame warningFrame{};
    for (int tick = 0; tick < 14400 && timeoutHud.state() == State::Running; ++tick) {
        int steering = 0;
        if (timeoutHud.passed() < timeoutHud.level().gateCount) {
            const double delta = angleDelta(timeoutHud.angle(), timeoutHud.level().gates[timeoutHud.passed()].angle);
            steering = delta > 1 ? 1 : delta < -1 ? -1 : 0;
        }
        timeoutHud.advance(8333334, steering, tick < 8 ? slowSequence[tick] : 0);
        if (tick == timeoutHud.timeLimitTicks()-1200) warningFrame = render(timeoutHud, *straight, DrawMode::Lit);
    }
    check(colored(warningFrame, 256, 56, Red) > 0 && colored(warningFrame, 256, 56, Green) == 0,
          "falling behind required pace turns the balance red");
    const auto expiredFrame = render(timeoutHud, *straight, DrawMode::Lit);
    check(timeoutHud.timedOut() && colored(expiredFrame, 256, 56, Green) == 0 &&
          colored(expiredFrame, 256, 56, Red) > 0, "timeout retains the final time deficit");
    save(std::filesystem::path(argv[2]) / "hud-time-warning.ppm", warningFrame);
    save(std::filesystem::path(argv[2]) / "hud-time-expired.ppm", expiredFrame);
    std::set<unsigned> shades;
    for (auto color : lit) if (color >= BaseCount) shades.insert(color / BaseCount);
    check(shades.size() >= 3, "angled light must produce multiple face intensities");
    for (unsigned level = 0; level < levelCount; ++level) {
        const auto mesh = sampleSurface(read(game.level().surface), surfaceSides, surfaceRows);
        check(mesh.has_value(), "render track fixture");
        TrackPreview dosPreview(true);
        Frame dosA{},dosB{};
        IndexedCanvas dosCanvasA(dosA.data(),width,true),dosCanvasB(dosB.data(),width,true);
        dosPreview.drawIndexed(dosCanvasA,level,*mesh,game.level().surfacePeriod,0);
        dosPreview.drawIndexed(dosCanvasB,level,*mesh,game.level().surfacePeriod,2);
        check(dosA!=dosB,"DOS surface preview must rotate");
        std::set<unsigned> dosShades;
        for (auto color:dosA) if (color>=PreviewRed) dosShades.insert(color);
        check(dosShades.size()>=4,"DOS surface preview must use lit red material shades");
        save(std::filesystem::path(argv[2])/("dos-preview-"+std::to_string(level+1)+".ppm"),dosA);
        TrackPreview nativePreview;
        const auto firstNative=nativePreview.render(level,*mesh,game.level().surfacePeriod,0,144,96);
        const auto rotatedNative=nativePreview.render(level,*mesh,game.level().surfacePeriod,2,144,96);
        check(firstNative!=rotatedNative,"lit surface preview must rotate");
        std::set<unsigned> reds;
        for (std::size_t p=0;p<firstNative.size();p+=4)
            if (firstNative[p]>firstNative[p+1]*2 && firstNative[p]>firstNative[p+2]*2)
                reds.insert(firstNative[p]);
        std::ofstream nativeOut(std::filesystem::path(argv[2])/("native-preview-"+std::to_string(level+1)+".ppm"),std::ios::binary);
        nativeOut<<"P6\n144 96\n255\n";
        for (std::size_t p=0;p<firstNative.size();p+=4) {
            nativeOut.put(firstNative[p]); nativeOut.put(firstNative[p+1]); nativeOut.put(firstNative[p+2]);
        }
        nativeOut.close();
        check(reds.size()>12,"native preview must have smooth red lighting");
        Game preview=game;
        preview.act(Action::PreviousLevel);
        preview.act(Action::NextLevel);
        Frame previewA{},previewB{};
        IndexedCanvas previewCanvasA(previewA.data(),width),previewCanvasB(previewB.data(),width);
        drawScene(previewCanvasA,preview,*mesh,buildRingShapes(preview.level()),Controls::Windows,DrawMode::Lit,0);
        drawScene(previewCanvasB,preview,*mesh,buildRingShapes(preview.level()),Controls::Windows,DrawMode::Lit,2);
        check(previewA!=previewB,"ready track preview must rotate independently of simulation");
        save(std::filesystem::path(argv[2]) / ("preview-"+std::to_string(level+1)+".ppm"),previewA);
        auto coverageGame=game;
        for (int step=0;step<12;++step) {
            const auto coverage=render(coverageGame,*mesh,DrawMode::Lit);
            for (int y=28;y<179;++y)
                check(coverage[y*width]!=Void && coverage[y*width+width-1]!=Void,
                      "near tunnel walls must cover both viewport edges");
            const double until=coverageGame.timeLimitSeconds()*(step+1)/12;
            while (coverageGame.state()==State::Running && coverageGame.elapsedSeconds()<until) {
                const double target=coverageGame.passed()<coverageGame.level().gateCount ?
                    coverageGame.level().gates[coverageGame.passed()].angle : coverageGame.angle();
                const double delta=angleDelta(coverageGame.angle(),target);
                const double speed=validationSpeedForLevel(level);
                coverageGame.advance(8333334,delta>1 ? 1 : delta<-1 ? -1 : 0,
                                     coverageGame.speed()<speed ? 1 : coverageGame.speed()>speed ? -1 : 0);
            }
        }
        save(std::filesystem::path(argv[2]) / ("course-" + std::to_string(level+1) + ".ppm"), render(game, *mesh, DrawMode::Lit));
        if (level >= 5) {
            double previous = 0;
            for (unsigned i = 0; i < game.level().gateCount; ++i) {
                check(visibility::fair(*mesh, game.level(), game.level().gates[i], previous, validationSpeedForLevel(level), .2),
                      "corner hides a gap until too late to steer");
                previous = game.level().gates[i].angle;
            }
        }
        if (level == 5) {
            save(std::filesystem::path(argv[2]) / "serpent-flat.ppm", render(game, *mesh, DrawMode::Flat));
            save(std::filesystem::path(argv[2]) / "serpent-wire.ppm", render(game, *mesh, DrawMode::Wireframe));
        }
        game.act(Action::NextLevel);
        game.act(Action::Start);
    }
}
