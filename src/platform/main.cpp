#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "render/scene.h"
#include "platform/progress.h"
#include "render/track_preview.h"
#ifndef __DJGPP__
#include "render/tex_font.h"
#include "render/tex_font_atlas.h"
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace phase;

namespace {

#ifdef __EMSCRIPTEN__
constexpr Controls controls = Controls::Web;
#elif defined(__DJGPP__)
constexpr Controls controls = Controls::Dos;
#else
constexpr Controls controls = Controls::Windows;
#endif
constexpr bool web = controls == Controls::Web;

#ifndef __DJGPP__
class GeometryCanvas final : public Canvas {
public:
    GeometryCanvas() { vertices.reserve(32000); labels.reserve(512); }
    bool nativePreview() const override { return true; }

    void triangle(Point a, Point b, Point c, Color color) override {
        const auto [r, g, bChannel] = palette[color];
        const SDL_FColor shade{r / 255.0f, g / 255.0f, bChannel / 255.0f, 1};
        for (const Point p : {a, b, c}) vertices.push_back({{p.x, p.y}, shade, {}});
    }
    void smoothTriangle(Point a,Point b,Point c,Color base,float sa,float sb,float sc) override {
        const auto color=basePalette[base];
        const auto vertex=[&](Point point,float shade) {
            vertices.push_back({{point.x,point.y},
                {std::min(1.0f,color.r/255.0f*shade),std::min(1.0f,color.g/255.0f*shade),
                 std::min(1.0f,color.b/255.0f*shade),1}, {}});
        };
        vertex(a,sa); vertex(b,sb); vertex(c,sc);
    }

    void rect(int x, int y, int w, int h, Color color) override {
        if (w <= 0 || h <= 0) return;
        const float left = static_cast<float>(x), top = static_cast<float>(y);
        quad({left, top}, {left + w, top}, {left + w, top + h}, {left, top + h}, color);
    }

    void text(int x,int y,std::string_view value,Color color,float scale=1) override {
        if (scale<=0) return;
        float pen=static_cast<float>(x);
        for (unsigned char ch:value) {
            const auto& glyph=texfont::glyph(ch);
            if (glyph.width) labels.push_back({
                {static_cast<float>(glyph.x),static_cast<float>(glyph.y),
                 static_cast<float>(glyph.width*texfont::factor),static_cast<float>(texfont::height*texfont::factor)},
                {pen,static_cast<float>(y),
                 static_cast<float>(glyph.width*scale),static_cast<float>(texfont::height*scale)},color});
            pen+=glyph.advance*scale;
        }
    }

    bool draw(SDL_Renderer* renderer) {
        int w,h;
        if (!SDL_GetRenderOutputSize(renderer,&w,&h)) return false;
        const float scale=std::min(w/static_cast<float>(width),h/static_cast<float>(height));
        const float left=(w-width*scale)*.5f,top=(h-height*scale)*.5f;
        for (auto& vertex:vertices) {
            vertex.position.x=left+vertex.position.x*scale;
            vertex.position.y=top+vertex.position.y*scale;
        }
        bool ok = SDL_RenderGeometry(renderer, nullptr, vertices.data(),
                                           static_cast<int>(vertices.size()), nullptr, 0);
        vertices.clear();
        if (!labels.empty() && ok) {
            if (!fontTexture) {
                fontTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,
                                              texfont::atlasWidth,texfont::atlasHeight);
                if (!fontTexture) { labels.clear(); return false; }
                std::vector<std::uint8_t> pixels(texfont::atlasWidth*texfont::atlasHeight*4,255);
                for (std::size_t i=0;i<sizeof(texfont::atlasAlpha);++i) pixels[i*4+3]=texfont::atlasAlpha[i];
                ok=SDL_UpdateTexture(fontTexture,nullptr,pixels.data(),texfont::atlasWidth*4) &&
                   SDL_SetTextureBlendMode(fontTexture,SDL_BLENDMODE_BLEND) &&
                   SDL_SetTextureScaleMode(fontTexture,SDL_SCALEMODE_LINEAR);
            }
            // HUD and overlay labels sit above the completed panel geometry.
            for (const auto& glyph:labels) {
                if (!ok) break;
                const auto color=palette[glyph.color];
                SDL_FRect destination{left+glyph.destination.x*scale,top+glyph.destination.y*scale,
                                      glyph.destination.w*scale,glyph.destination.h*scale};
                ok=SDL_SetTextureColorMod(fontTexture,color.r,color.g,color.b) &&
                   SDL_RenderTexture(renderer,fontTexture,&glyph.source,&destination);
            }
        }
        labels.clear();
        return ok;
    }

private:
    std::vector<SDL_Vertex> vertices;
    struct Label { SDL_FRect source,destination; Color color; };
    std::vector<Label> labels;
    // SDL_DestroyRenderer owns and releases its textures.
    SDL_Texture* fontTexture=nullptr;
};
#endif

