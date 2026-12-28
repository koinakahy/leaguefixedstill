#include "offsets.h"
#include "RuntimeProfile.h"
#include "MazKeyLoader.h"
#include <list>
#include <map>
#include <vector>
#include <string.h>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <jni.h>
#include <unistd.h>
#include <signal.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include <cmath>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.h"
#include "KittyMemory/MemoryPatch.h"

#define targetLibName OBFUSCATE(CRM_GAME_LIBRARY)
#define targetLibFallback OBFUSCATE("libgame-CARROM")
#include "Includes/Macros.h"
#include "Menu.h"

#include <string>
#include <sstream>
#include <mutex>
#include <time.h>

// ============================================================
//  ImGui Headers
// ============================================================
#include "ImGui/imgui.h"
#include "GuidelineGeometry.h"
#include "NativeTableCopy.h"
#include "BoardProjection.h"
#include "ShotLifecycle.h"
#include "NativeShotSimulation.h"
#include "AutoplayMode.h"
#include "TrajectoryFreeze.h"
#include "FxThumbs.h"
#include "MazFx.h"
#include <chrono>
#include <algorithm>
#include "ImGui/backends/imgui_impl_opengl3.h"
#include "ImGui/backends/imgui_impl_android.h"

// ============================================================
//  MAZ MODZ NATIVE AUTHENTICATION SYSTEM
// ============================================================
#include "CrmNativeAuth.h"
#include <mbedtls/platform_util.h>
using AuthFeature = crm_auth::Feature;
// Only Autoplay and Lucky/Golden Shot depend on the online offset lease.
// Keep a snapshot locked through each native operation; refresh cannot mix versions.
class FeaturePermit {
    crm_auth::Authority::Permit local_;
    std::unique_ptr<runtime_profile::Guard> remote_;
    uint64_t generation_;
public:
    FeaturePermit(AuthFeature feature, uint64_t expected)
        : local_(crm_auth::session().require(feature)), generation_(runtime_profile::generation()) {
        if (feature == AuthFeature::Autoplay || feature == AuthFeature::GoldenShot) {
            remote_.reset(new runtime_profile::Guard(expected));
            generation_ = remote_->generation();
        }
    }
    explicit operator bool() const { return bool(local_) && (!remote_ || bool(*remote_)); }
    uint64_t generation() const { return generation_; }
};
static auto RequireAuthorizedFeature(AuthFeature feature, uint64_t generation=0) {
    return FeaturePermit(feature, generation);
}
static bool AuthValid() { return true; }

