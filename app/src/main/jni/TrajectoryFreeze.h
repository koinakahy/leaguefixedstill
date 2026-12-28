#pragma once
#include "NativeShotSimulation.h"

namespace trajectory {
inline unsigned pocketMask(const native_sim::Result& result) {
    unsigned mask=0;
    for(int i=0;i<result.pocketedPucksCount && i<puck_rules::Capacity;++i) {
        const int id=result.pocketedPocketIds[i];
        if(id>=0 && id<4) mask|=1u<<id;
    }
    return mask;
}

// Keep board-space points, not screen pixels, so rotations/viewports still use
// the same native projection as the live table. Never reuse a previous match.
struct Freeze {
    native_sim::Result result;
    native_sim::Point start{};
    double radius=0;
    uintptr_t table=0;
    uint64_t key=0;
    bool armed=false,frozen=false;
    void clear() { *this=Freeze{}; }
    void previewChanged(uint64_t currentKey) {
        if(!frozen && armed && key!=currentKey) clear();
    }
    void observe(uintptr_t currentTable,bool ownReady,bool shotStarted,bool enabled) {
        if(!enabled || !currentTable || (table && currentTable!=table)) {clear();return;}
        if(frozen && ownReady) {clear();return;}
        if(armed && shotStarted && !ownReady) frozen=true;
    }
    void capture(uintptr_t currentTable,uint64_t currentKey,const native_sim::Result& preview,
                 native_sim::Point striker,double strikerRadius) {
        if(frozen || !currentTable || preview.strikerTrail.size()<2) return;
        if(!armed || key!=currentKey || result.stepsSimulated!=preview.stepsSimulated) {
            result=preview;start=striker;radius=strikerRadius;key=currentKey;table=currentTable;armed=true;
        }
    }
};
}
