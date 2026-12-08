#pragma once

namespace phase {
inline constexpr int simulationTicksPerSecond=120;
struct SpeedRatio { int numerator,denominator; };
// Linear ramps through maps 1=.6x, 10=1x, 20=2x and 30=3x.
inline constexpr SpeedRatio speedRatio(unsigned index) {
    return index<10 ? SpeedRatio{27+2*static_cast<int>(index),45} :
                      SpeedRatio{static_cast<int>(index)+1,10};
}
// Keep real time growing despite the increasing required speed. Round the
// geometric flight distance upward to a simulation step, never shorten a lap.
inline constexpr int courseTicks(unsigned index) {
    const int limit=(200+3*static_cast<int>(index))*simulationTicksPerSecond/2;
    const auto ratio=speedRatio(index);
    return (limit*ratio.numerator+ratio.denominator-1)/ratio.denominator;
}
}
