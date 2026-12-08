// Unpackaged font acceptance: actual desktop renderer with an in-memory SDL
// surface. Opens no windows and never accesses the player's configuration.
#define SDL_MAIN_HANDLED
#include "../src/platform/main.cpp"
#undef main
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
namespace phase {
Config loadConfig() { return {}; }
bool saveConfig(const Config&) { return true; }
Progress loadProgress() { return {}; }
bool saveProgress(const Progress&) { return true; }
}
void check(bool good,const char* message) {
    if (!good) { std::cerr<<message<<": "<<SDL_GetError()<<'\n'; std::exit(1); }
}
int main(int argc,char** argv) {
    check(argc==3,"assets/output arguments required");
    SDL_SetMainReady();
    check(SDL_Init(0),"SDL initializes without video/audio");
    std::ifstream input(std::filesystem::path(argv[1])/"TUNNEL.TXT");
    const std::string source{std::istreambuf_iterator<char>(input),{}};
    const auto mesh=sampleSurface(source,surfaceSides,surfaceRows);
    check(mesh.has_value(),"font preview mesh loads");
    for (int scale:{1,4}) {
        auto* surface=SDL_CreateSurface(width*scale,height*scale,SDL_PIXELFORMAT_RGBA32);
        check(surface,"preview surface exists");
        {
            App app;
            app.renderer=SDL_CreateSoftwareRenderer(surface);
            check(app.renderer,"software renderer exists");
            app.meshes[0]=*mesh;
            app.config.tutorialComplete=true;
            for (int help=0;help<2;++help) {
                check(app.draw(),"desktop alpha-atlas drawing succeeds");
                const auto name=std::string(help ? "font-help-native-" : "font-ready-native-")+std::to_string(scale)+"x.bmp";
                check(SDL_SaveBMP(surface,(std::filesystem::path(argv[2])/name).string().c_str()),"preview saved");
                app.game.act(Action::Help);
            }
            app.config.records[0]={12500,143500,3};
            check(app.draw(),"ready panel with a personal record draws");
            const auto bestName="font-best-native-"+std::to_string(scale)+"x.bmp";
            check(SDL_SaveBMP(surface,(std::filesystem::path(argv[2])/bestName).string().c_str()),"record preview saved");
            std::ifstream ellipseFile(std::filesystem::path(argv[1])/"ELLIPSE.TXT");
            const std::string ellipseSource{std::istreambuf_iterator<char>(ellipseFile),{}};
            const auto ellipse=sampleSurface(ellipseSource,surfaceSides,surfaceRows);
            check(ellipse.has_value(),"ellipse preview mesh loads");
            app.meshes[1]=*ellipse;
            app.game.selectLevel(1);
            check(app.draw(),"compact map caption draws");
            const auto ellipseName="font-map-caption-native-"+std::to_string(scale)+"x.bmp";
            check(SDL_SaveBMP(surface,(std::filesystem::path(argv[2])/ellipseName).string().c_str()),"map caption preview saved");
            app.game.act(Action::Start);
            while (app.game.state()==State::Running) app.game.advance(250000000,0);
            check(app.game.state()==State::Failed && !app.game.timedOut(),"collision fixture reaches ring impact");
            check(app.draw(),"collision advice draws inside panel");
            const auto collisionName="font-collision-native-"+std::to_string(scale)+"x.bmp";
            check(SDL_SaveBMP(surface,(std::filesystem::path(argv[2])/collisionName).string().c_str()),"collision preview saved");
        }
        SDL_DestroySurface(surface);
    }
    SDL_Quit();
}
