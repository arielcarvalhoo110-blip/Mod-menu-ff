#include <jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <unistd.h>
#include <cmath>
#include <cstring>
#include <vector>
#include <mutex>
#include "And64InlineHook.hpp"

#define LOG_TAG "ModMenuESP"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// ================= OFFSETS (FF 1.135.1) =================
static constexpr uintptr_t OFF_GET_ATTACKABLE_CENTER_WS = 0x74950E4;
static constexpr uintptr_t OFF_GET_ATTACKABLE_RADIUS    = 0x7495148;
static constexpr uintptr_t OFF_IS_DEAD                  = 0x7495014;
static constexpr uintptr_t OFF_IS_LOCAL_ENTITY          = 0x7495B74;
static constexpr uintptr_t OFF_CAMERA_GET_MAIN          = 0x9ED5708;
static constexpr uintptr_t OFF_WORLD_TO_SCREEN          = 0x9ED538C;
static constexpr uintptr_t OFF_MATCH_GAME_REPLICATION_DICT = 0xC8;

struct Vector3 { float x, y, z; };
struct Box { float x, y, w, h; };

static uintptr_t g_il2cpp_base = 0;
static std::vector<Box> g_boxes;
static std::mutex g_box_mutex;

// IL2CPP APIs
typedef void* (*il2cpp_domain_get_t)();
typedef void* (*il2cpp_domain_assembly_open_t)(void*, const char*);
typedef void* (*il2cpp_assembly_get_image_t)(void*);
typedef void* (*il2cpp_class_from_name_t)(void*, const char*, const char*);
typedef void* (*il2cpp_class_get_field_from_name_t)(void*, const char*);
typedef void  (*il2cpp_field_static_get_value_t)(void*, void*);
typedef void* (*il2cpp_object_get_class_t)(void*);
typedef const char* (*il2cpp_class_get_name_t)(void*);

static il2cpp_domain_get_t fn_domain_get = nullptr;
static il2cpp_domain_assembly_open_t fn_assembly_open = nullptr;
static il2cpp_assembly_get_image_t fn_assembly_get_image = nullptr;
static il2cpp_class_from_name_t fn_class_from_name = nullptr;
static il2cpp_class_get_field_from_name_t fn_class_get_field = nullptr;
static il2cpp_field_static_get_value_t fn_field_static_get = nullptr;
static il2cpp_object_get_class_t fn_object_get_class = nullptr;
static il2cpp_class_get_name_t fn_class_get_name = nullptr;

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
    void* h = dlopen("libil2cpp.so", RTLD_LAZY);
    if (!h) return;

    fn_domain_get        = (il2cpp_domain_get_t)dlsym(h, "il2cpp_domain_get");
    fn_assembly_open     = (il2cpp_domain_assembly_open_t)dlsym(h, "il2cpp_domain_assembly_open");
    fn_assembly_get_image= (il2cpp_assembly_get_image_t)dlsym(h, "il2cpp_assembly_get_image");
    fn_class_from_name   = (il2cpp_class_from_name_t)dlsym(h, "il2cpp_class_from_name");
    fn_class_get_field   = (il2cpp_class_get_field_from_name_t)dlsym(h, "il2cpp_class_get_field_from_name");
    fn_field_static_get  = (il2cpp_field_static_get_value_t)dlsym(h, "il2cpp_field_static_get_value");
    fn_object_get_class  = (il2cpp_object_get_class_t)dlsym(h, "il2cpp_object_get_class");
    fn_class_get_name    = (il2cpp_class_get_name_t)dlsym(h, "il2cpp_class_get_name");
}

static void updateESP(int screenW, int screenH) {
    if (g_il2cpp_base == 0) resolveIL2CPP();
    if (g_il2cpp_base == 0 || !fn_domain_get) return;

    auto getMainCam = (void*(*)())(g_il2cpp_base + OFF_CAMERA_GET_MAIN);
    void* cam = getMainCam();
    if (!cam) return;

    void* domain = fn_domain_get();
    void* asmCSharp = fn_assembly_open(domain, "Assembly-CSharp.dll");
    if (!asmCSharp) return;
    void* image = fn_assembly_get_image(asmCSharp);
    if (!image) return;

    void* facadeClass = fn_class_from_name(image, "COW", "GameFacade");
    if (!facadeClass) facadeClass = fn_class_from_name(image, "", "GameFacade");
    if (!facadeClass) return;

    void* fieldMatchGame = fn_class_get_field(facadeClass, "CurrentMatchGame");
    if (!fieldMatchGame) return;

    void* matchGame = nullptr;
    fn_field_static_get(fieldMatchGame, &matchGame);
    if (!matchGame) return;

    void* dict = *(void**)((uintptr_t)matchGame + OFF_MATCH_GAME_REPLICATION_DICT);
    if (!dict) return;

    void* entries = *(void**)((uintptr_t)dict + 0x18);
    int32_t count = *(int32_t*)((uintptr_t)dict + 0x20);
    if (!entries || count <= 0 || count > 1000) return;

    auto isLocal   = (bool(*)(void*))(g_il2cpp_base + OFF_IS_LOCAL_ENTITY);
    auto isDead    = (bool(*)(void*))(g_il2cpp_base + OFF_IS_DEAD);
    auto getCenter = (Vector3(*)(void*))(g_il2cpp_base + OFF_GET_ATTACKABLE_CENTER_WS);
    auto getRadius = (float(*)(void*))(g_il2cpp_base + OFF_GET_ATTACKABLE_RADIUS);
    auto w2s       = (Vector3(*)(void*, Vector3))(g_il2cpp_base + OFF_WORLD_TO_SCREEN);

    std::vector<Box> localBoxes;

    for (int32_t i = 0; i < count; i++) {
        uintptr_t entryAddr = (uintptr_t)entries + 0x20 + (uintptr_t)i * 0x18;
        int32_t hashCode = *(int32_t*)entryAddr;
        if (hashCode < 0) continue;
        void* entity = *(void**)(entryAddr + 0x10);
        if (!entity) continue;

        if (fn_object_get_class && fn_class_get_name) {
            void* klass = fn_object_get_class(entity);
            const char* name = klass ? fn_class_get_name(klass) : nullptr;
            if (!name) continue;
            if (!strstr(name, "Player") && !strstr(name, "AttackableEntity")) continue;
        }

        if (isLocal(entity)) continue;
        if (isDead(entity)) continue;

        Vector3 pos = getCenter(entity);
        float rad = getRadius(entity);
        if (rad <= 0.01f || rad > 5.0f) rad = 0.8f;

        Vector3 sp = w2s(cam, pos);
        if (sp.z <= 0.1f) continue;

        Vector3 topW = {pos.x, pos.y + rad, pos.z};
        Vector3 botW = {pos.x, pos.y - rad, pos.z};
        Vector3 spTop = w2s(cam, topW);
        Vector3 spBot = w2s(cam, botW);

        float h = fabsf(spBot.y - spTop.y);
        if (h < 8.0f || h > screenH * 0.8f) continue;

        float w = h * 0.45f;
        localBoxes.push_back({sp.x - w * 0.5f, sp.y - h * 0.5f, w, h});
    }

    std::lock_guard<std::mutex> lk(g_box_mutex);
    g_boxes.swap(localBoxes);
}

