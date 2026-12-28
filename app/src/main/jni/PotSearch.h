#pragma once
#include "ShotSafety.h"
#include "PotCandidates.h"
#include "HumanAim.h"
#include "MultiPotPolicy.h"
#include "ForceRamp.h"

using PotCandidate = pot_search::Candidate;
static pot_search::Catalog g_PotCatalog;
static PotCandidate g_ProbeCandidate, g_ChosenPot;
static std::unique_ptr<native_sim::Session> g_PotProbe, g_FinalPotProbe;
static uint64_t g_SearchKey = 0;
static uint64_t g_SearchAuthGeneration = 0;
static bool g_HasChosenPot = false, g_MoveRequested = false;
static double g_AimSubmittedAt = 0, g_MoveRequestedAt = 0, g_PotChosenAt = 0, g_StageAt = 0;
static unsigned g_StageProbes = 0;
static uintptr_t g_SearchMatch = 0;
static MCPoint g_SearchStartStriker{};
static int g_BestCleanCount=0;
static int g_BestPotScore=-1;
static double g_FirstCleanPotAt=0;
static int g_MovePhase=0;
static double g_AimFrom=0,g_FinalAimAt=0;
static double g_AimVisualPower=0;
static double g_CompareUntil=0;
static bool g_BestHasQueen=false;
static MCPoint g_HumanMoveFrom{},g_HumanWaypoint{};
static double g_HumanMoveAt=0,g_LastMovePublish=0,g_MoveProgress=0;
static autoplay::ForceRamp g_ForceRamp;

