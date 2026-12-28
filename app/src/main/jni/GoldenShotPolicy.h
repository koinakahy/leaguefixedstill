#pragma once
#include "NativeShotSimulation.h"
#include <cmath>
#include <limits>

namespace golden_shot {
struct Band {
    double inner=0,outer=0;
    int ring=0;
    bool valid() const {return ring>=1 && ring<=3 && std::isfinite(inner) &&
        std::isfinite(outer) && inner>=0 && outer>inner+0.01 && outer<100;}
    double ideal() const {return ring==1?0:(inner+outer)*0.5;}
    bool contains(double distance) const {
        const double margin=std::min(0.2,(outer-inner)*0.1);
        return valid() && std::isfinite(distance) && distance>=0 &&
            (ring==1 || distance>inner+margin) && distance<outer-margin;
    }
};
inline double error(const native_sim::Result& r,native_sim::Point target,Band band) {
    if(!band.valid() || !r.completed || r.strikerPocketed || !(r.finalOnboardMask&r.movedPuckMask&1))
        return std::numeric_limits<double>::infinity();
    return std::abs(std::sqrt(native_sim::distanceSquared(r.finalPucks[0],target))-band.ideal());
}
inline bool accepts(const native_sim::Result& r,native_sim::Point target,Band band) {
    return std::isfinite(error(r,target,band)) &&
        band.contains(std::sqrt(native_sim::distanceSquared(r.finalPucks[0],target)));
}
struct Candidate {double angle=0,power=0;};
// Time-sliced native engine probes use the normal autoplay simulation API.
// Geometry only seeds the search: it is never taken as a verified result.
struct Search {
    static constexpr unsigned PowerSamples=40,RefineLimit=96,RefineLevels=8;
    std::vector<double> angles;
    unsigned cursor=0,refinement=0;
    Candidate best{};
    double bestError=std::numeric_limits<double>::infinity();
private:
    unsigned seed_=0,powerSample_=0,seedRefinements_=0,direction_=0,level_=0;
    Candidate localBest_{},anchor_{};
    double localError_=std::numeric_limits<double>::infinity(),anchorError_=0;
    void addAngle(double angle) {
        constexpr double circle=6.283185307179586;
        if(!std::isfinite(angle)) return;
        angle=std::remainder(angle,circle);
        for(double a:angles) if(std::abs(std::remainder(a-angle,circle))<1e-6) return;
        angles.push_back(angle);
    }
public:
    void begin(native_sim::Point striker,native_sim::Point puck,native_sim::Point target,
               double contactRadius,Band band) {
        *this=Search{};
        if(!band.valid() || !std::isfinite(contactRadius) || contactRadius<=0 ||
           !std::isfinite(striker.x) || !std::isfinite(striker.y) ||
           !std::isfinite(puck.x) || !std::isfinite(puck.y) ||
           !std::isfinite(target.x) || !std::isfinite(target.y)) return;
        const double separation=std::hypot(puck.x-striker.x,puck.y-striker.y);
        if(!std::isfinite(separation) || separation<=contactRadius) return;
        // Centre first, then points inside the selected annulus. Bullseye
        // has no annulus, so do not generate sixteen identical centre seeds.
        for(int i=0;i<(band.ring==1?1:17);++i) {
            const double t=i*6.283185307179586/16;
            native_sim::Point destination=target;
            if(i>0) {destination.x+=band.ideal()*std::cos(t);destination.y+=band.ideal()*std::sin(t);}
            const double dx=destination.x-puck.x,dy=destination.y-puck.y,len=std::hypot(dx,dy);
            if(len<1e-6) continue;
            const double angle=std::atan2(puck.y-dy/len*contactRadius-striker.y,
                                          puck.x-dx/len*contactRadius-striker.x);
            for(double delta:{0.,-.012,.012}) addAngle(angle+delta);
        }
        // Search the entire direct-contact arc if the target-derived contact
        // misses, is obstructed, or needs a different collision/bounce. Native
        // simulation remains the only acceptance authority; no guessed banks.
        const double centre=std::atan2(puck.y-striker.y,puck.x-striker.x);
        const double arc=std::asin(contactRadius/separation)*.98;
        addAngle(centre);
        for(int i=1;i<=12;++i) for(double sign:{-1.,1.}) addAngle(centre+sign*arc*i/12);
    }
    bool next(Candidate& out) {
        while(seed_<angles.size()) {
            if(powerSample_<PowerSamples) {
                out={angles[seed_],double(++powerSample_)/PowerSamples};
                ++cursor;return true;
            }
            // Complete a coarse power sweep for each contact, THEN refine its
            // own best endpoint. The old cursor%5 loop burned all 64 attempts
            // at the first weak contact, before useful powers were reached.
            if(direction_==8) {
                if(localError_>=anchorError_-1e-9) ++level_;
                direction_=0;
            }
            if(std::isfinite(localError_) && seedRefinements_<RefineLimit && level_<RefineLevels) {
                if(!direction_) {anchor_=localBest_;anchorError_=localError_;}
                // Freeze each stencil's centre until all axis AND diagonal
                // neighbours finish. Successful steps keep their resolution;
                // only a non-improving round halves the power/angle step.
                static constexpr int dp[]={-1,1,0,0,-1,-1,1,1};
                static constexpr int da[]={0,0,-1,1,-1,1,-1,1};
                const double scale=std::ldexp(1.,-static_cast<int>(level_));
                out={std::remainder(anchor_.angle+da[direction_]*.012*scale,6.283185307179586),
                     std::clamp(anchor_.power+dp[direction_]*.025*scale,.005,1.)};
                ++direction_;++seedRefinements_;++refinement;return true;
            }
            ++seed_;powerSample_=seedRefinements_=direction_=level_=0;
            localError_=std::numeric_limits<double>::infinity();
        }
        return false;
    }
    void observe(Candidate candidate,double value) {
        if(!std::isfinite(candidate.angle) || !std::isfinite(candidate.power) ||
           candidate.power<=0 || candidate.power>1) return;
        if(std::isfinite(value) && value<localError_) {localBest_=candidate;localError_=value;}
        if(std::isfinite(value) && value<bestError) {best=candidate;bestError=value;}
    }
};
} // namespace golden_shot