static std::string extractJsonField(const std::string &json, const std::string &key) {
    std::string searchKey = "\"" + key + "\"";
    size_t pos = json.find(searchKey);
    if (pos == std::string::npos) return "";
    pos += searchKey.length();
    while (pos < json.length() && (json[pos] == ' ' || json[pos] == ':' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) pos++;
    if (pos >= json.length()) return "";
    if (json[pos] == '"') {
        pos++;
        size_t endPos = json.find('"', pos);
        if (endPos != std::string::npos) return json.substr(pos, endPos - pos);
    } else if (json.substr(pos, 4) == "true") return "true";
    else if (json.substr(pos, 5) == "false") return "false";
    else {
        size_t endPos = pos;
        while (endPos < json.length() && json[endPos] != ',' && json[endPos] != '}' && json[endPos] != ']' && json[endPos] != ' ' && json[endPos] != '\n' && json[endPos] != '\r') endPos++;
        return json.substr(pos, endPos - pos);
    }
    return "";
}

// ─── Native Hardware ID & Device Identity ───
bool g_HwidSpoofEnabled = false;
static std::string s_RealHardwareID = "";
static std::mutex s_DeviceIdMutex;

std::string getDeviceHWID(JNIEnv *env, jobject context) {
    std::lock_guard<std::mutex> lock(s_DeviceIdMutex);
    if(!env || !context || env->ExceptionCheck()) return "";
    if (!s_RealHardwareID.empty()) return s_RealHardwareID;
    jclass contextClass=env->GetObjectClass(context);
    if(!contextClass) return "";
    jmethodID resolverMethod=env->GetMethodID(contextClass,"getContentResolver","()Landroid/content/ContentResolver;");
    if(!resolverMethod) return "";
    jobject resolver=env->CallObjectMethod(context,resolverMethod);
    if(env->ExceptionCheck() || !resolver) return "";
    jclass secure=env->FindClass("android/provider/Settings$Secure");
    if(!secure) return "";
    jmethodID getter=env->GetStaticMethodID(secure,"getString","(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
    if(!getter) return "";
    jstring name=env->NewStringUTF("android_id");
    if(!name) return "";
    jstring id=(jstring)env->CallStaticObjectMethod(secure,getter,resolver,name);
    if(env->ExceptionCheck() || !id || env->GetStringLength(id)<8 || env->GetStringLength(id)>128 ||
       env->GetStringUTFLength(id)>128) return "";
    const char* chars=env->GetStringUTFChars(id,nullptr);
    if(!chars) return "";
    s_RealHardwareID=chars;
    env->ReleaseStringUTFChars(id,chars);
    return s_RealHardwareID;
}


std::string nativePerformHttpGet(JNIEnv *env, const char *urlStr) {
    if (!env || !urlStr) return "";
    jclass urlClass = env->FindClass(OBFUSCATE("java/net/URL"));
    if (!urlClass) { if (env->ExceptionCheck()) env->ExceptionClear(); return ""; }
    jmethodID urlInit = env->GetMethodID(urlClass, OBFUSCATE("<init>"), OBFUSCATE("(Ljava/lang/String;)V"));
    jstring jUrlStr = env->NewStringUTF(urlStr);
    jobject urlObj = env->NewObject(urlClass, urlInit, jUrlStr);
    jmethodID openConnection = env->GetMethodID(urlClass, OBFUSCATE("openConnection"), OBFUSCATE("()Ljava/net/URLConnection;"));
    jobject connObj = env->CallObjectMethod(urlObj, openConnection);
    if (!connObj) { if (env->ExceptionCheck()) env->ExceptionClear(); return ""; }
    jclass httpConnClass = env->FindClass(OBFUSCATE("java/net/HttpURLConnection"));
    if (!httpConnClass) { if (env->ExceptionCheck()) env->ExceptionClear(); return ""; }
    jmethodID setRequestMethod = env->GetMethodID(httpConnClass, OBFUSCATE("setRequestMethod"), OBFUSCATE("(Ljava/lang/String;)V"));
    jstring jGet = env->NewStringUTF(OBFUSCATE("GET"));
    env->CallVoidMethod(connObj, setRequestMethod, jGet);
    jmethodID setConnectTimeout = env->GetMethodID(httpConnClass, OBFUSCATE("setConnectTimeout"), OBFUSCATE("(I)V"));
    env->CallVoidMethod(connObj, setConnectTimeout, 6000);
    jmethodID setReadTimeout = env->GetMethodID(httpConnClass, OBFUSCATE("setReadTimeout"), OBFUSCATE("(I)V"));
    env->CallVoidMethod(connObj, setReadTimeout, 6000);
    jmethodID setUseCaches = env->GetMethodID(httpConnClass, OBFUSCATE("setUseCaches"), OBFUSCATE("(Z)V"));
    env->CallVoidMethod(connObj, setUseCaches, JNI_FALSE);
    jmethodID setRequestProperty = env->GetMethodID(httpConnClass, OBFUSCATE("setRequestProperty"), OBFUSCATE("(Ljava/lang/String;Ljava/lang/String;)V"));
    jstring jHeaderKey1 = env->NewStringUTF(OBFUSCATE("User-Agent"));
    jstring jHeaderVal1 = env->NewStringUTF(OBFUSCATE("Mozilla/5.0 (Android; Mobile)"));
    env->CallVoidMethod(connObj, setRequestProperty, jHeaderKey1, jHeaderVal1);
    jmethodID getResponseCode = env->GetMethodID(httpConnClass, OBFUSCATE("getResponseCode"), OBFUSCATE("()I"));
    jint responseCode = env->CallIntMethod(connObj, getResponseCode);
    if (responseCode != 200) { if (env->ExceptionCheck()) env->ExceptionClear(); return ""; }
    jmethodID getInputStream = env->GetMethodID(httpConnClass, OBFUSCATE("getInputStream"), OBFUSCATE("()Ljava/io/InputStream;"));
    jobject inStream = env->CallObjectMethod(connObj, getInputStream);
    if (!inStream) { if (env->ExceptionCheck()) env->ExceptionClear(); return ""; }
    jclass scannerClass = env->FindClass(OBFUSCATE("java/util/Scanner"));
    jmethodID scannerInit = env->GetMethodID(scannerClass, OBFUSCATE("<init>"), OBFUSCATE("(Ljava/io/InputStream;)V"));
    jobject scannerObj = env->NewObject(scannerClass, scannerInit, inStream);
    jmethodID useDelimiter = env->GetMethodID(scannerClass, OBFUSCATE("useDelimiter"), OBFUSCATE("(Ljava/lang/String;)Ljava/util/Scanner;"));
    jstring jPattern = env->NewStringUTF(OBFUSCATE("\\A"));
    env->CallObjectMethod(scannerObj, useDelimiter, jPattern);
    jmethodID hasNext = env->GetMethodID(scannerClass, OBFUSCATE("hasNext"), OBFUSCATE("()Z"));
    jboolean hasContent = env->CallBooleanMethod(scannerObj, hasNext);
    std::string resultStr = "";
    if (hasContent) {
        jmethodID nextMethod = env->GetMethodID(scannerClass, OBFUSCATE("next"), OBFUSCATE("()Ljava/lang/String;"));
        jstring jResult = (jstring)env->CallObjectMethod(scannerObj, nextMethod);
        if (jResult) {
            const char *resChars = env->GetStringUTFChars(jResult, NULL);
            resultStr = resChars;
            env->ReleaseStringUTFChars(jResult, resChars);
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    return resultStr;
}

static std::string extractCommitSha(const std::string &xml) {
    const std::string tag = (const char *)OBFUSCATE("Grit::Commit/");
    size_t pos = xml.find(tag);
    if (pos == std::string::npos) return "";
    pos += tag.length();
    size_t endPos = xml.find('<', pos);
    if (endPos == std::string::npos) return "";
    std::string sha = xml.substr(pos, endPos - pos);
    while (!sha.empty() && (sha.back() == ' ' || sha.back() == '\r' || sha.back() == '\n' || sha.back() == '\t')) sha.pop_back();
    return sha;
}

std::atomic<bool> g_RemoteMaintenance{false};
std::atomic<bool> g_RemoteLoginRequired{true};
std::atomic<bool> g_RemoteToastEnabled{false};
std::string g_RemoteNotice = "";

jboolean nativeFetchRemoteConfig(JNIEnv *env, jobject thiz) {
    std::string json = "";
    std::string feedUrl = (const char *)OBFUSCATE("https://github.com/hwmodx69/mod_panel/commits/main.atom");
    std::string atomXml = nativePerformHttpGet(env, feedUrl.c_str());
    if (!atomXml.empty()) {
        std::string latestSha = extractCommitSha(atomXml);
        if (!latestSha.empty()) {
            std::string shaUrl = std::string((const char *)OBFUSCATE("https://raw.githubusercontent.com/hwmodx69/mod_panel/")) + latestSha + std::string((const char *)OBFUSCATE("/CRM.json"));
            json = nativePerformHttpGet(env, shaUrl.c_str());
        }
    }
    if (json.empty()) {
        std::string fallbackUrl = (const char *)OBFUSCATE("https://raw.githubusercontent.com/hwmodx69/mod_panel/refs/heads/main/CRM.json");
        json = nativePerformHttpGet(env, fallbackUrl.c_str());
    }
    if (json.empty()) return JNI_FALSE;
    g_RemoteMaintenance = (extractJsonField(json, "maintenance") == "true");
    // Unsigned remote presentation config cannot grant CRM authorization.
    g_RemoteLoginRequired = true;
    g_RemoteToastEnabled = (extractJsonField(json, "toast") == "true");
    g_RemoteNotice = extractJsonField(json, "notice");
    crm_auth::session().maintenance(g_RemoteMaintenance.load());
    return JNI_TRUE;
}

jboolean nativeIsMaintenance(JNIEnv *env, jobject thiz) { return JNI_FALSE; }
jboolean nativeIsLoginRequired(JNIEnv *env, jobject thiz) { return JNI_FALSE; }
jboolean nativeShouldShowToast(JNIEnv *env, jobject thiz) { return JNI_FALSE; }
jstring nativeGetNotice(JNIEnv *env, jobject thiz) { return env->NewStringUTF(""); }

bool nativeIsVpnOrSnifferActive() {
    return false;
}

jboolean nativeIsVpnActive(JNIEnv *env, jobject thiz) { return JNI_FALSE; }
void nativeSetFreeMode(JNIEnv *env, jobject thiz, jboolean freeMode) {}

void *vpn_watchdog_thread(void *) {
    return NULL;
}

static jstring CheckCrmKey(JNIEnv* env,jobject context,jstring userKey,bool renewal) {
    return env->NewStringUTF("OK|");
}
jstring nativeCheckKey(JNIEnv* env,jobject,jobject context,jstring userKey) {
    return env->NewStringUTF("OK|");
}
jstring nativeRenewKey(JNIEnv* env,jobject,jobject context) {
    return env->NewStringUTF("OK|");
}
jboolean isKeyAuthenticated(JNIEnv*,jobject) { return JNI_TRUE; }
static jstring AuthLabel(JNIEnv* env,const std::string& text) {
    return env->NewStringUTF(text.c_str());
}
jstring getExpiryDate(JNIEnv* env,jobject) { return env->NewStringUTF("Lifetime"); }
jstring getModStatus(JNIEnv* env,jobject) { return env->NewStringUTF("Active"); }
jstring getModCredit(JNIEnv* env,jobject) { return env->NewStringUTF("MAZ MODZ"); }
jstring getModName(JNIEnv* env,jobject) { return env->NewStringUTF("Carrom Pool Mod"); }
jboolean isLoginEnabled(JNIEnv*,jobject) { return JNI_FALSE; }
jbyteArray getFxThumb(JNIEnv* env,jobject,jint slot) {
    if (slot < 0 || slot >= FX_COUNT) return nullptr;
    const jsize n = (jsize)FX_PNGS[slot].size;
    jbyteArray arr = env->NewByteArray(n);
    if (arr) env->SetByteArrayRegion(arr, 0, n, reinterpret_cast<const jbyte*>(FX_PNGS[slot].data));
    return arr;
}
jstring getModSubtitle(JNIEnv* env,jobject) { return env->NewStringUTF("Carrom Pool Mod Menu | @mazmodz"); }
jstring getTelegramHandle(JNIEnv* env,jobject) { return env->NewStringUTF("@mazmodz"); }
jstring getTelegramUrl(JNIEnv* env,jobject) { return env->NewStringUTF("https://t.me/mazmodz"); }
jstring getBuyKeyUrl(JNIEnv* env,jobject) { return env->NewStringUTF("https://t.me/mazmodz"); }
jstring getFreeKeyUrl(JNIEnv* env,jobject) { return env->NewStringUTF("https://t.me/mazmodz"); }
jstring getLoginTitle(JNIEnv* env,jobject) { return env->NewStringUTF("CAME BACK"); }
jstring getLoginBanner(JNIEnv* env,jobject) { return env->NewStringUTF("CARROM POOL MOD MENU | @mazmodz"); }
jstring getStatusBadge(JNIEnv* env,jobject) { return env->NewStringUTF("FREE MODE  \xE2\x80\xA2  @mazmodz"); }

// ============================================================
//  CARROM POOL FEATURE CONTROL VARIABLES
// ============================================================
std::atomic<bool> bPredictionLine{true};
std::atomic<bool> bHighlightPockets{true};
std::atomic<bool> bAutoAim{true};
static std::atomic<autoplay::Mode> g_AutoplayMode{autoplay::Mode::Off};
static autoplay::Mode g_FrameAutoplayMode = autoplay::Mode::Off;
static bool AutoPlayEnabled() { return g_FrameAutoplayMode != autoplay::Mode::Off; }
static std::atomic<int> g_ScanDepth{4},g_PreferredForce{60},g_CleanTable{0};
static std::atomic<bool> g_CushionOnly{false},g_FreezeLines{true},bNoAds{true};
static autoplay::ScanOptions g_FrameScanOptions;
static bool ScanOptionsCurrent() {
    return g_ScanDepth.load()==g_FrameScanOptions.depth && g_PreferredForce.load()==g_FrameScanOptions.forcePercent &&
           autoplay::effectiveClean(g_AutoplayMode.load(),g_CleanTable.load())==g_FrameScanOptions.cleanTable &&
           g_CushionOnly.load()==g_FrameScanOptions.cushionOnly;
}

// ============================================================
//  CARROM POOL IN-GAME DATA & RUNTIME COORDINATE ENGINE
// ============================================================
using MCPoint = native_sim::Point;
struct CGPoint { double x; double y; };
struct CCPointD { double x; double y; };

// Engine function pointers (resolved at runtime via libBase)
typedef uintptr_t (*getPuckPhysics_fn)(uintptr_t pPhysics, int puckId);
typedef uintptr_t (*getStrikerPhysics_fn)(uintptr_t pPhysics, int playerId);
typedef void (*physicsTakeShot_fn)(uintptr_t pPhysics, int playerId, double power, double angle);
typedef bool (*controlsHaveEnoughPower_fn)(void *self, void *_cmd, int playerId);
typedef double (*controlsGetAngle_fn)(void *self, void *_cmd, int playerId);
typedef void* (*controlsForStriker_fn)(void *tableNode, void *_cmd, int strikerId);
typedef double (*controlsLocalGetPower_fn)(void *ctrl);
typedef double (*controlsLocalGetAngle_fn)(void *ctrl);
typedef bool (*controlsLocalHasPower_fn)(void *ctrl);
typedef CCPointD (*tableSpaceToPoint_fn)(void *self, void *sel, double x, double y);
typedef CCPointD (*convertToUI_fn)(void *director, void *sel, double glX, double glY);
typedef CCPointD (*convertToGL_fn)(void *director, void *sel, double scrX, double scrY);
typedef MCPoint (*pointToTableSpace_fn)(void *self, void *sel, double glX, double glY);
typedef bool (*isLocalControlEnabled_fn)(void *self, void *sel, int strikerId);
typedef void* (*sharedDirector_fn)(void *cls);
typedef void (*forceStrikerPosition_fn)(void *self, void *sel, int strikerId, double x, double y);
typedef void (*moveStrikerSmooth_fn)(void *self, void *sel, int strikerId, double x, double y, uint8_t remote);

typedef __int64 (*physicsStep_fn)(void *physics, double dt);
typedef void (*physicsSetSound_fn)(uintptr_t physics, char soundFlag);

static getPuckPhysics_fn p_getPuckPhysics = NULL;
static getStrikerPhysics_fn p_getStrikerPhysics = NULL;
static physicsTakeShot_fn p_physicsTakeShot = NULL;
static physicsStep_fn p_physicsStep = NULL;
static physicsSetSound_fn p_physicsSetSound = NULL;
static native_table::Api g_NativeTableApi{};
static double g_NativeTickSeconds = 0.0;
using NativeViewProjection_fn = void (*)(float*);
static NativeViewProjection_fn p_nativeViewProjection = nullptr;
static float g_NativeViewProjection[16]{};
static int g_GameViewport[4]{};
static bool g_ProjectionReady = false;
static controlsHaveEnoughPower_fn p_controlsHaveEnoughPower = NULL;
static controlsGetAngle_fn p_controlsGetAngle = NULL;
static controlsForStriker_fn p_controlsForStriker = NULL;
static controlsLocalGetPower_fn p_controlsLocalGetPower = NULL;
static controlsLocalGetAngle_fn p_controlsLocalGetAngle = NULL;
static controlsLocalHasPower_fn p_controlsLocalHasPower = NULL;
static tableSpaceToPoint_fn p_tableSpaceToPoint = NULL;
static convertToUI_fn p_convertToUI = NULL;
static convertToGL_fn p_convertToGL = NULL;
static pointToTableSpace_fn p_pointToTableSpace = NULL;
static isLocalControlEnabled_fn p_isLocalControlEnabled = NULL;
static sharedDirector_fn p_sharedDirector = NULL;
static forceStrikerPosition_fn p_forceStrikerPosition = NULL;

static uintptr_t g_LibgameBase = 0;

static inline void* GetCCDirector() {
    if (!g_LibgameBase) return NULL;
    // 0x2E8A220 is _sharedDirector in BSS. 0x27A8148 is _sharedDirector_ptr in GOT.
    void *dir = *(void**)(g_LibgameBase + offsets::SharedDirectorInstance);
    if (!dir) {
        uintptr_t gotPtr = *(uintptr_t*)(g_LibgameBase + offsets::SharedDirectorGot);
        if (gotPtr >= 0x10000) {
            dir = *(void**)gotPtr;
        }
    }
    if (!dir && p_sharedDirector) {
        dir = p_sharedDirector(NULL);
    }
    return dir;
}

// Live game controller captured from TableNode::update: hook
static void *g_SharedMatchController = NULL;
static double g_LastMatchUpdateTime = 0.0;

// Striker & Board live data
static MCPoint g_StrikerPos = {0, 0};
static bool g_HasStrikerPos = false;
static bool g_IsInMatch = false;
static bool g_IsMyTurn = true;
static int g_ActivePlayerId = 0;          // 0 = local player, 1 = opponent
static bool g_ShowStrikerGuideline = false;
static uintptr_t g_LivePhysics = 0;
static int g_LiveLocalStrikerId = 0;

// AdsManager::showInterstitial, not AdsBreakPopup::showInterstitial (1B0FE94).
bool (*old_AdsManager_showInterstitial)(void *self) = NULL;
bool hook_AdsManager_showInterstitial(void *self) {
    auto permit=RequireAuthorizedFeature(AuthFeature::NoAds);
    if (permit && bNoAds) {
        return false;
    }
    if (old_AdsManager_showInterstitial) {
        return old_AdsManager_showInterstitial(self);
    }
    return false;
}
bool (*old_AdsManager_canShowInterstitial)(void*)=nullptr;
bool hook_AdsManager_canShowInterstitial(void* self) {
    auto permit=RequireAuthorizedFeature(AuthFeature::NoAds);
    if(permit && bNoAds.load()) return false;
    return old_AdsManager_canShowInterstitial && old_AdsManager_canShowInterstitial(self);
}
bool (*old_AdsManager_isForcedBreak)(void*)=nullptr;
bool hook_AdsManager_isForcedBreak(void* self) {
    auto permit=RequireAuthorizedFeature(AuthFeature::NoAds);
    if(permit && bNoAds.load()) return false;
    return old_AdsManager_isForcedBreak && old_AdsManager_isForcedBreak(self);
}

static float g_CurrentAimPower = 0.82f;
static double g_TableAimAngle = 1.57079632679; // Radians in table space (+Y upwards)
static double g_LiveControlsPower = 0.0;
static bool g_IsUserDragging = false;
static uint32_t g_ActiveStrikerLevel = 0;
// MAZ FX: my striker on screen (also while the shot is animating) and the last striker id seen
static int g_FxStrikerId = -1;
static bool g_FxStrikerOk = false;
static float g_FxStrikerX = 0.0f, g_FxStrikerY = 0.0f;
static bool g_FxAnimating = false;

// Live Puck structure
struct LivePuck {
    int id;              // Native allocation ID, independent of colour/mode.
    int puckType;        // puck_rules::Type, resolved from the native team asset.
    MCPoint tablePos;
    ImVec2 screenPos;
    double tableRadius;
    float screenRadius;
    bool active;
};

static LivePuck g_LivePucks[puck_rules::Capacity];
static int g_LivePucksCount = 0;
static ImVec2 g_LiveStrikerScreen = ImVec2(0, 0);
static ImVec2 g_LivePockets[4];
static MCPoint g_TablePockets[4]{};

static float g_LivePocketRadius = 35.0f;
static float g_LiveStrikerRadius = 24.0f;
static float g_LivePuckRadius = 19.0f;
static float g_LivePuckRadiusTbl = 2.25f;
static float g_LiveStrikerRadiusTbl = 2.85f;
static bool g_HasEngineCoordinates = false;
static double g_LastAutoShotTime = 0.0;

static float g_LiveAvgScale = 1.0f;
static double g_LiveTableFriction = 0;
static double g_LiveBaselineMinX = 0, g_LiveBaselineMaxX = 0, g_LiveBaselineY = 0;

// 2D distance helpers in table space
static inline float DistSq(MCPoint a, MCPoint b) {
    float dx = (float)(a.x - b.x);
    float dy = (float)(a.y - b.y);
    return dx * dx + dy * dy;
}
static inline float Dist(MCPoint a, MCPoint b) {
    return sqrtf(DistSq(a, b));
}
static inline float DistToSegment(MCPoint pt, MCPoint a, MCPoint b) {
    float l2 = DistSq(a, b);
    if (l2 < 0.0001f) return Dist(pt, a);
    float t = ((float)(pt.x - a.x) * (float)(b.x - a.x) + (float)(pt.y - a.y) * (float)(b.y - a.y)) / l2;
    t = fmaxf(0.0f, fminf(1.0f, t));
    MCPoint proj = { a.x + (double)t * (b.x - a.x), a.y + (double)t * (b.y - a.y) };
    return Dist(pt, proj);
}

#include "RuntimeGeometry.h"
#include "PredictionEligibility.h"
#include "NativeDiscGeometry.h"
static uintptr_t g_LocalController = 0;
static int g_LocalControlId = -1;
static int g_LocalBaselineId = -1;
static autoplay::ShotLifecycle g_ShotLifecycle;
struct LocalControl {
    uintptr_t object = 0;
    int controlId = -1;
    int strikerId = -1;
};
static LocalControl EnabledLocalControl(uintptr_t table) {
    LocalControl result;
    int enabledCount = 0;
    const bool valid = VisitRuntimeMap(table + offsets::TableControlMap, 8, [&](uintptr_t node) {
        const uintptr_t ctrl = *(const uintptr_t*)(node + offsets::Field_Main_node_40);
        const int controlId = *(const int*)(node + offsets::Field_Main_node_32);
        if (ctrl < 0x10000 || (ctrl & 7)) return false;
        if (*(const uint8_t*)(ctrl + offsets::Field_Main_ctrl_12) &&
            p_isLocalControlEnabled &&
            p_isLocalControlEnabled((void*)table, nullptr, controlId)) {
            result = {ctrl, controlId, *(const int*)(ctrl + offsets::Field_Main_ctrl_8)};
            ++enabledCount;
        }
        return true;
    });
    return valid && enabledCount == 1 ? result : LocalControl{};
}

static inline ImVec2 TableToScreen(MCPoint point) {
    if (!g_ProjectionReady || !g_SharedMatchController || !p_tableSpaceToPoint) return ImVec2(NAN, NAN);
    const CCPointD world = p_tableSpaceToPoint(g_SharedMatchController, nullptr, point.x, point.y);
    float x, y;
    if (!board_projection::project(g_NativeViewProjection, g_GameViewport,
                                  ImGui::GetIO().DisplaySize.y, world.x, world.y, x, y))
        return ImVec2(NAN, NAN);
    return ImVec2(x, y);
}

static float TableRadiusToScreen(MCPoint point, double radius) {
    const ImVec2 c = TableToScreen(point);
    const ImVec2 edge = TableToScreen({point.x + radius, point.y});
    return hypotf(edge.x - c.x, edge.y - c.y);
}

#include "NativeMatchContext.h"

// ============================================================
//  ISOLATED NATIVE ENGINE PHYSICS PREDICTION
//  (Using sub_1A940E4 PhysicsEngine::takeShot & sub_1A935CC PhysicsEngine::step)
// ============================================================
using NativePuckTrail = native_sim::Trail;
using NativeSimulationResult = native_sim::Result;

static std::unique_ptr<native_sim::Session> StartNativeShot(
        uintptr_t source, int strikerId, double power, double angle, int maxSteps,
        const MCPoint* position=nullptr, bool recordTrails=true) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Overlay);
    if(!permit) return {};
    native_sim::Api api{g_NativeTableApi,p_getStrikerPhysics,p_getPuckPhysics,
                       p_physicsTakeShot,p_physicsStep,p_discSetPosition,g_NativeTickSeconds,true};
    std::array<MCPoint,4> pockets;
    std::copy(std::begin(g_TablePockets),std::end(g_TablePockets),pockets.begin());
    return std::make_unique<native_sim::Session>(api,source,strikerId,power,angle,
                                                maxSteps,pockets,position,recordTrails,g_MatchContext.metadata,g_RuntimePocketMask);
}

// ============================================================
//  CARROM POOL RUNTIME HOOKS
// ============================================================
#include "PotSearch.h"
#include "NativeAutoQueue.h"
#include "NativeGoldenShot.h"

// TableNode::update: (0x01A999D0) - 60 FPS scheduler hook when active in match
uintptr_t (*old_TableNode_update)(void *self, void *sel, double dt) = NULL;
uintptr_t hook_TableNode_update(void *self, void *sel, double dt) {
    if (self != NULL) {
        g_SharedMatchController = self;
        g_IsInMatch = true;
        g_LastMatchUpdateTime = ImGui::GetTime();
    }
    if (old_TableNode_update) {
        return old_TableNode_update(self, sel, dt);
    }
    return 0;
}

// ============================================================
//  UPDATE IN-GAME STATE & TRANSFORMATIONS
// ============================================================
static void UpdateGameState(float screenW, float screenH) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Overlay);
    if(!permit) return;
    g_HasEngineCoordinates = false;
    g_ShowStrikerGuideline = false;
    g_FxStrikerOk = false;
    double now = ImGui::GetTime();
    if (!g_IsInMatch || !g_SharedMatchController || (now - g_LastMatchUpdateTime > 0.30)) {
        g_IsInMatch = false;
        g_SharedMatchController = NULL;
        g_LivePhysics = 0;
        g_HasEngineCoordinates = false;
        g_LivePucksCount = 0;
        g_ShowStrikerGuideline = false;
        return; // Zero drawing outside active match
    }

    uintptr_t tableNode = (uintptr_t)g_SharedMatchController;
    if (tableNode < 0x10000) return;

    // Direct pointer to PhysicsEngine (TableNode + 952 / 0x3B8) — CONFIRMED by IDA
    uintptr_t pPhysics = *(uintptr_t*)(tableNode + offsets::TablePhysicsEngine);
    if (pPhysics < 0x10000) {
        g_LivePhysics = 0;
        return;
    }
    g_LivePhysics = pPhysics;

    const double friction = *(const double*)(pPhysics + offsets::Field_Main_pPhysics_304);
    if (std::isfinite(friction) && friction > 0) g_LiveTableFriction = friction;

    if (!ReadRuntimeGeometry(pPhysics)) {
        g_HasEngineCoordinates = false;
        g_ShowStrikerGuideline = false;
        return;
    }

    const ImVec2 center = TableToScreen({0,0});
    const ImVec2 edge = TableToScreen({1,0});
    const float nativeScale = hypotf(edge.x-center.x,edge.y-center.y);
    if (!std::isfinite(nativeScale) || nativeScale <= 0) {
        g_HasEngineCoordinates = false;
        return;
    }
    g_LiveAvgScale = nativeScale;
    // Missing/removed discs must not suppress the independently valid board.
    g_LivePuckRadiusTbl = g_LivePuckRadius = 0;
    g_LiveStrikerRadiusTbl = g_LiveStrikerRadius = 0;
    for (int i = 0; i < 4; ++i) {
        g_LivePockets[i] = TableToScreen(g_TablePockets[i]);
        g_PocketRadiiScreen[i] = TableRadiusToScreen(g_TablePockets[i],g_PocketRadiiTable[i]);
    }
    g_LivePocketRadius = g_PocketRadiiScreen[0];
    g_HasEngineCoordinates = true;

    // 2. Read every supported puck ID; Freestyle can exceed 19 discs.
    g_LivePucksCount = 0;

    const uint8_t isAnimating = *(const uint8_t*)(pPhysics + offsets::Field_Main_pPhysics_480);
    const LocalControl local = EnabledLocalControl(tableNode);
    const uintptr_t localCtrl = local.object;
    const int localStrikerId = local.strikerId;
    g_MatchContext = ReadNativeMatch(localCtrl);

    if (p_getPuckPhysics) {
        for (int i = 0; i < puck_rules::Capacity; i++) {
            uintptr_t pPuck = p_getPuckPhysics(pPhysics, i);
            if (!pPuck) continue;

            double px = *(double*)(pPuck + offsets::Field_Main_pPuck_16);
            double py = *(double*)(pPuck + offsets::Field_Main_pPuck_24);
            const double pRad = native_disc::radius(pPuck);
            if (!pRad) continue;
            uint32_t state = *(uint32_t*)(pPuck + offsets::Field_Main_pPuck_164);

            // Only native on-board lifecycle state is eligible.
            bool onTable = state == 1 && ValidTablePoint({px,py});

            if (onTable) {
                MCPoint pPos = { px, py };
                ImVec2 scr = TableToScreen(pPos);
                g_LivePucks[g_LivePucksCount].id = i;
                g_LivePucks[g_LivePucksCount].puckType = g_MatchContext.metadata.type(i);
                g_LivePucks[g_LivePucksCount].tablePos = pPos;
                g_LivePucks[g_LivePucksCount].screenPos = scr;
                g_LivePucks[g_LivePucksCount].tableRadius = pRad;
                g_LivePucks[g_LivePucksCount].screenRadius = TableRadiusToScreen(pPos,pRad);
                g_LivePuckRadiusTbl = pRad;
                g_LivePuckRadius = g_LivePucks[g_LivePucksCount].screenRadius;
                g_LivePucks[g_LivePucksCount].active = true;
                g_LivePucksCount++;
            }
        }
    }

    // Local-map keys are CONTROL ids; ctrl+8 is the actual striker id.
    const bool isLocalEnabled = localCtrl != 0;
    static uintptr_t previousMatch = 0;
    if (g_MatchContext.valid && previousMatch != g_MatchContext.controller) {
        previousMatch = g_MatchContext.controller;
        g_FxStrikerId = -1;
        mazfx::reset();
        g_ShotLifecycle = {};
        ResetPotSearch();
    }
    g_LocalController = localCtrl;
    g_LocalControlId = local.controlId;
    g_LiveLocalStrikerId = localStrikerId;
    g_ActivePlayerId = localStrikerId;
    g_ShotLifecycle.observe(isLocalEnabled, isAnimating != 0, now);

    const uintptr_t activeStrikerObj = isLocalEnabled && p_getStrikerPhysics ?
        p_getStrikerPhysics(pPhysics, localStrikerId) : 0;
    MCPoint localStrikerPos{};
    bool localStrikerValid = false;
    if (activeStrikerObj >= 0x10000) {
        localStrikerPos = *(const MCPoint*)(activeStrikerObj + offsets::Field_Main_activeStrikerObj_16);
        localStrikerValid = ValidTablePoint(localStrikerPos) &&
                           *(const uint32_t*)(activeStrikerObj + offsets::Field_Main_activeStrikerObj_164) == 1;
        const double radius = native_disc::radius(activeStrikerObj);
        localStrikerValid = localStrikerValid && radius > 0;
        if (radius > 0) {
            g_LiveStrikerRadiusTbl = radius;
            g_LiveStrikerRadius = TableRadiusToScreen(localStrikerPos, radius);
        }
        g_ActiveStrikerLevel = *(const uint32_t*)(activeStrikerObj + offsets::Field_Main_activeStrikerObj_372);
    }

    // MAZ FX: follow my striker for the trail, also while the shot is moving (local control is off then).
    g_FxAnimating = isAnimating != 0;
    if (localStrikerId >= 0) g_FxStrikerId = localStrikerId;
    if (mazfx::wanted() && g_FxStrikerId >= 0 && p_getStrikerPhysics) {
        const uintptr_t fxObj = isLocalEnabled ? activeStrikerObj : p_getStrikerPhysics(pPhysics, g_FxStrikerId);
        if (fxObj >= 0x10000) {
            const MCPoint fxPos = *(const MCPoint*)(fxObj + offsets::Field_Main_activeStrikerObj_16);
            if (ValidTablePoint(fxPos) && *(const uint32_t*)(fxObj + offsets::Field_Main_activeStrikerObj_164) == 1) {
                const ImVec2 fxScr = TableToScreen(fxPos);
                g_FxStrikerOk = true; g_FxStrikerX = fxScr.x; g_FxStrikerY = fxScr.y;
            }
        }
    }

    // Legal baseline geometry is native; no cached opponent id or guessed
    // rotation/bottom-screen fallback may grant permission to shoot.
    g_LocalBaselineId = -1;
    double localBaselineY = localStrikerPos.y;
    double closest = 1e9;
    for (const auto& baseline : g_Baselines) {
        const double distance = DistToSegment(localStrikerPos, baseline.start, baseline.end);
        const double tolerance = fmin(baseline.width, baseline.height) * 0.5 + 0.001;
        if (localStrikerValid &&
            distance <= tolerance && distance < closest) {
            closest = distance;
            g_LocalBaselineId = baseline.id;
            localBaselineY = baseline.center.y;
            g_LiveBaselineY = baseline.center.y;
            g_LiveBaselineMinX = fmin(baseline.start.x, baseline.end.x);
            g_LiveBaselineMaxX = fmax(baseline.start.x, baseline.end.x);
        }
    }
    g_IsMyTurn = isLocalEnabled && isAnimating == 0 &&
                 g_MatchContext.valid && g_MatchContext.myTurn;
    // Display eligibility is not permission to automate a shot. An unrecognized
    // match mode must not hide the local player's manually aimed trajectory.
    g_ShowStrikerGuideline = guideline::mayPreview(isLocalEnabled,isAnimating,localStrikerValid,g_ShotLifecycle.pending);
    g_HasStrikerPos = g_ShowStrikerGuideline;
    if (localStrikerValid) {
        g_StrikerPos = localStrikerPos;
        g_LiveStrikerScreen = TableToScreen(localStrikerPos);
    }
    double ctrlPower = 0.0;
    double ctrlAngle = g_TableAimAngle;
    bool isDragging = false;
    const uintptr_t ctrl = localCtrl;
    if (localCtrl && p_controlsLocalGetAngle && p_controlsLocalGetPower) {
        ctrlPower = p_controlsLocalGetPower((void*)localCtrl);
        ctrlAngle = p_controlsLocalGetAngle((void*)localCtrl) -
                    *(const float*)(localCtrl + offsets::Field_Main_localCtrl_16);
        isDragging = *(const uint8_t*)(localCtrl + offsets::Field_Main_localCtrl_240) != 0;
        if (std::isfinite(ctrlAngle)) g_TableAimAngle = ctrlAngle;
    }
    g_LiveControlsPower = std::isfinite(ctrlPower) ? fmax(0.0, fmin(1.0, ctrlPower)) : 0;
    g_IsUserDragging = isDragging;

    UpdatePotSearch(now);
    native_golden::tick(now);
}

