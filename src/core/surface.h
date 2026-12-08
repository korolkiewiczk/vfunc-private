#pragma once

#include <optional>
#include <string_view>
#include <vector>

namespace phase {

struct Vec3 { double x, y, z; };

struct Mesh {
    int around, along;
    std::vector<Vec3> vertices;

    const Vec3& at(int ring, int column) const { return vertices[ring * (around + 1) + column]; }
};

std::optional<Mesh> sampleSurface(std::string_view bytes, int around, int along);

}
