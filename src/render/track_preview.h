#pragma once
#include "core/surface.h"
#include "render/canvas.h"
#include <cstdint>
#include <vector>

namespace phase {
// Native-resolution, supersampled RGB preview with a depth buffer.
class TrackPreview {
public:
    explicit TrackPreview(bool lowDetail=false) : lowDetail_(lowDetail) {}
    const std::vector<std::uint8_t>& render(unsigned level, const Mesh& section,
                                          double period, double seconds, int width, int height);
    void drawIndexed(Canvas& canvas,unsigned level,const Mesh& section,double period,double seconds,int x=142,int y=88);
private:
    bool lowDetail_;
    unsigned cachedLevel_ = 100;
    std::vector<Vec3> positions_, normals_;
    std::vector<std::uint8_t> pixels_;
};
}
