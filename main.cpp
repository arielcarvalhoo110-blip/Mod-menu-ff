#include <jni.h>
#include <android/log.h>
#include <android/looper.h>
#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <unistd.h>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <vector>

#define LOG_TAG "ModMenuESP"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static constexpr uintptr_t OFF_GET_ATTACKABLE_CENTER_WS = 0x74950E4;
static constexpr uintptr_t OFF_GET_ATTACKABLE_RADIUS    = 0x7495148;
static constexpr uintptr_t OFF_IS_DEAD                  = 0x7495014;
static constexpr uintptr_t OFF_IS_LOCAL_ENTITY          = 0x7495B74;
static constexpr uintptr_t OFF_CAMERA_GET_MAIN          = 0x9ED5708;
static constexpr uintptr_t OFF_WORLD_TO_SCREEN          = 0x9ED538C;
static constexpr uintptr_t OFF_MATCH_GAME_DICT          = 0xC8;

struct Vector3 { float x, y, z; };
struct Box { float x, y, w, h; };

static JavaVM* g_vm = nullptr;
static uintptr_t g_il2cpp_base = 0;
static bool g_loggedBoxes = false;

static jobject g_context = nullptr;
static jobject g_sv = nullptr;
static jobject g_surface = nullptr;
static jobject g_paint = nullptr;
static jclass g_surfaceClass = nullptr;
static jclass g_canvasClass = nullptr;
static jclass g_paintClass = nullptr;
static jclass g_porterDuffClass = nullptr;
static jclass g_paintStyleClass = nullptr;

typedef void* (*il2cpp_domain_get_t)();
typedef void* (*il2cpp_domain_assembly_open_t)(void*, const char*);
typedef void* (*il2cpp_assembly_get_image_t)(void*);
typedef void* (*il2cpp_class_from_name_t)(void*, const char*, const char*);
typedef void* (*il2cpp_class_get_field_from_name_t)(void*, const char*);
typedef void  (*il2cpp_field_static_get_value_t)(void*, void*);
typedef void* (*il2cpp_object_get_class_t)(void*);
typedef bool  (*il2cpp_class_is_assignable_from_t)(void*, void*);

static il2cpp_domain_get_t fn_domain_get = nullptr;
static il2cpp_domain_assembly_open_t fn_assembly_open = nullptr;
static il2cpp_assembly_get_image_t fn_assembly_get_image = nullptr;
static il2cpp_class_from_name_t fn_class_from_name = nullptr;
static il2cpp_class_get_field_from_name_t fn_class_get_field = nullptr;
static il2cpp_field_static_get_value_t fn_field_static_get = nullptr;
static il2cpp_object_get_class_t fn_object_get_class = nullptr;
static il2cpp_class_is_assignable_from_t fn_is_assignable = nullptr;

static void* g_fieldMatchGame = nullptr;
static void* g_attackableClass = nullptr;

static uintptr_t getModuleBase(const char* name) {
    struct Ctx { const char* name; uintptr_t base; } ctx{name, 0};
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* data) -> int {
        auto* c = (Ctx*)data;
        if (info->dlpi_name && strstr(info->dlpi_name, c->name)) {
            c->base = (uintptr_t)info->dlpi_addr;
            return 1;
        }
        return 0;
    }, &ctx);
    return ctx.base;
}

static void resolveIL2CPP() {
    if (g_il2cpp_base == 0) g_il2cpp_base = getModuleBase("libil2cpp.so");
    if (g_il2cpp_base == 0) return;
    if (fn_domain_get) return;

    void* h = dlopen("libil2cpp.so", RTLD_LAZY);
    if (!h) return;

    fn_domain_get         = (il2cpp_domain_get_t)dlsym(h, "il2cpp_domain_get");
    fn_assembly_open      = (il2cpp_domain_assembly_open_t)dlsym(h, "il2cpp_domain_assembly_open");
    fn_assembly_get_image = (il2cpp_assembly_get_image_t)dlsym(h, "il2cpp_assembly_get_image");
    fn_class_from_name    = (il2cpp_class_from_name_t)dlsym(h, "il2cpp_class_from_name");
    fn_class_get_field    = (il2cpp_class_get_field_from_name_t)dlsym(h, "il2cpp_class_get_field_from_name");
    fn_field_static_get   = (il2cpp_field_static_get_value_t)dlsym(h, "il2cpp_field_static_get_value");
    fn_object_get_class   = (il2cpp_object_get_class_t)dlsym(h, "il2cpp_object_get_class");
    fn_is_assignable      = (il2cpp_class_is_assignable_from_t)dlsym(h, "il2cpp_class_is_assignable_from");

    LOGI("IL2CPP base=%p domain_get=%p", (void*)g_il2cpp_base, (void*)fn_domain_get);
}

