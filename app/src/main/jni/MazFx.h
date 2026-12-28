#pragma once
// MAZ FX - line thickness, custom line colours, striker trail styles and pocket effects.
// Ported from Carrom_Maz_Fx_clean. In the old project these were applied on top of a separate "core" library;
// here they are driven directly by the native engine (real puck types, striker and pocket positions).
#include <atomic>
#include <vector>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "ImGui/imgui.h"

namespace mazfx {

static int g_FxW = 0;                 // screen width in pixels (set every frame by tick())
static unsigned g_FrameNo = 0;        // overlay frames
static ImDrawList* g_FxDraw = nullptr;

// ---- settings owned by the mod menu (feature ids 28-35). They are never forwarded to the core.
#define MOD_FEAT_THICKNESS 28
#define MOD_FEAT_SIDE      29
#define MOD_FEAT_STRIKER   30
#define MOD_FEAT_MINE      31
#define MOD_FEAT_OPP       32
#define MOD_FEAT_QUEEN     33
#define MOD_FEAT_REFRESH   34
#define MOD_FEAT_SMART     35
#define MOD_FEAT_TRAIL_COLOR  38
#define MOD_FEAT_TRAIL_LEN    39
#define MOD_FEAT_POCKET_COLOR 40
#define MOD_FEAT_POCKET_LEVEL 41
#define MOD_FEAT_TRAIL_STYLE  44
#define MOD_FEAT_POCKET_STYLE 45
#define MOD_LINE_THICKNESS_DEFAULT 3

static std::atomic<int> g_LineThickness{MOD_LINE_THICKNESS_DEFAULT};
static std::atomic<int> g_MySide{1};          // 1 = my pucks are black, 2 = my pucks are white
static std::atomic<int> g_ColStriker{1};      // palette index, see PaletteCol()
static std::atomic<int> g_ColMine{2};
static std::atomic<int> g_ColOpp{3};
static std::atomic<int> g_ColQueen{4};
static std::atomic<int> g_Refresh{1};         // core runs every Nth frame while lines are visible (1 = every frame)
static std::atomic<int> g_SmartColors{0};
static std::atomic<int> g_TrailRgb{0};        // 0 = off, else 0xRRGGBB
static std::atomic<int> g_TrailLen{5};
static std::atomic<int> g_PocketRgb{0};       // 0 = off, else 0xRRGGBB
static std::atomic<int> g_PocketLevel{5};
static std::atomic<int> g_TrailStyle{0};      // 0 = custom colour, 1 Verdant, 2 Burst, 3 Wanderlust
static std::atomic<int> g_PocketStyle{0};     // 0 = custom colour, 1 Jade Echo, 2 Mystic, 3 Spectral

static inline bool ModOwnsFeature(int id) { return (id >= MOD_FEAT_THICKNESS && id <= MOD_FEAT_SMART) || (id >= MOD_FEAT_TRAIL_COLOR && id <= MOD_FEAT_POCKET_STYLE); }

static void ModSetFeature(int id, int value, bool b) {
    switch (id) {
        case MOD_FEAT_THICKNESS: g_LineThickness.store(value < 1 ? 1 : (value > 10 ? 10 : value)); break;
        case MOD_FEAT_SIDE:      g_MySide.store(value == 2 ? 2 : 1); break;
        case MOD_FEAT_STRIKER:   g_ColStriker.store(value); break;
        case MOD_FEAT_MINE:      g_ColMine.store(value); break;
        case MOD_FEAT_OPP:       g_ColOpp.store(value); break;
        case MOD_FEAT_QUEEN:     g_ColQueen.store(value); break;
        case MOD_FEAT_REFRESH:   g_Refresh.store(value < 1 ? 1 : (value > 4 ? 4 : value)); break;
        case MOD_FEAT_SMART:     g_SmartColors.store(b ? 1 : 0); break;
        case MOD_FEAT_TRAIL_COLOR:  g_TrailRgb.store(value & 0xFFFFFF); break;
        case MOD_FEAT_TRAIL_LEN:    g_TrailLen.store(value < 1 ? 1 : (value > 10 ? 10 : value)); break;
        case MOD_FEAT_POCKET_COLOR: g_PocketRgb.store(value & 0xFFFFFF); break;
        case MOD_FEAT_POCKET_LEVEL: g_PocketLevel.store(value < 1 ? 1 : (value > 10 ? 10 : value)); break;
        case MOD_FEAT_TRAIL_STYLE:  g_TrailStyle.store(value < 0 ? 0 : (value > 3 ? 3 : value)); break;
        case MOD_FEAT_POCKET_STYLE: g_PocketStyle.store(value < 0 ? 0 : (value > 3 ? 3 : value)); break;
    }
}

static int ModGetFeature(int id) {
    switch (id) {
        case MOD_FEAT_THICKNESS: return g_LineThickness.load();
        case MOD_FEAT_SIDE:      return g_MySide.load();
        case MOD_FEAT_STRIKER:   return g_ColStriker.load();
        case MOD_FEAT_MINE:      return g_ColMine.load();
        case MOD_FEAT_OPP:       return g_ColOpp.load();
        case MOD_FEAT_QUEEN:     return g_ColQueen.load();
        case MOD_FEAT_REFRESH:   return g_Refresh.load();
        case MOD_FEAT_SMART:     return g_SmartColors.load();
        case MOD_FEAT_TRAIL_COLOR:  return g_TrailRgb.load();
        case MOD_FEAT_TRAIL_LEN:    return g_TrailLen.load();
        case MOD_FEAT_POCKET_COLOR: return g_PocketRgb.load();
        case MOD_FEAT_POCKET_LEVEL: return g_PocketLevel.load();
        case MOD_FEAT_TRAIL_STYLE:  return g_TrailStyle.load();
        case MOD_FEAT_POCKET_STYLE: return g_PocketStyle.load();
    }
    return 0;
}

// Palette used by the Customisation tab (index 1..10, same order as the menu buttons)
static uint32_t PaletteCol(int idx) {
    static const uint32_t pal[] = {
        IM_COL32(255, 255, 255, 255),
        IM_COL32(255, 255, 255, 255), IM_COL32(0, 0, 0, 255),     IM_COL32(255, 212, 0, 255),
        IM_COL32(255, 34, 34, 255),   IM_COL32(0, 229, 255, 255), IM_COL32(34, 221, 85, 255),
        IM_COL32(47, 107, 255, 255),  IM_COL32(255, 138, 0, 255), IM_COL32(255, 95, 181, 255),
        IM_COL32(162, 75, 255, 255)};
    if (idx < 1 || idx > 10) idx = 1;
    return pal[idx];
}

static inline float ScaleThickness(float t) {
    float v = t * ((float)g_LineThickness.load(std::memory_order_relaxed) / (float)MOD_LINE_THICKNESS_DEFAULT);
    return v < 1.0f ? 1.0f : v;
}

// ---- state of the skins / trail / pocket effects ----
struct TrailPt { float x, y; unsigned born; };
struct Spark { float x, y, vx, vy, life, maxLife, r; unsigned char type; uint32_t rgb; float ph; };
struct PocketFx { float x, y, t; int style; };
static std::vector<PocketFx> g_PocketFx;
static std::vector<TrailPt> g_Trail;
static std::vector<Spark> g_Sparks;
static std::vector<ImVec2> g_Pockets;      // learned from the core's pocket highlight circles
static bool g_StrikerSeen = false;
static float g_StrikerX = 0.0f, g_StrikerY = 0.0f;
static unsigned g_StrikerFrame = 0;
static uint32_t g_Rng = 2463534242u;
static float Rand01() {
    g_Rng ^= g_Rng << 13; g_Rng ^= g_Rng >> 17; g_Rng ^= g_Rng << 5;
    return (float)(g_Rng & 0xFFFFFFu) / 16777216.0f;
}
static bool EffectsWanted() {
    return g_TrailRgb.load() || g_PocketRgb.load() || g_TrailStyle.load() || g_PocketStyle.load();
}

static void SpawnSparks(float x, float y) {
    const int lvl = g_PocketLevel.load();
    const float sc = (float)g_FxW / 1080.0f;
    const int n = 10 + lvl * 6;
    for (int i = 0; i < n && g_Sparks.size() < 400; ++i) {
        const float a = Rand01() * 6.2831853f;
        const float sp = (80.0f + Rand01() * 320.0f) * sc * (0.6f + 0.1f * (float)lvl);
        g_Sparks.push_back({x, y, std::cos(a) * sp, std::sin(a) * sp, 0.0f, 0.35f + Rand01() * 0.5f, (1.5f + Rand01() * 2.5f) * sc, 0});
    }
    g_Sparks.push_back({x, y, 0.0f, 0.0f, 0.0f, 0.30f, 12.0f * sc, 1});
}

// Little embers that fly off the striker while it moves (part of the trail effect).
static void SpawnEmbers(float x, float y, float dx, float dy) {
    const float sc = (float)g_FxW / 1080.0f;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    const float bx = -dx / len, by = -dy / len;          // straight back
    const int n = 2 + g_TrailLen.load() / 3;
    for (int i = 0; i < n && g_Sparks.size() < 400; ++i) {
        const float side = (Rand01() - 0.5f) * 1.6f;
        const float sp = (60.0f + Rand01() * 220.0f) * sc;
        g_Sparks.push_back({x + (Rand01() - 0.5f) * 20.0f * sc, y + (Rand01() - 0.5f) * 20.0f * sc,
                            (bx + -by * side) * sp, (by + bx * side) * sp, 0.0f, 0.35f + Rand01() * 0.45f,
                            (1.5f + Rand01() * 2.5f) * sc, 2});
    }
}

static void AddSpark(float x, float y, float vx, float vy, float maxLife, float r, unsigned char type, uint32_t rgb, float ph) {
    if (g_Sparks.size() < 500) g_Sparks.push_back({x, y, vx, vy, 0.0f, maxLife, r, type, rgb, ph});
}
static inline uint32_t Pack(int r, int g, int b) { return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b; }

// Particles that belong to the chosen trail style, spawned while the striker moves.
static void SpawnStyleParticles(int style, float x, float y, float dx, float dy) {
    const float sc = (float)g_FxW / 1080.0f;
    const float R = 0.040f * (float)g_FxW;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    const float bx = -dx / len, by = -dy / len;    // straight back
    const float nx = -by, ny = bx;                 // sideways
    const int lvl = g_TrailLen.load();
    if (style == 1) {                                   // Verdant: glittering sparks
        const int n = 4 + lvl / 2;
        for (int i = 0; i < n; ++i) {
            const float along = Rand01() * len, lat = (Rand01() - 0.5f) * R * 1.5f;
            AddSpark(x + bx * along + nx * lat, y + by * along + ny * lat,
                     (bx * (10.0f + Rand01() * 70.0f) + nx * (Rand01() - 0.5f) * 40.0f) * sc,
                     (by * (10.0f + Rand01() * 70.0f) + ny * (Rand01() - 0.5f) * 40.0f) * sc,
                     0.5f + Rand01() * 0.8f, (1.3f + Rand01() * 2.2f) * sc, 3, Pack(255, 240, 80), Rand01() * 6.28f);
        }
    } else if (style == 2) {                            // Burst: soft smoke puffs + embers
        for (int i = 0; i < 2; ++i) {
            const float lat = (Rand01() - 0.5f) * R * 0.9f;
            AddSpark(x + nx * lat, y + ny * lat, (bx * (30.0f + Rand01() * 60.0f) + nx * (Rand01() - 0.5f) * 30.0f) * sc,
                     (by * (30.0f + Rand01() * 60.0f) + ny * (Rand01() - 0.5f) * 30.0f) * sc,
                     0.5f + Rand01() * 0.45f, R * (0.38f + Rand01() * 0.3f), 4, Pack(255, 118 + (int)(Rand01() * 30.0f), 22), 0.0f);
        }
        if (Rand01() < 0.6f)
            AddSpark(x, y, (bx * (100.0f + Rand01() * 160.0f) + nx * (Rand01() - 0.5f) * 90.0f) * sc,
                     (by * (100.0f + Rand01() * 160.0f) + ny * (Rand01() - 0.5f) * 90.0f) * sc,
                     0.3f + Rand01() * 0.3f, (1.5f + Rand01() * 1.5f) * sc, 6, Pack(255, 200, 70), 0.0f);
    } else if (style == 3) {                            // Wanderlust: fireflies
        if (Rand01() < 0.55f) {
            const float lat = (Rand01() - 0.5f) * R * 1.2f;
            AddSpark(x + nx * lat, y + ny * lat, (bx * (15.0f + Rand01() * 40.0f)) * sc, (by * (15.0f + Rand01() * 40.0f)) * sc,
                     0.7f + Rand01() * 0.7f, (1.5f + Rand01() * 1.8f) * sc, 5, Pack(255, 176, 46), Rand01() * 6.28f);
        }
    }
}

static void SpawnPocketFx(float x, float y, int style) {
    x += 0.012f * (float)g_FxW; y -= 0.012f * (float)g_FxW;   // slightly up and right
    const float sc = (float)g_FxW / 1080.0f;
    const int lvl = g_PocketLevel.load();
    if (g_PocketFx.size() < 24) g_PocketFx.push_back({x, y, 0.0f, style});
    int n = 0;
    uint32_t rgb = Pack(255, 232, 74);
    float spd = 1.0f;
    if (style == 1) { n = 12 + lvl * 2; rgb = Pack(255, 232, 74); spd = 1.0f; }       // Jade Echo: golden sparkles
    else if (style == 2) { n = 8 + lvl; rgb = Pack(255, 190, 245); spd = 0.9f; }      // Mystic: pink sparkles
    else if (style == 3) { n = 10 + lvl * 2; rgb = Pack(190, 225, 255); spd = 1.1f; } // Spectral: blue-white sparks
    for (int i = 0; i < n; ++i) {
        const float a = Rand01() * 6.2831853f;
        const float sp = (110.0f + Rand01() * 300.0f) * sc * spd;
        AddSpark(x, y, std::cos(a) * sp, std::sin(a) * sp, 0.45f + Rand01() * 0.55f, (1.3f + Rand01() * 2.4f) * sc, 6, rgb, 0.0f);
    }
}

static inline ImU32 Rgba(int r, int g, int b, int a) { return IM_COL32(r, g, b, a < 0 ? 0 : (a > 255 ? 255 : a)); }
static inline ImU32 MixToWhite(int r, int g, int b, float t, int a) {
    return Rgba((int)(r + (255 - r) * t), (int)(g + (255 - g) * t), (int)(b + (255 - b) * t), a);
}
static inline float Sat01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
static inline int MixI(int a, int b, float t) { return (int)((float)a + (float)(b - a) * t); }

// soft blob made of a few nested discs
static void GlowDisc(ImDrawList* d, float x, float y, float r, int cr, int cg, int cb, float alpha) {
    d->AddCircleFilled(ImVec2(x, y), r,         Rgba(cr, cg, cb, (int)(alpha * 0.28f)), 20);
    d->AddCircleFilled(ImVec2(x, y), r * 0.72f, Rgba(cr, cg, cb, (int)(alpha * 0.34f)), 20);
    d->AddCircleFilled(ImVec2(x, y), r * 0.45f, Rgba(cr, cg, cb, (int)(alpha * 0.45f)), 16);
}

static std::vector<ImVec2> g_TrPts;
static std::vector<float> g_TrAge;

// newest -> oldest points of the striker's path, with their age 0..1
static void BuildTrailPoints(float life) {
    size_t drop = 0;
    while (drop < g_Trail.size() && (float)(g_FrameNo - g_Trail[drop].born) > life) ++drop;
    if (drop) g_Trail.erase(g_Trail.begin(), g_Trail.begin() + drop);
    g_TrPts.clear();
    g_TrAge.clear();
    if (g_StrikerSeen && g_FrameNo - g_StrikerFrame <= 3) {
        g_TrPts.push_back(ImVec2(g_StrikerX, g_StrikerY));
        g_TrAge.push_back(0.0f);
    }
    for (int i = (int)g_Trail.size() - 1; i >= 0; --i) {
        const float a = (float)(g_FrameNo - g_Trail[i].born) / life;
        if (a >= 1.0f) continue;
        if (!g_TrPts.empty() && std::fabs(g_TrPts.back().x - g_Trail[i].x) + std::fabs(g_TrPts.back().y - g_Trail[i].y) < 2.0f) continue;
        g_TrPts.push_back(ImVec2(g_Trail[i].x, g_Trail[i].y));
        g_TrAge.push_back(a);
    }
}

// Coloured triangle strip along the path. widthOf(age) = half width, colorOf(age) = colour.
template <class WF, class CF>
static void RibbonStrip(ImDrawList* d, float tNow, float waveAmp, WF widthOf, CF colorOf) {
    const int n = (int)g_TrPts.size();
    if (n < 2) return;
    const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
    d->PrimReserve((n - 1) * 6, n * 2);
    const ImDrawIdx base = (ImDrawIdx)d->_VtxCurrentIdx;
    for (int i = 0; i < n; ++i) {
        const ImVec2 pa = g_TrPts[i > 0 ? i - 1 : 0];
        const ImVec2 pb = g_TrPts[i < n - 1 ? i + 1 : n - 1];
        float tx = pa.x - pb.x, ty = pa.y - pb.y;
        float tl = std::sqrt(tx * tx + ty * ty);
        if (tl < 0.001f) { tx = 1.0f; ty = 0.0f; tl = 1.0f; }
        const float nx = -ty / tl, ny = tx / tl;
        const float wave = std::sin(tNow * 11.0f - (float)i * 0.55f) * waveAmp * g_TrAge[i];
        const float cx = g_TrPts[i].x + nx * wave, cy = g_TrPts[i].y + ny * wave;
        const float hw = widthOf(g_TrAge[i]);
        const ImU32 col = colorOf(g_TrAge[i]);
        d->PrimWriteVtx(ImVec2(cx + nx * hw, cy + ny * hw), uv, col);
        d->PrimWriteVtx(ImVec2(cx - nx * hw, cy - ny * hw), uv, col);
    }
    for (int i = 0; i < n - 1; ++i) {
        const ImDrawIdx v = (ImDrawIdx)(base + i * 2);
        d->PrimWriteIdx(v);     d->PrimWriteIdx(v + 1); d->PrimWriteIdx(v + 2);
        d->PrimWriteIdx(v + 1); d->PrimWriteIdx(v + 3); d->PrimWriteIdx(v + 2);
    }
}

// point on the path at a given age, with its sideways direction; false if the path is not that long
static bool PathAt(float ageT, ImVec2& pos, ImVec2& nrm, float& tailLen) {
    const int n = (int)g_TrPts.size();
    for (int i = 0; i + 1 < n; ++i) {
        if (g_TrAge[i] <= ageT && g_TrAge[i + 1] > ageT) {
            const float f = (ageT - g_TrAge[i]) / std::max(0.0001f, g_TrAge[i + 1] - g_TrAge[i]);
            pos = ImVec2(g_TrPts[i].x + (g_TrPts[i + 1].x - g_TrPts[i].x) * f, g_TrPts[i].y + (g_TrPts[i + 1].y - g_TrPts[i].y) * f);
            float tx = g_TrPts[i].x - g_TrPts[i + 1].x, ty = g_TrPts[i].y - g_TrPts[i + 1].y;
            float tl = std::sqrt(tx * tx + ty * ty);
            if (tl < 0.001f) return false;
            nrm = ImVec2(-ty / tl, tx / tl);
            tailLen = tl;
            return true;
        }
    }
    return false;
}

static void DrawStyledTrail(ImDrawList* d, int style, float R, float sc, float tNow) {
    const float lenK = style == 3 ? 0.6f : 1.0f;
    const float life = (12.0f + (float)g_TrailLen.load() * 9.0f) * lenK;
    BuildTrailPoints(life);
    if (g_TrPts.size() < 2) return;
    if (style == 1) {                                        // ---- Verdant: green cone + glitter
        RibbonStrip(d, tNow, R * 0.10f,
            [=](float a) { return R * std::pow(1.0f - a, 0.85f); },
            [=](float a) { return Rgba(MixI(190, 55, a), MixI(255, 175, a), MixI(60, 30, a), (int)(215.0f * std::pow(1.0f - a, 1.1f))); });
        RibbonStrip(d, tNow, R * 0.10f,
            [=](float a) { return R * 0.42f * std::pow(1.0f - a, 0.9f); },
            [=](float a) { return Rgba(240, 255, 130, (int)(170.0f * (1.0f - a))); });
    } else if (style == 2) {                                 // ---- Burst: fire cone + smoke
        RibbonStrip(d, tNow, R * 0.06f,
            [=](float a) { return R * std::pow(1.0f - a, 0.7f); },
            [=](float a) { return Rgba(255, MixI(225, 110, std::pow(a, 0.8f)), MixI(50, 20, a), (int)(235.0f * std::pow(1.0f - a, 0.9f))); });
        RibbonStrip(d, tNow, R * 0.06f,
            [=](float a) { return R * 0.42f * std::pow(1.0f - a, 0.8f); },
            [=](float a) { return Rgba(255, 246, 160, (int)(200.0f * (1.0f - a))); });
    } else if (style == 3) {                                 // ---- Wanderlust: leather suitcase
        RibbonStrip(d, tNow, 0.0f,
            [=](float a) { return R * 0.95f * (1.0f - 0.55f * a); },
            [=](float a) { return Rgba(MixI(150, 96, a), MixI(86, 52, a), MixI(46, 27, a), (int)(255.0f * (1.0f - std::pow(a, 2.4f)))); });
        const float fadeA = 1.0f;
        (void)fadeA;
        const float straps[2] = {0.17f, 0.47f};
        for (int k = 0; k < 2; ++k) {
            ImVec2 pos, nrm; float tl;
            if (!PathAt(straps[k], pos, nrm, tl)) continue;
            const float hw = R * 0.95f * (1.0f - 0.55f * straps[k]);
            const int al = (int)(240.0f * (1.0f - std::pow(straps[k], 2.4f)));
            d->AddLine(ImVec2(pos.x + nrm.x * hw, pos.y + nrm.y * hw), ImVec2(pos.x - nrm.x * hw, pos.y - nrm.y * hw), Rgba(84, 46, 22, al), 6.0f * sc);
            d->AddRectFilled(ImVec2(pos.x - 4.0f * sc, pos.y - 7.0f * sc), ImVec2(pos.x + 4.0f * sc, pos.y + 7.0f * sc), Rgba(224, 178, 66, al), 2.0f * sc);
            d->AddRectFilled(ImVec2(pos.x - 1.5f * sc, pos.y - 4.0f * sc), ImVec2(pos.x + 1.5f * sc, pos.y + 4.0f * sc), Rgba(70, 40, 18, al), 1.0f * sc);
        }
        const float stk[3] = {0.30f, 0.37f, 0.62f};
        const float lat[3] = {0.35f, -0.32f, 0.18f};
        const int sr[3] = {228, 206, 90}, sg[3] = {216, 78, 152}, sb[3] = {190, 66, 170};
        for (int k = 0; k < 3; ++k) {
            ImVec2 pos, nrm; float tl;
            if (!PathAt(stk[k], pos, nrm, tl)) continue;
            const float w = R * 0.95f * (1.0f - 0.55f * stk[k]);
            const int al = (int)(235.0f * (1.0f - std::pow(stk[k], 2.4f)));
            d->AddCircleFilled(ImVec2(pos.x + nrm.x * lat[k] * w, pos.y + nrm.y * lat[k] * w), R * 0.20f, Rgba(sr[k], sg[k], sb[k], al), 10);
        }
    }
}

static void DrawPocketFx(ImDrawList* d, const PocketFx& f, float pr, float sc, float tNow) {
    const float t = f.t, x = f.x, y = f.y;
    const ImVec2 c(x, y);
    if (f.style == 1) {                                      // ---- Jade Echo
        const float dur = 1.4f;
        const float fade = Sat01((dur - t) / 0.4f);
        const float coin = Sat01((t - 0.05f) / 0.1f) * fade;
        const float flash = Sat01(1.0f - t / 0.28f);
        GlowDisc(d, x, y, pr * 1.55f, 60, 255, 110, 150.0f * fade);
        d->AddCircleFilled(c, pr, Rgba(14, 86, 38, (int)(255.0f * coin)), 32);
        for (int i = 0; i < 8; ++i) {
            const float a = (float)i * 0.7853982f + t * 0.6f;
            d->AddLine(ImVec2(x + std::cos(a) * pr * 0.2f, y + std::sin(a) * pr * 0.2f), ImVec2(x + std::cos(a) * pr * 0.95f, y + std::sin(a) * pr * 0.95f),
                       Rgba(52, 200, 86, (int)(210.0f * coin)), 2.5f * sc);
        }
        d->AddCircle(c, pr * 0.62f, Rgba(235, 255, 240, (int)(150.0f * coin)), 28, 2.0f * sc);
        d->AddCircle(c, pr * 1.03f, Rgba(90, 255, 130, (int)(190.0f * coin * (0.8f + 0.2f * std::sin(t * 14.0f)))), 32, 4.0f * sc);
        if (flash > 0.0f) {
            d->AddCircleFilled(c, pr * 1.12f, Rgba(150, 255, 90, (int)(255.0f * flash)), 32);
            d->AddCircleFilled(c, pr * 0.5f, Rgba(235, 255, 210, (int)(220.0f * flash)), 24);
        }
    } else if (f.style == 2) {                               // ---- Mystic
        const float flash = Sat01(1.0f - t / 0.38f);
        const float col = Sat01(1.0f - t / 0.8f);
        for (int j = 0; j < 5; ++j)
            GlowDisc(d, x, y - (float)j * pr * 0.55f * (0.6f + t), pr * (0.85f - 0.11f * (float)j), 255, 70, 220, 200.0f * col * (1.0f - 0.18f * (float)j));
        const float rayK = Sat01(t / 0.22f);
        for (int i = 0; i < 18; ++i) {
            const float ang = (float)i * 0.3490659f + 0.2f;
            const float len = pr * (0.9f + 1.9f * rayK) * ((i & 1) ? 1.0f : 0.65f);
            const float r0 = pr * 0.45f, w = 0.085f;
            const ImVec2 b1(x + std::cos(ang - w) * r0, y + std::sin(ang - w) * r0);
            const ImVec2 b2(x + std::cos(ang + w) * r0, y + std::sin(ang + w) * r0);
            const ImVec2 tip(x + std::cos(ang) * (r0 + len), y + std::sin(ang) * (r0 + len));
            const int m = i % 3;
            d->AddTriangleFilled(b1, b2, tip, m == 0 ? Rgba(255, 255, 255, (int)(255.0f * flash)) : (m == 1 ? Rgba(255, 150, 230, (int)(255.0f * flash)) : Rgba(255, 232, 130, (int)(255.0f * flash))));
        }
        GlowDisc(d, x, y, pr * 1.25f, 255, 200, 255, 255.0f * flash);
        d->AddCircleFilled(c, pr * 0.8f * (0.7f + 0.3f * flash), Rgba(255, 255, 255, (int)(255.0f * flash)), 28);
        d->AddCircleFilled(c, pr * 0.45f, Rgba(255, 222, 140, (int)(255.0f * flash)), 20);
        const float rt = Sat01((t - 0.12f) / 0.9f);
        d->AddCircle(c, pr * (1.0f + 0.75f * rt), Rgba(255, 175, 240, (int)(210.0f * (1.0f - rt))), 36, 3.5f * sc * (1.0f - 0.5f * rt));
        d->AddCircleFilled(c, pr * 0.95f, Rgba(255, 90, 210, (int)(90.0f * Sat01(1.0f - (t - 0.2f) / 0.5f) * Sat01(t / 0.1f))), 28);
    } else if (f.style == 3) {                               // ---- Spectral
        const float fade = Sat01((1.8f - t) / 0.5f);
        const float flash = Sat01(1.0f - t / 0.3f);
        const float beam = Sat01(1.0f - t / 0.55f);
        for (int j = 0; j < 5; ++j)
            GlowDisc(d, x, y - (float)j * pr * 0.6f, pr * (0.8f - 0.1f * (float)j), 255, 70, 200, 190.0f * beam * (1.0f - 0.18f * (float)j));
        const float orb = Sat01((t - 0.05f) / 0.1f) * Sat01((0.95f - t) / 0.45f);
        GlowDisc(d, x, y, pr * 1.5f, 60, 130, 255, 200.0f * orb);
        d->AddCircleFilled(c, pr * 0.95f, Rgba(30, 60, 190, (int)(230.0f * orb)), 32);
        d->AddCircleFilled(c, pr * 0.72f, Rgba(90, 170, 255, (int)(200.0f * orb)), 28);
        d->AddCircleFilled(c, pr * 0.38f, Rgba(215, 240, 255, (int)(200.0f * orb)), 20);
        d->AddCircleFilled(c, pr * 0.9f, Rgba(8, 10, 30, (int)(150.0f * Sat01((t - 0.55f) / 0.3f) * fade)), 28);
        if (flash > 0.0f) d->AddCircleFilled(c, pr * 1.1f, Rgba(235, 215, 255, (int)(255.0f * flash)), 32);
        const float arcA = Sat01((t - 0.12f) / 0.12f) * fade;
        if (arcA > 0.0f) {
            for (int i = 0; i < 4; ++i) {
                const float rad = pr * (0.98f + 0.13f * (float)i);
                const float spd = ((i & 1) ? -1.0f : 1.0f) * (2.6f + 0.9f * (float)i);
                const float a0 = (float)i * 1.7f + t * spd;
                const float span = 1.5f + 0.35f * (float)i;
                ImVec2 pts[16];
                for (int k = 0; k < 16; ++k) {
                    const float a = a0 + span * (float)k / 15.0f;
                    const float r = rad + std::sin(t * 34.0f + (float)i * 5.1f + (float)k * 1.9f) * pr * 0.07f;
                    pts[k] = ImVec2(x + std::cos(a) * r, y + std::sin(a) * r * 0.92f);
                }
                d->AddPolyline(pts, 16, Rgba(60, 140, 255, (int)(95.0f * arcA)), 0, 6.0f * sc);
                d->AddPolyline(pts, 16, Rgba(185, 225, 255, (int)(235.0f * arcA)), 0, 2.0f * sc);
            }
            d->AddCircle(c, pr * 1.1f, Rgba(150, 200, 255, (int)(110.0f * arcA)), 32, 2.0f * sc);
        }
    }
    (void)tNow;
}


// Striker trail (custom ribbon or one of the 3 styles) and pocket effects, drawn on top of the game.
static void DrawEffects() {
    ImDrawList* d = g_FxDraw;
    if (!d || g_FxW <= 0) return;
    const float W = (float)g_FxW;
    const float sc = W / 1080.0f;
    const float dt = std::min(0.05f, ImGui::GetIO().DeltaTime);
    const float tNow = (float)ImGui::GetTime();
    const float strikerR = 0.040f * W;
    const int style = g_TrailStyle.load();

    // ---- striker trail ----
    const uint32_t trail = (uint32_t)g_TrailRgb.load();
    if (style > 0) {
        DrawStyledTrail(d, style, strikerR, sc, tNow);
    } else if (trail && !g_Trail.empty()) {
        BuildTrailPoints(12.0f + (float)g_TrailLen.load() * 9.0f);
        const int n = (int)g_TrPts.size();
        if (n >= 2) {
            const int cr = (trail >> 16) & 0xFF, cg = (trail >> 8) & 0xFF, cb = trail & 0xFF;
            const float pulse = 0.85f + 0.15f * std::sin(tNow * 9.0f);
            RibbonStrip(d, tNow, strikerR * 0.16f,
                [=](float a) { return strikerR * std::pow(1.0f - a, 0.75f) * pulse; },
                [=](float a) { return Rgba(cr, cg, cb, (int)(140.0f * std::pow(1.0f - a, 1.2f))); });
            RibbonStrip(d, tNow, strikerR * 0.16f,
                [=](float a) { return strikerR * 0.38f * std::pow(1.0f - a, 0.75f); },
                [=](float a) { return MixToWhite(cr, cg, cb, 0.55f, (int)(230.0f * std::pow(1.0f - a, 1.2f))); });
            if (g_StrikerSeen && g_FrameNo - g_StrikerFrame <= 3)
                d->AddCircleFilled(ImVec2(g_StrikerX, g_StrikerY), strikerR * 0.55f * pulse, Rgba(cr, cg, cb, 70), 20);
        }
    } else if (!trail) {
        g_Trail.clear();
    }

    // ---- particles: embers, glitter, smoke, fireflies, sparks ----
    const uint32_t pk = (uint32_t)g_PocketRgb.load();
    for (size_t i = 0; i < g_Sparks.size();) {
        Spark& s = g_Sparks[i];
        uint32_t rgb = s.type >= 3 ? s.rgb : (s.type == 2 ? trail : pk);
        s.life += dt;
        if (!rgb || s.life >= s.maxLife) { g_Sparks.erase(g_Sparks.begin() + i); continue; }
        const float k = s.life / s.maxLife;
        int pr = (rgb >> 16) & 0xFF, pg = (rgb >> 8) & 0xFF, pb = rgb & 0xFF;
        if (s.type == 1) {
            d->AddCircle(ImVec2(s.x, s.y), s.r + k * 40.0f * sc, Rgba(pr, pg, pb, (int)(220.0f * (1.0f - k))), 24, 3.0f * sc);
        } else if (s.type == 4) {                              // smoke puff: grows and fades
            s.x += s.vx * dt; s.y += s.vy * dt; s.vx *= 0.97f; s.vy *= 0.97f;
            GlowDisc(d, s.x, s.y, s.r * (1.0f + 0.9f * k), pr, pg, pb, 150.0f * (1.0f - k));
        } else if (s.type == 3 || s.type == 5 || s.type == 6) { // glowing dots
            s.x += s.vx * dt; s.y += s.vy * dt;
            const float drag = s.type == 6 ? 0.93f : 0.985f;
            s.vx *= drag; s.vy *= drag;
            const float tw = s.type == 6 ? 1.0f : 0.55f + 0.45f * std::sin(s.life * (s.type == 3 ? 18.0f : 9.0f) + s.ph);
            if (s.type == 3) { pr = MixI(pr, 255, 0.0f); pg = MixI(pg, 120, k * 0.8f); pb = MixI(pb, 30, k * 0.8f); }
            const float al = (1.0f - k) * tw;
            d->AddCircleFilled(ImVec2(s.x, s.y), s.r * 2.4f, Rgba(pr, pg, pb, (int)(55.0f * al)), 10);
            d->AddCircleFilled(ImVec2(s.x, s.y), s.r, Rgba(std::min(255, pr + 40), std::min(255, pg + 40), std::min(255, pb + 40), (int)(245.0f * al)), 8);
        } else {
            s.x += s.vx * dt; s.y += s.vy * dt; s.vx *= 0.96f; s.vy *= 0.96f;
            const ImU32 col = s.type == 2 ? MixToWhite(pr, pg, pb, 0.5f, (int)(230.0f * (1.0f - k))) : Rgba(pr, pg, pb, (int)(255.0f * (1.0f - k)));
            d->AddCircleFilled(ImVec2(s.x, s.y), s.r * (1.0f - 0.6f * k), col, 8);
        }
        ++i;
    }

    // ---- pocket effects ----
    const int pstyle = g_PocketStyle.load();
    if (!pstyle && g_PocketFx.empty() == false) g_PocketFx.clear();
    const float pr0 = 0.042f * W * (0.75f + 0.05f * (float)g_PocketLevel.load());
    static const float durs[4] = {0.0f, 1.4f, 1.3f, 1.8f};
    for (size_t i = 0; i < g_PocketFx.size();) {
        PocketFx& f = g_PocketFx[i];
        f.t += dt;
        if (f.style < 1 || f.style > 3 || f.t >= durs[f.style]) { g_PocketFx.erase(g_PocketFx.begin() + i); continue; }
        DrawPocketFx(d, f, pr0, sc, tNow);
        ++i;
    }
}


// ======================= glue to the native engine =======================
struct PuckPrev { bool seen; float x, y; unsigned last; };
static PuckPrev g_Prev[64];

inline bool wanted() { return EffectsWanted(); }

inline void reset() {
    g_PocketFx.clear(); g_Trail.clear(); g_Sparks.clear();
    g_StrikerSeen = false;
    for (auto& p : g_Prev) p.seen = false;
}

// Puck type values come from puck_rules::Type: 0 queen, 1 white, 2 black, 3 unknown.
// Returns 0 when the engine's own colour should be kept.
inline uint32_t TintFor(int puckType) {
    if (!g_SmartColors.load()) return 0;
    const int side = g_MySide.load();
    switch (puckType) {
        case 0: return PaletteCol(g_ColQueen.load());
        case 2: return PaletteCol(side == 1 ? g_ColMine.load() : g_ColOpp.load());
        case 1: return PaletteCol(side == 2 ? g_ColMine.load() : g_ColOpp.load());
        default: return 0;
    }
}
inline uint32_t StrikerTint() { return g_SmartColors.load() ? PaletteCol(g_ColStriker.load()) : 0; }

// Called once per overlay frame while a match is on screen.
//  strikerOk/sx/sy : my striker (screen pixels), valid while it is on the board
//  ids/xs/ys/n     : every puck that is on the board right now (screen pixels)
inline void tick(ImDrawList* d, float W, bool strikerOk, float sx, float sy, bool animating,
                 const ImVec2* pockets, int np, const int* ids, const float* xs, const float* ys, int n) {
    g_FxDraw = d;
    g_FxW = (int)W;
    ++g_FrameNo;
    if (!d || W <= 0.0f) return;
    if (!EffectsWanted()) { reset(); return; }

    // ---- striker trail ----
    if (strikerOk) {
        g_StrikerSeen = true;
        g_StrikerX = sx; g_StrikerY = sy; g_StrikerFrame = g_FrameNo;
        if (g_TrailRgb.load() || g_TrailStyle.load()) {
            if (g_Trail.empty() || std::fabs(g_Trail.back().x - sx) + std::fabs(g_Trail.back().y - sy) > 3.0f) {
                if (!g_Trail.empty()) {
                    if (g_TrailStyle.load()) SpawnStyleParticles(g_TrailStyle.load(), sx, sy, sx - g_Trail.back().x, sy - g_Trail.back().y);
                    else SpawnEmbers(sx, sy, sx - g_Trail.back().x, sy - g_Trail.back().y);
                }
                g_Trail.push_back({sx, sy, g_FrameNo});
                if (g_Trail.size() > 160) g_Trail.erase(g_Trail.begin(), g_Trail.begin() + 40);
            }
        }
    }

    // ---- pocket effects: a puck that was on the board last frame and is gone now, near a pocket ----
    bool present[64] = {};
    for (int i = 0; i < n; ++i) {
        const int id = ids[i];
        if (id < 0 || id >= 64) continue;
        present[id] = true;
        g_Prev[id] = {true, xs[i], ys[i], g_FrameNo};
    }
    const int pstyle = g_PocketStyle.load();
    for (int id = 0; id < 64; ++id) {
        PuckPrev& p = g_Prev[id];
        if (!p.seen || present[id]) continue;
        const bool fresh = (g_FrameNo - p.last) <= 2;
        p.seen = false;
        if (!fresh || !animating || np <= 0) continue;
        if (!g_PocketRgb.load() && !pstyle) continue;
        int best = -1;
        float bestD = (0.20f * W) * (0.20f * W);
        for (int k = 0; k < np; ++k) {
            const float dx = pockets[k].x - p.x, dy = pockets[k].y - p.y;
            if (dx * dx + dy * dy < bestD) { bestD = dx * dx + dy * dy; best = k; }
        }
        if (best >= 0) {
            if (pstyle) SpawnPocketFx(pockets[best].x, pockets[best].y, pstyle);
            else SpawnSparks(pockets[best].x, pockets[best].y);
        }
    }

    DrawEffects();
}

} // namespace mazfx