// ================= GLES2 DRAW =================
static GLuint g_program = 0;
static GLint  g_uScreen = -1;
static GLint  g_uColor = -1;

static GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    return s;
}

static void initGL() {
    if (g_program != 0) return;
    const char* vs =
        "attribute vec2 aPos;\n"
        "uniform vec2 uScreen;\n"
        "void main() {\n"
        "  vec2 clip = vec2((aPos.x / uScreen.x) * 2.0 - 1.0, 1.0 - (aPos.y / uScreen.y) * 2.0);\n"
        "  gl_Position = vec4(clip, 0.0, 1.0);\n"
        "}\n";
    const char* fs =
        "precision mediump float;\n"
        "uniform vec4 uColor;\n"
        "void main() {\n"
        "  gl_FragColor = uColor;\n"
        "}\n";
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    g_program = glCreateProgram();
    glAttachShader(g_program, v);
    glAttachShader(g_program, f);
    glBindAttribLocation(g_program, 0, "aPos");
    glLinkProgram(g_program);
    g_uScreen = glGetUniformLocation(g_program, "uScreen");
    g_uColor  = glGetUniformLocation(g_program, "uColor");
    glDeleteShader(v);
    glDeleteShader(f);
}

static void drawBoxesGL(int w, int h) {
    std::vector<Box> boxes;
    {
        std::lock_guard<std::mutex> lk(g_box_mutex);
        boxes = g_boxes;
    }
    if (boxes.empty()) return;

    initGL();
    if (!g_program) return;

    GLint oldViewport[4];
    glGetIntegerv(GL_VIEWPORT, oldViewport);
    glViewport(0, 0, w, h);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(g_program);
    glUniform2f(g_uScreen, (float)w, (float)h);
    glUniform4f(g_uColor, 0.0f, 1.0f, 0.4f, 1.0f);
    glLineWidth(2.0f);

    for (const auto& b : boxes) {
        float x1 = b.x, y1 = b.y;
        float x2 = b.x + b.w, y2 = b.y + b.h;
        float verts[] = { x1, y1, x2, y1, x2, y2, x1, y2 };
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
        glDrawArrays(GL_LINE_LOOP, 0, 4);
    }

    glDisableVertexAttribArray(0);
    glUseProgram(0);
    glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
}

// ================= EGL HOOK =================
typedef EGLBoolean (*eglSwapBuffers_t)(EGLDisplay, EGLSurface);
static eglSwapBuffers_t orig_eglSwapBuffers = nullptr;

static EGLBoolean hooked_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    static int frame = 0;
    frame++;
    if (frame % 2 == 0) {
        EGLint w = 0, h = 0;
        eglQuerySurface(dpy, surface, EGL_WIDTH, &w);
        eglQuerySurface(dpy, surface, EGL_HEIGHT, &h);
        if (w > 100 && h > 100) {
            updateESP(w, h);
            drawBoxesGL(w, h);
        }
    }
    return orig_eglSwapBuffers(dpy, surface);
}

static void* hookThread(void*) {
    for (int i = 0; i < 120; i++) {
        resolveIL2CPP();
        void* eglSym = dlsym(RTLD_DEFAULT, "eglSwapBuffers");
        if (!eglSym) {
            void* eglLib = dlopen("libEGL.so", RTLD_LAZY);
            if (eglLib) eglSym = dlsym(eglLib, "eglSwapBuffers");
        }
        if (eglSym && orig_eglSwapBuffers == nullptr) {
            A64HookFunction(eglSym, (void*)hooked_eglSwapBuffers, (void**)&orig_eglSwapBuffers);
            LOGI("A64HookFunction eglSwapBuffers instalado");
            if (orig_eglSwapBuffers) break;
        }
        usleep(500 * 1000);
    }
    return nullptr;
}

jint JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("libmodmenu.so carregada (ESP - And64InlineHook)");
    pthread_t t;
    pthread_create(&t, nullptr, hookThread, nullptr);
    pthread_detach(t);
    return JNI_VERSION_1_6;
}