static bool initOverlay(JNIEnv* env) {
    if (g_surface && g_paint) return true;
    if (env->ExceptionCheck()) env->ExceptionClear();

    if (!g_context) {
        jclass atClass = env->FindClass("android/app/ActivityThread");
        if (atClass) {
            jmethodID curApp = env->GetStaticMethodID(atClass, "currentApplication", "()Landroid/app/Application;");
            if (curApp) {
                jobject app = env->CallStaticObjectMethod(atClass, curApp);
                if (env->ExceptionCheck()) env->ExceptionClear();
                if (app) g_context = env->NewGlobalRef(app);
            }
        }
        if (!g_context) return false;
    }

    jclass svClass = env->FindClass("android/view/SurfaceView");
    jclass lpClass = env->FindClass("android/view/WindowManager$LayoutParams");
    if (!svClass || !lpClass) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }

    #include <jni.h>
#include <android/log.h>
#include <android/looper.h>
#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <unistd.h>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <vector>

#define LOG_TAG "ModMenuESP"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static constexpr uintptr_t OFF_GET_ATTACKABLE_CENTER_WS = 0x74950E4;
static constexpr uintptr_t OFF_GET_ATTACKABLE_RADIUS    = 0x7495148;
static constexpr uintptr_t OFF_IS_DEAD                  = 0x7495014;
static constexpr uintptr_t OFF_IS_LOCAL_ENTITY          = 0x7495B74;
static constexpr uintptr_t OFF_CAMERA_GET_MAIN          = 0x9ED5708;
static constexpr uintptr_t OFF_WORLD_TO_SCREEN          = 0x9ED538C;
static constexpr uintptr_t OFF_MATCH_GAME_DICT          = 0xC8;

struct Vector3 { float x, y, z; };
struct Box { float x, y, w, h; };

static JavaVM* g_vm = nullptr;
static uintptr_t g_il2cpp_base = 0;
static bool g_loggedBoxes = false;

static jobject g_context = nullptr;
static jobject g_sv = nullptr;
static jobject g_surface = nullptr;
static jobject g_paint = nullptr;
static jclass g_surfaceClass = nullptr;
static jclass g_canvasClass = nullptr;
static jclass g_paintClass = nullptr;
static jclass g_porterDuffClass = nullptr;
static jclass g_paintStyleClass = nullptr;

typedef void* (*il2cpp_domain_get_t)();
typedef void* (*il2cpp_domain_assembly_open_t)(void*, const char*);
typedef void* (*il2cpp_assembly_get_image_t)(void*);
typedef void* (*il2cpp_class_from_name_t)(void*, const char*, const char*);
typedef void* (*il2cpp_class_get_field_from_name_t)(void*, const char*);
typedef void  (*il2cpp_field_static_get_value_t)(void*, void*);
typedef void* (*il2cpp_object_get_class_t)(void*);
typedef bool  (*il2cpp_class_is_assignable_from_t)(void*, void*);

static il2cpp_domain_get_t fn_domain_get = nullptr;
static il2cpp_domain_assembly_open_t fn_assembly_open = nullptr;
static il2cpp_assembly_get_image_t fn_assembly_get_image = nullptr;
static il2cpp_class_from_name_t fn_class_from_name = nullptr;
static il2cpp_class_get_field_from_name_t fn_class_get_field = nullptr;
static il2cpp_field_static_get_value_t fn_field_static_get = nullptr;
static il2cpp_object_get_class_t fn_object_get_class = nullptr;
static il2cpp_class_is_assignable_from_t fn_is_assignable = nullptr;

static void* g_fieldMatchGame = nullptr;
static void* g_attackableClass = nullptr;

