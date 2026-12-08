#include "platform/progress.h"
#include <SDL3/SDL.h>
#include <memory>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
EM_JS(int,readBrowserProgress,(),{
    try {
        const value=localStorage.getItem('vfunc.progress.v1');
        return value!==null && /^(0|[1-9][0-9]?)$/.test(value) ? Number(value) : 0;
    } catch (e) { return 0; }
});
EM_JS(int,writeBrowserProgress,(int completed),{
    try { localStorage.setItem('vfunc.progress.v1',String(completed)); return 1; }
    catch (e) { return 0; }
});
#endif
namespace phase {
namespace {
#ifndef __EMSCRIPTEN__
std::string configPath() {
    const char* base=SDL_GetBasePath();
    return std::string(base ? base : "")+"CONFIG.CFG";
}
std::string progressPath() {
#ifdef __DJGPP__
    const char* base=SDL_GetBasePath();
    return std::string(base ? base : "")+"PROGRESS.SAV";
#else
    std::unique_ptr<char,decltype(&SDL_free)> path(SDL_GetPrefPath("VFUNC","PhaseRunner"),SDL_free);
    return path ? std::string(path.get())+"progress.sav" : std::string{};
#endif
}
#endif
}
#ifdef __EMSCRIPTEN__
EM_JS(char*,readBrowserConfig,(),{
    try { return stringToNewUTF8(localStorage.getItem('vfunc.config.v1') || ""); }
    catch (e) { return 0; }
});
EM_JS(int,writeBrowserConfig,(const char* bytes),{
    try { localStorage.setItem('vfunc.config.v1',UTF8ToString(bytes)); return 1; }
    catch (e) { return 0; }
});
#endif
Config loadConfig() {
#ifdef __EMSCRIPTEN__
    std::unique_ptr<char,decltype(&SDL_free)> bytes(readBrowserConfig(),SDL_free);
    return bytes ? Config::decode(bytes.get()) : Config{};
#else
    const auto path=configPath();
    auto* file=SDL_IOFromFile(path.c_str(),"rb");
    if (!file) return {};
    char bytes[8193]{};
    const auto size=SDL_ReadIO(file,bytes,sizeof(bytes));
    SDL_CloseIO(file);
    return Config::decode(std::string(bytes,size));
#endif
}
bool saveConfig(const Config& config) {
    const auto bytes=config.encode();
#ifdef __EMSCRIPTEN__
    return writeBrowserConfig(bytes.c_str())!=0;
#else
    const auto path=configPath();
#ifdef __DJGPP__
    return SDL_SaveFile(path.c_str(),bytes.data(),bytes.size());
#else
    const auto temporary=path+".tmp";
    return SDL_SaveFile(temporary.c_str(),bytes.data(),bytes.size()) && SDL_RenamePath(temporary.c_str(),path.c_str());
#endif
#endif
}
Progress loadProgress() {
#ifdef __EMSCRIPTEN__
    const int value=readBrowserProgress();
    return Progress::decode("VFUNC_PROGRESS_1\n"+std::to_string(value)+"\n");
#else
    const auto path=progressPath();
    if (path.empty()) return {};
    auto* file=SDL_IOFromFile(path.c_str(),"rb");
    if (!file) return {};
    char buffer[65]{};
    const auto size=SDL_ReadIO(file,buffer,sizeof(buffer));
    SDL_CloseIO(file);
    return Progress::decode({buffer,size});
#endif
}
bool saveProgress(const Progress& progress) {
#ifdef __EMSCRIPTEN__
    return writeBrowserProgress(static_cast<int>(progress.completed()))!=0;
#else
    const auto path=progressPath();
    const auto bytes=progress.encode();
    if (path.empty()) return false;
#ifdef __DJGPP__
    return SDL_SaveFile(path.c_str(),bytes.data(),bytes.size());
#else
    const auto temporary=path.substr(0,path.size()-3)+"tmp";
    return SDL_SaveFile(temporary.c_str(),bytes.data(),bytes.size()) &&
           SDL_RenamePath(temporary.c_str(),path.c_str());
#endif
#endif
}
}
