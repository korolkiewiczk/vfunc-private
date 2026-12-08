#pragma once
#include "game/progress.h"
#include "game/config.h"
namespace phase {
Config loadConfig();
bool saveConfig(const Config& config);
Progress loadProgress();
bool saveProgress(const Progress& progress);
}