static uintptr_t getModuleBase(const char* name) {
    struct Ctx { const char* name; uintptr_t base; } ctx{name, 0};
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* data) -> int {
        auto* c = (Ctx*)data;
        if (info->dlpi_name && strstr(info->dlpi_name, c->name)) {
            c->base = (uintptr_t)info->dlpi_addr;
            return 1;
        }
        return 0;
    }, &ctx);
    return ctx.base;
}

static void resolveIL2CPP() {
    if (g_il2cpp_base == 0) g_il2cpp_base = getModuleBase("libil2cpp.so");
    if (g_il2cpp_base == 0) return;
    if (fn_domain_get) return;

    void* h = dlopen("libil2cpp.so", RTLD_LAZY);
    if (!h) return;

    fn_domain_get         = (il2cpp_domain_get_t)dlsym(h, "il2cpp_domain_get");
    fn_assembly_open      = (il2cpp_domain_assembly_open_t)dlsym(h, "il2cpp_domain_assembly_open");
    fn_assembly_get_image = (il2cpp_assembly_get_image_t)dlsym(h, "il2cpp_assembly_get_image");
    fn_class_from_name    = (il2cpp_class_from_name_t)dlsym(h, "il2cpp_class_from_name");
    fn_class_get_field    = (il2cpp_class_get_field_from_name_t)dlsym(h, "il2cpp_class_get_field_from_name");
    fn_field_static_get   = (il2cpp_field_static_get_value_t)dlsym(h, "il2cpp_field_static_get_value");
    fn_object_get_class   = (il2cpp_object_get_class_t)dlsym(h, "il2cpp_object_get_class");
    fn_is_assignable      = (il2cpp_class_is_assignable_from_t)dlsym(h, "il2cpp_class_is_assignable_from");

    LOGI("IL2CPP base=%p domain_get=%p", (void*)g_il2cpp_base, (void*)fn_domain_get);
}

static bool initOverlay(JNIEnv* env) {
    if (g_surface && g_paint) return true;
    if (env->ExceptionCheck()) env->ExceptionClear();

    if (!g_context) {
        jclass atClass = env->FindClass("android/app/ActivityThread");
        if (atClass) {
            jmethodID curApp = env->GetStaticMethodID(atClass, "currentApplication", "()Landroid/app/Application;");
            if (curApp) {
                jobject app = env->CallStaticObjectMethod(atClass, curApp);
                if (env->ExceptionCheck()) env->ExceptionClear();
                if (app) g_context = env->NewGlobalRef(app);
            }
        }
        if (!g_context) return false;
    }

    jclass svClass = env->FindClass("android/view/SurfaceView");
    jclass lpClass = env->FindClass("android/view/WindowManager$LayoutParams");
    if (!svClass || !lpClass) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }

    jmethodID svCtor = env->GetMethodID(svClass, "<init>", "(Landroid/content/Context;)V");
    jobject sv = env->NewObject(svClass, svCtor, g_context);

    jmethodID lpCtor = env->GetMethodID(lpClass, "<init>", "(IIIII)V");
    int flags = 8 | 16 | 256 | 512;
    jobject lp = env->NewObject(lpClass, lpCtor, -1, -1, 2038, flags, -3);

    jfieldID gravityF = env->GetFieldID(lpClass, "gravity", "I");
    env->SetIntField(lp, gravityF, 51);

    jmethodID getService = env->GetMethodID(env->GetObjectClass(g_context), "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    jstring wmStr = env->NewStringUTF("window");
    jobject wm = env->CallObjectMethod(g_context, getService, wmStr);
    if (!wm) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }

    jclass wmClass = env->GetObjectClass(wm);
    jmethodID addView = env->GetMethodID(wmClass, "addView", "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V");
    env->CallVoidMethod(wm, addView, sv, lp);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }

    jmethodID getHolder = env->GetMethodID(svClass, "getHolder", "()Landroid/view/SurfaceHolder;");
    jobject holder = env->CallObjectMethod(sv, getHolder);
    jclass holderClass = env->FindClass("android/view/SurfaceHolder");
    jmethodID getSurface = env->GetMethodID(holderClass, "getSurface", "()Landroid/view/Surface;");
    jobject surface = env->CallObjectMethod(holder, getSurface);

    g_sv = env->NewGlobalRef(sv);
    g_surface = env->NewGlobalRef(surface);
    g_surfaceClass = (jclass)env->NewGlobalRef(env->FindClass("android/view/Surface"));
    g_canvasClass  = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/Canvas"));
    g_paintClass   = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/Paint"));
    g_porterDuffClass = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/PorterDuff$Mode"));
    g_paintStyleClass = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/Paint$Style"));

    jmethodID paintCtor = env->GetMethodID(g_paintClass, "<init>", "()V");
    jobject paint = env->NewObject(g_paintClass, paintCtor);
    jmethodID setColor = env->GetMethodID(g_paintClass, "setColor", "(I)V");
    env->CallVoidMethod(paint, setColor, (jint)0xFF00FF66);
    jfieldID strokeF = env->GetStaticFieldID(g_paintStyleClass, "STROKE", "Landroid/graphics/Paint$Style;");
    jobject stroke = env->GetStaticObjectField(g_paintStyleClass, strokeF);
    jmethodID setStyle = env->GetMethodID(g_paintClass, "setStyle", "(Landroid/graphics/Paint$Style;)V");
    env->CallVoidMethod(paint, setStyle, stroke);
    jmethodID setStrokeW = env->GetMethodID(g_paintClass, "setStrokeWidth", "(F)V");
    env->CallVoidMethod(paint, setStrokeW, 4.0f);
    g_paint = env->NewGlobalRef(paint);

    return g_surface != nullptr && g_paint != nullptr;
}

