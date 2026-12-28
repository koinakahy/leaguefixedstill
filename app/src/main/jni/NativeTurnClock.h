#pragma once
#include "offsets.h"

namespace native_turn_clock {
static uintptr_t imp(uintptr_t object,uintptr_t selector) {
    if(!GamePointer(object)) return 0;
    using Lookup=uintptr_t(*)(uintptr_t,uintptr_t);
    return ((Lookup)(g_LibgameBase+offsets::ObjcLookupImplementation))(object,g_LibgameBase+selector);
}
static uintptr_t objectMessage(uintptr_t object,uintptr_t selector) {
    const uintptr_t fn=imp(object,selector);
    return fn?((uintptr_t(*)(uintptr_t,uintptr_t))fn)(object,g_LibgameBase+selector):0;
}
static double playerSeconds(uintptr_t node,uintptr_t player) {
    // MatchPlayerNode resumeTurn: -> startTurn:animation: -> Avatar timer.
    // Validate each implementation before relying on its ivar layout.
    if(imp(node,offsets::Sel_resumeTurn)!=g_LibgameBase+offsets::Method_resumeTurn ||
       !SameNativePlayer(*(const uintptr_t*)(node+offsets::Field_NativeTurnClock_node_984),player) ||
       !*(const uint8_t*)(node+offsets::Field_NativeTurnClock_node_992)) return -1;
    uintptr_t avatar=*(const uintptr_t*)(node+offsets::Field_NativeTurnClock_node_936);
    auto start=imp(avatar,offsets::Sel_startProgressWithTimeLeft_totalTime);
    if(start==g_LibgameBase+offsets::Method_startProgressWithTimeLeft_totalTime) { // Avatar wrapper.
        avatar=*(const uintptr_t*)(avatar+offsets::Field_NativeTurnClock_avatar_944);start=imp(avatar,offsets::Sel_startProgressWithTimeLeft_totalTime);
    }
    if(start!=g_LibgameBase+offsets::Method_startProgressWithTimeLeft_totalTime_19C91F4) return -1;
    const uintptr_t timer=*(const uintptr_t*)(avatar+offsets::Field_NativeTurnClock_avatar_1064);
    if(imp(timer,offsets::Sel_setupWithTimeRemaining_totalTime)!=g_LibgameBase+offsets::Method_setupWithTimeRemaining_totalTime) return -1;
    // 0x1B6FD5C sets total +960 / remaining +964 (float seconds).
    // 0x1B70014 decrements remaining by native scheduler dt, including resume.
    const double total=*(const float*)(timer+offsets::Field_NativeTurnClock_timer_960),left=*(const float*)(timer+offsets::Field_NativeTurnClock_timer_964);
    if(!std::isfinite(total) || !std::isfinite(left) || total<=0 || total>600 || left>total+0.1) return -1;
    if(((bool(*)(uintptr_t))(g_LibgameBase+offsets::Method_isPaused))(timer)) return 0; // Paused: do not submit.
    return std::max(0.0,left);
}
static double read(uintptr_t controller,uintptr_t player) {
    // Controller +120 is the verified team-node map's linked iteration head
    // (0x19FE898). TeamNode +936.children contains MatchPlayerNodes (0x1A1CA84).
    uintptr_t link=*(const uintptr_t*)(controller+offsets::Field_NativeTurnClock_controller_120);
    for(int i=0;GamePointer(link) && i<8;++i,link=*(const uintptr_t*)link) {
        const uintptr_t node=*(const uintptr_t*)(link+offsets::Field_NativeTurnClock_link_24);
        const auto resume=imp(node,offsets::Sel_resumeTurn);
        if(resume==g_LibgameBase+offsets::Method_resumeTurn) {
            const double seconds=playerSeconds(node,player);if(seconds>=0) return seconds;
        } else if(resume==g_LibgameBase+offsets::Method_resumeTurn_1A1CA84) {
            const uintptr_t children=objectMessage(*(const uintptr_t*)(node+offsets::Field_NativeTurnClock_node_936),offsets::Sel_children);
            if(!GamePointer(children)) continue;
            const uint64_t count=objectMessage(children,offsets::Sel_count);
            if(count>8) continue;
            const uintptr_t get=imp(children,offsets::Sel_objectAtIndex);
            if(!get) continue;
            for(uint64_t j=0;j<count;++j) {
                const uintptr_t child=((uintptr_t(*)(uintptr_t,uintptr_t,uint64_t))get)(children,g_LibgameBase+offsets::Sel_objectAtIndex,j);
                const double seconds=playerSeconds(child,player);if(seconds>=0) return seconds;
            }
        }
    }
    return -1; // Unknown layout: don't invent a turn duration or timestamp.
}
}