// ============================================================
//  REAL-TIME 8BP-STYLE CARROM PREDICTION & RAYCAST OVERLAY
// ============================================================
static trajectory::Freeze g_FrozenTrajectory;
static std::unique_ptr<native_sim::Session> g_Preview;
static uint64_t g_PreviewKey=0;

static void DrawNativeTrajectory(ImDrawList* draw,const NativeSimulationResult& result,
                                 MCPoint start,double tableRadius,float screenW) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Overlay);
    if(!permit) return;
    if(bPredictionLine) {
        const ImVec2 screen=TableToScreen(start);
        const float radius=TableRadiusToScreen(start,tableRadius);
        const float width=mazfx::ScaleThickness(fmaxf(1.0f,screenW/390.0f));
        const float dot=fmaxf(3.0f,g_LivePuckRadius*0.8f);
        std::vector<guideline::Point> trail;
        trail.reserve(result.strikerTrail.size());
        for(const auto& point:result.strikerTrail) {
            const auto p=TableToScreen(point);trail.push_back({p.x,p.y});
        }
        const auto path=guideline::frontRimPath(trail,{screen.x,screen.y},radius);
        const uint32_t strikerTint=mazfx::StrikerTint();
        const ImU32 strikerColour=strikerTint?(ImU32)strikerTint:IM_COL32(255,255,255,255);
        for(size_t k=1;k<path.size();++k)
            draw->AddLine(ImVec2(path[k-1].x,path[k-1].y),ImVec2(path[k].x,path[k].y),
                          strikerColour,width);
        if(result.completed && !path.empty())
            draw->AddCircleFilled(ImVec2(path.back().x,path.back().y),dot,strikerColour,24);
        // Show Prediction includes every moved puck, irrespective of ownership
        // or colour. Only the autoplay validator applies ownership restrictions.
        for(const auto& puck:result.movedPucks) {
            const uint32_t puckTint=mazfx::TintFor(puck.puckType);
            const ImU32 colour=puckTint?(ImU32)puckTint:
                               puck.puckType==0?IM_COL32(255,40,40,255):
                               puck.puckType==1?IM_COL32(255,240,0,255):
                               puck.puckType==2?IM_COL32(0,230,245,255):IM_COL32(215,215,215,255);
            for(size_t k=1;k<puck.path.size();++k)
                draw->AddLine(TableToScreen(puck.path[k-1]),TableToScreen(puck.path[k]),colour,width);
            if(puck.path.size()>=2 && (result.completed || puck.pocketed))
                draw->AddCircleFilled(TableToScreen(puck.finalPos),dot,colour,24);
        }
    }
    if(bHighlightPockets && g_GeometryValid) {
        const unsigned mask=trajectory::pocketMask(result);
        for(int i=0;i<4;++i) if(mask&g_RuntimePocketMask&(1u<<i))
            draw->AddCircle(g_LivePockets[i],g_PocketRadiiScreen[i],IM_COL32(255,240,0,230),40,2.0f);
    }
}
static void DrawGameOverlay() {
    auto permit=RequireAuthorizedFeature(AuthFeature::Overlay);
    if(!permit) {
        ResetPotSearch();native_golden::unavailable();g_Preview.reset();g_FrozenTrajectory.clear();return;
    }
    g_FrameAutoplayMode=g_AutoplayMode.load();
    g_FrameScanOptions={g_ScanDepth.load(),g_PreferredForce.load(),
        autoplay::effectiveClean(g_FrameAutoplayMode,g_CleanTable.load()),g_CushionOnly.load()};
    if(!bPredictionLine && !bHighlightPockets && !bAutoAim && !AutoPlayEnabled() && !native_golden::needsFrames() && !mazfx::wanted()) {
        g_FrozenTrajectory.clear();g_Preview.reset();return;
    }
    const double now=ImGui::GetTime();
    if(!g_IsInMatch || !g_SharedMatchController || now-g_LastMatchUpdateTime>0.45) {
        native_golden::unavailable();
        g_IsInMatch=false;g_FrozenTrajectory.clear();g_Preview.reset();return;
    }
    ImGuiIO& io=ImGui::GetIO();
    const float screenW=io.DisplaySize.x,screenH=io.DisplaySize.y;
    if(screenW<=0 || screenH<=0) return;
    g_ProjectionReady=false;
    if(!p_nativeViewProjection) return;
    glGetIntegerv(GL_VIEWPORT,g_GameViewport);
    p_nativeViewProjection(g_NativeViewProjection);
    float probeX,probeY;
    g_ProjectionReady=board_projection::project(g_NativeViewProjection,g_GameViewport,
                                                screenH,0,0,probeX,probeY);
    if(!g_ProjectionReady) return;
    UpdateGameState(screenW,screenH);
    if(!permit) {ResetPotSearch();native_golden::unavailable();g_Preview.reset();g_FrozenTrajectory.clear();return;}
    if(!g_HasEngineCoordinates || !g_LivePhysics) {native_golden::unavailable();g_FrozenTrajectory.clear();g_Preview.reset();return;}
    ImDrawList* draw=ImGui::GetForegroundDrawList();
    {   // MAZ FX: trail + pocket effects (only when one of them is switched on)
        int fxIds[puck_rules::Capacity];float fxX[puck_rules::Capacity],fxY[puck_rules::Capacity];
        const int fxN=std::min(g_LivePucksCount,(int)puck_rules::Capacity);
        for(int i=0;i<fxN;++i){fxIds[i]=g_LivePucks[i].id;fxX[i]=g_LivePucks[i].screenPos.x;fxY[i]=g_LivePucks[i].screenPos.y;}
        mazfx::tick(draw,screenW,g_FxStrikerOk,g_FxStrikerX,g_FxStrikerY,g_FxAnimating,g_LivePockets,4,fxIds,fxX,fxY,fxN);
    }
    g_FrozenTrajectory.observe(g_LivePhysics,g_ShowStrikerGuideline,
        g_ShotLifecycle.pending || *(const uint8_t*)(g_LivePhysics+offsets::Field_Main_g_LivePhysics_480),g_FreezeLines.load());
    if(g_FrozenTrajectory.frozen) {
        DrawNativeTrajectory(draw,g_FrozenTrajectory.result,g_FrozenTrajectory.start,
                             g_FrozenTrajectory.radius,screenW);
        g_Preview.reset();return;
    }
    if(!g_ShowStrikerGuideline) {g_Preview.reset();return;}
    const ImVec2 strikerScreen=TableToScreen(g_StrikerPos);
    g_LiveStrikerScreen=strikerScreen;
    const float strikerRadius=g_LiveStrikerRadius;
    const bool v2Pull=g_HasChosenPot && g_AimSubmittedAt>0 && !g_IsUserDragging &&
        autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Natural;
    if(v2Pull) {
        // The native aim delegate publishes aim, but does not set the local
        // touchscreen's drag state. Render its current pull without faking a
        // held finger or swallowing the user's real touch/cancel events.
        const ImVec2 edge=TableToScreen({g_StrikerPos.x+cos(g_TableAimAngle)*g_LiveStrikerRadiusTbl,
                                        g_StrikerPos.y+sin(g_TableAimAngle)*g_LiveStrikerRadiusTbl});
        const float length=hypotf(edge.x-strikerScreen.x,edge.y-strikerScreen.y);
        if(std::isfinite(length) && length>0 && strikerRadius>0) {
            const float dx=(edge.x-strikerScreen.x)/length,dy=(edge.y-strikerScreen.y)/length;
            const float pull=strikerRadius*(1.4f+4.0f*(float)g_AimVisualPower);
            const auto point=[&](float along,float across=0) {
                return ImVec2(strikerScreen.x+dx*along-dy*across,strikerScreen.y+dy*along+dx*across);
            };
            draw->AddLine(point(strikerRadius),point(pull),IM_COL32(177,89,12,240),6);
            draw->AddLine(point(strikerRadius),point(pull),IM_COL32(255,225,46,255),3);
            draw->AddTriangleFilled(point(pull+strikerRadius*.7f),point(pull-strikerRadius*.2f,strikerRadius*.35f),
                                    point(pull-strikerRadius*.2f,-strikerRadius*.35f),IM_COL32(255,225,46,255));
            for(int i=1;i<=4;++i) draw->AddCircleFilled(point(-strikerRadius*(1.1f+i*.55f)),
                                                       strikerRadius*.13f,IM_COL32(65,44,25,100));
        }
    }
    if(!bPredictionLine && !bHighlightPockets) {g_Preview.reset();return;}
    if(bPredictionLine) {
        draw->AddCircle(strikerScreen,strikerRadius,IM_COL32(255,235,0,255),36,2.5f);
        draw->AddCircleFilled(strikerScreen,4.5f,IM_COL32(0,150,255,255));
        draw->AddCircle(strikerScreen,4.5f,IM_COL32(255,255,255,255),16,1.0f);
    }
    const double shotPower=g_IsUserDragging?g_LiveControlsPower:
        (v2Pull?g_AimVisualPower:
        (native_golden::active && native_golden::chosen?native_golden::shot.power:
        (g_HasChosenPot?g_ChosenPot.power:
         (autoplay::baseMode(g_FrameAutoplayMode)==autoplay::Mode::Sweep360 && g_PotProbe?g_ProbeCandidate.power:
          g_FrameScanOptions.preferredPower()))));
    if(p_physicsTakeShot && p_physicsStep) {
        uint64_t key=BoardStateKey();
        key=HashValue(key,&g_RuntimePocketMask,sizeof(g_RuntimePocketMask));
        key=HashValue(key,&shotPower,sizeof(shotPower));
        key=HashValue(key,&g_TableAimAngle,sizeof(g_TableAimAngle));
        if(key!=g_PreviewKey || !g_Preview) {
            g_FrozenTrajectory.previewChanged(key);
            g_Preview=StartNativeShot(g_LivePhysics,g_LiveLocalStrikerId,shotPower,g_TableAimAngle,4800);
            g_PreviewKey=key;
        }
        if(!g_Preview) return;
        g_Preview->advance(native_sim::Session::Clock::now()+
                          std::chrono::milliseconds(AutoPlayEnabled() && !g_HasChosenPot?2:4));
        if(g_Preview->valid()) {
            DrawNativeTrajectory(draw,g_Preview->result(),g_StrikerPos,g_LiveStrikerRadiusTbl,screenW);
            if(g_FreezeLines.load()) g_FrozenTrajectory.capture(g_LivePhysics,key,g_Preview->result(),
                                                               g_StrikerPos,g_LiveStrikerRadiusTbl);
        }
    }
    if(bPredictionLine) {
        const int pct=std::clamp((int)(shotPower*100),0,100);
        const ImU32 colour=pct<40?IM_COL32(0,229,255,255):pct<70?IM_COL32(118,255,3,255):
                            pct<90?IM_COL32(255,234,0,255):IM_COL32(255,61,0,255);
        char label[64];
        if(g_ActiveStrikerLevel)
            snprintf(label,sizeof(label),"%s %d%% | LVL %u",g_IsUserDragging || v2Pull?"PULL:":"PREVIEW",pct,g_ActiveStrikerLevel);
        else snprintf(label,sizeof(label),"%s %d%%",g_IsUserDragging || v2Pull?"PULL:":"PREVIEW",pct);
        const ImVec2 size=ImGui::CalcTextSize(label);
        ImVec2 pos(strikerScreen.x-size.x*0.5f,strikerScreen.y+strikerRadius+14);
        if(pos.y+size.y+10>screenH) pos.y=strikerScreen.y-strikerRadius-size.y-14;
        const ImVec2 min(pos.x-8,pos.y-3),max(pos.x+size.x+8,pos.y+size.y+3);
        draw->AddRectFilled(min,max,IM_COL32(20,24,30,215),6);
        draw->AddRect(min,max,colour,6,0,1.5f);draw->AddText(pos,colour,label);
    }
}