class Sound {
public:
    Sound() {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
        const SDL_AudioSpec spec{SDL_AUDIO_S16, 1, 22050};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream_) return;
        for (std::size_t tone = 0; tone < notes_.size(); ++tone) {
            double phase = 0;
            const double start[] = {360, 660, 165, 440};
            const double end[] = {650, 1020, 52, 880};
            auto& note = notes_[tone];
            for (std::size_t i = 0; i < note.size(); ++i) {
                const double t = static_cast<double>(i) / note.size();
                phase += 6.283185307179586 * (start[tone] + (end[tone] - start[tone]) * t) / spec.freq;
                const double level = std::min(t * 40, 1.0) * (1 - t) * (1 - t);
                note[i] = static_cast<Sint16>(std::sin(phase) * level * 4500);
            }
        }
        SDL_ResumeAudioStreamDevice(stream_);
    }

    ~Sound() { SDL_DestroyAudioStream(stream_); }
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;

    void play(unsigned tone) {
        if (!stream_) return;
        auto& note = notes_[tone];
        SDL_ClearAudioStream(stream_);
        SDL_PutAudioStreamData(stream_, note.data(), static_cast<int>(note.size() * sizeof(Sint16)));
    }

private:
    SDL_AudioStream* stream_ = nullptr;
    std::array<std::array<Sint16, 4000>, 4> notes_{};
};

struct App {
    Game game;
    Progress progress;
    Config config;
    int tutorialPage=0;
    bool mouseEnabled=true;
    DrawMode drawMode = DrawMode::Smooth;
    std::array<Mesh, levelCount> meshes{};
    RingShapes rings{};
    std::uint64_t cachedPattern = 0;
    SDL_Window* window = nullptr;
    TrackPreview preview{controls==Controls::Dos};
#ifdef __DJGPP__
    SDL_Surface* surface = nullptr;
#else
    SDL_Renderer* renderer = nullptr;
    GeometryCanvas canvas;
    SDL_Texture* previewTexture = nullptr;
    int previewWidth=0,previewHeight=0;
#endif
    std::unique_ptr<Sound> sound;
    std::array<bool, SDL_SCANCODE_COUNT> keys{};
    bool left = false, right = false, faster = false, slower = false, focused = true, dirty = true;
    Uint64 clock = 0;
    Uint64 previewFrame = 0;

    ~App() {
        sound.reset();
#ifndef __DJGPP__
        SDL_DestroyTexture(previewTexture);
        SDL_DestroyRenderer(renderer);
#endif
        SDL_DestroyWindow(window);
    }

    void persistConfig() {
        config.mouse=mouseEnabled;
        config.drawMode=static_cast<int>(drawMode);
        if (!saveConfig(config)) SDL_Log("Could not save configuration: %s",SDL_GetError());
    }

    void syncMouse() {
        const bool capture=mouseEnabled && focused && game.state()==State::Running && !game.help();
        if (window && SDL_GetWindowRelativeMouseMode(window)!=capture)
            SDL_SetWindowRelativeMouseMode(window,capture);
        if (!capture) game.clearMouseMotion();
    }

