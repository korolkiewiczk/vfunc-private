#pragma once

#include "core/surface.h"
#include "game/game.h"
#include "game/config.h"
#include "render/canvas.h"

namespace phase {

inline constexpr int wallSides = 24;
inline constexpr int surfaceSides = 48;
inline constexpr int surfaceRows = 48;
inline constexpr int ringSegments = 28;
inline constexpr int gapSegments = 8;

struct RingShape {
    std::array<float, ringSegments + 1> hazard;
    std::array<float, gapSegments + 1> gap;
};

using RingShapes = std::array<RingShape, maxGates>;
enum class DrawMode { Smooth, Lit, Flat, Wireframe };
enum class Controls { Windows, Dos, Web };
RingShapes buildRingShapes(const Level& level);
void drawScene(Canvas& canvas, const Game& game, const Mesh& tunnel, const RingShapes& rings, Controls controls, DrawMode mode = DrawMode::Smooth, double animationSeconds = 0, bool mouseEnabled = true, const Config* config = nullptr, int tutorialPage = 0);

}

