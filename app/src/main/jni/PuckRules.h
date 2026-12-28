#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace puck_rules {
// Bounded capacity, not a claim about native layout size. ReadNativeMatch
// rejects layouts outside this range rather than silently truncating them.
constexpr int Capacity=64;
using Mask=uint64_t;
constexpr Mask All=~Mask{0};
enum Type : int { Queen=0, White=1, Black=2, Unknown=3 };
inline Type assetType(const char* data, size_t size) {
    if (!data) return Unknown;
    if (size==10 && !std::memcmp(data,"puck_queen",10)) return Queen;
    // Module 1477 PuckNode::nodeWithPuckEntity:points: (0x1A4DF94).
    if (size==6 && !std::memcmp(data,"puck_1",6)) return Black;
    if (size==6 && !std::memcmp(data,"puck_2",6)) return White;
    return Unknown; // Never infer a cosmetic's colour from its numeric disc ID.
}
struct Metadata {
    Mask known=0, white=0, black=0, queen=0;
    int type(int id) const {
        if (id<0 || id>=Capacity) return Unknown;
        const auto bit=Mask{1}<<id;
        return (queen&bit)?Queen:(white&bit)?White:(black&bit)?Black:Unknown;
    }
    void assign(int id,Type value) {
        if(id<0 || id>=Capacity) return;
        const auto bit=Mask{1}<<id;
        white&=~bit;black&=~bit;queen&=~bit;
        if(value==Unknown) {known&=~bit;return;}
        known|=bit;
        if(value==White) white|=bit;
        if(value==Black) black|=bit;
        if(value==Queen) queen|=bit;
    }
};
struct Position {
    Mask own=0, opponent=0, queen=0, onboard=0;
    bool points=false, carrom=false, valid=false;
    int queenState=0; // Native Carrom state +240: 0 free, 1 cover due, 2 covered.
    bool coverIsOurs=false;
    Mask targets() const {return points?onboard:((own|queen)&onboard);}
};
inline bool resolveCarromQueen(Position& board,Metadata& metadata,Mask membership) {
    if(!board.carrom) return true; // ID 0 is an ordinary puck in Disc Pool.
    // Module 1477 concrete MatchStateCarrom: 1A240B4 and 1A24790 use
    // disc ID 0 for queen events/returns, independently of the equipped asset.
    // Missing identity is NOT permission to disable Carrom's last-puck rule.
    if(!(membership&Mask{1}) || board.points || (board.queen&~Mask{1})) return false;
    board.queen=Mask{1};board.own&=~Mask{1};board.opponent&=~Mask{1};
    metadata.assign(0,Queen);
    return true;
}
inline bool samePosition(const Position& a,const Position& b) {
    return a.own==b.own && a.opponent==b.opponent && a.queen==b.queen && a.onboard==b.onboard &&
           a.points==b.points && a.carrom==b.carrom && a.valid==b.valid &&
           a.queenState==b.queenState && a.coverIsOurs==b.coverIsOurs;
}
inline int count(Mask mask) {
    int n=0;for(;mask;mask&=mask-1) ++n;return n;
}
inline bool accepts(const Position& board, bool completed, bool strikerPotted,
                    const int* ids, size_t size, bool aggressive=false) {
    if(!board.valid || !completed || strikerPotted || !ids || !size || size>Capacity) return false;
    Mask potted=0;
    for(size_t i=0;i<size;++i) {
        if(ids[i]<0 || ids[i]>=Capacity) return false;
        const Mask bit=Mask{1}<<ids[i];
        if(!(board.onboard&bit) || (potted&bit)) return false;
        potted|=bit;
    }
    if(board.points) return true;
    if(potted&~(board.own|board.opponent|board.queen)) return false;
    const Mask own=board.own&board.onboard, opponents=board.opponent&board.onboard;
    if(!aggressive && (potted&opponents)) return false;
    // Even aggressive multi-pots need our own legal pot/queen, and must leave
    // an opponent disc on the board. A scratch never qualifies.
    if(opponents && (potted&opponents)==opponents) return false;
    if(!(potted&(own|board.queen))) return false;
    if(board.carrom) {
        if(!board.queen || count(board.queen)!=1 || board.queenState<0 || board.queenState>2) return false;
        // A respawn/stale snapshot must not make an on-table queen look covered.
        if((board.queenState==0) != bool(board.queen&board.onboard)) return false;
        if(board.queenState==1 && (!board.coverIsOurs || !(potted&own))) return false;
        // No last ordinary puck before queen. Queen+last in the SAME simulated
        // shot is conservatively held back: physics alone doesn't prove cover
        // event ordering. Pot the queen, then cover with the remaining puck.
        if(board.queenState==0 && own && (potted&own)==own) return false;
    }
    return true;
}
inline int score(const Position& board,const int* ids,size_t size,bool aggressive) {
    Mask mask=0;
    for(size_t i=0;i<size;++i) if(ids[i]>=0 && ids[i]<Capacity) mask|=Mask{1}<<ids[i];
    const int queenPriority=board.carrom && board.queenState==0 && (mask&board.queen)?1000:0;
    return queenPriority + 100*count(mask&board.own) +
           (board.points?100:aggressive?40:0)*count(mask&~board.own);
}
} // namespace puck_rules
