#pragma once
#include "offsets.h"
#include "NativeTableCopy.h"
#include "NativeDiscGeometry.h"
#include "NativeCollisionHistory.h"
#include "PuckRules.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <memory>
#include <vector>

namespace native_sim {
struct Point { double x = 0, y = 0; };
inline double distanceSquared(Point a, Point b) {
    return (a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);
}
struct Trail {
    int id = -1, puckType = puck_rules::Unknown;
    std::vector<Point> path;
    bool pocketed = false;
    int pocketId = -1;
    Point finalPos{};
    int firstMovedStep = 0;
};
struct Result {
    std::vector<Point> strikerTrail;
    std::vector<Trail> movedPucks;
    int pocketedPucksCount = 0;
    int pocketedPuckIds[puck_rules::Capacity]{}, pocketedPocketIds[puck_rules::Capacity]{};
    bool queenPocketed = false, whitePocketed = false, blackPocketed = false;
    bool strikerPocketed = false, completed = false;
    int stepsSimulated = 0;
    puck_rules::Mask cushionPotMask=0;
    int cushionHits=0;
    // Fixed-size end state for stopping-target searches; no trails/allocations
    // are needed in a scan probe. Valid only when completed is true.
    std::array<Point,puck_rules::Capacity> finalPucks{};
    puck_rules::Mask finalOnboardMask=0;
    puck_rules::Mask movedPuckMask=0;
};
struct Api {
    native_table::Api copy;
    uintptr_t (*getStriker)(uintptr_t,int);
    uintptr_t (*getPuck)(uintptr_t,int);
    void (*takeShot)(uintptr_t,int,double,double);
    long long (*step)(void*,double);
    void (*setPosition)(uintptr_t,double,double);
    double tickSeconds;
    bool collisionHistory=false;
};

// A budget expiry yields the same isolated engine for the next frame. It does
// not discard a difficult break shot or restart that shot from tick zero.
class Session {
public:
    using Clock = std::chrono::steady_clock;
private:
    Api api_;
    std::unique_ptr<native_table::IsolatedCopy> copy_;
    std::array<Point,4> pockets_;
    unsigned pocketMask_=15;
    Result result_;
    puck_rules::Metadata metadata_;
    native_collision::History collisions_;
    Point initial_[puck_rules::Capacity]{};
    bool potted_[puck_rules::Capacity]{};
    int activeIds_[puck_rules::Capacity]{},activeCount_=0;
    int trailIndex_[puck_rules::Capacity];
    int strikerId_, maxSteps_;
    bool record_, valid_ = false, done_ = false;
    bool historyValid_=false;
    static Point position(uintptr_t p) { return *reinterpret_cast<const Point*>(p+offsets::DiscPhysicsPosition); }
    static uint32_t state(uintptr_t p) { return *reinterpret_cast<const uint32_t*>(p+offsets::DiscPhysicsLifecycle); }
    static bool finite(Point p) {return std::isfinite(p.x) && std::isfinite(p.y);}
    int pocket(Point p) const {
        int nearest = -1;
        for (int i=0;i<4;++i) if(pocketMask_&(1u<<i))
            if (nearest<0 || distanceSquared(p,pockets_[i])<distanceSquared(p,pockets_[nearest])) nearest=i;
        return nearest;
    }
    void recordTick(uintptr_t engine, bool moving) {
        const uintptr_t striker = api_.getStriker(engine,strikerId_);
        if (!striker) { valid_=false; done_=true; return; }
        if(historyValid_ && !collisions_.update(engine,striker,api_.getPuck,result_.stepsSimulated)) {
            // Optional bank classification must not blank otherwise valid
            // physics guidelines. Cushion-only remains fail-closed (mask 0).
            historyValid_=false;collisions_={};result_.cushionPotMask=0;
        }
        result_.cushionHits=collisions_.wallHits;
        const Point s = position(striker);
        if (!finite(s)) {valid_=false;done_=true;return;}
        result_.strikerPocketed |= state(striker)==2 || state(striker)==3;
        if (record_ && (result_.strikerTrail.empty() ||
            distanceSquared(result_.strikerTrail.back(),s)>1e-8 || !moving)) result_.strikerTrail.push_back(s);
        for (int index=0;index<activeCount_;++index) {
            const int id=activeIds_[index];
            const uintptr_t disc=api_.getPuck(engine,id);
            if (!disc) { valid_=false; done_=true; return; }
            const auto lifecycle=state(disc);
            const bool potted=lifecycle==2 || lifecycle==3;
            if(!moving) {
                const Point final=position(disc);
                if(!finite(final)) {valid_=false;done_=true;return;}
                result_.finalPucks[id]=final;
                if(distanceSquared(initial_[id],final)>1e-8) result_.movedPuckMask|=puck_rules::Mask{1}<<id;
                if(lifecycle==1) result_.finalOnboardMask|=puck_rules::Mask{1}<<id;
            }
            // Search probes need lifecycle events, not thousands of points,
            // per-tick map allocations, distances and trail copies.
            if (!record_ && (!potted || potted_[id])) continue;
            const Point p=position(disc);
            if (!finite(p)) { valid_=false; done_=true; return; }
            if (potted && !potted_[id]) {
                potted_[id]=true;
                const int n=result_.pocketedPucksCount++;
                result_.pocketedPuckIds[n]=id;
                result_.pocketedPocketIds[n]=pocket(p);
                result_.queenPocketed |= metadata_.type(id)==puck_rules::Queen;
                result_.whitePocketed |= metadata_.type(id)==puck_rules::White;
                result_.blackPocketed |= metadata_.type(id)==puck_rules::Black;
                if(historyValid_ && (collisions_.strikerBank || (collisions_.cushionPucks&(puck_rules::Mask{1}<<id)))) result_.cushionPotMask|=puck_rules::Mask{1}<<id;
            }
            if (!record_) continue;
            if (trailIndex_[id]<0 && (distanceSquared(initial_[id],p)>1e-8 || potted)) {
                Trail trail;
                trail.id=id;
                trail.puckType=metadata_.type(id);
                trail.path.push_back(initial_[id]);
                trail.firstMovedStep=result_.stepsSimulated;
                trailIndex_[id]=static_cast<int>(result_.movedPucks.size());
                result_.movedPucks.push_back(std::move(trail));
            }
            if (trailIndex_[id]<0) continue;
            auto& trail=result_.movedPucks[trailIndex_[id]];
            if (distanceSquared(trail.path.back(),p)>1e-8 || !moving) trail.path.push_back(p);
            trail.finalPos=p;
            if (potted && !trail.pocketed) { trail.pocketed=true; trail.pocketId=pocket(p); }
        }
    }
public:
    Session(Api api, uintptr_t source, int strikerId, double power, double angle,
            int maxSteps, const std::array<Point,4>& pockets,
            const Point* candidatePosition=nullptr, bool recordTrails=true,
            puck_rules::Metadata metadata={},unsigned pocketMask=15)
        : api_(api),pockets_(pockets),pocketMask_(pocketMask&15),metadata_(metadata),strikerId_(strikerId),
          maxSteps_(std::clamp(maxSteps,1,4800)),record_(recordTrails) {
        std::fill(std::begin(trailIndex_),std::end(trailIndex_),-1);
        if (!source || !api.getStriker || !api.getPuck || !api.takeShot || !api.step ||
            !std::isfinite(power) || power<=0 || power>1 || !std::isfinite(angle) ||
            !std::isfinite(api.tickSeconds) || api.tickSeconds<=0 ||
            *reinterpret_cast<const uint8_t*>(source+offsets::TableLogicMoving)) return;
        const uintptr_t liveStriker=api.getStriker(source,strikerId);
        if (!liveStriker || state(liveStriker)!=1 || !native_disc::radius(liveStriker) ||
            !finite(position(liveStriker))) return;
        for (Point p:pockets) if (!finite(p)) return;
        copy_=std::make_unique<native_table::IsolatedCopy>(source,api.copy);
        const uintptr_t engine=copy_->get();
        if (!engine || engine==source) return;
        historyValid_=api.collisionHistory && collisions_.initialize(engine);
        const uintptr_t striker=api.getStriker(engine,strikerId);
        if (!striker) return;
        if (candidatePosition) {
            if (!api.setPosition || !std::isfinite(candidatePosition->x) || !std::isfinite(candidatePosition->y)) return;
            api.setPosition(striker,candidatePosition->x,candidatePosition->y);
        }
        for (int id=0;id<puck_rules::Capacity;++id) {
            const uintptr_t disc=api.getPuck(engine,id);
            if (!disc || state(disc)!=1) continue;
            if (!finite(position(disc))) return;
            activeIds_[activeCount_++]=id;
            initial_[id]=position(disc);
        }
        if (record_) result_.strikerTrail.push_back(position(striker));
        api.takeShot(engine,strikerId,power,angle);
        valid_=true;
    }
    bool valid() const { return valid_; }
    bool done() const { return done_ || !valid_; }
    const Result& result() const { return result_; }
    void advance(Clock::time_point deadline, int maxTicks=4800) {
        if (done()) return;
        int ticks=0;
        while (ticks<maxTicks && result_.stepsSimulated<maxSteps_) {
            if (Clock::now()>=deadline) return;
            const bool moving=(api_.step(reinterpret_cast<void*>(copy_->get()),api_.tickSeconds)&1)!=0;
            ++ticks; ++result_.stepsSimulated;
            recordTick(copy_->get(),moving);
            if (!valid_) return;
            if (!moving) { result_.completed=true; done_=true; return; }
            if (!record_ && result_.strikerPocketed) { done_=true; return; }
        }
        if (result_.stepsSimulated>=maxSteps_) done_=true; // Incomplete is never a verified pot.
    }
};

inline bool showTrail(const Trail& trail, bool multi, int focusedId, int earliestStep) {
    return trail.path.size()>=2 && (multi || trail.id==focusedId || trail.pocketed ||
                                  trail.firstMovedStep<=earliestStep+1);
}
} // namespace native_sim
