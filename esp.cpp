// SO2 ESP v2 - logs, permiso, env por hilo, resolucion correcta
#include <jni.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <initializer_list>
#include <android/log.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "SO2ESP", __VA_ARGS__)
#define SYM(n) dlsym(gIl2, n)

#define CLS_CORE   "GameCore"
#define CLS_PLAYER "Player"
#define CLS_CAM    "Camera"
#define F_PLAYERS  {"Players", "m_Players", "AllPlayers"}
#define F_LOCAL    {"LocalPlayer", "m_LocalPlayer"}
#define F_HP       {"Health", "m_Health"}
#define F_TEAM     {"Team", "m_Team", "TeamId"}
#define F_NAME     {"Nickname", "m_Nickname", "Name"}
#define MAX_HP     100.f

static JavaVM* gVm;
static thread_local JNIEnv* env;
static jobject gApp, gWm, gHolder, gIcon, gPaintBox,<｜begin▁of▁sentence｜>// SO2 ESP v2 - logs, permiso, env por hilo, resolucion correcta
#include <jni.h>
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <initializer_list>
#include <android/log.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "SO2ESP", __VA_ARGS__)
#define SYM(n) dlsym(gIl2, n)

#define CLS_CORE   "GameCore"
#define CLS_PLAYER "Player"
#define CLS_CAM    "Camera"
#define F_PLAYERS  {"Players", "m_Players", "AllPlayers"}
#define F_LOCAL    {"LocalPlayer", "m_LocalPlayer"}
#define F_HP       {"Health", "m_Health"}
#define F_TEAM     {"Team", "m_Team", "TeamId"}
#define F_NAME     {"Nickname", "m_Nickname", "Name"}
#define MAX_HP     100.f

static JavaVM* gVm;
static thread_local JNIEnv* env;
static jobject gApp, gWm, gHolder, gIcon, gPaintBox, gPaintTxt, gClearMode;
static bool gOn = true, gLast = false;
static void* gIl2;

typedef void* (*t_dom)(void); typedef int (*t_att)(void*);
typedef void* (*t_asms)(void*, size_t*); typedef void* (*t_img)(void*);
typedef void* (*t_cfn)(void*, const char*, const char*);
typedef const char* (*t_cname)(void*);
typedef void* (*t_fld)(void*, const char*); typedef size_t (*t_foff)(void*, void*);
typedef void* (*t_mth)(void*, const char*, int);
typedef void* (*t_inv)(void*, void*, void**, void**);
static t_dom il_dom; static t_att il_att; static t_asms il_asms; static t_img il_img;
static t_cfn il_cfn; static t_cname il_cname; static t_fld il_fld; static t_foff il_foff;
static t_mth il_mth; static t_inv il_inv;

struct V3 { float x, y, z; };
struct Prop { size_t off = (size_t)-1; void* get = nullptr; bool ok() const { return off != (size_t)-1 || get; } };
static void* gCamCls, *gCoreCls, *gPlayerCls, *gW2S, *gGetMain, *gGetTr, *gGetPos;
static Prop pPlayers, pLocal, pHp, pTeam, pName;

template <typename T> static inline T rd(void* o, size_t off) { return *(T*)((char*)o + off); }

static void* call(void* m, void* o, void** p = nullptr) {
    if (!m || !il_inv) return nullptr;
    void* ex = nullptr;
    void* r = il_inv(m, o, p, &ex);
    if (ex) LOG("excepcion en invoke");
    return r;
}

// campo por nombre y, si no existe, propiedad get_X
static Prop resolveProp(void* k, std::initializer_list<const char*> names) {
    Prop p;
    for (auto n : names) { void* f = il_fld(k, n); if (f) { p.off = il_foff(k, f); return p; } }
    for (auto n : names) {
        const char* b = n; if (b[0] == 'm' && b[1] == '_') b += 2;
        char m[64]; snprintf(m, sizeof m, "get_%s", b);
        void* g = il_mth(k, m, 0); if (g) { p.get = g; return p; }
    }
    return p;
}

