#pragma once
#include "PuckRules.h"
#include "HumanAim.h"

namespace autoplay {
// Compare completed, legal native simulations, never the geometric estimate.
inline int multiPotScore(const puck_rules::Position& board,const int* ids,int size,ScanOptions options) {
    if(!options.cleanTable) return puck_rules::score(board,ids,size,options.aggressive());
    puck_rules::Mask mask=0;
    for(int i=0;i<size;++i) if(ids[i]>=0 && ids[i]<puck_rules::Capacity) mask|=puck_rules::Mask{1}<<ids[i];
    const int own=puck_rules::count(mask&board.own);
    const int pots=puck_rules::count(mask);
    const bool queen=board.carrom && board.queenState==0 && (mask&board.queen);
    return (queen?1000000:0)+(board.points || options.aggressive()?pots:own)*1000+own*10+pots;
}
inline double comparisonWindow(ScanOptions options,double remaining,Mode mode) {
    if(!options.cleanTable) return 0.25;
    // Compare multiple completed shots without the old 4-6 second clean-mode wait.
    // Reserve native-time headroom for movement, final simulation and release.
    const double cap=baseMode(mode)==Mode::Natural?1.0:0.65;
    if(remaining<0) return cap;
    const auto timing=humanTiming(mode,0,remaining);
    const double reserve=1.5+timing.decision+timing.move+timing.approach+timing.adjust+timing.settle;
    return std::clamp((remaining-reserve)*0.55,0.0,cap);
}
}
