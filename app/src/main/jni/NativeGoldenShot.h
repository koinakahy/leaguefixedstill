#pragma once
#include "offsets.h"
#include "GoldenShotPolicy.h"

namespace native_golden {
static std::atomic<int> selectedRing{0},request{0};
static std::atomic<uint64_t> requestGeneration{0};
static void command(int value) {
    auto permit=RequireAuthorizedFeature(AuthFeature::GoldenShot);
    if(!permit || (value!=1 && value!=2)) return;
    requestGeneration.store(permit.generation());request.store(value);
}
static bool active=false,chosen=false;
static std::atomic<const char*> status{"Select a colour"};
struct Context {
    uintptr_t controller=0,flow=0,layout=0,targetNode=0;
    MCPoint target{};
    std::vector<int> rings;
    bool valid=false;
};
static Context context(uintptr_t ctrl) {
    Context c;
    if(!GamePointer(ctrl) || *(const int*)(ctrl+offsets::Field_NativeGoldenShot_ctrl_8)!=0) return c;
    const uintptr_t release=*(const uintptr_t*)(ctrl+offsets::Field_NativeGoldenShot_ctrl_112),aim=*(const uintptr_t*)(ctrl+offsets::Field_NativeGoldenShot_ctrl_64);
    if(!GamePointer(release) || !GamePointer(aim) ||
       *(const uintptr_t*)release!=g_LibgameBase+runtime_profile::get(6) ||
       *(const uintptr_t*)aim!=g_LibgameBase+runtime_profile::get(5)) return c;
    c.controller=*(const uintptr_t*)(release+offsets::Field_NativeGoldenShot_release_8);
    if(!GamePointer(c.controller) || *(const uintptr_t*)(aim+offsets::Field_NativeGoldenShot_aim_8)!=c.controller) return c;
    const uintptr_t vt=*(const uintptr_t*)c.controller;
    if(vt!=g_LibgameBase+offsets::GoldenControllerVtable && vt!=g_LibgameBase+offsets::LuckyControllerVtable) return c;
    c.flow=*(const uintptr_t*)(c.controller+offsets::Field_NativeGoldenShot_c_controller_56);
    // IDA: 1A0CC58 / 1A10904 -> secondary +136 -> enterStateTurnPlayer.
    if(!GamePointer(c.flow) || *(const uintptr_t*)c.flow!=g_LibgameBase+runtime_profile::get(7) ||
       *(const int*)(c.flow+offsets::Field_NativeGoldenShot_c_flow_784)!=15) return c;
    c.layout=*(const uintptr_t*)(c.flow+offsets::Field_NativeGoldenShot_c_flow_960);
    if(!GamePointer(c.layout)) return c;
    c.target=*(const MCPoint*)(c.layout+offsets::Field_NativeGoldenShot_c_layout_32);
    if(!ValidTablePoint(c.target)) return c;
    const uintptr_t view=*(const uintptr_t*)(c.controller+offsets::Field_NativeGoldenShot_c_controller_64);
    if(!GamePointer(view) || native_queue::message<uintptr_t>(view,offsets::Sel_tableNode)!=(uintptr_t)g_SharedMatchController) return c;
    c.targetNode=native_queue::message<uintptr_t>(view,offsets::Sel_target);
    if(native_turn_clock::imp(c.targetNode,runtime_profile::get(9))!=g_LibgameBase+runtime_profile::get(4)) return c;
    // Read the same small vector as getAvailableRings, then its native ID mapping.
    const uintptr_t begin=*(const uintptr_t*)(c.targetNode+offsets::Field_NativeGoldenShot_c_targetNode_976),end=*(const uintptr_t*)(c.targetNode+offsets::Field_NativeGoldenShot_c_targetNode_984);
    if(begin<0x10000 || (begin&3) || end<begin || (end-begin)%4 || end-begin>12) return c;
    for(uintptr_t p=begin;p<end;p+=4) {
        const int id=native_queue::message<int>(c.targetNode,runtime_profile::get(8),*(const unsigned*)p);
        if(id<1 || id>3 || std::find(c.rings.begin(),c.rings.end(),id)!=c.rings.end()) return Context{};
        c.rings.push_back(id);
    }
    c.valid=!c.rings.empty();return c;
}
static int score(const std::vector<int>& rings,double distance) {
    // Native scorer reads live goldenShotGeneralConfig deltas, not hardcoded radii.
    return native_queue::call<int>(runtime_profile::get(3),(uintptr_t)&rings,distance);
}
static golden_shot::Band band(int ring) {
    golden_shot::Band b; b.ring=ring;
    if(ring<1 || ring>3) return {};
    for(int i=1;i<=ring;++i) {
        const std::vector<int> single{i};
        if(score(single,0)!=i || score(single,99)!=0) return {};
        double low=0,high=99;
        for(int n=0;n<18;++n) {
            const double mid=(low+high)*.5;
            if(score(single,mid)==i) low=mid; else high=mid;
        }
        if(i==ring) b.outer=low; else b.inner=high;
    }
    return b;
}
static Context initial;
static golden_shot::Search search;
static golden_shot::Candidate candidate,shot;
static golden_shot::Band targetBand;
static std::unique_ptr<native_sim::Session> probe,finalProbe;
static uint64_t boardKey=0;
static uint64_t authGeneration=0;
static double started=0,aimed=0,fromAngle=0;
static autoplay::Mode mode=autoplay::Mode::Fast;
static int ring=0;
static void stop(const char* why) {
    active=chosen=false;probe.reset();finalProbe.reset();aimed=0;status=why;
}
static bool needsFrames() {return active || request.load()!=0;}
static void unavailable() {
    const int command=request.exchange(0);
    if(active || command) stop("Error: open a shot board");
}
static bool same(const Context& c) {
    return c.valid && c.controller==initial.controller && c.flow==initial.flow &&
        c.layout==initial.layout && c.targetNode==initial.targetNode && c.rings==initial.rings &&
        native_sim::distanceSquared(c.target,initial.target)<1e-10;
}
static bool verified(const native_sim::Result& r,const Context& c) {
    return golden_shot::accepts(r,c.target,targetBand) &&
        score(c.rings,std::sqrt(native_sim::distanceSquared(r.finalPucks[0],c.target)))==ring;
}
static void tick(double now) {
    auto permit=RequireAuthorizedFeature(AuthFeature::GoldenShot);
    if(!permit || (active && authGeneration!=permit.generation())) {
        request.store(0);stop("Service unavailable");return;
    }
    const int command=request.exchange(0);
    if(command && requestGeneration.load()!=permit.generation()) {stop("Login required");return;}
    if(command==2) {stop("Cancelled");return;}
    if(!active && command!=1) return;
    const auto local=EnabledLocalControl((uintptr_t)g_SharedMatchController);
    const Context current=context(local.object);
    if(!current.valid || !g_GeometryValid || !g_ShowStrikerGuideline || g_IsUserDragging ||
       g_ShotLifecycle.pending || !g_LivePhysics || *(const uint8_t*)(g_LivePhysics+offsets::Field_NativeGoldenShot_g_LivePhysics_480)) {
        stop("Error: board not ready");return;
    }
    if(command==1) {
        if(active) return; // Repeated button taps cannot restart or duplicate a shot.
        ring=selectedRing.load();
        if(std::find(current.rings.begin(),current.rings.end(),ring)==current.rings.end()) {
            stop("Error: colour unavailable");return;
        }
        targetBand=band(ring);
        const uintptr_t puck=p_getPuckPhysics(g_LivePhysics,0);
        if(!targetBand.valid() || !puck || *(const uint32_t*)(puck+offsets::Field_NativeGoldenShot_puck_164)!=1) {
            stop("Error: target unavailable");return;
        }
        const double radius=native_disc::radius(puck);
        if(!radius || !g_LiveStrikerRadiusTbl || !ValidTablePoint(*(const MCPoint*)(puck+offsets::Field_NativeGoldenShot_puck_16))) {
            stop("Error: invalid geometry");return;
        }
        initial=current;boardKey=BoardStateKey();started=now;aimed=0;chosen=false;
        authGeneration=permit.generation();
        mode=g_FrameAutoplayMode==autoplay::Mode::Off?autoplay::Mode::Fast:g_FrameAutoplayMode;
        search.begin(g_StrikerPos,*(const MCPoint*)(puck+offsets::Field_NativeGoldenShot_puck_16),current.target,
                     radius+g_LiveStrikerRadiusTbl,targetBand);
        active=true;status="Performing shot...";probe.reset();finalProbe.reset();
    }
    if(!same(current) || BoardStateKey()!=boardKey || selectedRing.load()!=ring) {
        stop("Cancelled: board changed");return;
    }
    if(now-started>25) {stop("Error: scan timed out");return;}
    const auto deadline=native_sim::Session::Clock::now()+std::chrono::milliseconds(6);
    if(!chosen) {
        while(native_sim::Session::Clock::now()<deadline) {
            if(!probe) {
                if(!search.next(candidate)) {stop("Error: no safe shot found");return;}
                probe=StartNativeShot(g_LivePhysics,0,candidate.power,candidate.angle,4800,nullptr,false);
            }
            if(!probe) {stop("Login required");return;}
            probe->advance(deadline);
            if(!probe->done()) return;
            if(probe->valid()) {
                search.observe(candidate,golden_shot::error(probe->result(),current.target,targetBand));
                if(verified(probe->result(),current)) {
                    shot=candidate;chosen=true;fromAngle=g_TableAimAngle;
                    status="Performing shot...";probe.reset();break;
                }
            }
            probe.reset();
        }
        if(!chosen) return;
    }
    if(!runtime_profile::ready()) {stop("Service unavailable");return;}
    const auto timing=autoplay::humanTiming(mode,boardKey,-1);
    if(!aimed) {aimed=now;return;}
    const double held=now-aimed;
    g_TableAimAngle=autoplay::aimAt(fromAngle,shot.angle,held,timing,boardKey);
    if(mode!=autoplay::Mode::Natural) g_TableAimAngle=shot.angle;
    if(!AimAuthorized(AuthFeature::GoldenShot,authGeneration,local.object,0,g_TableAimAngle,shot.power)) {
        stop("Login required");return;
    }
    if(held<timing.approach+timing.adjust+timing.settle) return;
    if(!finalProbe) finalProbe=StartNativeShot(g_LivePhysics,0,shot.power,shot.angle,4800,nullptr,false);
    if(!finalProbe) {stop("Login required");return;}
    finalProbe->advance(deadline);
    if(!finalProbe->done()) return;
    const auto last=EnabledLocalControl((uintptr_t)g_SharedMatchController);
    const Context fresh=context(last.object);
    if(request.load() || last.object!=local.object || !same(fresh) || BoardStateKey()!=boardKey ||
       selectedRing.load()!=ring || !finalProbe->valid() || !verified(finalProbe->result(),fresh)) {
        stop("Error: verification failed");return;
    }
    stop("Shot sent"); // Disarm BEFORE normal release delegate.
    if(!ReleaseAuthorized(AuthFeature::GoldenShot,authGeneration,last.object,0,
                         (unsigned)std::clamp(held*1000.,1.,25000.),shot.angle,shot.power,now)) {
        stop("Login required");return;
    }
    g_ShowStrikerGuideline=false;
}
} // namespace native_golden
