#pragma once
#include "core/surface.h"
#include "core/track.h"
#include "game/game.h"
#include <cmath>

namespace visibility {
using namespace phase;
struct XY { double x, y; };
inline XY vertex(const Mesh& mesh, double z, double period, int col) {
    const double row = z * mesh.along / period;
    const int whole = static_cast<int>(row), index = whole % mesh.along;
    const auto a = mesh.at(index, col), b = mesh.at(index + 1, col);
    return {a.x + (b.x-a.x)*(row-whole), a.y + (b.y-a.y)*(row-whole)};
}
inline XY center(const Mesh& mesh, double z, double period) {
    XY result{};
    for (int col=0;col<mesh.around;++col) {
        const auto p=vertex(mesh,z,period,col);
        result.x+=p.x/mesh.around; result.y+=p.y/mesh.around;
    }
    return result;
}
inline bool visible(const Mesh& mesh, double period, double cameraZ, double gateZ, double angle, double fraction, unsigned level = 0) {
    if (cameraZ < 0) return false;
    const auto origin=center(mesh,cameraZ,period),gc=center(mesh,gateZ,period);
    const double column=wrapAngle(270-angle)*mesh.around/360;
    const int col=static_cast<int>(column);
    const auto a=vertex(mesh,gateZ,period,col),b=vertex(mesh,gateZ,period,col+1);
    const XY target{gc.x+fraction*(a.x+(b.x-a.x)*(column-col)-gc.x),
                    gc.y+fraction*(a.y+(b.y-a.y)*(column-col)-gc.y)};
    const auto start = trackFrame(level,cameraZ,period).point(origin.x,origin.y);
    const auto end = trackFrame(level,gateZ,period).point(target.x,target.y);
    const auto ray = end-start;
    for (int step=1;step<40;++step) {
        const double t=step/40.0,z=cameraZ+(gateZ-cameraZ)*t;
        const auto frame = trackFrame(level,z,period);
        const double denominator = dot(ray,frame.forward);
        if (denominator <= 1e-8) return false;
        const double intersection = dot(frame.center-start,frame.forward)/denominator;
        if (intersection < 0 || intersection > 1) return false;
        const auto local = start+ray*intersection-frame.center;
        const XY point{dot(local,frame.right),dot(local,frame.down)};
        bool inside=false;
        auto prev=vertex(mesh,z,period,0);
        for (int i=1;i<=mesh.around;++i) {
            const auto next=vertex(mesh,z,period,i);
            if ((prev.y>point.y)!=(next.y>point.y) &&
                point.x<(next.x-prev.x)*(point.y-prev.y)/(next.y-prev.y)+prev.x) inside=!inside;
            prev=next;
        }
        if (!inside) return false;
    }
    return true;
}
inline bool fair(const Mesh& mesh,const Level& level,const Gate& gate,double previous, double speed = 1, double reaction = .3) {
    unsigned index = 0;
    while (index+1 < levelCount && levels[index].surface != level.surface) ++index;
    const double required=std::abs(angleDelta(previous,gate.angle))/240+reaction;
    const double gateZ=4+gate.tick*trackSpeed/ticksPerSecond;
    for (double warning=0;warning<=required+.04;warning+=.04) {
        const double cameraZ=gateZ-4-warning*trackSpeed*speed;
        if (gateZ-cameraZ > 35.5) return false;
        if (!visible(mesh,level.surfacePeriod,cameraZ,gateZ,gate.angle,.9,index)) return false;
        // At least one cyan edge of the opening must be visible as well.
        if (!visible(mesh,level.surfacePeriod,cameraZ,gateZ,gate.angle-gate.halfGap,.86,index) &&
            !visible(mesh,level.surfacePeriod,cameraZ,gateZ,gate.angle+gate.halfGap,.86,index)) return false;
    }
    return true;
}
}
