// SO2 ESP - todo en uno: hook, ESP, overlay y boton flotante
#include <jni.h>
#include <dlfcn.h>
#include <unistd.h>
#include <thread>
#include <cstdint>
#include <initializer_list>

// ====== AJUSTA ESTO CON TU DUMP ======
#define CLS_CORE   "GameCore"
#define CLS_CAM    "Camera"
#define F_PLAYERS  {"Players", "m_Players", "AllPlayers"}
#define F_LOCAL    {"LocalPlayer", "m_LocalPlayer"}
#define F_HP       {"Health", "m_Health"}
#define F_TEAM     {"Team", "m_Team", "TeamId"}
#define F_NAME     {"Nickname", "m_Nickname", "Name"}
#define MAX_HP     100.f
// =====================================

static JavaVM* gVm; static JNIEnv* gEnv;
static jobject gApp, gWm, gHolder, gIcon, gPaintBox, gPaintTxt, gClearMode;
static bool gOn = true, gLast = false;
static void* gIl2;

typedef void* (*t_dom)(void); typedef int (*t_att)(void*);
typedef void* (*t_asms)(void*, size_t*); typedef void* (*t_img)(void*);
typedef void* (*t_cfn)(void*, const char*, const char*);
typedef void* (*t_fld)(void*, const char*); typedef size_t (*t_foff)(void*, void*);
typedef void* (*t_mth)(void*, const char*, int);
typedef void* (*t_inv)(void*, void*, void**, void**);
static t_dom il_dom; static t_att il_att; static t_asms il_asms; static t_img il_img;
static t_cfn il_cfn; static t_fld il_fld; static t_foff il_foff; static t_mth il_mth; static t_inv il_inv;

struct V3 { float x, y, z; };
static void* gCamCls, *gCoreCls, *gW2S, *gGetMain, *gGetTr, *gGetPos;
static size_t oPlayers, oLocal, oHp, oTeam, oName;

#define R(n) dlsym(gIl2, n)
#define M(cl, n, s) gEnv->GetMethodID(cl, n, s)
#define S(cl, n, s) gEnv->GetStaticMethodID(cl, n, s)

template <typename T> static inline T rd(void* o, size_t off) { return *(T*)((char*)o + off); }

static void* call(void* m, void* o, void** p = nullptr) {
    if (!m) return nullptr;
    void* ex = nullptr;
    return il_inv(m, o, p, &ex);
}

static size_t foff(void* k, std::initializer_list<const char*> n) {
    for (auto s : n) { void* f = il_fld(k, s); if (f) return il_foff(k, f); }
    return (size_t)-1;
}

static void* findCls(const char* n, void** imgOut = nullptr) {
    size_t c = 0; void** a = (void**)il_asms(il_dom(), &c);
    for (size_t i = 0; i < c; i++) {
        void* im = il_img(a[i]);
        void* k = il_cfn(im, "", n);
        if (k) { if (imgOut) *imgOut = im; return k; }
    }
    return nullptr;
}