static float readF(void* o, const Prop& p, float def = 0.f) {
    if (!o || !p.ok()) return def;
    if (p.off != (size_t)-1) return rd<float>(o, p.off);
    void* r = call(p.get, o); return r ? *(float*)((char*)r + 0x10) : def;
}
static int readI(void* o, const Prop& p, int def = -1) {
    if (!o || !p.ok()) return def;
    if (p.off != (size_t)-1) return rd<int>(o, p.off);
    void* r = call(p.get, o); return r ? *(int*)((char*)r + 0x10) : def;
}
static void* readP(void* o, const Prop& p) {
    if (!o || !p.ok()) return nullptr;
    if (p.off != (size_t)-1) return rd<void*>(o, p.off);
    return call(p.get, o);
}

static void* findClsAnywhere(const char* n) {
    size_t c = 0; void** a = (void**)il_asms(il_dom(), &c);
    if (!a) return nullptr;
    for (size_t i = 0; i < c; i++) {
        void* im = il_img(a[i]); if (!im) continue;
        void* k = il_cfn(im, "", n); if (k) return k;
    }
    return nullptr;
}

// ---------- overlay ----------
static bool hasOverlayPerm() {
    jclass ctx = env->FindClass("android/content/Context");
    jint r = env->CallIntMethod(gApp, env->GetMethodID(ctx, "checkSelfPermission", "(Ljava/lang/String;)I"),
        env->NewStringUTF("android.permission.SYSTEM_ALERT_WINDOW"));
    LOG("permiso overlay = %d (0 = concedido)", r);
    return r == 0;
}

static void setupOverlay() {
    if (!hasOverlayPerm()) { LOG("SIN permiso de overlay: concede 'Mostrar sobre otras apps' a Standoff 2"); return; }

    jclass ctxw = env->FindClass("android/content/ContextWrapper");
    jobject wm = env->CallObjectMethod(gApp, env->GetMethodID(ctxw, "getSystemService",
        "(Ljava/lang/String;)Ljava/lang/Object;"), env->NewStringUTF("window"));
    gWm = env->NewGlobalRef(wm);

    jclass sv = env->FindClass("android/view/SurfaceView");
    jobject surf = env->NewObject(sv, env->GetMethodID(sv, "<init>", "(Landroid/content/Context;)V"), gApp);
    env->CallVoidMethod(surf, env->GetMethodID(sv, "setZOrderOnTop", "(Z)V"), JNI_TRUE);
    jobject h = env->CallObjectMethod(surf, env->GetMethodID(sv, "getHolder", "()Landroid/view/SurfaceHolder;"));
    jclass sh = env->FindClass("android/view/SurfaceHolder");
    env->CallVoidMethod(h, env->GetMethodID(sh, "setFormat", "(I)V"), (jint)-3);
    gHolder = env->NewGlobalRef(h);

    jclass lp = env->FindClass("android/view/WindowManager$LayoutParams");
    jmethodID ctor = env->GetMethodID(lp, "<init>", "(IIIII)V");
    jobject p = env->NewObject(lp, ctor, (jint)-1, (jint)-1, (jint)2038, (jint)(8 | 16 | 256 | 512), (jint)-3);
    jclass wmc = env->FindClass("android/view/WindowManager");
    jmethodID add = env->GetMethodID(wmc, "addView", "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V");
    env->CallVoidMethod(gWm, add, surf, p);
    LOG("surface anadida, excepcion=%d", env->ExceptionCheck());

    jclass tv = env->FindClass("android/widget/TextView");
    jobject b = env->NewObject(tv, env->GetMethodID(tv, "<init>", "(Landroid/content/Context;)V"), gApp);
    env->CallVoidMethod(b, env->GetMethodID(tv, "setText", "(Ljava/lang/CharSequence;)V"), env->NewStringUTF("ESP"));
    env->CallVoidMethod(b, env->GetMethodID(tv, "setTextSize", "(F)V"), 16.f);
    jclass vc = env->FindClass("android/view/View");
    env->CallVoidMethod(b, env->GetMethodID(vc, "setBackgroundColor", "(I)V"), (jint)0xCC00AA00);
    jobject bp = env->NewObject(lp, ctor, (jint)130, (jint)130, (jint)2038, (jint)(8 | 256), (jint)-3);
    env->SetIntField(bp, env->GetFieldID(lp, "x", "I"), 40);
    env->SetIntField(bp, env->GetFieldID(lp, "y", "I"), 420);
    env->SetIntField(bp, env->GetFieldID(lp, "gravity", "I"), 51);
    env->CallVoidMethod(gWm, add, b, bp);
    gIcon = env->NewGlobalRef(b);
    LOG("boton anadido, excepcion=%d", env->ExceptionCheck());

    jclass pc = env->FindClass("android/graphics/Paint");
    jmethodID pctor = env->GetMethodID(pc, "<init>", "()V");
    gPaintBox = env->NewGlobalRef(env->NewObject(pc, pctor));
    jclass st = env->FindClass("android/graphics/Paint$Style");
    env->CallVoidMethod(gPaintBox, env->GetMethodID(pc, "setStyle", "(Landroid/graphics/Paint$Style;)V"),
        env->GetStaticObjectField(st, env->GetStaticFieldID(st, "STROKE", "Landroid/graphics/Paint$Style;")));
    env->CallVoidMethod(gPaintBox, env->GetMethodID(pc, "setStrokeWidth", "(F)V"), 4.f);
    gPaintTxt = env->NewGlobalRef(env->NewObject(pc, pctor));
    env->CallVoidMethod(gPaintTxt, env->GetMethodID(pc, "setTextSize", "(F)V"), 30.f);
    env->CallVoidMethod(gPaintTxt, env->GetMethodID(pc, "setColor", "(I)V"), (jint)0xFFFFFFFF);
    jclass md = env->FindClass("android/graphics/PorterDuff$Mode");
    gClearMode = env->NewGlobalRef(env->GetStaticObjectField(md,
        env->GetStaticFieldID(md, "CLEAR", "Landroid/graphics/PorterDuff$Mode;")));
    LOG("overlay listo");
}