    void chooseLevel(int direction) {
        if (game.state()!=State::Ready || game.help()) return;
        const int target=std::clamp(static_cast<int>(game.levelIndex())+direction,0,
                                    static_cast<int>(progress.startLevel()));
        if (target==static_cast<int>(game.levelIndex())) return;
        game.selectLevel(static_cast<unsigned>(target));
        tutorialPage=0;
        keys.fill(false);
        left=right=faster=slower=false;
        dirty=true;
        syncMouse();
    }

    void tick(Uint64 now) {
        constexpr Uint64 previewInterval=controls==Controls::Dos ? 100000000 : 33333333;
        if (focused && (game.state()==State::Ready || game.state()==State::Complete) && !game.help() && now/previewInterval != previewFrame) {
            previewFrame=now/previewInterval;
            dirty=true;
        }
        const auto before = game.state();
        const auto passed = game.passed();
        if (focused && before == State::Running && !game.help()) {
            const bool steerLeft = left || keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A];
            const bool steerRight = right || keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D];
            const bool accelerate = faster || keys[SDL_SCANCODE_UP];
            const bool decelerate = slower || keys[SDL_SCANCODE_DOWN];
            game.advance(now - clock, static_cast<int>(steerRight) - static_cast<int>(steerLeft),
                         static_cast<int>(accelerate) - static_cast<int>(decelerate));
            if (game.state()==State::Complete && progress.recordCompletion(game.levelIndex())) {
                if (!saveProgress(progress)) SDL_Log("Could not save campaign progress: %s",SDL_GetError());
            }
            if (game.state()==State::Complete) { config.record(game); persistConfig(); }
            if (game.state()!=before) syncMouse();
            if (sound && config.sound) {
                if (game.state() == State::Failed) sound->play(2);
                else if (game.state() == State::Complete) sound->play(3);
                else if (game.passed() != passed) sound->play(1);
            }
            dirty = true;
        }
        clock = now;
    }

    void suspend() {
        left = right = faster = slower = false;
        keys.fill(false);
        game.suspend();
        syncMouse();
        clock = SDL_GetTicksNS();
        dirty = true;
    }

    void action(Action action) {
        if (tutorialPage && action==Action::Pause && !game.help()) { tutorialPage=0; dirty=true; return; }
        if (action==Action::Start && game.state()==State::Ready && !game.help() &&
            game.levelIndex()==0 && !config.tutorialComplete) {
            if (tutorialPage<3) { ++tutorialPage; dirty=true; return; }
            tutorialPage=0;
        }
        if (action==Action::PreviousLevel || action==Action::NextLevel) tutorialPage=0;
        const auto previous = game.state();
        game.act(action);
        syncMouse();
        if (action == Action::PreviousLevel || action == Action::NextLevel) {
            keys.fill(false);
            left = right = faster = slower = false;
        }
        dirty = true;
        if (previous != State::Running && previous != State::Paused && game.state() == State::Running) {
            if (config.sound) {
                if (!sound) sound = std::make_unique<Sound>();
                sound->play(0);
            }
            clock = SDL_GetTicksNS();
        }
    }

    bool draw() {
        if (cachedPattern != game.patternRevision()) {
            rings = buildRingShapes(game.level());
            cachedPattern = game.patternRevision();
        }
        const bool nextPreview = game.state()==State::Complete && !game.campaignComplete();
        const bool showPreview = (game.state()==State::Ready && !game.help() && !tutorialPage) || nextPreview;
        const unsigned previewLevel = game.levelIndex() + (nextPreview ? 1 : 0);
        const int previewX = nextPreview ? 220 : 142;
        const int previewY = nextPreview ? 100 : 88;
#ifdef __DJGPP__
        if (!SDL_LockSurface(surface)) return false;
        IndexedCanvas canvas(surface->pixels, surface->pitch,true);
        drawScene(canvas, game, meshes[game.levelIndex()], rings, controls, drawMode, clock/1e9,mouseEnabled,&config,tutorialPage);
        if (showPreview)
            preview.drawIndexed(canvas,previewLevel,meshes[previewLevel],levels[previewLevel].surfacePeriod,clock/1e9,previewX,previewY);
        SDL_UnlockSurface(surface);
        return SDL_UpdateWindowSurface(window);
#else
        if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) || !SDL_RenderClear(renderer)) return false;
        drawScene(canvas, game, meshes[game.levelIndex()], rings, controls, drawMode, clock/1e9,mouseEnabled,&config,tutorialPage);
        if (!canvas.draw(renderer)) return false;
        if (showPreview) {
            int w,h;
            if (!SDL_GetRenderOutputSize(renderer,&w,&h)) return false;
            const float scale=std::min(w/static_cast<float>(width),h/static_cast<float>(height));
            const int pw=std::max(1,static_cast<int>(std::round(36*scale)));
            const int ph=std::max(1,static_cast<int>(std::round(24*scale)));
            if (!previewTexture || pw!=previewWidth || ph!=previewHeight) {
                SDL_DestroyTexture(previewTexture);
                previewTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,pw,ph);
                if (!previewTexture) return false;
                SDL_SetTextureScaleMode(previewTexture,SDL_SCALEMODE_LINEAR);
                previewWidth=pw; previewHeight=ph;
            }
            const auto& pixels=preview.render(previewLevel,meshes[previewLevel],levels[previewLevel].surfacePeriod,clock/1e9,pw,ph);
            if (!SDL_UpdateTexture(previewTexture,nullptr,pixels.data(),pw*4)) return false;
            const SDL_FRect destination{(w-width*scale)*.5f+previewX*scale,(h-height*scale)*.5f+previewY*scale,
                                        static_cast<float>(pw),static_cast<float>(ph)};
            if (!SDL_RenderTexture(renderer,previewTexture,nullptr,&destination)) return false;
        }
        return SDL_RenderPresent(renderer);