// ---------- overlay ----------
static void setupOverlay() {
    jclass ctxw = gEnv->FindClass("android/content/ContextWrapper");
    jobject wm = gEnv->CallObjectMethod(gApp, M(ctxw, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;"), gEnv->NewStringUTF("window"));
    gWm = gEnv->NewGlobalRef(wm);

    jclass sv = gEnv->FindClass("android/view/SurfaceView");
    jobject surf = gEnv->NewObject(sv, M(sv, "<init>", "(Landroid/content/Context;)V"), gApp);
    gEnv->CallVoidMethod(surf, M(sv, "setZOrderOnTop", "(Z)V"), JNI_TRUE);
    jobject h = gEnv->CallObjectMethod(surf, M(sv, "getHolder", "()Landroid/view/SurfaceHolder;"));
    gEnv->CallVoidMethod(h, M(gEnv->FindClass("android/view/SurfaceHolder"), "setFormat", "(I)V"), (jint)-3);
    gHolder = gEnv->NewGlobalRef(h);

    jclass lp = gEnv->FindClass("android/view/WindowManager$LayoutParams");
    jobject p = gEnv->NewObject(lp, M(lp, "<init>", "(IIIII)V"),
        (jint)-1, (jint)-1, (jint)2038, (jint)(8 | 16 | 256 | 512), (jint)-3);
    jclass wmc = gEnv->FindClass("android/view/WindowManager");
    gEnv->CallVoidMethod(gWm, M(wmc, "addView", "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V"), surf, p);

    // boton flotante
    jclass tv = gEnv->FindClass("android/widget/TextView");
    jobject b = gEnv->NewObject(tv, M(tv, "<init>", "(Landroid/content/Context;)V"), gApp);
    gEnv->CallVoidMethod(b, M(tv, "setText", "(Ljava/lang/CharSequence;)V"), gEnv->NewStringUTF("ESP"));
    gEnv->CallVoidMethod(b, M(tv, "setTextSize", "(F)V"), 16.f);
    gEnv->CallVoidMethod(b, M(gEnv->FindClass("android/view/View"), "setBackgroundColor", "(I)V"), (jint)0xCC00AA00);
    jobject bp = gEnv->NewObject(lp, M(lp, "<init>", "(IIIII)V"),
        (jint)130, (jint)130, (jint)2038, (jint)(8 | 256), (jint)-3);
    gEnv->SetIntField(bp, gEnv->GetFieldID(lp, "x", "I"), 40);
    gEnv->SetIntField(bp, gEnv->GetFieldID(lp, "y", "I"), 420);
    gEnv->SetIntField(bp, gEnv->GetFieldID(lp, "gravity", "I"), 51);
    gEnv->CallVoidMethod(gWm, M(wmc, "addView", "(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V"), b, bp);
    gIcon = gEnv->NewGlobalRef(b);

    jclass pc = gEnv->FindClass("android/graphics/Paint");
    jclass st = gEnv->FindClass("android/graphics/Paint$Style");
    gPaintBox = gEnv->NewGlobalRef(gEnv->NewObject(pc, M(pc, "<init>", "()V")));
    gEnv->CallVoidMethod(gPaintBox, M(pc, "setStyle", "(Landroid/graphics/Paint$Style;)V"),
        gEnv->GetStaticObjectField(st, gEnv->GetStaticFieldID(st, "STROKE", "Landroid/graphics/Paint$Style;")));
    gEnv->CallVoidMethod(gPaintBox, M(pc, "setStrokeWidth", "(F)V"), 4.f);
    gPaintTxt = gEnv->NewGlobalRef(gEnv->NewObject(pc, M(pc, "<init>", "()V")));
    gEnv->CallVoidMethod(gPaintTxt, M(pc, "setTextSize", "(F)V"), 30.f);
    gEnv->CallVoidMethod(gPaintTxt, M(pc, "setColor", "(I)V"), (jint)0xFFFFFFFF);
    jclass md = gEnv->FindClass("android/graphics/PorterDuff$Mode");
    gClearMode = gEnv->NewGlobalRef(gEnv->GetStaticObjectField(md,
        gEnv->GetStaticFieldID(md, "CLEAR", "Landroid/graphics/PorterDuff$Mode;")));
}

static void uiThread() {
    gVm->AttachCurrentThread(&gEnv, nullptr);
    jclass lo = gEnv->FindClass("android/os/Looper");
    gEnv->CallStaticVoidMethod(lo, S(lo, "prepare", "()V"));
    setupOverlay();
    gEnv->CallStaticVoidMethod(lo, S(lo, "loop", "()V"));
}

// ---------- ESP ----------
static void drawThread() {
    gVm->AttachCurrentThread(&gEnv, nullptr);
    for (int i = 0; i < 100 && !gIl2; i++) {
        gIl2 = dlopen("libil2cpp.so", RTLD_NOW);
        if (!gIl2) usleep(100000);
    }
    if (!gIl2) return;

    il_dom = (t_dom)R("il2cpp_domain_get");
    il_att = (t_att)R("il2cpp_thread_attach");
    il_asms = (t_asms)R("il2cpp_domain_get_assemblies");
    il_img = (t_img)R("il2cpp_assembly_get_image");
    il_cfn = (t_cfn)R("il2cpp_class_from_name");
    il_fld = (t_fld)R("il2cpp_class_get_field_from_name");
    il_foff = (t_foff)R("il2cpp_field_get_offset");
    il_mth = (t_mth)R("il2cpp_class_get_method_from_name");
    il_inv = (t_inv)R("il2cpp_runtime_invoke");
    il_att(il_dom());

    void* img = nullptr;
    gCoreCls = findCls(CLS_CORE, &img);
    gCamCls = findCls(CLS_CAM, &img);
    if (!gCoreCls || !gCamCls || !img) return;

    oPlayers = foff(gCoreCls, F_PLAYERS);
    oLocal = foff(gCoreCls, F_LOCAL);
    oHp = foff(gCoreCls, F_HP);
    oTeam = foff(gCoreCls, F_TEAM);
    oName = foff(gCoreCls, F_NAME);
    gGetMain = il_mth(gCamCls, "get_main", 0);
    gW2S = il_mth(gCamCls, "WorldToScreenPoint", 1);
    void* compCls = il_cfn(img, "", "Component");
    void* trCls = il_cfn(img, "", "Transform");
    gGetTr = compCls ? il_mth(compCls, "get_transform", 0) : nullptr;
    gGetPos = trCls ? il_mth(trCls, "get_position", 0) : nullptr;

    jclass hc = gEnv->FindClass("android/view/SurfaceHolder");
    jclass cc = gEnv->FindClass("android/graphics/Canvas");
    jclass vc = gEnv->FindClass("android/view/View");
    jclass pc = gEnv->FindClass("android/graphics/Paint");
    jmethodID lock = M(hc, "lockCanvas", "()Landroid/graphics/Canvas;");
    jmethodID unlock = M(hc, "unlockCanvasAndPost", "(Landroid/graphics/Canvas;)V");
    jmethodID valid = M(hc, "isValid", "()Z");
    jmethodID dcol = M(cc, "drawColor", "(ILandroid/graphics/PorterDuff$Mode;)V");
    jmethodID drect = M(cc, "drawRect", "(FFFFLandroid/graphics/Paint;)V");
    jmethodID dtext = M(cc, "drawText", "(Ljava/lang/String;FFLandroid/graphics/Paint;)V");
    jmethodID wdt = M(cc, "getWidth", "()I");
    jmethodID hgt = M(cc, "getHeight", "()I");
    jmethodID press = M(vc, "isPressed", "()Z");
    jmethodID bg = M(vc, "setBackgroundColor", "(I)V");
    jmethodID pcol = M(pc, "setColor", "(I)V");

    while (true) {
        usleep(33000);
        if (!gEnv->CallBooleanMethod(gHolder, valid)) continue;
        jobject c = gEnv->CallObjectMethod(gHolder, lock);
        if (!c) continue;
        int W = gEnv->CallIntMethod(c, wdt);
        int H = gEnv->CallIntMethod(c, hgt);
        gEnv->CallVoidMethod(c, dcol, (jint)0, gClearMode);

        bool pr = gEnv->CallBooleanMethod(gIcon, press);
        if (pr && !gLast) {
            gOn = !gOn;
            gEnv->CallVoidMethod(gIcon, bg, gOn ? (jint)0xCC00AA00 : (jint)0xCC550000);
        }
        gLast = pr;

        if (gOn && oPlayers != (size_t)-1) {
            void* core = call(il_mth(gCoreCls, "get_Instance", 0), nullptr);
            if (!core) core = call(il_mth(gCoreCls, "get_instance", 0), nullptr);
            void* cam = call(gGetMain, nullptr);
            void* list = core ? rd<void*>(core, oPlayers) : nullptr;
            if (list && cam) {
                void* items = rd<void*>(list, 0x10);
                int n = rd<int>(list, 0x18);
                void* me = oLocal != (size_t)-1 ? rd<void*>(core, oLocal) : nullptr;
                int myTeam = (me && oTeam != (size_t)-1) ? rd<int>(me, oTeam) : -99;
                for (int i = 0; i < n && i < 32; i++) {
                    void* pl = ((void**)items)[i];
                    if (!pl || pl == me) continue;
                    if (oTeam != (size_t)-1 && rd<int>(pl, oTeam) == myTeam) continue;
                    if (oHp != (size_t)-1 && rd<float>(pl, oHp) <= 0.f) continue;
                    void* tr = call(gGetTr, pl);
                    if (!tr) continue;
                    void* po = call(gGetPos, tr);
                    if (!po) continue;
                    V3 w = *(V3*)((char*)po + 0x10);
                    V3 hd{w.x, w.y + 1.7f, w.z}, ft{w.x, w.y, w.z};
                    void* a[1];
                    a[0] = &hd; void* rh = call(gW2S, cam, a); if (!rh) continue;
                    a[0] = &ft; void* rf = call(gW2S, cam, a); if (!rf) continue;
                    V3 sh = *(V3*)((char*)rh + 0x10), sf = *(V3*)((char*)rf + 0x10);
                    if (sh.z < 0.f || sf.z < 0.f) continue;
                    float top = H - sh.y, bot = H - sf.y, hh = bot - top, ww = hh * 0.55f;
                    float hp = oHp != (size_t)-1 ? rd<float>(pl, oHp) : MAX_HP;
                    gEnv->CallVoidMethod(gPaintBox, pcol, (jint)0xFF00FF66);
                    gEnv->CallVoidMethod(c, drect, sh.x - ww / 2, top, sh.x + ww / 2, bot, gPaintBox);
                    gEnv->CallVoidMethod(c, drect, sh.x - ww / 2 - 12, bot - hh * (hp / MAX_HP),
                        sh.x - ww / 2 - 6, bot, gPaintBox);
                    if (oName != (size_t)-1) {
                        void* s = rd<void*>(pl, oName);
                        if (s) {
                            int len = *(int*)((char*)s + 0x10);
                            char buf[40] = {};
                            uint16_t* ch = (uint16_t*)((char*)s + 0x14);
                            for (int k = 0; k < len && k < 30; k++) buf[k] = ch[k] < 128 ? (char)ch[k] : '?';
                            gEnv->CallVoidMethod(c, dtext, gEnv->NewStringUTF(buf), sh.x - ww / 2, top - 12, gPaintTxt);
                        }
                    }
                }
            }
        }
        gEnv->CallVoidMethod(gHolder, unlock, c);
        gEnv->DeleteLocalRef(c);
    }
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    gVm = vm;
    vm->GetEnv((void**)&gEnv, JNI_VERSION_1_6);
    jclass at = gEnv->FindClass("android/app/ActivityThread");
    jobject th = gEnv->CallStaticObjectMethod(at, S(at, "currentActivityThread", "()Landroid/app/ActivityThread;"));
    jobject app = gEnv->CallObjectMethod(th, M(at, "getApplication", "()Landroid/app/Application;"));
    gApp = gEnv->NewGlobalRef(app);
    std::thread(uiThread).detach();
    std::thread(drawThread).detach();
    return JNI_VERSION_1_6;
}