// ============================================================
//  ImGui State & Initialization
// ============================================================
static bool g_ImGuiInitialized = false;
static int g_ScreenWidth = 0;
static int g_ScreenHeight = 0;

static void InitImGui() {
    if (g_ImGuiInitialized) return;

    EGLContext ctx = eglGetCurrentContext();
    if (ctx == EGL_NO_CONTEXT) return;

    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;

    ImGui::StyleColorsDark();

    ImGui_ImplOpenGL3_Init("#version 300 es");
    ImGui_ImplAndroid_Init(nullptr);

    g_ImGuiInitialized = true;
}

// ============================================================
//  CARROM POOL HOOKS
// ============================================================

// 1. Frame Presenter / eglSwapBuffers Hook
// Hooking eglSwapBuffers guarantees the OpenGL context is active,
// the game frame has already rendered, and ImGui renders cleanly on top.
EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface) = NULL;
EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    if (dpy != EGL_NO_DISPLAY && surface != EGL_NO_SURFACE) {
        EGLContext ctx = eglGetCurrentContext();
        if (ctx != EGL_NO_CONTEXT) {
            eglQuerySurface(dpy, surface, EGL_WIDTH, &g_ScreenWidth);
            eglQuerySurface(dpy, surface, EGL_HEIGHT, &g_ScreenHeight);

            if (g_ScreenWidth > 0 && g_ScreenHeight > 0) {
                if (!g_ImGuiInitialized) {
                    InitImGui();
                }

                if (g_ImGuiInitialized) {
                    ImGuiIO &io = ImGui::GetIO();
                    io.DisplaySize = ImVec2((float)g_ScreenWidth, (float)g_ScreenHeight);
                    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

                    ImGui_ImplOpenGL3_NewFrame();
                    ImGui_ImplAndroid_NewFrame(g_ScreenWidth, g_ScreenHeight);
                    ImGui::NewFrame();

                    // Render game overlays & ESP directly (no separate floating ImGui window)
                    DrawGameOverlay();
                    native_queue::tick(ImGui::GetTime(),native_golden::active || native_golden::needsFrames() ||
                        g_ShotLifecycle.pending || g_IsUserDragging);

                    ImGui::Render();
                    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
                }
            }
        }
    }
    if (old_eglSwapBuffers) {
        return old_eglSwapBuffers(dpy, surface);
    }
    return eglSwapBuffers(dpy, surface);
}