static uint64_t HashValue(uint64_t hash, const void* data, size_t size) {
    for (size_t i = 0; i < size; ++i) hash = (hash ^ ((const uint8_t*)data)[i]) * 1099511628211ULL;
    return hash;
}
static uint64_t BoardStateKey(bool includeStriker = true) {
    uint64_t hash = 1469598103934665603ULL;
    hash = HashValue(hash, &g_LivePhysics, sizeof(g_LivePhysics));
    for (int i = 0; i < puck_rules::Capacity; ++i) {
        const uintptr_t p = p_getPuckPhysics(g_LivePhysics, i);
        hash = HashValue(hash, &p, sizeof(p));
        if (p) {
            hash = HashValue(hash, (void*)(p + 16), 24);
            hash = HashValue(hash, (void*)(p + 164), 4);
        }
    }
    hash = HashValue(hash, &g_MatchContext.turn, sizeof(g_MatchContext.turn));
    hash = HashValue(hash, &g_MatchContext.baselineId, sizeof(g_MatchContext.baselineId));
    hash = HashValue(hash, &g_MatchContext.legalPucks, sizeof(g_MatchContext.legalPucks));
    const auto& rules=g_MatchContext.rules;
    for(const puck_rules::Mask value:{rules.own,rules.opponent,rules.queen,rules.onboard,
         puck_rules::Mask(rules.queenState),puck_rules::Mask(rules.coverIsOurs),puck_rules::Mask(rules.carrom),puck_rules::Mask(rules.points)})
        hash=HashValue(hash,&value,sizeof(value));
    hash = HashValue(hash, &g_FrameScanOptions.depth, sizeof(g_FrameScanOptions.depth));
    hash = HashValue(hash, &g_FrameScanOptions.forcePercent, sizeof(g_FrameScanOptions.forcePercent));
    hash = HashValue(hash, &g_FrameScanOptions.cleanTable, sizeof(g_FrameScanOptions.cleanTable));
    hash = HashValue(hash, &g_FrameScanOptions.cushionOnly, sizeof(g_FrameScanOptions.cushionOnly));
    hash = HashValue(hash, &g_FrameAutoplayMode, sizeof(g_FrameAutoplayMode));
    hash = HashValue(hash, &g_ActiveStrikerLevel, sizeof(g_ActiveStrikerLevel));
    hash = HashValue(hash, &g_LiveTableFriction, sizeof(g_LiveTableFriction));
    if (includeStriker) hash = HashValue(hash, &g_StrikerPos, sizeof(g_StrikerPos));
    return hash;
}
static puck_rules::Mask SelectedLegalPucks() {
    return g_MatchContext.legalPucks;
}
static bool IsValidatedPot(const NativeSimulationResult& r, int targetId) {
    if(targetId<0 || targetId>=puck_rules::Capacity || !(SelectedLegalPucks()&(puck_rules::Mask{1}<<targetId)) ||
       (g_FrameScanOptions.cushionOnly && !(r.cushionPotMask&(puck_rules::Mask{1}<<targetId))) ||
       !puck_rules::accepts(g_MatchContext.rules,r.completed,r.strikerPocketed,
           r.pocketedPuckIds,r.pocketedPucksCount,g_FrameScanOptions.aggressive())) return false;
    for(int i=0;i<r.pocketedPucksCount;++i) if(r.pocketedPuckIds[i]==targetId) return true;
    return false;
}
static bool IsAnyValidatedPot(const NativeSimulationResult& r) {
    return (!g_FrameScanOptions.cushionOnly || (r.cushionPotMask&SelectedLegalPucks())) &&
        puck_rules::accepts(g_MatchContext.rules,r.completed,r.strikerPocketed,
            r.pocketedPuckIds,r.pocketedPucksCount,g_FrameScanOptions.aggressive());
}
static void BeginPotCatalog() {
    pot_search::Board board;
    board.striker=g_StrikerPos;
    board.strikerRadius=g_LiveStrikerRadiusTbl;
    board.legalMask=SelectedLegalPucks();
    // Aggressive may use an opponent as the first combination contact, but
    // accepts() still requires our own/queen pot and leaves an opponent puck.
    if(g_FrameScanOptions.aggressive()) board.legalMask|=g_MatchContext.rules.opponent&g_MatchContext.rules.onboard;
    if(g_MatchContext.rules.carrom && g_MatchContext.rules.queenState==0)
        board.priorityMask=g_MatchContext.rules.queen;
    board.pointsMode=g_MatchContext.pointsMode;
    board.reposition=AutoPlayEnabled();
    board.options=g_FrameScanOptions;
    board.preferredPower=g_FrameScanOptions.preferredPower();
    board.startAngle=g_TableAimAngle;
    board.sweep360=autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Sweep360;
    board.rampForce=AutoPlayEnabled() && !g_FrameScanOptions.cleanTable;
    board.border=g_BoardOutline;
    for (const auto& baseline:g_Baselines) if (baseline.id==g_MatchContext.baselineId) {
        board.baselineStart=baseline.start;board.baselineEnd=baseline.end;break;
    }
    for (int i=0;i<4;++i) board.pockets[i]={g_TablePockets[i],g_PocketRadiiTable[i]};
    for (int i=0;i<g_LivePucksCount;++i)
        board.discs.push_back({g_LivePucks[i].id,g_LivePucks[i].tablePos,g_LivePucks[i].tableRadius});
    g_PotCatalog.begin(std::move(board));
}
static void ResetPotSearch() {
    g_PotProbe.reset();
    g_FinalPotProbe.reset();
    g_PotCatalog={};
    g_SearchKey=0;
    g_SearchAuthGeneration=0;
    g_HasChosenPot=false;
    g_MoveRequested=false;
    g_AimSubmittedAt=0;
    g_PotChosenAt=0;
    g_StageProbes=0;
    g_BestCleanCount=0;g_FirstCleanPotAt=0;
    g_BestPotScore=-1;
    g_MovePhase=0;g_FinalAimAt=0;g_AimFrom=0;
    g_AimVisualPower=0;
    g_CompareUntil=0;g_BestHasQueen=false;
    g_HumanMoveAt=g_LastMovePublish=g_MoveProgress=0;
    g_ForceRamp={};
}