static void* uiThread(void*) {
    JavaVMAttachArgs a{JNI_VERSION_1_6, (char*)"so2esp-ui", nullptr};
    gVm->AttachCurrentThread(&env, &a);

    for (int i = 0; i < 100 && !gApp; i++) {
        jclass at = env->FindClass("android/app/ActivityThread");
        if (at) {
            jobject th = env->CallStaticObjectMethod(at, env->GetStaticMethodID(at,
                "currentActivityThread", "()Landroid/app/ActivityThread;"));
            if (th) {
                jobject app = env->CallObjectMethod(th, env->GetMethodID(at, "getApplication", "()Landroid/app/Application;"));
                if (app) gApp = env->NewGlobalRef(app);
            }
        }
        if (!gApp) usleep(100000);
    }
    if (!gApp) { LOG("no consegui Application"); return nullptr; }
    LOG("Application ok");

    jclass lo = env->FindClass("android/os/Looper");
    env->CallStaticVoidMethod(lo, env->GetStaticMethodID(lo, "prepare", "()V"));
    setupOverlay();
    env->CallStaticVoidMethod(lo, env->GetStaticMethodID(lo, "loop", "()V"));
    return nullptr;
}

// ---------- ESP ----------
static bool resolveAll() {
    for (int i = 0; i < 150 && !gIl2; i++) { gIl2 = dlopen("libil2cpp.so", RTLD_NOLOAD | RTLD_NOW); if (!gIl2) usleep(100000); }
    if (!gIl2) { LOG("libil2cpp no encontrada"); return false; }

    il_dom = (t_dom)SYM("il2cpp_domain_get"); il_att = (t_att)SYM("il2cpp_thread_attach");
    il_asms = (t_asms)SYM("il2cpp_domain_get_assemblies"); il_img = (t_img)SYM("il2cpp_assembly_get_image");
    il_cfn = (t_cfn)SYM("il2cpp_class_from_name"); il_cname = (t_cname)SYM("il2cpp_class_get_name");
    il_fld = (t_fld)SYM("il2cpp_class_get_field_from_name"); il_foff = (t_foff)SYM("il2cpp_field_get_offset");
    il_mth = (t_mth)SYM("il2cpp_class_get_method_from_name"); il_inv = (t_inv)SYM("il2cpp_runtime_invoke");
    if (!il_dom || !il_att || !il_asms || !il_img || !il_cfn || !il_fld || !il_foff || !il_mth || !il_inv) {
        LOG("faltan simbolos il2cpp"); return false;
    }
    for (int i = 0; i < 150; i++) { void* d = il_dom(); if (d) { il_att(d); break; } usleep(100000); }

    gCoreCls = findClsAnywhere(CLS_CORE);
    gPlayerCls = findClsAnywhere(CLS_PLAYER);
    gCamCls = findClsAnywhere(CLS_CAM);
    LOG("clases core=%p player=%p cam=%p", gCoreCls, gPlayerCls, gCamCls);
    if (!gCoreCls || !gPlayerCls || !gCamCls) return false;

    void* comp = findClsAnywhere("Component");
    void* tr = findClsAnywhere("Transform");
    gGetTr = comp ? il_mth(comp, "get_transform", 0) : nullptr;
    gGetPos = tr ? il_mth(tr, "get_position", 0) : nullptr;
    gGetMain = il_mth(gCamCls, "get_main", 0);
    gW2S = il_mth(gCamCls, "WorldToScreenPoint", 1);
    LOG("metodos tr=%p pos=%p main=%p w2s=%p", gGetTr, gGetPos, gGetMain, gW2S);
    if (!gGetTr || !gGetPos || !gGetMain || !gW2S) return false;

    pPlayers = resolveProp(gCoreCls, F_PLAYERS);
    pLocal = resolveProp(gCoreCls, F_LOCAL);
    pHp = resolveProp(gPlayerCls, F_HP);
    pTeam = resolveProp(gPlayerCls, F_TEAM);
    pName = resolveProp(gPlayerCls, F_NAME);
    LOG("props players=%zu local=%zu hp=%zu team=%zu name=%zu", pPlayers.off, pLocal.off, pHp.off, pTeam.off, pName.off);
    return pPlayers.ok();
}