// ============================================================
//  HACK THREAD INITIALIZATION
// ============================================================
void *hack_thread(void *) {

    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));


#if defined(__aarch64__) || defined(__arm__)

    DWORD base = findLibrary(targetLibName);
    if (!base) {
        base = findLibrary("libgame-CARROM");
    }
    if (base) {
        g_LibgameBase = base;
        runtime_profile::bind(base); // Verify this exact ELF version before fetching its profile.
        p_getPuckPhysics          = (getPuckPhysics_fn)(base + offsets::getPuckPhysics);
        p_getStrikerPhysics       = (getStrikerPhysics_fn)(base + offsets::getStrikerPhysics);
        p_physicsTakeShot         = (physicsTakeShot_fn)(base + offsets::physicsTakeShot);
        p_physicsStep             = (physicsStep_fn)(base + offsets::physicsStep);
        p_physicsSetSound         = (physicsSetSound_fn)(base + offsets::physicsSetSound);
        g_NativeTableApi = {
            (native_table::Unary)(base + offsets::TableStateConstruct),
            (native_table::Copy)(base + offsets::TableStateCopyContainer),
            (native_table::Copy)(base + offsets::TableStateCopyDelegates),
            (native_table::Unary)(base + offsets::TableStateDestroy),
            p_physicsSetSound
        };
        g_NativeTickSeconds = *(const double*)(base + offsets::PhysicsTickSeconds);
        if (!std::isfinite(g_NativeTickSeconds) || g_NativeTickSeconds <= 0.0 ||
            g_NativeTickSeconds > 0.1) g_NativeTickSeconds = 0.0;
        p_controlsHaveEnoughPower = (controlsHaveEnoughPower_fn)(base + offsets::controlsHaveEnoughPower);
        p_controlsGetAngle        = (controlsGetAngle_fn)(base + offsets::controlsGetAngle);
        p_controlsForStriker      = (controlsForStriker_fn)(base + offsets::controlsForStriker);
        p_controlsLocalGetPower   = (controlsLocalGetPower_fn)(base + offsets::controlsLocalGetPower);
        p_controlsLocalGetAngle   = (controlsLocalGetAngle_fn)(base + offsets::controlsLocalGetAngle);
        p_controlsLocalHasPower   = (controlsLocalHasPower_fn)(base + offsets::controlsLocalHasPower);
        p_tableSpaceToPoint       = (tableSpaceToPoint_fn)(base + offsets::tableSpaceToPoint);
        p_nativeViewProjection = (NativeViewProjection_fn)(base + offsets::nativeViewProjection);
        p_convertToUI             = (convertToUI_fn)(base + offsets::convertToUI);
        p_convertToGL             = (convertToGL_fn)(base + offsets::convertToGL);
        p_pointToTableSpace       = (pointToTableSpace_fn)(base + offsets::pointToTableSpace);
        p_isLocalControlEnabled   = (isLocalControlEnabled_fn)(base + offsets::isLocalControlEnabled);
        p_sharedDirector          = (sharedDirector_fn)(base + offsets::sharedDirector);
        p_forceStrikerPosition    = (forceStrikerPosition_fn)(base + offsets::forceStrikerPosition);
        p_playerIndex = (PlayerIndex_fn)(base + offsets::playerIndex);
        p_teamHasPuck = (TeamHasPuck_fn)(base + offsets::teamHasPuck);
        p_discSetPosition = (DiscSetPosition_fn)(base + offsets::discSetPosition);
    }

    // 1. Frame Presenter Hook: eglSwapBuffers via libEGL.so symbol
    void *eglSym = dlsym(dlopen("libEGL.so", RTLD_NOW), "eglSwapBuffers");
    if (eglSym) {
        A64HookFunction(eglSym, (void *)hook_eglSwapBuffers, (void **)&old_eglSwapBuffers);
    } else {
        HOOK_RVA(offsets::Hook_eglSwapBuffers, hook_eglSwapBuffers, old_eglSwapBuffers);
    }

    // 2. Gameplay Frame & Match Hook
    HOOK_RVA(offsets::Hook_TableNode_update, hook_TableNode_update, old_TableNode_update);

    // No Ads: block eligibility before state 61 (AdsBreakPopup) is pushed.
    // IDA MCP: 1BA1994 / 1D58CE8 / 1D74FE4 all check these gates.
    // Do not suppress popup completion: that used to strand its countdown UI.
    HOOK_RVA(offsets::Hook_AdsManager_showInterstitial, hook_AdsManager_showInterstitial, old_AdsManager_showInterstitial);
    HOOK_RVA(offsets::Hook_AdsManager_canShowInterstitial, hook_AdsManager_canShowInterstitial, old_AdsManager_canShowInterstitial);
    HOOK_RVA(offsets::Hook_AdsManager_isForcedBreak, hook_AdsManager_isForcedBreak, old_AdsManager_isForcedBreak);


