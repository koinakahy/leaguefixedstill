#pragma once
#include "offsets.h"
#include <cstdint>
#include "PuckRules.h"
#include <cstddef>

namespace native_collision {
// Module 1477, IDA MCP: 1A944F4 appends 72-byte contact records. Type 1
// (disc/disc) goes to TableLogic+504; type 2/3 (edge/vertex) to +528.
// Records hold disc pointers at +24/+32. No guessed bank-ray classification.
struct View {
    uintptr_t begin=0;
    size_t count=0;
    static bool read(uintptr_t engine,size_t offset,View& out) {
        const auto begin=*reinterpret_cast<const uintptr_t*>(engine+offset);
        const auto end=*reinterpret_cast<const uintptr_t*>(engine+offset+offsets::VectorEndPointer);
        if(!begin && !end) {out={};return true;}
        if(begin<0x10000 || (begin&7) || end<begin || (end-begin)%offsets::ContactRecordSize || (end-begin)/offsets::ContactRecordSize>65536) return false;
        out={begin,(end-begin)/offsets::ContactRecordSize};return true;
    }
};
class History {
    size_t discCursor_=0,wallCursor_=0;
    int firstContactStep_=0,firstStrikerWallStep_=0;
public:
    puck_rules::Mask cushionPucks=0;
    bool strikerBank=false;
    int wallHits=0;
    bool initialize(uintptr_t engine) {
        View discs,walls;
        if(!View::read(engine,offsets::TableLogicDiscContacts,discs)||!View::read(engine,offsets::TableLogicWallContacts,walls)) return false;
        // The native copy ctor also copies prior live history. Ignore it.
        discCursor_=discs.count;wallCursor_=walls.count;return true;
    }
    bool update(uintptr_t engine,uintptr_t striker,uintptr_t (*getPuck)(uintptr_t,int),int step) {
        View discs,walls;
        if(!View::read(engine,offsets::TableLogicDiscContacts,discs)||!View::read(engine,offsets::TableLogicWallContacts,walls)) return false;
        if(discs.count<discCursor_ || walls.count<wallCursor_) return false;
        for(size_t i=discCursor_;i<discs.count;++i) {
            const auto p=discs.begin+i*offsets::ContactRecordSize;
            if(*reinterpret_cast<const int*>(p)!=1) return false;
            const auto a=*reinterpret_cast<const uintptr_t*>(p+offsets::ContactFirstDisc),b=*reinterpret_cast<const uintptr_t*>(p+offsets::ContactSecondDisc);
            if((a==striker || b==striker) && !firstContactStep_) firstContactStep_=step;
        }
        for(size_t i=wallCursor_;i<walls.count;++i) {
            const auto p=walls.begin+i*offsets::ContactRecordSize;
            const int type=*reinterpret_cast<const int*>(p);
            if(type!=2 && type!=3) return false;
            const auto disc=*reinterpret_cast<const uintptr_t*>(p+offsets::ContactFirstDisc);
            ++wallHits;
            if(disc==striker && !firstStrikerWallStep_) firstStrikerWallStep_=step;
            else for(int id=0;id<puck_rules::Capacity;++id) if(disc && getPuck(engine,id)==disc) {
                cushionPucks|=puck_rules::Mask{1}<<id;break;
            }
        }
        // Separate native vectors do not preserve inter-vector ordering within
        // one tick. Fail closed for an ambiguous same-tick striker bank/contact.
        strikerBank=firstStrikerWallStep_ && firstContactStep_>firstStrikerWallStep_;
        discCursor_=discs.count;wallCursor_=walls.count;return true;
    }
};
} // namespace native_collision