static void updateESP(int sw, int sh, std::vector<Box>& out) {
    resolveIL2CPP();
    if (!g_il2cpp_base || !fn_domain_get) return;

    auto getMainCam = (void*(*)())(g_il2cpp_base + OFF_CAMERA_GET_MAIN);
    void* cam = getMainCam();
    if (!cam) return;

    if (!g_fieldMatchGame || !g_attackableClass) {
        void* domain = fn_domain_get();
        if (!domain) return;
        void* asmCSharp = fn_assembly_open(domain, "Assembly-CSharp.dll");
        if (!asmCSharp) return;
        void* image = fn_assembly_get_image(asmCSharp);
        if (!image) return;

        void* facade = fn_class_from_name(image, "COW", "GameFacade");
        if (!facade) facade = fn_class_from_name(image, "", "GameFacade");
        if (facade && fn_class_get_field) {
            g_fieldMatchGame = fn_class_get_field(facade, "CurrentMatchGame");
        }
        g_attackableClass = fn_class_from_name(image, "COW.GamePlay", "AttackableEntity");
    }
    if (!g_fieldMatchGame) return;

    void* matchGame = nullptr;
    fn_field_static_get(g_fieldMatchGame, &matchGame);
    if (!matchGame) return;

    void* dict = *(void**)((uintptr_t)matchGame + OFF_MATCH_GAME_DICT);
    if (!dict) return;

    void* entries = *(void**)((uintptr_t)dict + 0x18);
    int32_t count = *(int32_t*)((uintptr_t)dict + 0x20);
    if (!entries || count <= 0 || count > 500) return;

    auto isLocal   = (bool(*)(void*))(g_il2cpp_base + OFF_IS_LOCAL_ENTITY);
    auto isDead    = (bool(*)(void*))(g_il2cpp_base + OFF_IS_DEAD);
    auto getCenter = (Vector3(*)(void*))(g_il2cpp_base + OFF_GET_ATTACKABLE_CENTER_WS);
    auto getRadius = (float(*)(void*))(g_il2cpp_base + OFF_GET_ATTACKABLE_RADIUS);
    auto w2s       = (Vector3(*)(void*, Vector3))(g_il2cpp_base + OFF_WORLD_TO_SCREEN);

    for (int32_t i = 0; i < count; i++) {
        uintptr_t entryAddr = (uintptr_t)entries + 0x20 + (uintptr_t)i * 0x18;
        int32_t hashCode = *(int32_t*)entryAddr;
        if (hashCode < 0) continue;

        void* entity = *(void**)(entryAddr + 0x10);
        if (!entity) continue;

        void* klass = fn_object_get_class ? fn_object_get_class(entity) : nullptr;
        if (!klass || !fn_is_assignable || !g_attackableClass) continue;
        if (!fn_is_assignable(g_attackableClass, klass)) continue;

        if (isLocal(entity)) continue;
        if (isDead(entity)) continue;

        Vector3 pos = getCenter(entity);
        Vector3 sp = w2s(cam, pos);
        if (sp.z <= 0.1f) continue;

        float rad = getRadius(entity);
        if (rad < 0.1f || rad > 3.0f) rad = 0.8f;

        Vector3 spTop = w2s(cam, {pos.x, pos.y + rad, pos.z});
        Vector3 spBot = w2s(cam, {pos.x, pos.y - rad, pos.z});

        float y1 = (float)sh - spTop.y;
        float y2 = (float)sh - spBot.y;
        float top = fminf(y1, y2);
        float bottom = fmaxf(y1, y2);
        float h = bottom - top;
        if (h < 8.0f || h > sh * 0.8f) continue;

        float w = h * 0.45f;
        out.push_back({sp.x - w * 0.5f, top, w, h});
    }

    if (!out.empty() && !g_loggedBoxes) {
        LOGI("ESP ativo: %zu caixas", out.size());
        g_loggedBoxes = true;
    }
}