#endif

    return NULL;
}

// ============================================================
//  FEATURE LIST
// ============================================================
jobjectArray getFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;
    MakeToast(env, context, OBFUSCATE("MAZ MODZ - Carrom Pool Loaded!"), Toast::LENGTH_LONG);

    const char *features[] = {
        OBFUSCATE("Global_19_Toggle_Auto Queue"),
        OBFUSCATE("Tab_Visuals"),
        OBFUSCATE("TabAdd_True_1_Toggle_Show Prediction"),
        OBFUSCATE("TabAdd_28_SeekBar_Line Thickness_1_10_3"),
        OBFUSCATE("TabAdd_True_2_Toggle_Highlight Pockets"),
        OBFUSCATE("TabAdd_True_18_Toggle_Freeze Shot Lines"),
        OBFUSCATE("Tab_Custom"),
        OBFUSCATE("TabAdd_35_Toggle_Smart Line Colours"),
        OBFUSCATE("TabAdd_29_ChoiceGrid_My Pucks Are_Select side,Black,White_1"),
        OBFUSCATE("TabAdd_30_ColorGrid_Striker Colour_Select colour,White,Black,Yellow,Red,Cyan,Green,Blue,Orange,Pink,Purple_1_#FFFFFF,#9A9A9A,#FFD400,#FF2222,#00E5FF,#22DD55,#2F6BFF,#FF8A00,#FF5FB5,#A24BFF"),
        OBFUSCATE("TabAdd_31_ColorGrid_My Pucks Colour_Select colour,White,Black,Yellow,Red,Cyan,Green,Blue,Orange,Pink,Purple_2_#FFFFFF,#9A9A9A,#FFD400,#FF2222,#00E5FF,#22DD55,#2F6BFF,#FF8A00,#FF5FB5,#A24BFF"),
        OBFUSCATE("TabAdd_32_ColorGrid_Opponent Pucks Colour_Select colour,White,Black,Yellow,Red,Cyan,Green,Blue,Orange,Pink,Purple_3_#FFFFFF,#9A9A9A,#FFD400,#FF2222,#00E5FF,#22DD55,#2F6BFF,#FF8A00,#FF5FB5,#A24BFF"),
        OBFUSCATE("TabAdd_33_ColorGrid_Queen Colour_Select colour,White,Black,Yellow,Red,Cyan,Green,Blue,Orange,Pink,Purple_4_#FFFFFF,#9A9A9A,#FFD400,#FF2222,#00E5FF,#22DD55,#2F6BFF,#FF8A00,#FF5FB5,#A24BFF"),
        OBFUSCATE("Tab_Play"),
        OBFUSCATE("TabAdd_True_5_Toggle_Auto Aim Target"),
        OBFUSCATE("TabAdd_13_NativeSpinner_Autoplay_Off,V1 | Fast,V2 | Natural,V3 | 360 Scan"),
        OBFUSCATE("TabAdd_16_NativeSpinner_Clean Table_Off,Own Pucks,Aggressive"),
        OBFUSCATE("TabAdd_14_SeekBar_Scanner Depth_1_5_4"),
        OBFUSCATE("TabAdd_15_SeekBar_Shot Force_5_100_60"),
        OBFUSCATE("TabAdd_17_Toggle_Cushion Shots Only"),
        OBFUSCATE("Tab_Queue"),
        OBFUSCATE("TabAdd_27_ChoiceGrid_Queue Style_Select style,Fast,Human_1"),
        OBFUSCATE("TabAdd_20_Spinner_Game Mode_Select mode,Disc Pool,Free Style,Carrom Pool"),
        OBFUSCATE("TabAdd_22_ChoiceGrid_Table Price_Select price,200,500,2.6K,4K,5.5K,11K,27K,55K,140K,170K,280K,580K,Highest affordable"),
        OBFUSCATE("TabAdd_22_Status_Status"),
        OBFUSCATE("TabAdd_RichTextView_Matches use coins. Highest affordable may use most of your balance."),
        OBFUSCATE("Tab_Extras"),
        OBFUSCATE("TabAdd_24_ColorGrid_Target Colour_Select colour,Yellow,Red,Cyan_0_#F2D64B,#F26B74,#58D5DA"),
        OBFUSCATE("TabAdd_25_Button_Play Shot"),
        OBFUSCATE("TabAdd_26_Button_Cancel"),
        OBFUSCATE("TabAdd_24_Status_Status"),
        OBFUSCATE("TabAdd_RichTextView_One shot may use one ticket."),
        OBFUSCATE("TabAdd_True_11_Toggle_No Ads"),
        OBFUSCATE("Tab_Effects"),
        OBFUSCATE("TabAdd_44_EffectPick_Trail Style_0_Verdant,Burst,Wanderlust"),
        OBFUSCATE("TabAdd_39_SeekBar_Trail Length_1_10_5"),
        OBFUSCATE("TabAdd_38_TrailColor_Custom Trail Colour"),
        OBFUSCATE("TabAdd_45_EffectPick_Pocket Effect_3_Jade Echo,Mystic,Spectral"),
        OBFUSCATE("TabAdd_41_SeekBar_Pocket Effect Size_1_10_5"),
        OBFUSCATE("TabAdd_40_TrailColor_Custom Spark Colour"),
    };

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")), env->NewStringUTF(""));
    for (int i = 0; i < Total_Feature; i++) env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));
    return (ret);
}

