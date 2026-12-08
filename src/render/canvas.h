#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace phase {

inline constexpr int width = 320;
inline constexpr int height = 200;

struct Point { float x, y; };
struct RGB { std::uint8_t r, g, b; };

enum Color : std::uint8_t {
    Void, Wall0, Wall1, Rib, Seam, Panel, Edge, Muted, White, Cyan, CyanDim,
    Amber, AmberDark, AmberLight, Red, Green, Violet, Purple,
    TealWall, TealPanel, TealRib, PlumWall, PlumPanel, BronzeWall, BronzePanel, BronzeRib,
    IndigoWall, IndigoPanel, IndigoRib, BaseCount, PreviewRed = BaseCount * 7,
    FontShade = PreviewRed + 32, Count = FontShade + 18
};

inline constexpr std::array<RGB, BaseCount> basePalette{{
    {5, 7, 18}, {12, 17, 36}, {16, 24, 49}, {28, 49, 80}, {35, 69, 98},
    {10, 14, 30}, {45, 59, 92}, {158, 177, 201}, {244, 249, 255},
    {92, 250, 232}, {36, 124, 132}, {252, 144, 73}, {157, 59, 68},
    {255, 213, 141}, {252, 100, 112}, {151, 252, 145}, {196, 169, 255}, {68, 51, 120},
    {7, 26, 31}, {12, 41, 47}, {29, 86, 93},
    {24, 15, 40}, {40, 23, 61},
    {31, 17, 26}, {48, 25, 30}, {107, 57, 57},
    {18, 19, 46}, {30, 31, 68}, {66, 75, 135}
}};

inline constexpr std::array<Color,6> fontColors{{White,Muted,Cyan,Red,Green,AmberLight}};

inline constexpr auto palette = [] {
    std::array<RGB, Count> result{};
    for (unsigned bank = 0; bank < 7; ++bank) {
        const float factor = bank == 0 ? 1.0f : .45f + .38f * (bank - 1);
        for (unsigned i = 0; i < BaseCount; ++i) {
            const auto scale = [=](unsigned channel) {
                const unsigned value = static_cast<unsigned>(channel * factor);
                return static_cast<std::uint8_t>(value > 255 ? 255 : value);
            };
            result[bank * BaseCount + i] = {scale(basePalette[i].r), scale(basePalette[i].g), scale(basePalette[i].b)};
        }
    }
    for (unsigned i=0;i<32;++i) {
        const float t=i/31.0f;
        const float highlight=t>.8f ? (t-.8f)*5 : 0;
        result[PreviewRed+i]={static_cast<std::uint8_t>(16+239*t),
            static_cast<std::uint8_t>(3+150*highlight*highlight),
            static_cast<std::uint8_t>(6+130*highlight*highlight)};
    }
    for (unsigned c=0;c<fontColors.size();++c) {
        const auto ink=basePalette[fontColors[c]], bg=basePalette[Panel];
        for (unsigned a=1;a<4;++a) {
            result[FontShade+c*3+a-1]={
                static_cast<std::uint8_t>((ink.r*a+bg.r*(4-a)+2)/4),
                static_cast<std::uint8_t>((ink.g*a+bg.g*(4-a)+2)/4),
                static_cast<std::uint8_t>((ink.b*a+bg.b*(4-a)+2)/4)};
        }
    }
    return result;
}();
static_assert(Count <= 256, "VGA palette overflow");

class Canvas {
public:
    virtual ~Canvas() = default;
    virtual bool nativePreview() const { return false; }
    virtual void triangle(Point a, Point b, Point c, Color color) = 0;
    virtual void smoothTriangle(Point a,Point b,Point c,Color base,float sa,float sb,float sc) = 0;
    virtual void rect(int x, int y, int w, int h, Color color) = 0;
    void quad(Point a, Point b, Point c, Point d, Color color);
    void line(Point a, Point b, float width, Color color);
    static int textWidth(std::string_view value, float scale = 1);
    virtual void text(int x, int y, std::string_view value, Color color, float scale = 1);
    void centered(int y, std::string_view value, Color color, float scale = 1);
};

class IndexedCanvas final : public Canvas {
public:
    IndexedCanvas(void* pixels, int pitch, bool externalPreview = false)
        : pixels_(static_cast<std::uint8_t*>(pixels)), pitch_(pitch), externalPreview_(externalPreview) {}
    bool nativePreview() const override { return externalPreview_; }
    void triangle(Point a, Point b, Point c, Color color) override;
    void smoothTriangle(Point a,Point b,Point c,Color base,float sa,float sb,float sc) override;
    void rect(int x, int y, int w, int h, Color color) override;
private:
    std::uint8_t* pixels_;
    int pitch_;
    bool externalPreview_;
};

}
