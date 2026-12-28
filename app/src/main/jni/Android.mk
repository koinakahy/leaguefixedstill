LOCAL_PATH := $(call my-dir)
MAIN_LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

# Build the pinned, maintained crypto source; do not link the obsolete bundled
# OpenSSL 1.1.0c archives or Android's private platform crypto libraries.
LOCAL_MODULE := crmcrypto
LOCAL_C_INCLUDES := $(MAIN_LOCAL_PATH) $(MAIN_LOCAL_PATH)/vendor/mbedtls-3.6.7/include
LOCAL_CFLAGS := -O2 -fvisibility=hidden -ffunction-sections -fdata-sections -DMBEDTLS_CONFIG_FILE=\"CrmCryptoConfig.h\"
LOCAL_SRC_FILES := $(addprefix vendor/mbedtls-3.6.7/library/,aes.c asn1parse.c asn1write.c base64.c bignum.c bignum_core.c bignum_mod.c bignum_mod_raw.c block_cipher.c cipher.c cipher_wrap.c constant_time.c gcm.c md.c oid.c pk.c pk_wrap.c pkparse.c platform_util.c rsa.c rsa_alt_helpers.c sha1.c sha256.c)
include $(BUILD_STATIC_LIBRARY)
include $(CLEAR_VARS)

LOCAL_MODULE    := HwMods

LOCAL_CFLAGS := -Wno-error=format-security -fvisibility=hidden -ffunction-sections -fdata-sections -fstack-protector-strong -w
LOCAL_CFLAGS += -fno-rtti -fexceptions -fpermissive
LOCAL_CPPFLAGS := -Wno-error=format-security -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections -fstack-protector-strong -w -s -std=c++17
LOCAL_CPPFLAGS += -Wno-error=c++11-narrowing -fms-extensions -fno-rtti -fexceptions -fpermissive
LOCAL_CPPFLAGS += -DMBEDTLS_CONFIG_FILE=\"CrmCryptoConfig.h\"
LOCAL_LDFLAGS += -Wl,--gc-sections,--strip-all,-z,relro,-z,now,-z,noexecstack -llog
LOCAL_LDFLAGS += -Wl,--version-script,$(MAIN_LOCAL_PATH)/HwMods.exports.map -Wl,--no-undefined-version
LOCAL_ARM_MODE := arm

LOCAL_C_INCLUDES += $(MAIN_LOCAL_PATH)
LOCAL_C_INCLUDES += $(MAIN_LOCAL_PATH)/vendor/mbedtls-3.6.7/include
LOCAL_STATIC_LIBRARIES := crmcrypto
LOCAL_LDFLAGS += -Wl,--exclude-libs,ALL

LOCAL_SRC_FILES := Main.cpp CrmNativeAuth.cpp MazKeyLoader.cpp \
	Substrate/hde64.c \
	Substrate/SubstrateDebug.cpp \
	Substrate/SubstrateHook.cpp \
	Substrate/SubstratePosixMemory.cpp \
	Substrate/SymbolFinder.cpp \
	KittyMemory/KittyMemory.cpp \
	KittyMemory/MemoryPatch.cpp \
	KittyMemory/MemoryBackup.cpp \
	KittyMemory/KittyUtils.cpp \
	And64InlineHook/And64InlineHook.cpp \
	ImGui/imgui.cpp \
	ImGui/imgui_draw.cpp \
	ImGui/imgui_widgets.cpp \
	ImGui/imgui_tables.cpp \
	ImGui/backends/imgui_impl_opengl3.cpp \
	ImGui/backends/imgui_impl_android.cpp

LOCAL_LDLIBS := -llog -landroid -lGLESv2 -lGLESv3 -lEGL -ldl

include $(BUILD_SHARED_LIBRARY)
