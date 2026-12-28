#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace auto_queue {
// One atomic snapshot prevents a new mode being paired with an old fee while
// the Android menu thread changes settings. No default mode or paid entry.
struct Config {
    uint64_t bits=0;
    static constexpr uint64_t HumanBit=uint64_t(1)<<34;
    unsigned mode() const {return (bits>>1)&3;}
    bool highest() const {return (bits&8)!=0;}
    unsigned fee() const {return static_cast<unsigned>((bits>>4)&0x3FFFFFFF);}
    bool human() const {return (bits&HumanBit)!=0;}
    bool ready() const {return (bits&1) && mode()>=1 && mode()<=3 &&
                             (highest() || (fee()>0 && fee()<=1000000000));}
    static Config make(bool enabled,unsigned mode,unsigned fee,bool highest=false,bool human=false) {
        return {uint64_t(enabled)|(uint64_t(mode&3)<<1)|(uint64_t(highest)<<3)|
                (uint64_t(fee&0x3FFFFFFF)<<4)|(human?HumanBit:0)};
    }
};
inline bool eligible(Config config,unsigned mode,unsigned fee,bool coins,uint64_t balance,bool unlocked,bool enabled) {
    return config.ready() && config.mode()==mode && fee>0 && (config.highest() || fee==config.fee()) && coins &&
           balance>=fee && unlocked && enabled;
}
// User-provided reference labels are candidate entry fees, NOT trusted tier
// IDs or prices. Every entry is matched against current native cost+currency.
inline unsigned presetFee(int selection) {
    constexpr unsigned fees[]={0,200,500,2600,4000,5500,11000,27000,55000,140000,170000,280000,580000};
    return selection>0 && selection<int(sizeof(fees)/sizeof(fees[0]))?fees[selection]:0;
}
inline Config configure(Config config,int feature,int value) {
    bool on=config.bits&1,highest=config.highest(),human=config.human();
    unsigned mode=config.mode(),fee=config.fee();
    if(feature==19) on=value!=0;
    else if(feature==20) mode=value>=0 && value<=3?value:0;
    else if(feature==22) {highest=value==13;fee=highest?0:presetFee(value);}
    else if(feature==27) human=value==2;
    // Highest affordable is item 13 in the SAME exclusive price-button group.
    // Retired feature 23 cannot leave a hidden override enabled.
    // Keep the switch and native state in sync. Retired custom input is ignored.
    return Config::make(on,mode,fee,highest,human);
}
struct Timing {double poll,screen,back,results,slide;};
inline Timing timing(Config c) {return c.human()?Timing{.25,.9,.8,1.3,.8}:Timing{.1,.15,.15,.4,0};}
inline bool sensitivePopup(const char* name) {
    if(!name) return true;
    for(const char* word:{"Purchase","Payment","Reward","Claim","Golden","Match","Login",
                         "Consent","Permission","Cash","Exit","Connect","Ad"})
        if(strstr(name,word)) return true;
    return false;
}
inline bool protectedBackScreen(const char* name) {
    if(!name) return true;
    for(const char* word:{"Purchase","Payment","Consent","Permission","Match","Connect",
                         "Exit","Logout","Account","AgeGating","ClaimRewards","ClaimRewardCost"})
        if(strstr(name,word)) return true;
    return false;
}
inline bool activeMatch(int state,bool recentTableUpdate,bool completedResultsBelow=false) {
    // Cocos can keep updating the underlying table behind Results/menu nodes.
    // A visible, known lobby/result state takes precedence over that heartbeat.
    return recentTableUpdate && !completedResultsBelow && state!=5 && state!=7 && state!=40 && state!=43;
}
inline bool lobbyName(const char* name) {
    // No generic Back on gameplay, matchmaking, payment or exit-confirmation
    // nodes. Ordinary menus can use the same native Home route as tier Back.
    return name && (!strcmp(name,"MenuMain") || !strcmp(name,"MenuTierSelectorGame") ||
        !strcmp(name,"MenuShop") || !strcmp(name,"MenuShopGame") || !strcmp(name,"MenuEquipment") ||
        !strcmp(name,"MenuFriends") || !strcmp(name,"MenuAddFriends") ||
        !strcmp(name,"MenuLanguage") || !strcmp(name,"MenuFreeCoins") ||
        !strcmp(name,"MenuChallengeSelector") || !strcmp(name,"MenuPassAndPlaySelect") ||
        !strcmp(name,"EventsLobbyMenu") || !strcmp(name,"LoginCalendarMenu") ||
        !strcmp(name,"CustomEventMenu") || !strcmp(name,"CollectionMenu") ||
        !strcmp(name,"CollectionPageMenu"));
}
struct BestTier {
    int id=-1;
    unsigned fee=0;
    bool ambiguous=false;
    void offer(int candidate,unsigned cost) {
        if(cost>fee) {id=candidate;fee=cost;ambiguous=false;}
        else if(cost==fee && candidate!=id) ambiguous=true;
    }
    bool valid() const {return id>=0 && fee && !ambiguous;}
};
struct Navigation {
    int state=-1,scrollTier=-1;
    uintptr_t node=0;
    double stateSince=0,scrollAt=0,modeAt=0;
    bool opened=false;
    void clearActions() {opened=false;scrollTier=-1;scrollAt=modeAt=0;}
    bool mayOpenMode(double now,bool human) const {return !opened || now-modeAt>=(human?2.0:1.0);}
    void openingMode(double now) {opened=true;modeAt=now;}
    void reset() {*this=Navigation{};}
    void observe(int current,double now) {
        if(current!=state) {state=current;node=0;stateSince=now;clearActions();}
    }
    void observeNode(uintptr_t current,double now) {
        // A second popup can reuse the same menu ID after the first closes.
        if(current!=node) {node=current;stateSince=now;clearActions();}
    }
};
struct Gate {
    uint64_t config=0;
    bool submitted=false,sawMatch=false,returned=false;
    void observe(Config current,bool inMatch) {
        if(!(current.bits&1)) *this=Gate{};
        // Changing a selection is not permission to submit twice while an
        // earlier matchmaking request is still awaiting acknowledgement.
        config=current.bits;
        if(inMatch) {sawMatch=true;returned=false;}
    }
    // Invoke only on a verified ordinary lobby/tier node, never on a timeout,
    // connection popup or matchmaking screen. A real match (or its Results)
    // followed by that node completes the cycle even if Results Back was missed.
    // Report the completed cycle so UI action latches are reset as well.
    bool home() {
        returned=false;
        if(!sawMatch) return false;
        submitted=false;sawMatch=false;
        return true;
    }
    void results() {sawMatch=true;returned=true;}
    bool maySubmit() const {return !submitted;}
    void submit() {submitted=true;}
};
}