static void drawFrame(JNIEnv* env) {
    if (!g_surface || !g_paint) return;
    if (env->PushLocalFrame(64) != 0) return;

    jmethodID isValid = env->GetMethodID(g_surfaceClass, "isValid", "()Z");
    if (!env->CallBooleanMethod(g_surface, isValid)) {
        env->PopLocalFrame(nullptr);
        return;
    }

    jmethodID lockCanvas = env->GetMethodID(g_surfaceClass, "lockCanvas", "(Landroid/graphics/Rect;)Landroid/graphics/Canvas;");
    jobject canvas = env->CallObjectMethod(g_surface, lockCanvas, nullptr);
    if (!canvas) {
        env->PopLocalFrame(nullptr);
        return;
    }

    jmethodID getW = env->GetMethodID(g_canvasClass, "getWidth", "()I");
    jmethodID getH = env->GetMethodID(g_canvasClass, "getHeight", "()I");
    int w = env->CallIntMethod(canvas, getW);
    int h = env->CallIntMethod(canvas, getH);

    jfieldID clearF = env->GetStaticFieldID(g_porterDuffClass, "CLEAR", "Landroid/graphics/PorterDuff$Mode;");
    jobject clearMode = env->GetStaticObjectField(g_porterDuffClass, clearF);
    jmethodID drawColorMode = env->GetMethodID(g_canvasClass, "drawColor", "(ILandroid/graphics/PorterDuff$Mode;)V");
    env->CallVoidMethod(canvas, drawColorMode, 0, clearMode);

    std::vector<Box> boxes;
    updateESP(w, h, boxes);

    jmethodID drawRect = env->GetMethodID(g_canvasClass, "drawRect", "(FFFFLandroid/graphics/Paint;)V");
    for (const auto& b : boxes) {
        env->CallVoidMethod(canvas, drawRect, b.x, b.y, b.x + b.w, b.y + b.h, g_paint);
    }

    jmethodID unlock = env->GetMethodID(g_surfaceClass, "unlockCanvasAndPost", "(Landroid/graphics/Canvas;)V");
    env->CallVoidMethod(g_surface, unlock, canvas);

    env->PopLocalFrame(nullptr);
}

static void* workerThread(void*) {
    JavaVMAttachArgs args = { JNI_VERSION_1_6, "ModMenuWorker", nullptr };
    JNIEnv* env = nullptr;
    if (g_vm->AttachCurrentThread(&env, &args) != JNI_OK) return nullptr;

    int tries = 0;
    ALooper_prepare(0);
    
    while (tries < 600) {
        if (initOverlay(env)) break;
        usleep(33 * 1000);
        tries++;
    }

    while (true) {
     ALooper_pollAll(0, nullptr, nullptr, nullptr);   
        drawFrame(env);
        usleep(33 * 1000);
    }
    return nullptr;
}

jint JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("libmodmenu.so carregada (ESP v2)");
    g_vm = vm;
    pthread_t t;
    pthread_create(&t, nullptr, workerThread, nullptr);
    pthread_detach(t);
    return JNI_VERSION_1_6;
}

    g_sv = env->NewGlobalRef(sv);
    jobject surface = env->CallObjectMethod(holder, getSurface);
