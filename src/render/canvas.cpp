#include "render/canvas.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace phase {
namespace {

using Glyph = std::array<std::uint8_t, 7>;
constexpr Glyph letters[] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {31,4,4,4,4,4,31},
    {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
};
constexpr Glyph digits[] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
};

Glyph glyph(char ch) {
    if (ch >= 'A' && ch <= 'Z') return letters[ch - 'A'];
    if (ch >= '0' && ch <= '9') return digits[ch - '0'];
    switch (ch) {
    case '%': return {17,18,2,4,8,9,17};
    case '/': return {1,1,2,4,8,16,16};
    case '-': return {0,0,0,31,0,0,0};
    case '+': return {0,4,4,31,4,4,0};
    case '.': return {0,0,0,0,0,6,6};
    case ':': return {0,6,6,0,6,6,0};
    default: return {};
    }
}

float xAt(Point a, Point b, float y) {
    return a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
}

}

void Canvas::quad(Point a, Point b, Point c, Point d, Color color) {
    triangle(a, b, c, color);
    triangle(a, c, d, color);
}

void Canvas::line(Point a, Point b, float thickness, Color color) {
    const Point delta{b.x - a.x, b.y - a.y};
    const float len = std::max(std::abs(delta.x), std::abs(delta.y));
    if (len < .2f) return;
    const Point offset{-delta.y * thickness / (2 * len), delta.x * thickness / (2 * len)};
    quad({a.x + offset.x, a.y + offset.y}, {b.x + offset.x, b.y + offset.y},
         {b.x - offset.x, b.y - offset.y}, {a.x - offset.x, a.y - offset.y}, color);
}

void Canvas::text(int x, int y, std::string_view value, Color color, int scale) {
    for (char ch : value) {
        const auto shape = glyph(ch);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (shape[row] & (16 >> col))
                    rect(x + scale * col, y + scale * row, scale, scale, color);
            }
        }
        x += 6 * scale;
    }
}

void Canvas::centered(int y, std::string_view value, Color color, int scale) {
    text((width - (static_cast<int>(value.size()) * 6 - 1) * scale) / 2, y, value, color, scale);
}

void IndexedCanvas::rect(int x, int y, int w, int h, Color color) {
    const int left = std::max(x, 0), right = std::min(x + w, width);
    if (right <= left) return;
    for (int row = std::max(y, 0); row < std::min(y + h, height); ++row)
        std::memset(pixels_ + row * pitch_ + left, color, right - left);
}

void IndexedCanvas::triangle(Point a, Point b, Point c, Color color) {
    if (a.y > b.y) std::swap(a, b);
    if (b.y > c.y) std::swap(b, c);
    if (a.y > b.y) std::swap(a, b);
    const int first = std::max(0, static_cast<int>(std::ceil(a.y - .5f)));
    const int last = std::min(height, static_cast<int>(std::ceil(c.y - .5f)));
    for (int row = first; row < last; ++row) {
        const float y = row + .5f;
        const float x1 = xAt(a, c, y);
        const float x2 = y < b.y ? xAt(a, b, y) : xAt(b, c, y);
        const int left = std::max(0, static_cast<int>(std::ceil(std::min(x1, x2) - .5f)));
        const int right = std::min(width, static_cast<int>(std::ceil(std::max(x1, x2) - .5f)));
        if (right > left) std::memset(pixels_ + row * pitch_ + left, color, right - left);
    }
}

void IndexedCanvas::smoothTriangle(Point a,Point b,Point c,Color base,float sa,float sb,float sc) {
    const auto edge=[](Point p,Point q,float x,float y) { return (x-p.x)*(q.y-p.y)-(y-p.y)*(q.x-p.x); };
    const float area=edge(a,b,c.x,c.y);
    if (std::abs(area)<1e-8f) return;
    const int first=std::max(0,static_cast<int>(std::ceil(std::min({a.y,b.y,c.y})-.5f)));
    const int last=std::min(height,static_cast<int>(std::ceil(std::max({a.y,b.y,c.y})-.5f)));
    for (int y=first;y<last;++y) {
        float left=static_cast<float>(width),right=0;
        for (auto pair:{std::pair<Point,Point>{a,b},{b,c},{c,a}}) {
            if ((pair.first.y>y+.5f)!=(pair.second.y>y+.5f)) {
                const float x=xAt(pair.first,pair.second,y+.5f);
                left=std::min(left,x); right=std::max(right,x);
            }
        }
        const int x0=std::max(0,static_cast<int>(std::ceil(left-.5f)));
        const int x1=std::min(width,static_cast<int>(std::ceil(right-.5f)));
        float shade=sc+(sa-sc)*edge(b,c,x0+.5f,y+.5f)/area+(sb-sc)*edge(c,a,x0+.5f,y+.5f)/area;
        const float delta=((sa-sc)*(c.y-b.y)+(sb-sc)*(a.y-c.y))/area;
        for (int x=x0;x<x1;++x,shade+=delta) {
            const int bank=std::clamp(static_cast<int>((shade-.45f)/.38f+.5f),0,5)+1;
            pixels_[y*pitch_+x]=static_cast<std::uint8_t>(base+bank*BaseCount);
        }
    }
}

}
