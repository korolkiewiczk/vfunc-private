#pragma once
#include "game/game.h"
#include <sstream>
#include <string>
#include <array>
#include <algorithm>
namespace phase {
struct MapRecord {
    int score=0;
    int timeMs=0;
    unsigned medal=0;
};
// Human-readable, versioned configuration. Gameplay progress remains compatible.
struct Config {
    bool mouse=true, sound=true, fullscreen=false, tutorialComplete=false, followCamera=false;
    int drawMode=0;
    std::array<MapRecord,levelCount> records{};
    static int medalThreshold(unsigned level,unsigned percent) {
        level=std::min(level,levelCount-1);
        const auto ratio=speedRatio(level);
        const long long rings=levels[level].gateCount*pointsPerRing;
        // Include the fixed clear bonus in both nominal and maximum scores.
        const long long nominal=rings*ratio.numerator+completionBonus*ratio.denominator;
        const long long divisor=100LL*ratio.denominator;
        const long long target=(nominal*percent+divisor-1)/divisor;
        return static_cast<int>(std::min(target,rings*4+completionBonus));
    }
    static unsigned medalForScore(unsigned level,int score) {
        return score>=medalThreshold(level,150) ? 3 : score>=medalThreshold(level,125) ? 2 : 1;
    }
    static unsigned medalFor(const Game& game) {
        if (game.state()!=State::Complete) return 0;
        return medalForScore(game.levelIndex(),game.levelScore());
    }
    void record(const Game& game) {
        if (game.state()!=State::Complete) return;
        auto& r=records[game.levelIndex()];
        r.score=std::max(r.score,game.levelScore());
        const int time=static_cast<int>(game.elapsedSeconds()*1000+.5);
        if (!r.timeMs || time<r.timeMs) r.timeMs=time;
        r.medal=std::max(r.medal,medalFor(game));
        if (game.levelIndex()==0) tutorialComplete=true;
    }
    std::string encode() const {
        std::ostringstream out;
        out<<"VFUNC_CONFIG_1\n"<<"mouse "<<mouse<<"\nsound "<<sound
           <<"\nfollow_camera "<<followCamera<<"\nfullscreen "<<fullscreen<<"\ndraw_mode "<<drawMode
           <<"\ntutorial_complete "<<tutorialComplete<<'\n';
        for (unsigned i=0;i<levelCount;++i) {
            const auto& r=records[i];
            out<<"record "<<i<<' '<<r.score<<' '<<r.timeMs<<' '<<r.medal<<'\n';
        }
        return out.str();
    }
    static Config decode(const std::string& bytes) {
        Config result;
        if (bytes.size()>8192) return result;
        std::istringstream input(bytes);
        std::string line;
        if (!std::getline(input,line) || line!="VFUNC_CONFIG_1") return result;
        while (std::getline(input,line)) {
            std::istringstream row(line);
            std::string key,extra; int value;
            if (!(row>>key>>value)) continue;
            if (key=="record") {
                int score,time,medal;
                if (value>=0 && value<static_cast<int>(levelCount) && row>>score>>time>>medal &&
                    !(row>>extra) && score>=0 && score<=static_cast<int>(levels[value].gateCount)*pointsPerRing*4+completionBonus && time>0 && time<=144000 && medal>=1 && medal<=3)
                    result.records[value]={score,time,medalForScore(value,score)};
            } else if (!(row>>extra)) {
                if (key=="draw_mode" && value>=0 && value<=3) result.drawMode=value;
                if (value!=0 && value!=1) continue;
                if (key=="follow_camera") result.followCamera=value;
                if (key=="mouse") result.mouse=value;
                if (key=="sound") result.sound=value;
                if (key=="fullscreen") result.fullscreen=value;
                if (key=="tutorial_complete") result.tutorialComplete=value;
            }
        }
        return result;
    }
};
}