g_surface = env->NewGlobalRef(surface);
    g_surfaceClass = (jclass)env->NewGlobalRef(env->FindClass("android/view/Surface"));
    g_canvasClass  = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/Canvas"));
    g_paintClass   = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/Paint"));
    g_porterDuffClass = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/PorterDuff$Mode"));
    g_paintStyleClass = (jclass)env->NewGlobalRef(env->FindClass("android/graphics/Paint$Style"));

    jmethodID paintCtor = env->GetMethodID(g_paintClass, "<init>", "()V");
    jobject paint = env->NewObject(g_paintClass, paintCtor);
    jmethodID setColor = env->GetMethodID(g_paintClass, "setColor", "(I)V");
    env->CallVoidMethod(paint, setColor, (jint)0xFF00FF66);
    jfieldID strokeF = env->GetStaticFieldID(g_paintStyleClass, "STROKE", "Landroid/graphics/Paint$Style;");
    jobject stroke = env->GetStaticObjectField(g_paintStyleClass, strokeF);
    jmethodID setStyle = env->GetMethodID(g_paintClass, "setStyle", "(Landroid/graphics/Paint$Style;)V");
    env->CallVoidMethod(paint, setStyle, stroke);
    jmethodID setStrokeW = env->GetMethodID(g_paintClass, "setStrokeWidth", "(F)V");
    env->CallVoidMethod(paint, setStrokeW, 4.0f);
    g_paint = env->NewGlobalRef(paint);

    return g_surface != nullptr && g_paint != nullptr;
}

static void updateESP(int sw, int sh, std::vector<Box>& out) {
    resolveIL2CPP();
    if (!g_il2cpp_base || !fn_domain_get) return;

    auto getMainCam = (void*(*)())(g_il2cpp_base + OFF_CAMERA_GET_MAIN);
    void* cam = getMainCam();
    if (!cam) return;

    if (!g_fieldMatchGame || !g_attackableClass) {
        void* domain = fn_domain_get();
        if (!domain) return;
        void* asmCSharp = fn_assembly_open(domain, "Assembly-CSharp.dll");
        if (!asmCSharp) return;
        void* image = fn_assembly_get_image(asmCSharp);
        if (!image) return;

        void* facade = fn_class_from_name(image, "COW", "GameFacade");
        if (!facade) facade = fn_class_from_name(image, "", "GameFacade");
        if (facade && fn_class_get_field) {
            g_fieldMatchGame = fn_class_get_field(facade, "CurrentMatchGame");
        }
        g_attackableClass = fn_class_from_name(image, "COW.GamePlay", "AttackableEntity");
    }
    if (!g_fieldMatchGame) return;

    void* matchGame = nullptr;
    fn_field_static_get(g_fieldMatchGame, &matchGame);
    if (!matchGame) return;

    void* dict = *(void**)((uintptr_t)matchGame + OFF_MATCH_GAME_DICT);
    if (!dict) return;

    void* entries = *(void**)((uintptr_t)dict + 0x18);
    int32_t count = *(int32_t*)((uintptr_t)dict + 0x20);
    if (!entries || count <= 0 || count > 500) return;

    auto isLocal   = (bool(*)(void*))(g_il2cpp_base + OFF_IS_LOCAL_ENTITY);
    auto isDead    = (bool(*)(void*))(g_il2cpp_base + OFF_IS_DEAD);
    auto getCenter = (Vector3(*)(void*))(g_il2cpp_base + OFF_GET_ATTACKABLE_CENTER_WS);
    auto getRadius = (float(*)(void*))(g_il2cpp_base + OFF_GET_ATTACKABLE_RADIUS);
    auto w2s       = (Vector3(*)(void*, Vector3))(g_il2cpp_base + OFF_WORLD_TO_SCREEN);

    for (int32_t i = 0; i < count; i++) {
        uintptr_t entryAddr = (uintptr_t)entries + 0x20 + (uintptr_t)i * 0x18;
        int32_t hashCode = *(int32_t*)entryAddr;
        if (hashCode < 0) continue;

        void* entity = *(void**)(entryAddr + 0x10);
        if (!entity) continue;

        void* klass = fn_object_get_class ? fn_object_get_class(entity) : nullptr;
        if (!klass || !fn_is_assignable || !g_attackableClass) continue;
        if (!fn_is_assignable(g_attackableClass, klass)) continue;

        if (isLocal(entity)) continue;
        if (isDead(entity)) continue;

        Vector3 pos = getCenter(entity);
        Vector3 sp = w2s(cam, pos);
        if (sp.z <= 0.1f) continue;

        float rad = getRadius(entity);
        if (rad < 0.1f || rad > 3.0f) rad = 0.8f;

        Vector3 spTop = w2s(cam, {pos.x, pos.y + rad, pos.z});
        Vector3 spBot = w2s(cam, {pos.x, pos.y - rad, pos.z});

        float y1 = (float)sh - spTop.y;
        float y2 = (float)sh - spBot.y;
        float top = fminf(y1, y2);
        float bottom = fmaxf(y1, y2);
        float h = bottom - top;
        if (h < 8.0f || h > sh * 0.8f) continue;

        float w = h * 0.45f;
        out.push_back({sp.x - w * 0.5f, top, w, h});
    }

    if (!out.empty() && !g_loggedBoxes) {
        LOGI("ESP ativo: %zu caixas", out.size());
        g_loggedBoxes = true;
    }
}