static void* drawThread(void*) {
    JavaVMAttachArgs a{JNI_VERSION_1_6, (char*)"so2esp-draw", nullptr};
    gVm->AttachCurrentThread(&env, &a);

    bool ok = false;
    for (int i = 0; i < 30 && !ok; i++) { ok = resolveAll(); if (!ok) sleep(2); }
    if (!ok) { LOG("resolucion fallida: revisa nombres y offsets del dump"); return nullptr; }

    jclass hc = env->FindClass("android/view/SurfaceHolder");
    jclass cc = env->FindClass("android/graphics/Canvas");
    jclass vc = env->FindClass("android/view/View");
    jclass pc = env->FindClass("android/graphics/Paint");
    jmethodID lock = env->GetMethodID(hc, "lockCanvas", "()Landroid/graphics/Canvas;");
    jmethodID unlock = env->GetMethodID(hc, "unlockCanvasAndPost", "(Landroid/graphics/Canvas;)V");
    jmethodID valid = env->GetMethodID(hc, "isValid", "()Z");
    jmethodID dcol = env->GetMethodID(cc, "drawColor", "(ILandroid/graphics/PorterDuff$Mode;)V");
    jmethodID drect = env->GetMethodID(cc, "drawRect", "(FFFFLandroid/graphics/Paint;)V");
    jmethodID dtext = env->GetMethodID(cc, "drawText", "(Ljava/lang/String;FFLandroid/graphics/Paint;)V");
    jmethodID hgt = env->GetMethodID(cc, "getHeight", "()I");
    jmethodID press = env->GetMethodID(vc, "isPressed", "()Z");
    jmethodID bg = env->GetMethodID(vc, "setBackgroundColor", "(I)V");
    jmethodID pcol = env->GetMethodID(pc, "setColor", "(I)V");

    while (true) {
        usleep(16000);
        if (!gHolder || !gIcon) continue;
        if (!env->CallBooleanMethod(gHolder, valid)) continue;
        jobject c = env->CallObjectMethod(gHolder, lock);
        if (!c) continue;
        int H = env->CallIntMethod(c, hgt);
        env->CallVoidMethod(c, dcol, (jint)0, gClearMode);

        bool pr = env->CallBooleanMethod(gIcon, press);
        if (pr && !gLast) {
            gOn = !gOn;
            env->CallVoidMethod(gIcon, bg, gOn ? (jint)0xCC00AA00 : (jint)0xCC550000);
        }
        gLast = pr;

        if (gOn) {
            void* core = call(il_mth(gCoreCls, "get_Instance", 0), nullptr);
            if (!core) core = call(il_mth(gCoreCls, "get_instance", 0), nullptr);
            void* cam = call(gGetMain, nullptr);
            void* list = readP(core, pPlayers);
            if (list && cam) {
                const char* kn = il_cname ? il_cname(*(void**)list) : nullptr;
                void** data; int n;
                if (kn && strstr(kn, "List")) { data = (void**)rd<void*>(list, 0x10); n = rd<int>(list, 0x18); }
                else { data = (void**)((char*)list + 0x20); n = rd<int>(list, 0x18); }
                if (data && n > 0 && n < 200) {
                    void* me = readP(core, pLocal);
                    int myTeam = readI(me, pTeam, -99);
                    for (int i = 0; i < n && i < 32; i++) {
                        void* pl = data[i];
                        if (!pl || pl == me) continue;
                        if (pTeam.ok() && readI(pl, pTeam, -98) == myTeam) continue;
                        if (pHp.ok() && readF(pl, pHp, 0.f) <= 0.f) continue;
                        void* tr = call(gGetTr, pl); if (!tr) continue;
                        void* po = call(gGetPos, tr); if (!po) continue;
                        V3 w = *(V3*)((char*)po + 0x10);
                        V3 hd{w.x, w.y + 1.7f, w.z}, ft{w.x, w.y, w.z};
                        void* arg[1];
                        arg[0] = &hd; void* rh = call(gW2S, cam, arg); if (!rh) continue;
                        arg[0] = &ft; void* rf = call(gW2S, cam, arg); if (!rf) continue;
                        V3 sh = *(V3*)((char*)rh + 0x10), sf = *(V3*)((char*)rf + 0x10);
                        if (sh.z < 0.f || sf.z < 0.f) continue;
                        float top = H - sh.y, bot = H - sf.y, hh = bot - top, ww = hh * 0.55f;
                        if (hh < 4.f || hh > H) continue;
                        float hp = readF(pl, pHp, MAX_HP);
                        env->CallVoidMethod(gPaintBox, pcol, (jint)0xFF00FF66);
                        env->CallVoidMethod(c, drect, sh.x - ww / 2, top, sh.x + ww / 2, bot, gPaintBox);
                        env->CallVoidMethod(c, drect, sh.x - ww / 2 - 12, bot - hh * (hp / MAX_HP),
                            sh.x - ww / 2 - 6, bot, gPaintBox);
                        void* s = readP(pl, pName);
                        if (s) {
                            int len = rd<int>(s, 0x10);
                            if (len > 0 && len < 32) {
                                char buf[40] = {};
                                uint16_t* ch = (uint16_t*)((char*)s + 0x14);
                                for (int k = 0; k < len && k < 30; k++) buf[k] = ch[k] < 128 ? (char)ch[k] : '?';
                                jstring js = env->NewStringUTF(buf);
                                env->CallVoidMethod(c, dtext, js, sh.x - ww / 2, top - 12, gPaintTxt);
                                env->DeleteLocalRef(js);
                            }
                        }
                    }
                }
            }
        }
        env->CallVoidMethod(gHolder, unlock, c);
        env->DeleteLocalRef(c);
    }
    return nullptr;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    gVm = vm;
    LOG("JNI_OnLoad alcanzado");
    pthread_t t;
    pthread_create(&t, nullptr, uiThread, nullptr);
    pthread_create(&t, nullptr, drawThread, nullptr);
    return JNI_VERSION_1_6;
}
