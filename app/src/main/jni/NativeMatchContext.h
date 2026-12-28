#pragma once
#include "offsets.h"
#include "PuckRules.h"

struct NativeMatchContext {
    uintptr_t controller = 0, model = 0, turn = 0, player = 0;
    int strikerId = -1, baselineId = -1;
    puck_rules::Mask legalPucks = 0;
    puck_rules::Metadata metadata;
    puck_rules::Position rules;
    double remainingSeconds=-1;
    bool myTurn = false, pointsMode = false, valid = false;
};
using PlayerIndex_fn = int (*)(uintptr_t, uintptr_t);
using TeamHasPuck_fn = bool (*)(uintptr_t, int);
using ControlsAim_fn = void (*)(uintptr_t, int, double, double);
using ControlsRelease_fn = void (*)(uintptr_t, int, char, unsigned, double, double);
using DiscSetPosition_fn = void (*)(uintptr_t, double, double);
static PlayerIndex_fn p_playerIndex = nullptr;
static TeamHasPuck_fn p_teamHasPuck = nullptr;
static DiscSetPosition_fn p_discSetPosition = nullptr;
static NativeMatchContext g_MatchContext;

static bool GamePointer(uintptr_t p) { return p >= 0x10000 && !(p & 7); }
static puck_rules::Type NativePuckAsset(uintptr_t s) {
    const uint8_t tag=*(const uint8_t*)s;
    const size_t length=(tag&1)?*(const size_t*)(s+offsets::Field_NativeMatchContext_s_8):tag>>1;
    if(length>64) return puck_rules::Unknown;
    const uintptr_t data=(tag&1)?*(const uintptr_t*)(s+offsets::Field_NativeMatchContext_s_16):s+1;
    return data>=0x10000?puck_rules::assetType((const char*)data,length):puck_rules::Unknown;
}
static bool SameNativePlayer(uintptr_t a, uintptr_t b) {
    if (!GamePointer(a) || !GamePointer(b)) return false;
    if (a == b) return true;
    auto stringData = [](uintptr_t s, size_t& length) -> const char* {
        const auto tag = *(const uint8_t*)s;
        length = (tag & 1) ? *(const size_t*)(s + offsets::Field_NativeMatchContext_s_8) : tag >> 1;
        if (!length || length > 256) return nullptr;
        const uintptr_t p = (tag & 1) ? *(const uintptr_t*)(s + offsets::Field_NativeMatchContext_s_16) : s + 1;
        return p >= 0x10000 ? (const char*)p : nullptr;
    };
    size_t an = 0, bn = 0;
    const char* ap = stringData(a, an);
    const char* bp = stringData(b, bn);
    return ap && bp && an == bn && !memcmp(ap, bp, an);
}

#include "NativeTurnClock.h"

