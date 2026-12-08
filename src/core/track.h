#pragma once
#include "core/surface.h"
#include "game/pacing.h"
#include <cmath>
#include <array>
#include <algorithm>

namespace phase {
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 operator*(Vec3 a, double s) { return {a.x*s,a.y*s,a.z*s}; }
inline double dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline Vec3 unit(Vec3 a) { return a*(1/std::sqrt(dot(a,a))); }

inline bool trackClosed(unsigned level) { return level >= 5; }
inline const char* trackChapter(unsigned level) {
    constexpr const char* names[] = {"I  FIRST BENDS", "II  SPATIAL LOOPS", "III  BRAIDS",
        "IV  TORUS KNOTS", "V  HARMONIC KNOTS", "VI  LABYRINTHS"};
    return names[level/5];
}
inline Vec3 trackCurve(unsigned level, double u) {
    const unsigned group = level/5, variant = level%5;
    const double n = variant+1;
    if (group == 0) {
        switch (variant) {
        case 0: return {0,0,u};
        case 1: return {.35*std::sin(u),0,u};
        case 2: return {0,.45*std::sin(u),u};
        case 3: return {.4*std::sin(u),.25*std::sin(2*u),u};
        default: return {.45*std::cos(u),.45*std::sin(u),u};
        }
    }
    if (group == 1) {
        switch (variant) {
        case 0: return {std::cos(u),0,std::sin(u)};
        case 1: return {std::cos(u),.25*std::sin(2*u),std::sin(u)};
        case 2: return {std::cos(u),.35*std::sin(3*u),std::sin(u)};
        case 3: return {std::sin(u),.35*std::cos(u),.5*std::sin(2*u)};
        default: return {(1+.25*std::cos(3*u))*std::cos(u),.3*std::sin(3*u),
                         (1+.25*std::cos(3*u))*std::sin(u)};
        }
    }
    const double p = group == 2 ? 1 : group == 3 ? 2 : group == 4 ? 3 : 4;
    constexpr int harmonicWindings[]={5,7,8,10,11};
    const double q = group == 2 ? n+2 : group == 3 ? 2*n+1 : group == 4 ? harmonicWindings[variant] : 2*n+3;
    const double twist = group >= 4 ? .10*std::sin((q+2)*u) : 0;
    const double r = 1+.30*std::cos(q*u)+twist;
    return {r*std::cos(p*u),.38*std::sin(q*u)+(group==5 ? .10*std::sin((q-2)*u) : 0),
            r*std::sin(p*u)};
}
struct TrackFrame {
    Vec3 center, right, down, forward;
    Vec3 point(double x, double y) const { return center+right*x+down*y; }
};
// Arc-length lookup and parallel transport avoid speed changes and frame flips
// at inflections. Tables are built once; no trigonometry is needed per vertex.
struct TrackTable {
    static constexpr int samples = 2048;
    std::array<Vec3,samples+1> centers{}, rights{}, forwards{};
    std::array<double,samples+1> lengths{};
    bool ready = false;
    void build(unsigned level) {
        constexpr double tau = 6.283185307179586;
        for (int i=0;i<=samples;++i) {
            const double u=tau*i/samples;
            centers[i]=trackCurve(level,u);
            forwards[i]=unit(trackCurve(level,u+.0001)-trackCurve(level,u-.0001));
            if (i) {
                const auto d=centers[i]-centers[i-1];
                lengths[i]=lengths[i-1]+std::sqrt(dot(d,d));
                const auto axis=cross(forwards[i-1],forwards[i]);
                const auto r=rights[i-1];
                const auto rotated=r+cross(axis,r)+cross(axis,cross(axis,r))*(1/(1+dot(forwards[i-1],forwards[i])));
                rights[i]=unit(rotated-forwards[i]*dot(rotated,forwards[i]));
            } else {
                const auto up=std::abs(forwards[i].y)<.9 ? Vec3{0,1,0} : Vec3{1,0,0};
                rights[i]=unit(cross(up,forwards[i]));
            }
        }
        const double roll=std::atan2(dot(cross(rights[samples],rights[0]),forwards[0]),dot(rights[samples],rights[0]));
        for (int i=0;i<=samples;++i) {
            const double a=roll*lengths[i]/lengths[samples];
            rights[i]=rights[i]*std::cos(a)+cross(forwards[i],rights[i])*std::sin(a);
        }
        ready=true;
    }
};
inline const TrackTable& trackTable(unsigned level) {
    static std::array<TrackTable,30> tables{};
    auto& table=tables[level];
    if (!table.ready) table.build(level);
    return table;
}
inline double courseSeconds(unsigned level) { return static_cast<double>(courseTicks(level))/simulationTicksPerSecond; }
inline double trackRadius(unsigned level) {
    if (trackClosed(level)) return courseSeconds(level)*8.0/trackTable(level).lengths[TrackTable::samples];
    return 28+level*1.6;
}
inline double trackLength(unsigned level) {
    return trackTable(level).lengths[TrackTable::samples]*trackRadius(level);
}
inline TrackFrame trackFrame(unsigned level, double distance, double /*period*/) {
    const auto& t=trackTable(level);
    const double radius=trackRadius(level), length=t.lengths[TrackTable::samples];
    const double lap=std::floor(distance/(radius*length));
    const double s=distance/radius-lap*length;
    auto it=std::upper_bound(t.lengths.begin(),t.lengths.end(),s);
    const int i=std::clamp(static_cast<int>(it-t.lengths.begin())-1,0,TrackTable::samples-1);
    const double mix=(s-t.lengths[i])/(t.lengths[i+1]-t.lengths[i]);
    const auto interpolate=[&](const auto& points) { return points[i]*(1-mix)+points[i+1]*mix; };
    const auto f=unit(interpolate(t.forwards));
    const auto r0=interpolate(t.rights);
    const auto r=unit(r0-f*dot(r0,f));
    const auto shift=(t.centers[TrackTable::samples]-t.centers[0])*lap;
    return {(interpolate(t.centers)+shift)*radius,r,cross(f,r),f};
}
inline Vec3 trackCenter(unsigned level,double distance,double period) { return trackFrame(level,distance,period).center; }
}
