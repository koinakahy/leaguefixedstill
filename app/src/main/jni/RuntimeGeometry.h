#pragma once

// Included after MCPoint and the runtime globals in Main.cpp.
struct RuntimeBaseline {
    int id = -1;
    MCPoint center{}, start{}, end{};
    double width = 0, height = 0;
};
static std::vector<MCPoint> g_BoardOutline;
static std::vector<RuntimeBaseline> g_Baselines;
static double g_PocketRadiiTable[4]{};
static float g_PocketRadiiScreen[4]{};
static bool g_GeometryValid = false;
static unsigned g_RuntimePocketMask = 0;

static bool ValidTablePoint(MCPoint p) {
    return std::isfinite(p.x) && std::isfinite(p.y) &&
           fabs(p.x) < 100.0 && fabs(p.y) < 100.0;
}

template<class Visit>
static bool VisitRuntimeMap(uintptr_t map, size_t limit, Visit visit) {
    size_t count = *(const size_t*)(map + 16);
    if (count > limit) return false;
    uintptr_t stack[64];
    size_t pending = 0, seen = 0;
    uintptr_t root = *(const uintptr_t*)(map + 8);
    if (root) stack[pending++] = root;
    while (pending) {
        uintptr_t node = stack[--pending];
        if (node < 0x10000 || (node & 7) || ++seen > count) return false;
        if (!visit(node)) return false;
        for (size_t off : {size_t(0), size_t(8)}) {
            uintptr_t child = *(const uintptr_t*)(node + off);
            if (child) {
                if (pending == 64) return false;
                stack[pending++] = child;
            }
        }
    }
    return seen == count;
}

static bool ReadRuntimeGeometry(uintptr_t physics) {
    g_GeometryValid = false;
    g_RuntimePocketMask = 0;
    std::fill(std::begin(g_TablePockets),std::end(g_TablePockets),MCPoint{});
    std::fill(std::begin(g_PocketRadiiTable),std::end(g_PocketRadiiTable),0.0);
    g_BoardOutline.clear();
    g_Baselines.clear();
    // TableLogic owns TableShape via shared_ptr at +0. Polygon points are
    // native MCPoint doubles (constructor 0x1A9E604), not screen percentages.
    uintptr_t shape = *(const uintptr_t*)physics;
    if (shape < 0x10000 || (shape & 7)) return false;
    uintptr_t begin = *(const uintptr_t*)(shape + 8);
    uintptr_t end = *(const uintptr_t*)(shape + 16);
    if (begin < 0x10000 || end < begin || (end - begin) % sizeof(MCPoint)) return false;
    size_t count = (end - begin) / sizeof(MCPoint);
    if (count < 3 || count > 256) return false;
    for (size_t i = 0; i < count; ++i) {
        MCPoint p = *(const MCPoint*)(begin + i * sizeof(MCPoint));
        if (!ValidTablePoint(p)) return false;
        g_BoardOutline.push_back(p);
    }
    unsigned pocketMask = 0;
    if (!VisitRuntimeMap(physics + 312, 4, [&](uintptr_t node) {
        int id = *(const int*)(node + 32);
        MCPoint point = *(const MCPoint*)(node + 56);
        double radius = *(const double*)(node + 72);
        if (id < 0 || id > 3 || (pocketMask & (1u << id)) ||
            !ValidTablePoint(point) || !std::isfinite(radius) || radius <= 0 || radius > 10) return false;
        pocketMask |= 1u << id;
        g_TablePockets[id] = point;
        g_PocketRadiiTable[id] = radius;
        return true;
    })) return false;
    unsigned baselineMask=0;
    const bool baselinesValid=VisitRuntimeMap(physics + 336, 4, [&](uintptr_t node) {
        const uintptr_t rect = node + 40;
        RuntimeBaseline b;
        b.id = *(const int*)(node + 32);
        if(b.id<0 || b.id>3 || (baselineMask&(1u<<b.id))) return false;
        baselineMask|=1u<<b.id;
        b.center = *(const MCPoint*)(rect + 8);
        b.width = *(const double*)(rect + 24);
        b.height = *(const double*)(rect + 32);
        uintptr_t points = *(const uintptr_t*)(rect + 56);
        uintptr_t pointsEnd = *(const uintptr_t*)(rect + 64);
        if (points < 0x10000 || pointsEnd < points || pointsEnd - points < 6 * sizeof(MCPoint) ||
            pointsEnd - points > 256 * sizeof(MCPoint)) return false;
        b.start = *(const MCPoint*)(points + 4 * sizeof(MCPoint));
        b.end = *(const MCPoint*)(points + 5 * sizeof(MCPoint));
        if (!ValidTablePoint(b.center) || !ValidTablePoint(b.start) || !ValidTablePoint(b.end) ||
            !std::isfinite(b.width) || !std::isfinite(b.height) || b.width < 0 || b.height < 0) return false;
        g_Baselines.push_back(b);
        return true;
    });
    // Baselines are optional for display, but invalid baseline data never
    // reaches the automated repositioner (it receives an empty set).
    if(!baselinesValid) g_Baselines.clear();
    // Special shot boards need not have four pockets or a normal baseline.
    // Do not discard their valid native polygon/striker for display purposes.
    g_RuntimePocketMask = pocketMask;
    g_GeometryValid = true;
    return g_GeometryValid;
}
