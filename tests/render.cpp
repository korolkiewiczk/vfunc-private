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
    check(initialShapes[0].gap != retryShapes[0].gap && initialFrame != retryFrame,
          "renderer must use the current attempt's randomized openings");
    save(std::filesystem::path(argv[2]) / "gaps-first.ppm",initialFrame);
    save(std::filesystem::path(argv[2]) / "gaps-retry.ppm",retryFrame);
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