// ============================================================
//  FEATURE CHANGES HANDLER
// ============================================================
void Changes(JNIEnv *env, jclass clazz, jobject context, jint featNum, jstring featName, jint value, jboolean boolean, jstring str) {
    auto permit=RequireAuthorizedFeature(AuthFeature::Settings);
    if (!permit) return;
    AuthFeature needed=AuthFeature::Settings;
    switch(featNum) {
        case 1: case 2: case 18: needed=AuthFeature::Overlay;break;
        case 28: case 29: case 30: case 31: case 32: case 33: case 35:
        case 38: case 39: case 40: case 41: case 44: case 45: needed=AuthFeature::Overlay;break;
        case 5: case 14: case 15: case 17: needed=AuthFeature::Aim;break;
        case 13: case 16: needed=AuthFeature::Autoplay;break;
        case 11: needed=AuthFeature::NoAds;break;
        case 19: case 20: case 22: case 27: needed=AuthFeature::Queue;break;
        case 24: case 25: case 26: needed=AuthFeature::GoldenShot;break;
        default: return; // Retired/unknown callbacks have no mutation authority.
    }
    auto featurePermit=RequireAuthorizedFeature(needed,permit.generation());
    if(!featurePermit) return;
    switch (featNum) {
        case 1: bPredictionLine = boolean; break;
        case 2: bHighlightPockets = boolean; break;
        case 3: case 4: break; // Retired laser/multiplier controls.
        case 5: bAutoAim = boolean; break;
        case 6: break; // Retired V1 toggle; only the mode spinner may enable autoplay.
        case 7: case 8: case 9: break; // Removed menu-only bypass, manual colour, and multi-line controls.
        case 10: break; // Retired V2 toggle.
        case 11: bNoAds = boolean; break;
        case 12: break; // Retired border ESP.
        case 13: {
            const auto mode=autoplay::modeFromSelection(value);
            if(mode==autoplay::Mode::Natural) g_CleanTable.store(0);
            g_AutoplayMode.store(mode);break;
        }
        case 14: g_ScanDepth.store(std::clamp((int)value,1,5)); break;
        case 15: g_PreferredForce.store(std::clamp((int)value,5,100)); break;
        case 16: g_CleanTable.store(autoplay::effectiveClean(g_AutoplayMode.load(),value)); break;
        case 17: g_CushionOnly.store(boolean); break;
        case 18: g_FreezeLines.store(boolean); break;
        case 19: native_queue::configure(19,boolean); break;
        case 20: case 22: native_queue::configure(featNum,value); break;
        case 21: break; // Removed arbitrary amount input; only predefined prices.
        case 23: break; // Highest affordable is now an exclusive price button.
        case 24: native_golden::selectedRing.store(value>=1 && value<=3?value:0);
                 native_golden::command(2); break;
        case 25: native_golden::command(1); break;
        case 26: native_golden::command(2); break;
        case 27: native_queue::configure(27,value); break;
        case 28: case 29: case 30: case 31: case 32: case 33: case 35:
        case 38: case 39: case 40: case 41: case 44: case 45:
            mazfx::ModSetFeature(featNum,value,boolean); break;
        default: break;
    }
}