#endif
    }
};

#ifdef __EMSCRIPTEN__
App* activeApp = nullptr;
#endif

SDL_AppResult fail(App& app, const char* message) {
    SDL_Log("%s: %s", message, SDL_GetError());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "VFUNC: Phase Runner", message, app.window);
    return SDL_APP_FAILURE;
}

#ifndef __DJGPP__
int initialScale() {
    SDL_Rect bounds{};
    const SDL_DisplayID display = SDL_GetPrimaryDisplay();
    if (!SDL_GetDisplayUsableBounds(display, &bounds)) return 1;
    return std::clamp(std::min((bounds.w - 24) / width, (bounds.h - 72) / height), 1, 4);
}

bool setPresentation(App& app) {
    int w, h;
    if (!SDL_GetRenderOutputSize(app.renderer, &w, &h)) return false;
    return SDL_SetRenderLogicalPresentation(app.renderer,w,h,SDL_LOGICAL_PRESENTATION_DISABLED);
}
#endif

}

SDL_AppResult SDL_AppInit(void** state, int, char**) {
    auto app = std::make_unique<App>();
    SDL_SetAppMetadata("VFUNC: Phase Runner", "1.7.0", "org.vfunc.phase-runner");
#ifdef __DJGPP__
    SDL_SetHint(SDL_HINT_DOS_ALLOW_DIRECT_FRAMEBUFFER, "1");
    SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, "30");
#elif !defined(__EMSCRIPTEN__)
    SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, "60");
#endif
    if (!SDL_Init(SDL_INIT_VIDEO)) return fail(*app, "Could not initialize SDL3 video.");

    const char* base = SDL_GetBasePath();
    for (unsigned i = 0; i < levels.size(); ++i) {
        const auto& level = levels[i];
        const std::string path = std::string(base ? base : "") + level.surface;
        std::size_t size = 0;
        std::unique_ptr<void, decltype(&SDL_free)> bytes(SDL_LoadFile(path.c_str(), &size), SDL_free);
        if (!bytes) return fail(*app, ("Missing track: " + std::string(level.surface)).c_str());
        auto mesh = sampleSurface({static_cast<const char*>(bytes.get()), size}, surfaceSides, surfaceRows);
        if (!mesh) return fail(*app, ("Invalid track: " + std::string(level.surface)).c_str());
        app->meshes[i] = std::move(*mesh);
    }

    const Uint64 entropy = SDL_GetPerformanceCounter() ^ SDL_GetTicksNS();
    app->game = Game(static_cast<std::uint32_t>(entropy) ^ static_cast<std::uint32_t>(entropy >> 32));
    app->config=loadConfig();
    app->mouseEnabled=app->config.mouse;
    app->drawMode=static_cast<DrawMode>(app->config.drawMode);
    app->progress=loadProgress();
    app->game.selectLevel(app->progress.startLevel());

