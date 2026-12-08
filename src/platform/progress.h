#pragma once
#include "game/progress.h"
namespace phase {
Progress loadProgress();
bool saveProgress(const Progress& progress);
}