static void drawFrame(JNIEnv* env) {
    if (!g_surface || !g_paint) return;
    if (env->PushLocalFrame(64) != 0) return;

    jmethodID isValid = env->GetMethodID(g_surfaceClass, "isValid", "()Z");
    if (!env->CallBooleanMethod(g_surface, isValid)) {
        env->PopLocalFrame(nullptr);
        return;
    }

    jmethodID lockCanvas = env->GetMethodID(g_surfaceClass, "lockCanvas", "(Landroid/graphics/Rect;)Landroid/graphics/Canvas;");
    jobject canvas = env->CallObjectMethod(g_surface, lockCanvas, nullptr);
    if (!canvas) {
        env->PopLocalFrame(nullptr);
        return;
    }

    jmethodID getW = env->GetMethodID(g_canvasClass, "getWidth", "()I");
    jmethodID getH = env->GetMethodID(g_canvasClass, "getHeight", "()I");
    int w = env->CallIntMethod(canvas, getW);
    int h = env->CallIntMethod(canvas, getH);

    jfieldID clearF = env->GetStaticFieldID(g_porterDuffClass, "CLEAR", "Landroid/graphics/PorterDuff$Mode;");
    jobject clearMode = env->GetStaticObjectField(g_porterDuffClass, clearF);
    jmethodID drawColorMode = env->GetMethodID(g_canvasClass, "drawColor", "(ILandroid/graphics/PorterDuff$Mode;)V");
    env->CallVoidMethod(canvas, drawColorMode, 0, clearMode);

    std::vector<Box> boxes;
    updateESP(w, h, boxes);

    jmethodID drawRect = env->GetMethodID(g_canvasClass, "drawRect", "(FFFFLandroid/graphics/Paint;)V");
    for (const auto& b : boxes) {
        env->CallVoidMethod(canvas, drawRect, b.x, b.y, b.x + b.w, b.y + b.h, g_paint);
    }

    jmethodID unlock = env->GetMethodID(g_surfaceClass, "unlockCanvasAndPost", "(Landroid/graphics/Canvas;)V");
    env->CallVoidMethod(g_surface, unlock, canvas);

    env->PopLocalFrame(nullptr);
}

static void* workerThread(void*) {
    JavaVMAttachArgs args = { JNI_VERSION_1_6, "ModMenuWorker", nullptr };
    JNIEnv* env = nullptr;
    if (g_vm->AttachCurrentThread(&env, &args) != JNI_OK) return nullptr;

    int tries = 0;
    ALooper_prepare(0);
    
    while (tries < 600) {
        if (initOverlay(env)) break;
        usleep(33 * 1000);
        tries++;
    }

    while (true) {
     ALooper_pollAll(0, nullptr, nullptr, nullptr);   
        drawFrame(env);
        usleep(33 * 1000);
    }
    return nullptr;
}

jint JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("libmodmenu.so carregada (ESP v2)");
    g_vm = vm;
    pthread_t t;
    pthread_create(&t, nullptr, workerThread, nullptr);
    pthread_detach(t);
    return JNI_VERSION_1_6;
}