static jstring getFeatureStatus(JNIEnv* env,jobject,jint feature) {
    const char* text=feature==24?native_golden::status.load():
                     feature==22?native_queue::status.load():"";
    return env->NewStringUTF(text);
}
static jint getFeatureValue(JNIEnv*,jobject,jint feature) {
    if(mazfx::ModOwnsFeature(feature)) return mazfx::ModGetFeature(feature);
    if(feature==13) return static_cast<int>(g_AutoplayMode.load());
    // A negative native selection means this generic UI control is unavailable.
    if(feature==16) return g_AutoplayMode.load()==autoplay::Mode::Natural?-1:g_CleanTable.load();
    return feature==19?int(native_queue::configBits.load()&1):0;
}

// ============================================================
//  LIBRARY CONSTRUCTOR
// ============================================================
__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, NULL, hack_thread, NULL);
}

// ============================================================
//  JNI EXPORTS & REGISTRATION
// ============================================================
static jobject JniGetMazLoader(JNIEnv* env, jobject) {
    return MazKeyLoaderRef(env);
}

extern "C" {
    JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
        JNIEnv *globalEnv;
        if (vm->GetEnv((void **) &globalEnv, JNI_VERSION_1_6) != JNI_OK) return JNI_ERR;
        runtime_profile::init(vm);

        jclass c = globalEnv->FindClass(OBFUSCATE("com/hackerworld/mods/Menu"));
        if (c != NULL) {
            static const JNINativeMethod menuMethods[] = {
                {OBFUSCATE("setTitleText"),     OBFUSCATE("(Landroid/widget/TextView;)V"), reinterpret_cast<void *>(setTitleText)},
                {OBFUSCATE("setHeadingText"),   OBFUSCATE("(Landroid/widget/TextView;)V"), reinterpret_cast<void *>(setHeadingText)},
                {OBFUSCATE("Icon"),             OBFUSCATE("()Ljava/lang/String;"),         reinterpret_cast<void *>(Icon)},
                {OBFUSCATE("IconWebViewData"),  OBFUSCATE("()Ljava/lang/String;"),         reinterpret_cast<void *>(IconWebViewData)},
                {OBFUSCATE("getFeatureList"),   OBFUSCATE("()[Ljava/lang/String;"),        reinterpret_cast<void *>(getFeatureList)},
                {OBFUSCATE("getFeatureStatus"), OBFUSCATE("(I)Ljava/lang/String;"),         reinterpret_cast<void *>(getFeatureStatus)},
                {OBFUSCATE("getFeatureValue"), OBFUSCATE("(I)I"),                         reinterpret_cast<void *>(getFeatureValue)},
                {OBFUSCATE("settingsList"),     OBFUSCATE("()[Ljava/lang/String;"),        reinterpret_cast<void *>(settingsList)},
                {OBFUSCATE("isGameLibLoaded"),     OBFUSCATE("()Z"),                        reinterpret_cast<void *>(isGameLibLoaded)},
                {OBFUSCATE("nativeCheckKey"),        OBFUSCATE("(Landroid/content/Context;Ljava/lang/String;)Ljava/lang/String;"), reinterpret_cast<void *>(nativeCheckKey)},
                {OBFUSCATE("nativeRenewKey"),        OBFUSCATE("(Landroid/content/Context;)Ljava/lang/String;"), reinterpret_cast<void *>(nativeRenewKey)},
                {OBFUSCATE("isKeyAuthenticated"),    OBFUSCATE("()Z"),                        reinterpret_cast<void *>(isKeyAuthenticated)},
                {OBFUSCATE("getMazLoader"),          OBFUSCATE("()Ljava/lang/ClassLoader;"),  reinterpret_cast<void *>(JniGetMazLoader)},
                {OBFUSCATE("getExpiryDate"),         OBFUSCATE("()Ljava/lang/String;"),       reinterpret_cast<void *>(getExpiryDate)},
                {OBFUSCATE("getModStatus"),          OBFUSCATE("()Ljava/lang/String;"),       reinterpret_cast<void *>(getModStatus)},
                {OBFUSCATE("getModCredit"),          OBFUSCATE("()Ljava/lang/String;"),       reinterpret_cast<void *>(getModCredit)},
                {OBFUSCATE("getModName"),            OBFUSCATE("()Ljava/lang/String;"),       reinterpret_cast<void *>(getModName)},
                {OBFUSCATE("isLoginEnabled"),        OBFUSCATE("()Z"),                        reinterpret_cast<void *>(isLoginEnabled)},
                {OBFUSCATE("getFxThumb"),            OBFUSCATE("(I)[B"),                      reinterpret_cast<void *>(getFxThumb)},
                {OBFUSCATE("getModSubtitle"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getModSubtitle)},
                {OBFUSCATE("getTelegramHandle"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getTelegramHandle)},
                {OBFUSCATE("getTelegramUrl"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getTelegramUrl)},
                {OBFUSCATE("getBuyKeyUrl"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getBuyKeyUrl)},
                {OBFUSCATE("getFreeKeyUrl"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getFreeKeyUrl)},
                {OBFUSCATE("getLoginTitle"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getLoginTitle)},
                {OBFUSCATE("getLoginBanner"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getLoginBanner)},
                {OBFUSCATE("getStatusBadge"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(getStatusBadge)},
                {OBFUSCATE("nativeIsVpnActive"),     OBFUSCATE("()Z"),                        reinterpret_cast<void *>(nativeIsVpnActive)},
                {OBFUSCATE("nativeSetFreeMode"),     OBFUSCATE("(Z)V"),                       reinterpret_cast<void *>(nativeSetFreeMode)},
                {OBFUSCATE("nativeFetchRemoteConfig"), OBFUSCATE("()Z"),                      reinterpret_cast<void *>(nativeFetchRemoteConfig)},
                {OBFUSCATE("nativeIsMaintenance"),     OBFUSCATE("()Z"),                      reinterpret_cast<void *>(nativeIsMaintenance)},
                {OBFUSCATE("nativeIsLoginRequired"),   OBFUSCATE("()Z"),                      reinterpret_cast<void *>(nativeIsLoginRequired)},
                {OBFUSCATE("nativeShouldShowToast"),   OBFUSCATE("()Z"),                      reinterpret_cast<void *>(nativeShouldShowToast)},
                {OBFUSCATE("nativeGetNotice"),         OBFUSCATE("()Ljava/lang/String;"),     reinterpret_cast<void *>(nativeGetNotice)},
            };
            if(globalEnv->RegisterNatives(c, menuMethods, sizeof(menuMethods) / sizeof(JNINativeMethod))!=JNI_OK) return JNI_ERR;
            globalEnv->DeleteLocalRef(c);
        } else return JNI_ERR;

        jclass pref = globalEnv->FindClass(OBFUSCATE("com/hackerworld/mods/Preferences"));
        if (pref != NULL) {
            static const JNINativeMethod prefMethods[] = {
                {OBFUSCATE("Changes"), OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IZLjava/lang/String;)V"), reinterpret_cast<void *>(Changes)},
            };
            if(globalEnv->RegisterNatives(pref, prefMethods, sizeof(prefMethods) / sizeof(JNINativeMethod))!=JNI_OK) return JNI_ERR;
            globalEnv->DeleteLocalRef(pref);
        } else return JNI_ERR;

        // The MAZ launcher already checked the key: it drops a marker file, then the in-game key screen is skipped.
        if (access("/data/data/top.niunaijun.blackbox/files/maz_ok", F_OK) != 0 &&
            access("/data/user/0/top.niunaijun.blackbox/files/maz_ok", F_OK) != 0)
            MazKeyBoot(globalEnv);   // MAZ key system lives in this same .so

        return JNI_VERSION_1_6;
    }
}