static void UpdatePotSearch(double now) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Aim);
    if(!permit) {ResetPotSearch();return;}
    if(g_SearchAuthGeneration && g_SearchAuthGeneration!=permit.generation()) ResetPotSearch();
    if (g_ShotLifecycle.pending) return;
    if (!(bAutoAim || AutoPlayEnabled()) || !g_MatchContext.valid ||
        !g_MatchContext.myTurn || !g_IsMyTurn || !g_ShowStrikerGuideline || !g_GeometryValid ||
        g_LocalBaselineId!=g_MatchContext.baselineId || g_IsUserDragging || !SelectedLegalPucks() ||
        !autoplay::hasTimeToSubmit(g_MatchContext.remainingSeconds)) {
        ResetPotSearch();return;
    }
    const uint64_t key=BoardStateKey(false);
    if (key!=g_SearchKey || g_SearchMatch!=g_MatchContext.controller ||
        (!g_MoveRequested && Dist(g_SearchStartStriker,g_StrikerPos)>0.001)) {
        ResetPotSearch();
        g_SearchAuthGeneration=permit.generation();
        g_SearchKey=key;
        g_SearchMatch=g_MatchContext.controller;
        g_SearchStartStriker=g_StrikerPos;
        g_StageAt=now;
        g_ForceRamp.begin(g_FrameScanOptions,now);
        BeginPotCatalog();
    }
    const auto deadline=native_sim::Session::Clock::now()+std::chrono::milliseconds(6);
    if (!g_HasChosenPot) {
        if(AutoPlayEnabled() && !g_BestCleanCount &&
           g_ForceRamp.advance(now,g_MatchContext.remainingSeconds,g_PotCatalog.exhausted())) {
            // Do not wait for a low-power backlog (or one long failed probe)
            // when the native timer calls for a stronger search. The new power
            // gets a fresh isolated simulation, with unchanged shot guards.
            g_PotProbe.reset();
            g_PotCatalog.setForce(g_ForceRamp.percent());
        }
        if (g_PotCatalog.generationDone() &&
            (g_StageProbes>=64u*(g_PotCatalog.stage()+1) || now-g_StageAt>1.0 || g_PotCatalog.exhausted()) &&
            g_PotCatalog.deepen()) {
            g_StageAt=now;g_StageProbes=0;
        }
        // Leave most of the frame slice to native simulation, including on
        // dense breaks and at the finest baseline/angle resolution.
        g_PotCatalog.generateUntil(std::min(deadline,native_sim::Session::Clock::now()+
                                                    std::chrono::milliseconds(1)));
        for (int tries=0;tries<32 && native_sim::Session::Clock::now()<deadline;++tries) {
            if (!g_PotProbe) {
                if (!g_PotCatalog.next(g_ProbeCandidate)) break;
                g_PotProbe=StartNativeShot(g_LivePhysics,g_LiveLocalStrikerId,
                    g_ProbeCandidate.power,g_ProbeCandidate.angle,4800,&g_ProbeCandidate.position,false);
            }
            if(!g_PotProbe) {ResetPotSearch();return;}
            g_PotProbe->advance(deadline);
            if (!g_PotProbe->done()) break; // Resume this exact simulation next frame.
            ++g_StageProbes;
            g_ForceRamp.completedProbe();
            if (autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Sweep360) g_TableAimAngle=g_ProbeCandidate.angle;
            if (g_PotProbe->valid() && IsAnyValidatedPot(g_PotProbe->result())) {
                const auto& result=g_PotProbe->result();
                const int score=autoplay::multiPotScore(g_MatchContext.rules,result.pocketedPuckIds,
                                                       result.pocketedPucksCount,g_FrameScanOptions);
                if(score>g_BestPotScore) {
                    g_BestPotScore=score;
                    g_ChosenPot=g_ProbeCandidate;
                    g_BestCleanCount=result.pocketedPucksCount;
                    g_BestHasQueen=false;
                    if(!g_FirstCleanPotAt) {
                        g_FirstCleanPotAt=now;
                        g_CompareUntil=now+autoplay::comparisonWindow(g_FrameScanOptions,
                            g_MatchContext.remainingSeconds,g_FrameAutoplayMode);
                    }
                    g_PotCatalog.refine(g_ProbeCandidate);
                // A break/combination can pot a different puck from the first hit.
                // Record the actual verified target for the final recheck.
                    for(int i=0;i<result.pocketedPucksCount;++i)
                        if(g_MatchContext.rules.queen&(puck_rules::Mask{1}<<result.pocketedPuckIds[i])) g_BestHasQueen=true;
                    for(int i=0;i<result.pocketedPucksCount;++i) {
                        const int id=result.pocketedPuckIds[i];
                        if((SelectedLegalPucks()&(puck_rules::Mask{1}<<id)) &&
                           (!g_FrameScanOptions.cushionOnly || (result.cushionPotMask&(puck_rules::Mask{1}<<id)))) {
                            g_ChosenPot.targetId=id;break;
                        }
                    }
                }
                // Full-force clean table compares legal multi-pots within its timer budget;
                // it never grants ownership of the opponent's remaining set.
                const bool seekQueen=g_MatchContext.rules.carrom && g_MatchContext.rules.queenState==0 &&
                                     (g_MatchContext.rules.queen&g_MatchContext.rules.onboard) && !g_BestHasQueen;
                if((!g_FrameScanOptions.cleanTable && !seekQueen) || g_BestCleanCount>=g_LivePucksCount) {
                    g_HasChosenPot=true;g_PotChosenAt=now;g_PotProbe.reset();break;
                }
            }
            g_PotProbe.reset();
        }
        const bool urgent=autoplay::ForceRamp::urgent(g_MatchContext.remainingSeconds);
        const double comparison=g_FrameScanOptions.cleanTable?g_CompareUntil-g_FirstCleanPotAt:
            g_MatchContext.rules.carrom && !g_BestHasQueen?0.65:0.25;
        if(g_BestCleanCount && (urgent || now-g_FirstCleanPotAt>=comparison ||
            (g_PotCatalog.exhausted() && g_PotCatalog.stage()==g_FrameScanOptions.maxStage()))) {
            g_HasChosenPot=true;g_PotChosenAt=now;g_PotProbe.reset();
        }
        if (!g_HasChosenPot) return;
    }
    if(!g_AimSubmittedAt) g_AimFrom=g_TableAimAngle;
    if(autoplay::baseMode(g_FrameAutoplayMode)!=autoplay::Mode::Natural || !AutoPlayEnabled()) g_TableAimAngle=g_ChosenPot.angle;
    g_CurrentAimPower=g_ChosenPot.power;
    if (!AutoPlayEnabled()) return;
    auto timing=autoplay::humanTiming(g_FrameAutoplayMode,g_SearchKey,g_MatchContext.remainingSeconds);
    if (now-g_PotChosenAt<timing.decision) return;
    const LocalControl local=EnabledLocalControl((uintptr_t)g_SharedMatchController);
    const NativeMatchContext fresh=ReadNativeMatch(local.object);
    if (!ScanOptionsCurrent() || g_AutoplayMode.load()!=g_FrameAutoplayMode || !fresh.valid || !fresh.myTurn ||
        fresh.controller!=g_MatchContext.controller || fresh.turn!=g_MatchContext.turn ||
        !puck_rules::samePosition(fresh.rules,g_MatchContext.rules) ||
        fresh.strikerId!=g_LiveLocalStrikerId || *(const uint8_t*)(g_LivePhysics+480) ||
        !NativeAimDelegateReady(local.object) || !autoplay::hasTimeToSubmit(fresh.remainingSeconds)) {
        ResetPotSearch();return;
    }
    timing=autoplay::humanTiming(g_FrameAutoplayMode,g_SearchKey,fresh.remainingSeconds);
    const bool natural=autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Natural;
    if(natural && g_MovePhase<2) {
        const auto& board=g_PotCatalog.board();
        if(g_MovePhase==0) {
            g_MovePhase=1;g_HumanMoveAt=now;g_HumanMoveFrom=g_StrikerPos;
            g_HumanWaypoint={(g_StrikerPos.x+g_ChosenPot.position.x)*.5,
                             (g_StrikerPos.y+g_ChosenPot.position.y)*.5};
            // Small reposition/correction even when the initial position works;
            // skip the detour when the clock is short or placement is blocked.
            if(Dist(g_StrikerPos,g_ChosenPot.position)<g_LiveStrikerRadiusTbl &&
               (fresh.remainingSeconds<0 || fresh.remainingSeconds>1.2)) {
                const auto delta=pot_search::delta(board.baselineEnd,board.baselineStart);
                const double length=pot_search::distance(board.baselineEnd,board.baselineStart);
                if(length>0) for(double direction:{g_SearchKey&1?1.0:-1.0,g_SearchKey&1?-1.0:1.0}) {
                    MCPoint p{g_StrikerPos.x+direction*delta.x/length*g_LiveStrikerRadiusTbl*1.4,
                              g_StrikerPos.y+direction*delta.y/length*g_LiveStrikerRadiusTbl*1.4};
                    if(pot_search::placementClear(board,p)) {g_HumanWaypoint=p;break;}
                }
            }
        }
        g_MoveProgress=std::max(g_MoveProgress,autoplay::moveProgress(now-g_HumanMoveAt,timing.move));
        const bool second=g_MoveProgress>=.5;
        const MCPoint a=second?g_HumanWaypoint:g_HumanMoveFrom;
        const MCPoint b=second?g_ChosenPot.position:g_HumanWaypoint;
        const double t=autoplay::smoothProgress(second?g_MoveProgress*2-1:g_MoveProgress*2,1);
        MCPoint p{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
        if(!pot_search::placementClear(board,p)) {
            // Do not publish an interpolated position through an occupied spot.
            p=g_ChosenPot.position;g_MoveProgress=1;
        }
        if(g_MoveProgress<1 && now-g_LastMovePublish<1.0/30.0) return;
        if(Dist(g_StrikerPos,p)>0.001) {
            if(!MoveNativeStriker(fresh,p,g_SearchAuthGeneration)) {ResetPotSearch();return;}
            g_MoveRequested=true;g_MoveRequestedAt=g_LastMovePublish=now;
        }
        if(g_MoveProgress<1) return;
        g_MovePhase=2;g_MoveRequestedAt=now;
        return; // Observe the native position on the next frame before aiming.
    }
    if (Dist(g_StrikerPos,g_ChosenPot.position)>0.001) {
        g_FinalPotProbe.reset();
        if (g_MovePhase<2) {
            if (!MoveNativeStriker(fresh,g_ChosenPot.position,g_SearchAuthGeneration)) {ResetPotSearch();return;}
            g_MoveRequested=true;g_MoveRequestedAt=now;g_MovePhase=2;
        } else if (now-g_MoveRequestedAt>1.5) ResetPotSearch();
        return;
    }
    if (!runtime_profile::ready()) { ResetPotSearch(); return; }
    if (!g_AimSubmittedAt) {
        const double angle=autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Natural?g_AimFrom:g_ChosenPot.angle;
        g_AimVisualPower=natural?g_ChosenPot.power*.2:g_ChosenPot.power;
        if(!AimAuthorized(AuthFeature::Autoplay,g_SearchAuthGeneration,local.object,fresh.strikerId,angle,g_AimVisualPower)) {ResetPotSearch();return;}
        g_AimSubmittedAt=now;return;
    }
    const double held=now-g_AimSubmittedAt;
    if(autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Natural) {
        g_TableAimAngle=autoplay::aimAt(g_AimFrom,g_ChosenPot.angle,held,timing,g_SearchKey);
        g_AimVisualPower=autoplay::powerAt(g_ChosenPot.power,held,timing);
        if(!AimAuthorized(AuthFeature::Autoplay,g_SearchAuthGeneration,local.object,fresh.strikerId,g_TableAimAngle,g_AimVisualPower)) {ResetPotSearch();return;}
        if(held<timing.approach+timing.adjust) return;
        if(!g_FinalAimAt) g_FinalAimAt=now;
    } else if(held<timing.settle) return;
    if (!g_FinalPotProbe)
        g_FinalPotProbe=StartNativeShot(g_LivePhysics,fresh.strikerId,
            g_ChosenPot.power,g_ChosenPot.angle,4800,nullptr,false);
    if(!g_FinalPotProbe) {ResetPotSearch();return;}
    g_FinalPotProbe->advance(deadline);
    if (!g_FinalPotProbe->done()) return;
    if(natural && now-g_FinalAimAt<timing.settle) return;
    if (!g_FinalPotProbe->valid() || !IsValidatedPot(g_FinalPotProbe->result(),g_ChosenPot.targetId)) {
        ResetPotSearch();return;
    }
    const LocalControl releaseControl=EnabledLocalControl((uintptr_t)g_SharedMatchController);
    const NativeMatchContext releaseMatch=ReadNativeMatch(releaseControl.object);
    if (!ScanOptionsCurrent() || g_AutoplayMode.load()!=g_FrameAutoplayMode || releaseControl.object!=local.object ||
        !releaseMatch.valid || !releaseMatch.myTurn || releaseMatch.turn!=fresh.turn ||
        releaseMatch.controller!=fresh.controller || releaseMatch.legalPucks!=fresh.legalPucks ||
        !puck_rules::samePosition(releaseMatch.rules,fresh.rules) ||
        !autoplay::hasTimeToSubmit(releaseMatch.remainingSeconds) ||
        *(const uint8_t*)(g_LivePhysics+480)) {ResetPotSearch();return;}
    if(!ReleaseAuthorized(AuthFeature::Autoplay,g_SearchAuthGeneration,local.object,fresh.strikerId,
                         (unsigned)std::clamp(held*1000.0,1.0,25000.0),g_ChosenPot.angle,g_ChosenPot.power,now)) {ResetPotSearch();return;}
    g_LastAutoShotTime=now;
    g_ShowStrikerGuideline=false;
    ResetPotSearch();
}
