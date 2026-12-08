#pragma once
#include "game/game.h"
#include <algorithm>
#include <string>
#include <string_view>

namespace phase {
class Progress {
public:
    unsigned completed() const { return completed_; }
    unsigned startLevel() const { return std::min(completed_,levelCount-1); }
    bool recordCompletion(unsigned level) {
        if (level>=levelCount || level+1<=completed_) return false;
        completed_=level+1;
        return true;
    }
    std::string encode() const { return "VFUNC_PROGRESS_1\n"+std::to_string(completed_)+"\n"; }
    static Progress decode(std::string_view bytes) {
        Progress result;
        constexpr std::string_view magic="VFUNC_PROGRESS_1\n";
        if (bytes.size()>64 || bytes.substr(0,magic.size())!=magic) return result;
        bytes.remove_prefix(magic.size());
        if (bytes.size()<2 || bytes.back()!='\n') return result;
        bytes.remove_suffix(1);
        unsigned value=0;
        for (char ch:bytes) {
            if (ch<'0' || ch>'9' || value>levelCount) return result;
            value=value*10+ch-'0';
        }
        if (value<=levelCount) result.completed_=value;
        return result;
    }
private:
    unsigned completed_=0;
};
}
