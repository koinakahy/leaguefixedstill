#pragma once
#include "offsets.h"
#include "QueuePolicy.h"
#include <type_traits>

// Module identity and versioned RVAs come from offsets.h. Native UI callbacks retain the game's balance, level,
// matchmaking and error paths; there is no fabricated queue/network request.
namespace native_queue {
static std::atomic<uint64_t> configBits{0};
static std::atomic<uint64_t> configGeneration{0};
static std::atomic<const char*> status{"Auto Queue is off"};
static auto_queue::Gate gate;
static double lastPoll=0,lastBack=0;
static auto_queue::Navigation navigation;
static uint64_t authGeneration=0;
template<class T,class... A> T call(uintptr_t rva,A... args) {
#ifdef CARROM_QUEUE_HOST_TEST
    return reinterpret_cast<T(*)(A...)>(QueueHostAddress(rva))(args...);
#else
    return reinterpret_cast<T(*)(A...)>(g_LibgameBase+rva)(args...);
#endif
}
template<class T,class... A> T message(uintptr_t object,uintptr_t selector,A... args) {
    const uintptr_t sel=g_LibgameBase+selector;
    const uintptr_t imp=call<uintptr_t>(offsets::ObjcLookupImplementation,object,sel);
    if(imp) return reinterpret_cast<T(*)(uintptr_t,uintptr_t,A...)>(imp)(object,sel,args...);
    if constexpr(!std::is_void_v<T>) return T{};
}
// Mutating queue callbacks, including the non-void fast-entry delegate, must
// pass the native session boundary immediately before dispatch.
template<class T,class... A> T action(uintptr_t rva,A... args) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Queue,authGeneration);
    const auto_queue::Config config{configBits.load()};
    if(!permit || !config.ready() || config.bits!=gate.config ||
       configGeneration.load()!=permit.generation()) {
        if constexpr(!std::is_void_v<T>) return T{}; else return;
    }
    return call<T>(rva,args...);
}
static bool stringEquals(uintptr_t object,const char* expected) {
    if(!GamePointer(object)) return false;
    const auto tag=*(const uint8_t*)object;
    const size_t size=(tag&1)?*(const size_t*)(object+offsets::Field_NativeAutoQueue_object_8):tag>>1;
    if(size!=strlen(expected) || size>64) return false;
    const uintptr_t data=(tag&1)?*(const uintptr_t*)(object+offsets::Field_NativeAutoQueue_object_16):object+1;
    return data>=0x10000 && !memcmp((const void*)data,expected,size);
}
static void configure(int feature,int value) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Queue);
    if(!permit) return;
    if(configGeneration.load()!=permit.generation()) configBits.fetch_and(~uint64_t(1));
    configGeneration.store(permit.generation());
    uint64_t previous=configBits.load(),next;
    do {
        next=auto_queue::configure({previous},feature,value).bits;
    } while(!configBits.compare_exchange_weak(previous,next));
}
static const char* className(uintptr_t cls) {
    if(cls<g_LibgameBase+offsets::RelroEnd || cls+24>=g_LibgameBase+offsets::ObjcClassUpperBound) return nullptr;
    const uintptr_t name=*(const uintptr_t*)(cls+offsets::Field_NativeAutoQueue_cls_16);
    if(name<g_LibgameBase+offsets::ClassNameLowerBound || name+128>=g_LibgameBase+offsets::TextStart ||
       !memchr((const void*)name,0,128)) return nullptr;
    return (const char*)name;
}
static bool promotionReady(uintptr_t node,uintptr_t& container) {
    if(*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936)) return false; // MenuStateNode input blocker.
    container=*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_1136);
    if(!GamePointer(container) ||
       native_turn_clock::imp(container,offsets::Sel_backButtonCallback_2A6A130)!=g_LibgameBase+offsets::Method_backButtonCallback_1DF41F0 ||
       *(const uint8_t*)(container+offsets::Field_NativeAutoQueue_container_972)) return false; // Already leaving.
    const uintptr_t popup=*(const uintptr_t*)(container+offsets::Field_NativeAutoQueue_container_960);
    if(popup) {
        // The offer's real X. Preserve close notifications and native cleanup,
        // without executing configurable backButtonAction (may open a purchase).
        if(!GamePointer(popup) ||
           native_turn_clock::imp(popup,offsets::Sel_exitButtonCallback)!=g_LibgameBase+offsets::Method_exitButtonCallback ||
           *(const uint8_t*)(popup+offsets::Field_NativeAutoQueue_popup_1456)) return false;
        const uintptr_t close=*(const uintptr_t*)(popup+offsets::Field_NativeAutoQueue_popup_1448); // createExitButton 235A75C.
        if(GamePointer(close) && message<uint8_t>(close,offsets::Sel_isVisible) &&
           message<uint8_t>(close,offsets::Sel_isEnabled)) return true;
        // Fullscreen remote offers (shops/streaks/etc.) use the outer footer
        // Back instead of an inner X. IDA 1D64034 reads node+1144; 1D48310 and
        // 1D482C4 use its +936 real button for visibility/enabled state.
        const uintptr_t footer=*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_1144);
        if(native_turn_clock::imp(footer,offsets::Sel_isBackButtonVisible)!=g_LibgameBase+offsets::Method_isBackButtonVisible) return false;
        const uintptr_t back=*(const uintptr_t*)(footer+offsets::Field_NativeAutoQueue_footer_936);
        return GamePointer(back) && message<uint8_t>(footer,offsets::Sel_isBackButtonVisible) &&
               message<uint8_t>(back,offsets::Sel_isEnabled);
    }
    const uintptr_t carousel=*(const uintptr_t*)(container+offsets::Field_NativeAutoQueue_container_936);
    // Cyclic offers have a different close path. Never force it during a
    // transaction/locked carousel; normal Back performs the closing cleanup.
    return GamePointer(carousel) &&
        native_turn_clock::imp(carousel,offsets::Sel_isTableLocked)==g_LibgameBase+offsets::Method_isTableLocked &&
        !message<uint8_t>(carousel,offsets::Sel_isTableLocked);
}
struct DismissAction { bool known=false; uintptr_t callback=0; };
static uintptr_t goldenBackView() {
    // IDA: MenuStateGame Back -> GameManager+8 -> CarromGameManager+232.
    // Golden controller's menu Back (19F3384) is a no-op. Its displayed view's
    // own Back (1984898) is the real exit path. Never use a stale table pointer.
    const uintptr_t manager=call<uintptr_t>(offsets::GameManagerShared);
    if(!GamePointer(manager)) return 0;
    const uintptr_t game=*(const uintptr_t*)(manager+offsets::Field_NativeAutoQueue_manager_8);
    if(!GamePointer(game) || *(const uintptr_t*)game!=g_LibgameBase+offsets::Vtable_ZTI17CarromGameManager) return 0;
    const uintptr_t controller=*(const uintptr_t*)(game+offsets::Field_NativeAutoQueue_game_232);
    if(!GamePointer(controller)) return 0;
    const uintptr_t vt=*(const uintptr_t*)controller;
    if(vt!=g_LibgameBase+offsets::GoldenControllerVtable && vt!=g_LibgameBase+offsets::LuckyControllerVtable) return 0;
    const uintptr_t view=*(const uintptr_t*)(controller+offsets::Field_NativeAutoQueue_controller_64);
    if(!GamePointer(view) || *(const uintptr_t*)view!=g_LibgameBase+offsets::Class_GameplayGoldenShotView ||
       !GamePointer(*(const uintptr_t*)(view+offsets::Field_NativeAutoQueue_view_1120))) return 0;
    const uintptr_t back=*(const uintptr_t*)(view+offsets::Field_NativeAutoQueue_view_1064); // Getter 198496C.
    // 19844B8 shows Back in idle; 1984784 hides it throughout shot animation.
    return GamePointer(back) && message<uint8_t>(back,offsets::Sel_isVisible)?view:0;
}
static DismissAction rewardDismissal(uintptr_t node,uintptr_t cls) {
    // Explicit dismissal/continue allowlist, NOT a blanket exemption for
    // Reward/Claim/Purchase names. No collect-ad, buy, exchange or claim-cost call.
    if(cls==g_LibgameBase+offsets::Class_RewardsMultiplierPopup) { // RewardsMultiplierPopup: Extra Rewards.
        if(native_turn_clock::imp(node,offsets::Sel_backButtonCallbackImpl)!=g_LibgameBase+offsets::Method_backButtonCallbackImpl_1A718A4 ||
           native_turn_clock::imp(node,offsets::Sel_getBackButtonOverlayNode)!=g_LibgameBase+offsets::Method_getBackButtonOverlayNode) return {true,0};
        const uintptr_t back=call<uintptr_t>(offsets::Method_getBackButtonOverlayNode,node);
        return {true,GamePointer(back) && message<uint8_t>(back,offsets::Sel_isBackButtonVisible)?offsets::Method_backButtonCallbackImpl_1A718A4:0u};
    }
    if(cls==g_LibgameBase+offsets::Class_CollectionShowAwardedRewardsPopup) { // Already-awarded collection reveal.
        // 18DD404 explicitly stops an in-progress reveal when +1168 is set,
        // then advances the already-awarded queue. Waiting for that flag made
        // the normal "Tap anywhere" path unavailable during the reveal.
        return {true,!*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936) &&
            native_turn_clock::imp(node,offsets::Sel_tryOpenNextReward)==g_LibgameBase+offsets::Method_tryOpenNextReward?offsets::Method_onClickOpenNextReward:0u};
    }
    if(cls==g_LibgameBase+offsets::Class_GenericClaimRewardsMenu || cls==g_LibgameBase+offsets::Class_CollectionClaimRewardsPopup) {
        // Generic/collection reward reveal ONLY. Golden/Lucky/cost claim menus
        // are excluded. Continue drains the native, already-created reward queue.
        // Module 1486: tryOpenNextReward (1BCE574) sets _isAnimating (+1064)
        // for each open card. Continue (1BCF228) clears it and advances the pack.
        // Waiting for that flag to clear before tapping deadlocks 3/4-card packs.
        // Check the real MenuStateNode input blocker, NOT the open-card flag.
        return {true,!*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936) &&
            native_turn_clock::imp(node,offsets::Sel_continueToNextReward)==g_LibgameBase+offsets::Method_continueToNextReward &&
            native_turn_clock::imp(node,offsets::Sel_tryOpenNextReward_2957ED0)==g_LibgameBase+offsets::Method_tryOpenNextReward_1B71838?offsets::Method_onClickOpenNextReward_1B724B4:0u};
    }
    if(cls==g_LibgameBase+offsets::Class_MenuGachaOpenChest || cls==g_LibgameBase+offsets::Class_GameMenuGachaOpenChest) {
        // Tap-through of an already-open chest, never purchaseButtonPressed.
        if(*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936) || // Native disableInput during Back/transactions.
           !*(const uint8_t*)(node+offsets::Field_NativeAutoQueue_node_1032) || *(const uint8_t*)(node+offsets::Field_NativeAutoQueue_node_1033) ||
           native_turn_clock::imp(node,offsets::Sel_backButtonCallback)!=g_LibgameBase+offsets::Method_backButtonCallback_1D3A718 ||
           native_turn_clock::imp(node,offsets::Sel_chestPressed)!=g_LibgameBase+offsets::NativeAutoQueue_Address_1D3AF44) return {true,0};
        const uintptr_t view=*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_992);
        if(!GamePointer(view) || *(const uintptr_t*)view!=g_LibgameBase+offsets::Class_MenuGachaOpenChestView) return {true,0};
        const uintptr_t back=*(const uintptr_t*)(view+offsets::Field_NativeAutoQueue_view_1136);
        if(GamePointer(back) && message<uint8_t>(back,offsets::Sel_isVisible))
            return {true,message<uint8_t>(back,offsets::Sel_isEnabled)?offsets::Method_backButtonCallback_1D3A718:0u};
        return {true,offsets::NativeAutoQueue_Address_1D3AF44}; // The game's animation/input guard remains in force.
    }
    if(cls==g_LibgameBase+offsets::Class_RewardCollectedPopup) { // Already-received reward notification.
        return {true,native_turn_clock::imp(node,offsets::Sel_backButtonCallbackImpl)==g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D61278?offsets::Method_backButtonCallbackImpl_1D61278:0u};
    }
    return {};
}
static void tick(double now,bool specialShotBusy=false) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Queue);
    if(!permit) {
        configBits.fetch_and(~uint64_t(1));gate={};navigation.reset();authGeneration=0;
        status="Login required";return;
    }
    if(configGeneration.load()!=permit.generation()) configBits.fetch_and(~uint64_t(1));
    if(authGeneration!=permit.generation()) {gate={};navigation.reset();authGeneration=permit.generation();}
    const auto_queue::Config config{configBits.load()};
    const auto timing=auto_queue::timing(config);
    if(!g_LibgameBase || now-lastPoll<timing.poll) return;
    lastPoll=now;
    if(config.bits!=gate.config) navigation.reset();
    gate.observe(config,false);
    if(!config.ready()) {status=(config.bits&1)?"Select a game mode and table price":"Auto Queue is off";return;}
    status="Waiting for native menu data";
    const uintptr_t manager=call<uintptr_t>(offsets::MenuManagerShared);
    if(!GamePointer(manager) || !*(const uint64_t*)(manager+offsets::Field_NativeAutoQueue_manager_48)) return;
    if(*(const uint8_t*)(manager+offsets::Field_NativeAutoQueue_manager_104)) {status="Waiting for menu transition";return;}
    const int state=call<int>(offsets::MenuManagerCurrentState,manager);
    const bool resultsBelow=call<uint8_t>(offsets::MenuManagerContainsState,manager,int(43))!=0;
    const bool inMatch=auto_queue::activeMatch(state,g_IsInMatch && now-g_LastMatchUpdateTime<0.3,resultsBelow);
    // Track gameplay too: otherwise returning to the SAME Home/tier ID can
    // retain opened/scroll latches from before the preceding match.
    navigation.observe(state,now);
    // StateEntry.instance resolves the currently displayed node. Never retain
    // borrowed menu/child pointers across frames or call a hidden cached menu.
    const uintptr_t entry=call<uintptr_t>(offsets::MenuManagerGetStateEntry,manager,(unsigned)state);
    if(!GamePointer(entry)) return;
    const uintptr_t node=message<uintptr_t>(entry,offsets::Sel_instance);
    if(!GamePointer(node)) return;
    navigation.observeNode(node,now);
    const uintptr_t cls=*(const uintptr_t*)node;
    const auto unchanged=[&]() {return bool(permit) && configBits.load()==config.bits &&
        !*(const uint8_t*)(manager+offsets::Field_NativeAutoQueue_manager_104) && call<int>(offsets::MenuManagerCurrentState,manager)==state;};
    const char* name=className(cls);
    const auto reward=rewardDismissal(node,cls);
    if(reward.known) {
        status="Waiting for reward screen Back / Continue";
        if(*(const int*)(node+offsets::Field_NativeAutoQueue_node_944)!=state || !reward.callback ||
           now-navigation.stateSince<timing.screen || now-lastBack<timing.back || !unchanged()) return;
        lastBack=now;status="Leaving reward screen (no ad or purchase)";
        action<void>(reward.callback,node);
        return; // Hidden table updates behind post-match rewards are not a new match.
    }
    const uintptr_t backImpl=native_turn_clock::imp(node,offsets::Sel_backButtonCallbackImpl);
    // Identify the native behavior, not a particular event's class/season.
    // Matching the implementation also validates its inherited ivar layout.
    const bool promotion=backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D64454;
    if(promotion && *(const int*)(node+offsets::Field_NativeAutoQueue_node_944)==state) {
        // A hidden TableNode may still tick behind an offer. Dismiss the verified
        // popup before the heartbeat guard; a popup is NOT match acknowledgement
        // and this branch can never submit an entry or navigate out of a match.
        status="Waiting for popup close readiness";
        if(now-navigation.stateSince<timing.screen || now-lastBack<timing.back || !unchanged()) return;
        uintptr_t container=0;
        if(promotion && !promotionReady(node,container)) {
            status="Offer close unavailable or transaction busy";return;
        }
        if(!unchanged()) return;
        lastBack=now;
        status="Closing promotion";
        action<void>(offsets::Method_backButtonCallback_1DF41F0,container);
        return;
    }
    // These verified ordinary menus can retain a stale hidden TableNode too.
    // Prefer verified navigation semantics over seasonal names. Subclasses and
    // differently configured events reusing these methods need no new name.
    if(cls==g_LibgameBase+offsets::Class_MenuStateGameCarrom && backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D66700 && !specialShotBusy &&
       *(const int*)(node+offsets::Field_NativeAutoQueue_node_944)==state && !*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936) &&
       native_turn_clock::imp(node,offsets::Sel_hasInputBlocker)==g_LibgameBase+offsets::Method_hasInputBlocker) {
        const uintptr_t view=goldenBackView();
        if(view) {
            status="Waiting for shot screen Back";
            if(now-navigation.stateSince<timing.screen || now-lastBack<timing.back || !unchanged()) return;
            lastBack=now;status="Leaving shot screen";
            action<void>(offsets::Method_backButtonCallback,view);return;
        }
    }
    // Native menu-manager Back dispatch (IDA 1D6E074): resolve the CURRENT node,
    // check hasInputBlocker, then call its own backButtonCallbackImpl. This
    // preserves subclass cleanup without enumerating seasonal/event names.
    // Never dispatch the base app-exit method or an unverified gameplay Back.
    const bool managedBack=state!=5 && state!=7 && state!=40 && state!=43 &&
        (!auto_queue::protectedBackScreen(name) ||
         backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl || backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl_1BA2050) &&
        native_turn_clock::imp(node,offsets::Sel_hasInputBlocker)==g_LibgameBase+offsets::Method_hasInputBlocker &&
        backImpl>=g_LibgameBase+offsets::TextStart && backImpl<g_LibgameBase+offsets::TextEnd &&
        backImpl!=g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D72AA8 && backImpl!=g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D66700;
    if(managedBack) {
        status="Waiting for screen Back";
        if(*(const int*)(node+offsets::Field_NativeAutoQueue_node_944)!=state || *(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936) ||
           now-navigation.stateSince<timing.screen || now-lastBack<timing.back || !unchanged()) return;
        lastBack=now;status="Closing current screen";
        action<void>(offsets::MenuManagerGoHome,manager);
        return; // Hidden table ticks behind a popup must not acknowledge an entry.
    }
    const bool ordinaryLobby=auto_queue::lobbyName(name) ||
        backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl_1BA2050 || // CustomEventMenu native navigation.
        backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl || // Calendar native Home route.
        backImpl==g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D744EC;   // Tier selector native Home route.
    gate.observe(config,inMatch && !ordinaryLobby);
    if(inMatch && !ordinaryLobby) {status="Match in progress - queue after Results";return;}
    if(now-navigation.stateSince<timing.screen) return;
    const auto completeCycle=[&]() {
        if(gate.home()) navigation.clearActions();
    };
    const auto homeRoute=[&]() {
        if(now-lastBack<timing.back || !unchanged() || !gate.maySubmit()) return;
        lastBack=now;
        status="Returning to Home";
        // IDA 1D744EC: the tier's normal Back uses enter(5), NOT state 7.
        // enter keeps priority, connectivity and animation paths intact.
        action<void>(offsets::MenuManagerEnterState,manager,unsigned(5),char(0));
    };
    if(state==43 && (cls==g_LibgameBase+offsets::Class_MenuMatchResults || cls==g_LibgameBase+offsets::Class_GameMenuMatchResults)) {
        status="Waiting for Results Back button";
        if(gate.returned || now-navigation.stateSince<timing.results) return;
        if(native_turn_clock::imp(node,offsets::Sel_backButtonCallbackImpl)!=g_LibgameBase+offsets::Method_backButtonCallbackImpl_1D5EBD0 ||
           native_turn_clock::imp(node,offsets::Sel_getBackButtonOverlayNode_2A64C40)!=g_LibgameBase+offsets::Method_getBackButtonOverlayNode_1D59F50) return;
        const uintptr_t back=call<uintptr_t>(offsets::Method_getBackButtonOverlayNode_1D59F50,node);
        if(!GamePointer(back) || !message<uint8_t>(back,offsets::Sel_isBackButtonVisible) || !unchanged()) return;
        gate.results(); // Results acknowledges a completed match even if its heartbeat was missed.
        status="Leaving Results for the next match";
        action<void>(offsets::Method_backButtonCallbackImpl_1D5EBD0,node); // Normal results Back callback, not Rematch.
        return;
    }
    if((state==5 || state==7) && cls==g_LibgameBase+offsets::Class_MenuMain) {
        completeCycle();
        status="Waiting to open selected game mode";
        if(!navigation.mayOpenMode(now,config.human()) || !gate.maySubmit() || !unchanged()) return;
        navigation.openingMode(now);
        status="Opening selected game mode";
        const uintptr_t callback=config.mode()==1?offsets::HomePlayDiscPoolCallback:config.mode()==2?offsets::HomeSelectFreestyle:offsets::HomePlayCarromCallback;
        action<void>(callback,node); // Disc Pool / Freestyle / Carrom native buttons.
        return;
    }
    if(state!=40 || cls!=g_LibgameBase+offsets::Class_MenuTierSelectorGame) {
        status="Waiting - this screen cannot be left safely";
        if(ordinaryLobby && *(const int*)(node+offsets::Field_NativeAutoQueue_node_944)==state && !*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_936)) {
            completeCycle();homeRoute();
        }
        return;
    }
    completeCycle(); // Also rearm when a finished match returns directly to tiers.
    if(!gate.maySubmit()) {status="Entry submitted - waiting for the game (no duplicate retry)";return;}
    const uintptr_t scroll=*(const uintptr_t*)(node+offsets::Field_NativeAutoQueue_node_992);
    if(!GamePointer(scroll)) return;
    const char* type=config.mode()==1?"discpool":config.mode()==2?"pointcarrom":"carrom";
    if(!stringEquals(scroll+offsets::TierScrollModeString,type)) {homeRoute();return;}
    const uintptr_t table=*(const uintptr_t*)(scroll+offsets::Field_NativeAutoQueue_scroll_992);
    if(!GamePointer(table)) return;
    const uintptr_t children=message<uintptr_t>(table,offsets::Sel_children_2B34AA8);
    if(!GamePointer(children)) return;
    const auto count=message<uint64_t>(children,offsets::Sel_count);
    if(count>256) return;
    const uintptr_t wallet=call<uintptr_t>(offsets::NativeAutoQueue_Function);
    if(!GamePointer(wallet)) return;
    const uint64_t coins=call<uint64_t>(offsets::NativeAutoQueue_Function_1EF29C8,wallet);
    auto_queue::BestTier best;
    uintptr_t candidate=0;
    for(uint64_t i=0;i<count;++i) {
        const uintptr_t child=message<uintptr_t>(children,offsets::Sel_objectAtIndex,i);
        if(!GamePointer(child) || *(const uintptr_t*)child!=g_LibgameBase+offsets::Class_TierNode) continue;
        const uintptr_t entity=*(const uintptr_t*)(child+offsets::Field_NativeAutoQueue_child_1328);
        if(!GamePointer(entity) || call<uint8_t>(offsets::NativeAutoQueue_Address,entity)) continue; // No lobby/event entry.
        const unsigned cost=*(const unsigned*)(entity+offsets::Field_NativeAutoQueue_entity_124);
        if(!auto_queue::eligible(config,config.mode(),cost,stringEquals(entity+offsets::TierCurrencyString,"coins"),coins,
            !call<uint8_t>(offsets::Method_isLocked,child),message<uint8_t>(child,offsets::Sel_isEnabled))) continue;
        const int id=*(const int*)(child+offsets::Field_NativeAutoQueue_child_1320);
        if(cost>best.fee) candidate=child;
        best.offer(id,cost);
    }
    if(!candidate || !best.valid()) {status="Selected price unavailable, locked, ambiguous or unaffordable";return;}
    const uintptr_t entity=*(const uintptr_t*)(candidate+offsets::Field_NativeAutoQueue_candidate_1328);
    if(!auto_queue::eligible(config,config.mode(),*(const unsigned*)(entity+offsets::Field_NativeAutoQueue_entity_124),
        stringEquals(entity+offsets::TierCurrencyString,"coins"),coins,!call<uint8_t>(offsets::Method_isLocked,candidate),
        message<uint8_t>(candidate,offsets::Sel_isEnabled)) || message<uint8_t>(candidate,offsets::Sel_isShowingRules)) return;
    const int id=*(const int*)(candidate+offsets::Field_NativeAutoQueue_candidate_1320);
    if(!config.human()) {
        const uintptr_t layout=*(const uintptr_t*)(candidate+offsets::Field_NativeAutoQueue_candidate_1344);
        // TierNode::itemPressed (1EC8EA8) delegates to this exact layout action.
        // Fast skips carousel scrolling, NOT its normal cost/connection checks.
        if(native_turn_clock::imp(layout,offsets::Sel_itemPressed)==g_LibgameBase+offsets::Method_itemPressed &&
           *(const uintptr_t*)(layout+offsets::Field_NativeAutoQueue_layout_944)==entity && unchanged()) {
            if(call<uint64_t>(offsets::NativeAutoQueue_Function_1EF29C8,wallet)<*(const unsigned*)(entity+offsets::Field_NativeAutoQueue_entity_124)) return;
            gate.submit();status="Fast entry submitted - waiting for matchmaking";
            action<uint8_t>(offsets::Method_itemPressed,layout);return;
        }
        // Different native layout: use the validated normal carousel path.
    }
    if(navigation.scrollTier!=id) {
        if(!unchanged()) return;
        navigation.scrollTier=id;navigation.scrollAt=now;
        status="Scrolling to selected table";
        action<void>(offsets::Method_scrollToTier,scroll,uintptr_t(0),id);return;
    }
    if(now-navigation.scrollAt<(config.human()?timing.slide:.55) || !unchanged()) return;
    if(call<uint64_t>(offsets::NativeAutoQueue_Function_1EF29C8,wallet)<*(const unsigned*)(entity+offsets::Field_NativeAutoQueue_entity_124)) return;
    gate.submit(); // Latch BEFORE callback: failed/cancelled queues never spam retries.
    status="Entry submitted - waiting for matchmaking";
    action<void>(offsets::Method_itemPressed_1ECC070,scroll,uintptr_t(0),candidate);
}
}