#ifdef __DJGPP__
    app->window = SDL_CreateWindow("VFUNC: Phase Runner", width, height, SDL_WINDOW_HIDDEN);
    if (!app->window) return fail(*app, "Could not open the VGA window.");
    int modeCount = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &modeCount);
    const SDL_DisplayMode* indexedMode = nullptr;
    for (int i = 0; i < modeCount; ++i) {
        const auto* mode = modes[i];
        if (mode->w == width && mode->h == height && mode->format == SDL_PIXELFORMAT_INDEX8) {
            indexedMode = mode;
            break;
        }
    }
    const bool modeSet = indexedMode && SDL_SetWindowFullscreenMode(app->window, indexedMode);
    SDL_free(modes);
    if (!modeSet || !SDL_SetWindowFullscreen(app->window, true) || !SDL_ShowWindow(app->window))
        return fail(*app, "Could not select VGA mode 13h.");
    SDL_HideCursor();
    app->surface = SDL_GetWindowSurface(app->window);
    if (!app->surface || app->surface->format != SDL_PIXELFORMAT_INDEX8 ||
        app->surface->w != width || app->surface->h != height)
        return fail(*app, "VGA 320x200 with an indexed surface is required.");
    std::array<SDL_Color, Count> colors{};
    for (unsigned i = 0; i < colors.size(); ++i)
        colors[i] = {palette[i].r, palette[i].g, palette[i].b, 255};
    auto* vgaPalette = SDL_CreateSurfacePalette(app->surface);
    if (!vgaPalette || !SDL_SetPaletteColors(vgaPalette, colors.data(), 0, Count))
        return fail(*app, "Could not set the VGA palette.");
#else
    const int scale = web ? 1 : initialScale();
    app->window = SDL_CreateWindow("VFUNC: Phase Runner", width * scale, height * scale,
                                  web ? 0 : SDL_WINDOW_RESIZABLE);
    if (!app->window) return fail(*app, "Could not open the game window.");
    app->renderer = SDL_CreateRenderer(app->window, web ? "opengles2" : nullptr);
    if (!app->renderer && web) app->renderer = SDL_CreateRenderer(app->window, nullptr);
    if (!app->renderer || !setPresentation(*app)) return fail(*app, "Could not initialize the renderer.");
    if (!web) SDL_SetRenderVSync(app->renderer, 1);
#endif
#ifndef __DJGPP__
    if (!web && app->config.fullscreen) SDL_SetWindowFullscreen(app->window,true);
#endif
    app->persistConfig();
    app->clock = SDL_GetTicksNS();
    *state = app.release();
#ifdef __EMSCRIPTEN__
    activeApp = static_cast<App*>(*state);
