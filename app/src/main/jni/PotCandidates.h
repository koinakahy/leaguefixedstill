#pragma once
#include "NativeShotSimulation.h"
#include "AutoplayMode.h"
#include <deque>
#include <set>
#include <unordered_set>

namespace pot_search {
using Point = native_sim::Point;
inline double distance(Point a,Point b) { return std::sqrt(native_sim::distanceSquared(a,b)); }
inline Point delta(Point a,Point b) { return {a.x-b.x,a.y-b.y}; }
inline double dot(Point a,Point b) { return a.x*b.x+a.y*b.y; }
inline double segmentDistance(Point p,Point a,Point b) {
    const Point d=delta(b,a);
    const double n=dot(d,d);
    const double t=n>1e-12?std::clamp(dot(delta(p,a),d)/n,0.0,1.0):0;
    return distance(p,{a.x+d.x*t,a.y+d.y*t});
}
struct Disc { int id; Point position; double radius; };
struct Pocket { Point position; double radius; };
struct Board {
    std::vector<Disc> discs;
    std::vector<Point> border;
    std::array<Pocket,4> pockets;
    Point striker, baselineStart, baselineEnd;
    double strikerRadius=0, preferredPower=1;
    double startAngle=0;
    puck_rules::Mask legalMask=0, priorityMask=0;
    bool reposition=false, pointsMode=false;
    autoplay::ScanOptions options;
    bool sweep360=false, rampForce=false;
};
enum class Family : size_t { Direct, Bank, Cluster, Combo, Sweep, Orbit, Refine, Count };
struct Candidate {
    Point position{};
    double angle=0, power=0;
    float priority=0;
    int targetId=-1;
    Family family=Family::Direct;
    bool operator<(const Candidate& other) const { return priority<other.priority; }
};
inline bool placementClear(const Board& b,Point position) {
    if (segmentDistance(position,b.baselineStart,b.baselineEnd)>0.002) return false;
    for (const auto& p:b.discs)
        if (distance(position,p.position)<b.strikerRadius+p.radius) return false;
    return true;
}
inline bool mirror(const Board& b,Point point,size_t edge,double radius,Point& out) {
    const Point a=b.border[edge],z=b.border[(edge+1)%b.border.size()];
    const double len=distance(a,z);
    if (len<=2*radius) return false;
    Point center{};
    for (Point p:b.border) {center.x+=p.x;center.y+=p.y;}
    center.x/=b.border.size();center.y/=b.border.size();
    Point normal{-(z.y-a.y)/len,(z.x-a.x)/len};
    if (dot(delta(center,a),normal)<0) {normal.x=-normal.x;normal.y=-normal.y;}
    const Point wall{a.x+normal.x*radius,a.y+normal.y*radius};
    const double d=dot(delta(point,wall),normal);
    out={point.x-2*d*normal.x,point.y-2*d*normal.y};
    return std::isfinite(out.x) && std::isfinite(out.y);
}

// Separate queues prevent thousands of direct-shot variations from starving
// break/combination/bank searches. Generation yields between puck/position pairs.
class Catalog {
    struct ShotKey {
        long long x,y,angle,power;
        bool operator==(const ShotKey& o) const {return x==o.x&&y==o.y&&angle==o.angle&&power==o.power;}
    };
    struct KeyHash {
        size_t operator()(const ShotKey& k) const {
            size_t h=1469598103934665603ULL;
            for (auto v:{k.x,k.y,k.angle,k.power}) h=(h^static_cast<size_t>(v))*1099511628211ULL;
            return h;
        }
    };
    Board board_;
    // Keep a bounded best-first frontier per family AND target. Materializing
    // every fine-resolution combination could otherwise add >150 MB per turn.
    static constexpr size_t PerTargetLimit=256, RecentProbeLimit=8192;
    std::array<std::array<std::multiset<Candidate>,puck_rules::Capacity>,static_cast<size_t>(Family::Count)> queues_;
    std::array<size_t,static_cast<size_t>(Family::Count)> nextTarget_{};
    std::unordered_set<ShotKey,KeyHash> seen_;
    std::deque<ShotKey> recentProbes_;
    std::deque<Candidate> orbit_;
    std::vector<double> orbitPowers_;
    size_t orbitAngle_=0,orbitPower_=0;
    std::vector<Point> positions_;
    size_t nextPosition_=0, nextDisc_=0, schedule_=0, pending_=0;
    int stage_=0;
    unsigned refinements_=0;
    bool clustered_=false;
    double activePower_=1;
    std::deque<Candidate> forceSeeds_,forceRetries_;
    unsigned forceSchedule_=0;
    void applyForce(Candidate& result) {
        if(!board_.rampForce) return;
        // Keep a small replay frontier while retaining the catalog's ongoing
        // target/position exploration. Stronger probes reuse geometry only,
        // never a lower-power simulation result.
        if(forceSeeds_.size()>=128) forceSeeds_.pop_front();
        forceSeeds_.push_back(result);
        result.power=activePower_;
    }
    bool legal(const Disc& d) const {
        return d.id>=0 && d.id<puck_rules::Capacity && (board_.legalMask&(puck_rules::Mask{1}<<d.id));
    }
    static ShotKey keyOf(const Candidate& c) {
        return {llround(c.position.x*100000),llround(c.position.y*100000),
                llround(c.angle*1000000),llround(c.power*1000000)};
    }
    void remember(const Candidate& candidate) {
        recentProbes_.push_back(keyOf(candidate));
        if(recentProbes_.size()>RecentProbeLimit) {
            seen_.erase(recentProbes_.front());recentProbes_.pop_front();
        }
    }
    void add(Point position,double angle,double power,double priority,int target,Family family) {
        constexpr double pi=3.14159265358979323846;
        angle=std::remainder(angle,2*pi);
        if (!std::isfinite(angle)||power<=0||power>1 ||
            (board_.options.cushionOnly && family!=Family::Bank && family!=Family::Refine)) return;
        const Candidate candidate{position,angle,power,
            static_cast<float>(priority-std::abs(power-board_.preferredPower)+
                ((board_.priorityMask&(puck_rules::Mask{1}<<target))?500:0)),target,family};
        auto& queue=queues_[static_cast<size_t>(family)][target];
        if(queue.size()>=PerTargetLimit && candidate.priority<=queue.begin()->priority) return;
        const ShotKey key=keyOf(candidate);
        if (!seen_.insert(key).second) return;
        if(queue.size()>=PerTargetLimit) {
            seen_.erase(keyOf(*queue.begin()));queue.erase(queue.begin());--pending_;
        }
        queue.insert(candidate);
        ++pending_;
    }
    void powers(Point s,double angle,double rank,int target,Family family,bool strong=false) {
        (void)strong;
        const double preferred=board_.options.preferredPower();
        if(board_.options.cleanTable) {add(s,angle,1.0,rank,target,family);return;}
        if(board_.rampForce) {add(s,angle,preferred,rank,target,family);return;}
        // Preferred force is a preference, not an unsafe hard cap: higher
        // powers stay searchable when the slower native probe cannot pot.
        add(s,angle,preferred,rank+10,target,family);
        for(double power:{0.4,0.65,0.85,1.0})
            add(s,angle,power,rank-300*std::abs(power-preferred),target,family);
        if(stage_>0) for(double power:{0.2,0.3,0.5,0.75,0.95})
            add(s,angle,power,rank-2-300*std::abs(power-preferred),target,family);
    }
    void generate(Point s,size_t firstDisc,size_t endDisc) {
        for (size_t index=firstDisc;index<endDisc;++index) {
            const Disc& puck=board_.discs[index];
            if (!legal(puck)) continue;
            const double fromStriker=distance(s,puck.position);
            if (fromStriker<=board_.strikerRadius+puck.radius) continue;
            const double centerAngle=atan2(puck.position.y-s.y,puck.position.x-s.x);
            const double hitArc=asin(std::clamp((board_.strikerRadius+puck.radius)/fromStriker,0.0,1.0));
            bool exposed=true;
            for (const Disc& other:board_.discs) if (other.id!=puck.id &&
                segmentDistance(other.position,s,puck.position)<board_.strikerRadius+other.radius &&
                distance(s,other.position)<fromStriker) exposed=false;
            const double hitRank=100-fromStriker-(exposed?0:80)-distance(s,board_.striker)*0.2;
            // Cluster hits are tested for ANY allowed pot, not only the first
            // puck struck. This includes chained pots from opening breaks.
            const int cuts=4<<stage_;
            for (int cut=0;cut<=cuts;++cut) {
                const double offset=(2.0*cut/cuts-1.0)*hitArc*0.98;
                powers(s,centerAngle+offset,hitRank-std::abs(offset)*10,puck.id,
                       clustered_?Family::Cluster:Family::Sweep,clustered_);
            }
            for (const Pocket& pocket:board_.pockets) {
                const double d=distance(puck.position,pocket.position);
                if (d<1e-6) continue;
                const Point direction{(pocket.position.x-puck.position.x)/d,(pocket.position.y-puck.position.y)/d};
                const Point contact{puck.position.x-direction.x*(puck.radius+board_.strikerRadius),
                                    puck.position.y-direction.y*(puck.radius+board_.strikerRadius)};
                const double length=distance(s,contact);
                if (length<1e-6) continue;
                const double alignment=dot(delta(contact,s),direction)/length;
                bool blocked=false;
                for (const Disc& other:board_.discs) if (other.id!=puck.id &&
                    (segmentDistance(other.position,s,contact)<board_.strikerRadius+other.radius ||
                     segmentDistance(other.position,puck.position,pocket.position)<puck.radius+other.radius)) blocked=true;
                const double rank=alignment*100-length-d*0.35-distance(s,board_.striker)*0.2-(blocked?120:0);
                if (alignment>0) {
                    const double angle=atan2(contact.y-s.y,contact.x-s.x);
                    const double step=atan2(std::max(0.001,pocket.radius-puck.radius),d)*0.4;
                    powers(s,angle,rank,puck.id,Family::Direct);
                    const int n=stage_==0?1:stage_==1?2:4;
                    for (int j=1;j<=n;++j) for (double sign:{-1.0,1.0})
                        powers(s,angle+sign*step*j/n,rank-5-j,puck.id,Family::Direct);
                }
                // Banks must be generated even if a DIRECT hit is backwards.
                for (size_t edge=0;edge<board_.border.size();++edge) {
                    Point reflected;
                    if (mirror(board_,contact,edge,board_.strikerRadius,reflected)) {
                        powers(s,atan2(reflected.y-s.y,reflected.x-s.x),rank,puck.id,Family::Bank,true);
                        if (stage_>=2) for (size_t second=0;second<board_.border.size();++second) {
                            Point twice;
                            if (second!=edge && mirror(board_,reflected,second,board_.strikerRadius,twice)) {
                                powers(s,atan2(twice.y-s.y,twice.x-s.x),rank-30,puck.id,Family::Bank,true);
                                if(stage_>=3) for(size_t third=0;third<board_.border.size();++third) {
                                    Point thrice;
                                    if(third!=second && mirror(board_,twice,third,board_.strikerRadius,thrice))
                                        powers(s,atan2(thrice.y-s.y,thrice.x-s.x),rank-45,puck.id,Family::Bank,true);
                                }
                            }
                        }
                    }
                    if (mirror(board_,pocket.position,edge,puck.radius,reflected)) {
                        const double rd=distance(puck.position,reflected);
                        if (rd<1e-6) continue;
                        Point ghost{puck.position.x-(reflected.x-puck.position.x)/rd*(puck.radius+board_.strikerRadius),
                                    puck.position.y-(reflected.y-puck.position.y)/rd*(puck.radius+board_.strikerRadius)};
                        powers(s,atan2(ghost.y-s.y,ghost.x-s.x),rank-20,puck.id,Family::Bank,true);
                    }
                }
                if (clustered_) continue; // Dense opening packs have their own broad contact-angle search.
                for (const Disc& feeder:board_.discs) {
                    if (feeder.id==puck.id || !legal(feeder)) continue;
                    const Point feederContact{puck.position.x-direction.x*(puck.radius+feeder.radius),
                                              puck.position.y-direction.y*(puck.radius+feeder.radius)};
                    const double fd=distance(feeder.position,feederContact);
                    if (fd<1e-6) continue;
                    const Point incoming{(feederContact.x-feeder.position.x)/fd,(feederContact.y-feeder.position.y)/fd};
                    if (dot(incoming,direction)<=0) continue;
                    const Point ghost{feeder.position.x-incoming.x*(feeder.radius+board_.strikerRadius),
                                      feeder.position.y-incoming.y*(feeder.radius+board_.strikerRadius)};
                    if (dot(delta(ghost,s),incoming)<=0) continue;
                    powers(s,atan2(ghost.y-s.y,ghost.x-s.x),rank-fd,puck.id,Family::Combo,true);
                }
            }
        }
    }
    void preparePositions() {
        positions_.clear();nextPosition_=0;nextDisc_=0;orbitAngle_=orbitPower_=0;
        if (placementClear(board_,board_.striker)) positions_.push_back(board_.striker);
        if (!board_.reposition) return;
        const int divisions=8<<stage_; // 9..129 actual legal baseline positions.
        for (int i=0;i<=divisions;++i) {
            const double t=static_cast<double>(i)/divisions;
            Point p{board_.baselineStart.x+(board_.baselineEnd.x-board_.baselineStart.x)*t,
                    board_.baselineStart.y+(board_.baselineEnd.y-board_.baselineStart.y)*t};
            if (distance(p,board_.striker)<0.002 || !placementClear(board_,p)) continue;
            positions_.push_back(p);
        }
        // Spread early probes across the baseline, rather than walking from one end.
        if (positions_.size()>2) std::rotate(positions_.begin()+1,
            positions_.begin()+1+(positions_.size()-1)/2,positions_.end());
    }
public:
    void begin(Board board) {
        board_=std::move(board);stage_=board_.options.cleanTable && !board_.sweep360?2:0;pending_=0;schedule_=0;seen_.clear();recentProbes_.clear();
        refinements_=0;
        activePower_=board_.options.preferredPower();
        forceSeeds_.clear();forceRetries_.clear();forceSchedule_=0;
        orbit_.clear();orbitPowers_.clear();
        orbitPowers_.push_back(board_.options.preferredPower());
        if(!board_.options.cleanTable && !board_.rampForce) for(double p:{0.4,0.65,0.85,1.0}) {
            if(std::abs(p-orbitPowers_[0])>0.0001) orbitPowers_.push_back(p);
        }
        for (auto& family:queues_) for(auto& queue:family) queue={};
        nextTarget_.fill(0);
        int neighbours=0;
        for (size_t i=0;i<board_.discs.size();++i) for(size_t j=i+1;j<board_.discs.size();++j)
            if(distance(board_.discs[i].position,board_.discs[j].position)<=
               (board_.discs[i].radius+board_.discs[j].radius)*1.15) ++neighbours;
        clustered_=board_.discs.size()>=7 && neighbours>=static_cast<int>(board_.discs.size()/2);
        preparePositions();
    }
    void refine(const Candidate& best) {
        if(!board_.options.cleanTable || board_.sweep360 || refinements_++>=16) return;
        // Search around a proven pot for a second/third pot, with bounded work.
        // Final native validation still rejects scratches and opponent wins.
        for(double offset:{-0.012,-0.006,-0.003,-0.0015,0.0015,0.003,0.006,0.012})
            add(best.position,best.angle+offset,1.0,1000-std::abs(offset),best.targetId,Family::Refine);
        const double length=distance(board_.baselineStart,board_.baselineEnd);
        if(!board_.reposition || length<0.001) return;
        const auto d=delta(board_.baselineEnd,board_.baselineStart);
        for(double shift:{-0.5,-0.25,0.25,0.5}) {
            const Point p{best.position.x+d.x/length*shift,best.position.y+d.y/length*shift};
            if(placementClear(board_,p)) add(p,best.angle,1.0,990,best.targetId,Family::Refine);
        }
    }
    void generateNextPosition() {
        if(board_.sweep360) {generateUntil(native_sim::Session::Clock::now()+std::chrono::milliseconds(1));return;}
        if(nextPosition_<positions_.size()) {
            generate(positions_[nextPosition_++],nextDisc_,board_.discs.size());nextDisc_=0;
        }
    }
    void generateUntil(native_sim::Session::Clock::time_point deadline) {
        while(!generationDone() && native_sim::Session::Clock::now()<deadline) {
            if(board_.sweep360) {
                if(orbit_.size()>=256) return;
                int target=-1;
                for(const Disc& disc:board_.discs) if(legal(disc)) {target=disc.id;break;}
                if(target<0) {nextPosition_=positions_.size();return;}
                constexpr double pi=3.14159265358979323846;
                const size_t angles=180u<<stage_; // Complete circle: 2 degrees down to 0.125 degrees.
                const Candidate candidate{positions_[nextPosition_],
                    std::remainder(board_.startAngle+2*pi*orbitAngle_/angles,2*pi),orbitPowers_[orbitPower_],0,target,Family::Orbit};
                if(seen_.insert(keyOf(candidate)).second) {orbit_.push_back(candidate);++pending_;}
                if(++orbitAngle_==angles) {
                    orbitAngle_=0;
                    if(++orbitPower_==orbitPowers_.size()) {orbitPower_=0;++nextPosition_;}
                }
                continue;
            }
            if(nextDisc_<board_.discs.size()) {
                generate(positions_[nextPosition_],nextDisc_,nextDisc_+1);++nextDisc_;
            }
            if(nextDisc_==board_.discs.size()) {++nextPosition_;nextDisc_=0;}
        }
    }
    bool generationDone() const {return nextPosition_==positions_.size();}
    const Board& board() const {return board_;}
    bool exhausted() const {return generationDone() && pending()==0;}
    int stage() const {return stage_;}
    bool clustered() const {return clustered_;}
    size_t pending() const {return pending_+forceRetries_.size();}
    bool setForce(int percent) {
        const double power=std::clamp(percent,5,100)/100.0;
        if(!board_.rampForce || power<=activePower_+1e-6) return false;
        activePower_=power;
        forceRetries_=forceSeeds_;forceSchedule_=0;
        return true;
    }
    bool deepen() {
        if(!generationDone()||stage_>=board_.options.maxStage()) return false;
        ++stage_;preparePositions();return true;
    }
    bool next(Candidate& result) {
        if(!forceRetries_.empty() && (!pending_ || forceSchedule_++%2==0)) {
            result=forceRetries_.front();forceRetries_.pop_front();result.power=activePower_;
            return true;
        }
        if(board_.sweep360) {
            if(orbit_.empty()) return false;
            result=orbit_.front();orbit_.pop_front();--pending_;remember(result);applyForce(result);return true;
        }
        const Family regular[]={Family::Direct,Family::Bank,Family::Direct,Family::Combo,Family::Sweep};
        const Family opening[]={Family::Cluster,Family::Direct,Family::Cluster,Family::Bank,Family::Cluster,Family::Sweep};
        const Family clean[]={Family::Cluster,Family::Combo,Family::Refine,Family::Bank,Family::Sweep,Family::Direct};
        const auto* order=board_.options.cleanTable?clean:clustered_?opening:regular;
        const size_t count=board_.options.cleanTable || clustered_?6:5;
        for(size_t i=0;i<count;++i) {
            const size_t family=static_cast<size_t>(order[schedule_++%count]);
            for(size_t target=0;target<puck_rules::Capacity;++target) {
                auto& queue=queues_[family][nextTarget_[family]++%puck_rules::Capacity];
                if(queue.empty()) continue;
                const auto best=std::prev(queue.end());
                result=*best;queue.erase(best);--pending_;
                remember(result);
                applyForce(result);
                return true;
            }
        }
        return false;
    }
};
} // namespace pot_search