static NativeMatchContext ReadNativeMatch(uintptr_t localController) {
    NativeMatchContext out;
    if (!GamePointer(localController) || !g_LibgameBase || !p_playerIndex || !p_teamHasPuck) return out;
    const uintptr_t closure = *(const uintptr_t*)(localController + offsets::Field_NativeMatchContext_localController_112); // release delegate+32
    if (!GamePointer(closure)) return out;
    const uintptr_t cvt = *(const uintptr_t*)closure;
    // Accept only the verified TurnBased release closure, not tutorial/golden-shot delegates.
    if (cvt != g_LibgameBase + offsets::TurnBasedReleaseVtable) return out;
    out.controller = *(const uintptr_t*)(closure + offsets::Field_NativeMatchContext_closure_8);
    if (!GamePointer(out.controller)) return out;
    const uintptr_t vt = *(const uintptr_t*)out.controller;
    if (vt < g_LibgameBase + offsets::RelroFirstVtable || vt >= g_LibgameBase + offsets::RelroEnd) return out;
    uintptr_t typeInfo = *(const uintptr_t*)(vt - 8);
    bool knownMode = false;
    // Factory MakeSharedEnabler instances have their own RTTI. Walk the
    // verified single-inheritance chain to the closest concrete game mode.
    for (int depth = 0; depth < 8; ++depth) {
        if (typeInfo < g_LibgameBase + offsets::RelroStart || typeInfo + 24 >= g_LibgameBase + offsets::RelroEnd) break;
        const uintptr_t typeName = *(const uintptr_t*)(typeInfo + offsets::Field_NativeMatchContext_typeInfo_8);
        if (typeName == g_LibgameBase + offsets::Symbol_ZTS26MatchControllerPointCarrom || typeName == g_LibgameBase + offsets::Symbol_ZTS28MatchControllerPointDiscPool) {
            out.pointsMode = knownMode = true;
            break;
        }
        if (typeName == g_LibgameBase + offsets::Symbol_ZTS21MatchControllerCarrom || typeName == g_LibgameBase + offsets::Symbol_ZTS23MatchControllerDiscPool) {
            out.rules.carrom = typeName == g_LibgameBase + offsets::Symbol_ZTS21MatchControllerCarrom;
            knownMode = true;
            break;
        }
        if (*(const uintptr_t*)typeInfo != g_LibgameBase + offsets::SingleInheritanceTypeInfoVtable) break;
        typeInfo = *(const uintptr_t*)(typeInfo + offsets::Field_NativeMatchContext_typeInfo_16);
    }
    if (!knownMode) return out;

    out.model = *(const uintptr_t*)(out.controller + offsets::Field_NativeMatchContext_out_controller_72);
    if (!GamePointer(out.model)) return out;
    // IDA 197DE14 increments this native next-disc ID, not a fixed 19 count.
    const unsigned allocated=*(const unsigned*)(out.model+offsets::Field_NativeMatchContext_out_model_744);
    if(!allocated || allocated>puck_rules::Capacity) return out;
    out.turn = *(const uintptr_t*)(out.model + offsets::Field_NativeMatchContext_out_model_752);
    out.player = *(const uintptr_t*)(out.model + offsets::Field_NativeMatchContext_out_model_664);
    if (!GamePointer(out.turn) || !GamePointer(out.player)) return out;
    const uintptr_t active = *(const uintptr_t*)(out.turn + offsets::Field_NativeMatchContext_out_turn_88);
    const uintptr_t baselineOwner = *(const uintptr_t*)(out.turn + offsets::Field_NativeMatchContext_out_turn_80);
    if (!GamePointer(active) || !GamePointer(baselineOwner)) return out;
    out.myTurn = SameNativePlayer(out.player, active);
    if (!out.myTurn) return out;
    out.strikerId = p_playerIndex(out.model, active);
    out.baselineId = p_playerIndex(out.model, baselineOwner);
    if (out.strikerId != *(const int*)(localController + offsets::Field_NativeMatchContext_localController_8)) return out;

    const int teamId = *(const int*)(out.player + offsets::Field_NativeMatchContext_out_player_448);
    const uintptr_t teams = *(const uintptr_t*)(out.model + offsets::Field_NativeMatchContext_out_model_640);
    const uintptr_t teamsEnd = *(const uintptr_t*)(out.model + offsets::Field_NativeMatchContext_out_model_648);
    if (!GamePointer(teams) || teamsEnd < teams || (teamsEnd-teams)%96 || teamsEnd-teams>8*96) return out;
    // IDA 0x197DE14 allocates sequential IDs, including ordinary ID 0 in
    // queenless modes. 0x1A02480 resolves the rendered asset via Team+32.
    puck_rules::Mask membership=0;
    for(uintptr_t team=teams;team<teamsEnd;team+=96) {
        const auto type=NativePuckAsset(team+offsets::TeamAssetString);
        for(int id=0;id<puck_rules::Capacity;++id) if(p_teamHasPuck(team,id)) {
            const puck_rules::Mask bit=puck_rules::Mask{1}<<id;
            if(membership&bit) return out;
            membership|=bit;
            out.metadata.assign(id,type);
            if(type==puck_rules::Queen) out.rules.queen|=bit;
            else if(*(const int*)team==teamId) out.rules.own|=bit;
            else out.rules.opponent|=bit;
        }
    }
    if(!puck_rules::resolveCarromQueen(out.rules,out.metadata,membership)) return out;
    const uintptr_t begin=*(const uintptr_t*)(out.turn+offsets::Field_NativeMatchContext_out_turn_32),end=*(const uintptr_t*)(out.turn+offsets::Field_NativeMatchContext_out_turn_40);
    if(!GamePointer(begin) || end<begin || (end-begin)%96 || end-begin>puck_rules::Capacity*96) return out;
    puck_rules::Mask seen=0;
    for(uintptr_t disc=begin;disc<end;disc+=96) {
        const int id=*(const int*)disc;
        if(id<0 || unsigned(id)>=allocated || !(membership&(puck_rules::Mask{1}<<id)) ||
           (seen&(puck_rules::Mask{1}<<id))) return out;
        seen|=puck_rules::Mask{1}<<id;
        if(*(const int*)(disc+offsets::Field_NativeMatchContext_disc_56)==1) out.rules.onboard|=puck_rules::Mask{1}<<id;
    }
    out.rules.points=out.pointsMode;
    if(out.pointsMode) out.rules.own=out.rules.onboard&~out.rules.queen;
    // Only the concrete Carrom state has these fields. Point and DiscPool
    // states must never be read past their own layout.
    if(out.rules.carrom) {
        out.rules.queenState=*(const int*)(out.turn+offsets::Field_NativeMatchContext_out_turn_240);
        const uintptr_t coverPlayer=*(const uintptr_t*)(out.turn+offsets::Field_NativeMatchContext_out_turn_248);
        // The no-cover sentinel is an empty string, not a full Player object.
        // Read the owner only while cover is actually due.
        out.rules.coverIsOurs=out.rules.queenState==1 && GamePointer(coverPlayer) &&
                             *(const int*)(coverPlayer+offsets::Field_NativeMatchContext_coverPlayer_448)==teamId;
        if(out.rules.queenState<0 || out.rules.queenState>2) return out;
    }
    out.legalPucks=out.rules.targets();
    out.valid=out.legalPucks!=0 && out.baselineId>=0 && out.baselineId<4;
    out.rules.valid=out.valid;
    if(out.valid) out.remainingSeconds=native_turn_clock::read(out.controller,out.player);
    return out;
}