#endif
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* state, SDL_Event* event) {
    auto& app = *static_cast<App*>(state);
    switch (event->type) {
    case SDL_EVENT_QUIT: return SDL_APP_SUCCESS;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        app.focused = false;
        app.suspend();
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        app.focused = true;
        app.clock = SDL_GetTicksNS();
        app.syncMouse();
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (app.mouseEnabled && app.focused && app.game.state()==State::Running && !app.game.help()) {
            app.tick(SDL_GetTicksNS());
            app.game.mouseMotion(event->motion.xrel*.35);
            app.dirty=true;
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (app.focused && app.game.state()==State::Running && !app.game.help()) {
            app.tick(SDL_GetTicksNS());
            const int direction=event->wheel.direction==SDL_MOUSEWHEEL_FLIPPED ? -1 : 1;
            app.game.wheelSpeed(direction*static_cast<int>(std::clamp<Sint32>(event->wheel.integer_y,-16,16)));
            app.dirty=true;
        }
        break;
#ifndef __DJGPP__
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        if (!setPresentation(app)) return fail(app, "Could not resize the renderer.");
        app.dirty = true;
        break;
#endif
    case SDL_EVENT_WINDOW_EXPOSED:
        app.dirty = true;
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        const auto scan = event->key.scancode;
        if (scan <= SDL_SCANCODE_UNKNOWN || scan >= SDL_SCANCODE_COUNT) break;
        app.tick(SDL_GetTicksNS());
        app.keys[scan] = event->type == SDL_EVENT_KEY_DOWN;
        if (!app.keys[scan] || event->key.repeat || !app.focused) break;
        switch (scan) {
        case SDL_SCANCODE_LEFT:
        case SDL_SCANCODE_UP: app.chooseLevel(-1); break;
        case SDL_SCANCODE_RIGHT:
        case SDL_SCANCODE_DOWN: app.chooseLevel(1); break;
        case SDL_SCANCODE_N:
        case SDL_SCANCODE_M:
            if (event->key.mod & SDL_KMOD_CTRL)
                app.action(scan == SDL_SCANCODE_N ? Action::PreviousLevel : Action::NextLevel);
            break;
        case SDL_SCANCODE_TAB:
            app.drawMode = static_cast<DrawMode>((static_cast<int>(app.drawMode) + 1) % 4);
            app.persistConfig();
            app.dirty = true;
            break;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_SPACE: app.action(Action::Start); break;
        case SDL_SCANCODE_ESCAPE: app.action(Action::Pause); break;
        case SDL_SCANCODE_F1: app.action(Action::Help); break;
        case SDL_SCANCODE_F2:
            app.config.sound=!app.config.sound;
            if (!app.config.sound) app.sound.reset();
            else if (app.game.state()==State::Running) app.sound=std::make_unique<Sound>();
            app.persistConfig();
            app.dirty=true;
            break;
        case SDL_SCANCODE_F4:
            app.config.followCamera=!app.config.followCamera;
            app.persistConfig();
            app.dirty=true;
            break;
        case SDL_SCANCODE_F3:
            app.mouseEnabled=!app.mouseEnabled;
            app.persistConfig();
            app.game.clearMouseMotion();
            app.syncMouse();
            app.dirty=true;
            break;
        case SDL_SCANCODE_Q: if (!web) return SDL_APP_SUCCESS; break;
#ifndef __DJGPP__
        case SDL_SCANCODE_F11:
            if (!web) {
                SDL_SetWindowFullscreen(app.window, !(SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN));
                app.config.fullscreen=(SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN)!=0;
                app.persistConfig();
                setPresentation(app);
                app.dirty = true;
            }
            break;
#endif
        default: break;
        }
        break;
    }
    default: break;
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* state) {
    auto& app = *static_cast<App*>(state);
    app.tick(SDL_GetTicksNS());
    if (app.dirty) {
        if (!app.draw()) return fail(app, "Could not present the game frame.");
        app.dirty = false;
    }
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* state, SDL_AppResult) {
#ifdef __EMSCRIPTEN__
    activeApp = nullptr;
#endif
    delete static_cast<App*>(state);
}

#ifdef __EMSCRIPTEN__
extern "C" EMSCRIPTEN_KEEPALIVE void phase_input(int action, int down) {
    if (!activeApp) return;
    auto& app = *activeApp;
    app.tick(SDL_GetTicksNS());
    switch (action) {
    case 0: app.left = down && app.focused; break;
    case 1: app.right = down && app.focused; break;
    case 2: if (down) app.action(Action::Start); break;
    case 3: if (down) app.action(Action::Pause); break;
    case 4: if (down) app.action(Action::Help); break;
    case 5: app.suspend(); break;
    case 6: if (down && app.focused) app.action(Action::PreviousLevel); break;
    case 7: if (down && app.focused) app.action(Action::NextLevel); break;
    case 9: app.faster = down && app.focused; break;
    case 10: app.slower = down && app.focused; break;
    case 8:
        if (down && app.focused) {
            app.drawMode = static_cast<DrawMode>((static_cast<int>(app.drawMode) + 1) % 4);
            app.persistConfig();
            app.dirty = true;
        }
        break;
    }
}
#endif