static bool NativeAimDelegateReady(uintptr_t ctrl) {
    if (!GamePointer(ctrl)) return false;
    const uintptr_t closure = *(const uintptr_t*)(ctrl + offsets::Field_NativeMatchContext_ctrl_64);
    return GamePointer(closure) && *(const uintptr_t*)closure == g_LibgameBase + offsets::TurnBasedAimVtable;
}

// Same position-publish + native smooth-move sequence as the striker-bar
// delegate 0x1A0522C, but our point is already in table space.
static bool MoveNativeStriker(const NativeMatchContext& match, MCPoint point, uint64_t generation) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Autoplay,generation);
    if(!permit) return false;
    const auto moveOffset=runtime_profile::get(2);
    if (!match.valid || !match.myTurn || !moveOffset || !ValidTablePoint(point)) return false;
    const uintptr_t input = *(const uintptr_t*)(match.controller + offsets::Field_NativeMatchContext_match_controller_56);
    if (!GamePointer(input)) return false;
    const uintptr_t vt = *(const uintptr_t*)input;
    if (vt < g_LibgameBase + offsets::RelroStart || vt + 80 >= g_LibgameBase + offsets::RelroEnd) return false;
    const uintptr_t fn = *(const uintptr_t*)(vt + offsets::Field_NativeMatchContext_vt_72);
    if (fn < g_LibgameBase + offsets::TextStart || fn >= g_LibgameBase + offsets::TextEnd) return false;
    using PublishPosition = void (*)(uintptr_t, double, double, double, double);
    if(!permit) return false;
    ((PublishPosition)fn)(input, point.x, point.y, 0.0, 0.0);
    if(!permit) return false;
    reinterpret_cast<moveStrikerSmooth_fn>(g_LibgameBase+moveOffset)(
        g_SharedMatchController, nullptr, match.strikerId, point.x, point.y, 0);
    return true;
}

// These are the only live aim/release calls made by our feature code. Permit
// generation binds multi-frame work to the login which requested it.
static bool AimAuthorized(AuthFeature feature,uint64_t generation,uintptr_t control,int striker,double angle,double power) {
    auto permit=RequireAuthorizedFeature(feature,generation);
    const auto aimOffset=permit ? runtime_profile::get(0) : 0;
    if(!permit || (feature!=AuthFeature::Autoplay && feature!=AuthFeature::GoldenShot) ||
       !GamePointer(control) || !aimOffset || striker<0 || striker>1 ||
       !std::isfinite(angle) || !std::isfinite(power) || power<0 || power>1) return false;
    reinterpret_cast<ControlsAim_fn>(g_LibgameBase+aimOffset)(
        control+offsets::Field_NativeMatchContext_control_32,striker,angle,power);
    return true;
}
static bool ReleaseAuthorized(AuthFeature feature,uint64_t generation,uintptr_t control,int striker,unsigned held,double angle,double power,double now) {
    auto permit=RequireAuthorizedFeature(feature,generation);
    const auto releaseOffset=permit ? runtime_profile::get(1) : 0;
    if(!permit || (feature!=AuthFeature::Autoplay && feature!=AuthFeature::GoldenShot) ||
       !GamePointer(control) || !releaseOffset || striker<0 || striker>1 ||
       !std::isfinite(angle) || !std::isfinite(power) || power<=0 || power>1 || held>25000) return false;
    g_ShotLifecycle.submitted(now);
    reinterpret_cast<ControlsRelease_fn>(g_LibgameBase+releaseOffset)(
        control+offsets::Field_NativeMatchContext_control_80,striker,1,held,angle,power);
    return true;
}
