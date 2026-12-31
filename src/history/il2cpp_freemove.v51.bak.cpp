// il2cpp_freemove.cpp (header comment lost during repair)

#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <string>
#include <mmsystem.h>

#define GRAV_COMP 1.333f   /* v50: per-frame gravity impulse the game adds to fallingSpeed (-g*dt ~ -1.333 @60fps) */

// ---------------------------------------------------------------- logging
// v34: asynchronous, lock-light ring buffer + dedicated low-priority flusher thread.
// The 125 Hz flight thread only formats into a local buffer and copies it into a slot;
// file I/O (WriteFile) never runs on the flight thread / game threads.
#define LOG_SLOTS 64
#define LOG_LINE  1024
static HANDLE g_logh = INVALID_HANDLE_VALUE;
static SRWLOCK g_q_lock = SRWLOCK_INIT;
static char  g_q[LOG_SLOTS][LOG_LINE];
static int   g_q_len[LOG_SLOTS];
static int   g_q_head = 0, g_q_tail = 0, g_q_count = 0;
static HANDLE g_q_event = nullptr;
static volatile LONG g_async_log = 0;
static volatile LONG g_dropped = 0;

static void log_write_raw(const char* s, int n) {
    DWORD w; WriteFile(g_logh, s, (DWORD)n, &w, nullptr);
}

static DWORD WINAPI log_flusher(LPVOID) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    char local[8][LOG_LINE]; int lens[8];
    for (;;) {
        WaitForSingleObject(g_q_event, 50);
        for (;;) {
            int n = 0;
            AcquireSRWLockExclusive(&g_q_lock);
            while (g_q_count > 0 && n < 8) {
                memcpy(local[n], g_q[g_q_tail], (size_t)g_q_len[g_q_tail]);
                lens[n] = g_q_len[g_q_tail];
                g_q_tail = (g_q_tail + 1) % LOG_SLOTS;
                g_q_count--; n++;
            }
            ReleaseSRWLockExclusive(&g_q_lock);
            if (n == 0) break;
            for (int i = 0; i < n; ++i) log_write_raw(local[i], lens[i]);
        }
        LONG d = InterlockedExchange(&g_dropped, 0);
        if (d > 0) {
            char b[64];
            int k = snprintf(b, sizeof(b), "[LOGDROP %ld lines]\n", d);
            if (k > 0) log_write_raw(b, k);
        }
    }
    return 0;
}

static void log_start_async() {
    if (g_q_event) return;
    g_q_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!g_q_event) return;
    HANDLE h = CreateThread(nullptr, 0, log_flusher, nullptr, 0, nullptr);
    if (h) { CloseHandle(h); InterlockedExchange(&g_async_log, 1); }
}

static void logf(const char* fmt, ...) {
    if (g_logh == INVALID_HANDLE_VALUE) {
        char path[MAX_PATH];
        GetTempPathA(MAX_PATH, path);
        strcat_s(path, sizeof(path), "endfield_noclip.log");
        HANDLE h = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return;
        if (InterlockedCompareExchangePointer((PVOID volatile*)&g_logh, h, (PVOID)INVALID_HANDLE_VALUE) != (PVOID)INVALID_HANDLE_VALUE) CloseHandle(h);
    }
    char buf[LOG_LINE];
    SYSTEMTIME t; GetLocalTime(&t);
    int n = sprintf_s(buf, sizeof(buf), "[%02d:%02d:%02d.%03d][tid %lu] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, GetCurrentThreadId());
    if (n < 0) n = 0;
    va_list a; va_start(a, fmt);
    int m = vsnprintf(buf + n, sizeof(buf) - (size_t)n - 2, fmt, a);
    va_end(a);
    if (m < 0) m = 0;
    n += m;
    if (n > (int)sizeof(buf) - 2) n = (int)sizeof(buf) - 2;
    buf[n++] = '\n';
    if (InterlockedCompareExchange(&g_async_log, 1, 1) == 1) {
        bool queued = false;
        AcquireSRWLockExclusive(&g_q_lock);
        if (g_q_count < LOG_SLOTS) {
            int idx = g_q_head;
            memcpy(g_q[idx], buf, (size_t)n);
            g_q_len[idx] = n;
            g_q_head = (g_q_head + 1) % LOG_SLOTS;
            g_q_count++;
            queued = true;
        }
        ReleaseSRWLockExclusive(&g_q_lock);
        if (queued) { SetEvent(g_q_event); return; }
        InterlockedIncrement(&g_dropped);   // full: drop for the caller (never block the flight thread)
        return;
    }
    log_write_raw(buf, n);
}

static std::string read_mode() {
    char path[MAX_PATH];
    GetTempPathA(MAX_PATH, path);
    strcat_s(path, sizeof(path), "endfield_noclip.mode");
    char buf[64] = {0};
    FILE* f = nullptr;
    if (fopen_s(&f, path, "r") == 0 && f) { fgets(buf, sizeof(buf), f); fclose(f); }
    std::string s(buf);
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
    /* v42f: always run in "dir" (fly/freemove) mode; the mode file is no longer required */
    (void)s;
    return "dir";
}

// ---------------------------------------------------------------- IL2CPP C API
typedef void*   (*fn_domain_get)();
typedef void*   (*fn_thread_attach)(void* domain);
typedef void*   (*fn_domain_assembly_open)(void* domain, const char* name);
typedef void*   (*fn_assembly_get_image)(void* assembly);
typedef void*   (*fn_class_from_name)(void* image, const char* ns, const char* name);
typedef void*   (*fn_class_get_methods)(void* klass, void** iter);
typedef const char* (*fn_method_get_name)(void* method);
typedef uint32_t(*fn_method_get_param_count)(void* method);
typedef void*   (*fn_method_get_param)(void* method, uint32_t index);
typedef void*   (*fn_method_get_return_type)(void* method);
typedef const char* (*fn_type_get_name)(void* type);
typedef uint32_t(*fn_image_get_class_count)(void* image);
typedef void*   (*fn_image_get_class)(void* image, uint32_t index);
typedef const char* (*fn_class_get_name)(void* klass);
typedef const char* (*fn_class_get_namespace)(void* klass);
typedef void**  (*fn_domain_get_assemblies)(void* domain, size_t* count);
typedef const char* (*fn_image_get_name)(void* image);
typedef void*   (*fn_class_get_fields)(void* klass, void** iter);
typedef const char* (*fn_field_get_name)(void* field);
typedef size_t  (*fn_field_get_offset)(void* field);
typedef void*   (*fn_runtime_invoke)(void* method, void* obj, void** params, void** exc);

static fn_domain_get               p_domain_get;
static fn_thread_attach            p_thread_attach;
static fn_domain_assembly_open     p_domain_assembly_open;
static fn_assembly_get_image       p_assembly_get_image;
static fn_class_from_name          p_class_from_name;
static fn_class_get_methods        p_class_get_methods;
static fn_method_get_name          p_method_get_name;
static fn_method_get_param_count   p_method_get_param_count;
static fn_method_get_param         p_method_get_param;
static fn_method_get_return_type   p_method_get_return_type;
static fn_type_get_name            p_type_get_name;
static fn_image_get_class_count    p_image_get_class_count;
static fn_image_get_class          p_image_get_class;
static fn_class_get_name           p_class_get_name;
static fn_class_get_namespace      p_class_get_namespace;
static fn_domain_get_assemblies    p_domain_get_assemblies;
static fn_image_get_name           p_image_get_name;
static fn_class_get_fields         p_class_get_fields;
static fn_field_get_name           p_field_get_name;
static fn_field_get_offset         p_field_get_offset;
static fn_runtime_invoke           p_runtime_invoke;

static bool resolve_api() {
    HMODULE ga = GetModuleHandleA("GameAssembly.dll");
    if (!ga) return false;
#define R(name) p_##name = (fn_##name)GetProcAddress(ga, "il2cpp_" #name); if (!p_##name) { logf("missing export il2cpp_" #name); return false; }
    R(domain_get) R(thread_attach) R(domain_assembly_open) R(assembly_get_image) R(class_from_name)
    R(class_get_methods) R(method_get_name) R(method_get_param_count) R(method_get_return_type)
    R(type_get_name) R(image_get_class_count) R(image_get_class) R(class_get_name)
    R(class_get_namespace) R(domain_get_assemblies) R(image_get_name)
#undef R
    p_method_get_param = (fn_method_get_param)GetProcAddress(ga, "il2cpp_method_get_param");
    p_class_get_fields = (fn_class_get_fields)GetProcAddress(ga, "il2cpp_class_get_fields");
    p_field_get_name   = (fn_field_get_name)GetProcAddress(ga, "il2cpp_field_get_name");
    p_field_get_offset = (fn_field_get_offset)GetProcAddress(ga, "il2cpp_field_get_offset");
    p_runtime_invoke   = (fn_runtime_invoke)GetProcAddress(ga, "il2cpp_runtime_invoke");
    return true;
}

static void* method_pointer(void* method) { return *(void**)method; }

// ---------------------------------------------------------------- hook state
typedef int (*getter_fn)(void* self);

static void* g_orig_collidable   = nullptr;   // 鍘
// [frag] get_collidableLayers 鐨
// [frag] methodPointer
static void* g_orig_overlap      = nullptr;   // 鍘
// [frag] get_overlapLayers
static void* g_orig_baseoverlap  = nullptr;   // 鍘
// [frag] get_baseOverlapLayers
static void* g_walkable          = nullptr;   // get_walkableLayers 鐨
// [frag] methodPointer

static inline int call_walkable(void* self) {
    if (!g_walkable) return 0;
    return ((getter_fn)g_walkable)(self);
}

// 杩欏嚑涓
// [frag] hook 閮芥槸 (this) -> LayerMask(4瀛楄妭,int)銆倄64: rcx=this锛岃繑鍥炲€
// [frag] eax銆俶s_abi 灏辨槸鏅€
// [frag] C 鍑芥暟銆
extern "C" __attribute__((ms_abi)) int hk_collidableLayers(void* self) {
    static long n = 0;
    int w = call_walkable(self);
    if ((n++ % 200) == 0) {
        int orig = g_orig_collidable ? ((getter_fn)g_orig_collidable)(self) : -1;
        logf("hk_collidableLayers self=%p walkable=0x%X origCollidable=0x%X", self, (unsigned)w, (unsigned)orig);
    }
    return w;
}

extern "C" __attribute__((ms_abi)) int hk_overlapLayers(void* self) {
    static long n = 0;
    int w = call_walkable(self);
    if ((n++ % 200) == 0) logf("hk_overlapLayers self=%p walkable=0x%X", self, (unsigned)w);
    return w;
}

extern "C" __attribute__((ms_abi)) int hk_baseOverlapLayers(void* self) {
    static long n = 0;
    int w = call_walkable(self);
    if ((n++ % 200) == 0) logf("hk_baseOverlapLayers self=%p walkable=0x%X", self, (unsigned)w);
    return w;
}

// 婵€杩涙ā寮忥細SphereCollisionSweep 鎭
// [frag] false
extern "C" __attribute__((ms_abi)) uint64_t hk_sweep(void* self, void* a2, void* a3, void* a4) {
    static long n = 0;
    if ((n++ % 64) == 0) logf("hk_sweep n=%ld self=%p a2=%p a3=%p a4=%p -> false", n, self, a2, a3, a4);
    return 0;
}

static bool write_pointer(void* method, void* value) {
    DWORD old = 0;
    if (!VirtualProtect(method, sizeof(void*), PAGE_EXECUTE_READWRITE, &old)) {
        logf("VirtualProtect(%p) failed err=%lu", method, GetLastError());
        return false;
    }
    *(void**)method = value;
    VirtualProtect(method, sizeof(void*), old, &old);
    return true;
}

// ---------------------------------------------------------------- fly state (F6)
extern "C" void* volatile g_player_self = nullptr;   // asm 璺虫澘鍐欏叆锛氭渶杩戜竴娆
// [frag] CharacterCollisionSweep 鐨
// [frag] this
extern "C" volatile int g_fly_flag = 0;              // asm 璺虫澘璇诲彇锛
// [frag] =椋炶妯″紡锛堟墍鏈夋壂鎺犳斁琛岋級
extern "C" volatile unsigned long long g_dbg_orig = 0;
extern "C" volatile unsigned long long g_dbg_zero = 0;
extern "C" volatile float g_dbg_dy = 0.0f;
// v20 diagnostics (written by sweep_tramp.S)
extern "C" volatile int g_dbg_armed = 0;
extern "C" volatile int g_dbg_ret = 0;
extern "C" volatile int g_dbg_origeax = 0;   /* v38: return value of the original sweep before force-patch */
extern "C" volatile float g_dbg_dist = 0.0f;
extern "C" volatile unsigned long long g_dbg_a5 = 0;
extern "C" volatile void* g_dbg_hitptr = nullptr;
extern "C" volatile void* g_dbg_b7ptr = nullptr;
extern "C" volatile int g_dbg_b7val = 0;
extern "C" volatile unsigned long long g_dbg_saved_ret = 0;
extern "C" volatile unsigned long long g_dbg_self = 0;
extern "C" volatile unsigned long long g_dbg_seq = 0;
extern "C" volatile unsigned long long g_dbg_hitbuf[8] = {0};
extern "C" volatile void* g_mc_self = nullptr;
extern "C" unsigned long long g_hit_tmpl[9] = {0};
extern "C" volatile unsigned long long g_hit_tmpl_ok = 0;
extern "C" volatile unsigned long long g_dbg_stk[10] = {0};
extern "C" volatile unsigned long long g_dbg_bA[8] = {0};
extern "C" volatile unsigned long long g_dbg_bB[8] = {0};
extern "C" volatile unsigned long long g_dbg_bC[8] = {0};
extern "C" volatile unsigned long long g_dbg_slotsave = 0;
static size_t g_logicpos_off = (size_t)-1;
static size_t g_rootpos_off  = (size_t)-1;
static size_t g_fallspeed_off = (size_t)-1;
static size_t g_coyote_off = (size_t)-1;
static size_t g_rootcomp_off = (size_t)-1;   /* v36 diag: m_rootComp (CharacterRootComponent) */
static size_t g_tele_off = (size_t)-1;       /* v39: <teleportedThisFrame>k__BackingField */
static size_t g_softtele_off = (size_t)-1;   /* v39: <softTeleportedThisFrame>k__BackingField */
static void*  g_m_isPlayerControlled = nullptr;
static void*  g_seen[128];
static int    g_nseen = 0;
static signed char    g_seen_isMain[128];       // v34: isMainCharacter is constant per character -> memoized
static unsigned char  g_seen_isMainKnown[128] = {0};

// ---------------- diagnostics: identify which MovementComponent belongs to whom ----------------
static void* find_named(void* klass, const char* name);   // forward decl (defined below)
static void* g_m_get_gameObject = nullptr;
static void* g_m_object_get_name = nullptr;
static void* g_m_get_transform = nullptr;
static void* g_m_camera_main = nullptr;
static void* g_m_transform_get_position = nullptr;
static void* g_m_transform_get_forward = nullptr;
static void* g_m_transform_set_position = nullptr;   /* v49: camera follow fix */

static void init_name_api(void* domain) {
    if (g_m_get_gameObject) return;
    const char* anames[] = { "UnityEngine.CoreModule.dll", "UnityEngine.CoreModule" };
    void* asm_ = nullptr;
    for (auto nm : anames) { asm_ = p_domain_assembly_open(domain, nm); if (asm_) break; }
    void* img = asm_ ? p_assembly_get_image(asm_) : nullptr;
    logf("DIAG unity image=%p asm=%p", img, asm_);
    if (!img) return;
    void* comp = p_class_from_name(img, "UnityEngine", "Component");
    void* obj  = p_class_from_name(img, "UnityEngine", "Object");
    void* cam  = p_class_from_name(img, "UnityEngine", "Camera");
    void* tr   = p_class_from_name(img, "UnityEngine", "Transform");
    g_m_get_gameObject = comp ? find_named(comp, "get_gameObject") : nullptr;
    g_m_object_get_name = obj ? find_named(obj, "get_name") : nullptr;
    g_m_get_transform = comp ? find_named(comp, "get_transform") : nullptr;
    g_m_camera_main = cam ? find_named(cam, "get_main") : nullptr;
    g_m_transform_get_position = tr ? find_named(tr, "get_position") : nullptr;
    g_m_transform_get_forward = tr ? find_named(tr, "get_forward") : nullptr;
    g_m_transform_set_position = tr ? find_named(tr, "set_position") : nullptr;   /* v49 */
    logf("DIAG api: comp=%p obj=%p cam=%p tr=%p getGO=%p getName=%p camMain=%p getTr=%p getPos=%p getFwd=%p setPos=%p",
         comp, obj, cam, tr, g_m_get_gameObject, g_m_object_get_name, g_m_camera_main, g_m_get_transform, g_m_transform_get_position, g_m_transform_get_forward, g_m_transform_set_position);
}

// 閫氳繃 m_rootComp(Transform) -> gameObject -> name 鍙栬鑹
// [frag] GameObject 鍚
static void mc_label(void* mc, wchar_t* out, int outn) {
    out[0] = L'?'; out[1] = 0;
    if (!mc || !g_m_get_gameObject || !g_m_object_get_name || !p_runtime_invoke) return;
    void* root = *(void**)((char*)mc + 0x2a8);
    if (!root || root < (void*)0x10000) return;
    void* exc = nullptr;
    void* go = p_runtime_invoke(g_m_get_gameObject, root, nullptr, &exc);
    if (!go || exc) return;
    exc = nullptr;
    void* s = p_runtime_invoke(g_m_object_get_name, go, nullptr, &exc);
    if (!s || exc) return;
    int len = *(int*)((char*)s + 0x10);
    if (len < 0) len = 0;
    if (len > outn - 1) len = outn - 1;
    memcpy(out, (char*)s + 0x14, (size_t)len * 2);
    out[len] = 0;
}

// 鍙
// [frag] Camera.main.transform.position 浣滀负鈥滄憚鍍忔満璺熼殢鐩爣鈥濈殑鍙傜収
static bool get_cam_pos(float* o) {
    if (!g_m_camera_main || !g_m_get_transform || !g_m_transform_get_position || !p_runtime_invoke) return false;
    void* exc = nullptr;
    void* cam = p_runtime_invoke(g_m_camera_main, nullptr, nullptr, &exc);
    if (!cam || exc) return false;
    exc = nullptr;
    void* tr = p_runtime_invoke(g_m_get_transform, cam, nullptr, &exc);
    if (!tr || exc) return false;
    exc = nullptr;
    void* v = p_runtime_invoke(g_m_transform_get_position, tr, nullptr, &exc);
    if (!v || exc) return false;
    float* f = (float*)((char*)v + 16);   // boxed Vector3: 16-byte object header then xyz
    o[0] = f[0]; o[1] = f[1]; o[2] = f[2];
    return true;
}

static bool get_cam_fwd(float* o) {
    if (!g_m_camera_main || !g_m_get_transform || !g_m_transform_get_forward || !p_runtime_invoke) return false;
    void* exc = nullptr;
    void* cam = p_runtime_invoke(g_m_camera_main, nullptr, nullptr, &exc);
    if (!cam || exc) return false;
    exc = nullptr;
    void* tr = p_runtime_invoke(g_m_get_transform, cam, nullptr, &exc);
    if (!tr || exc) return false;
    exc = nullptr;
    void* v = p_runtime_invoke(g_m_transform_get_forward, tr, nullptr, &exc);
    if (!v || exc) return false;
    float* f = (float*)((char*)v + 16);
    o[0] = f[0]; o[1] = f[1]; o[2] = f[2];
    return true;
}

/* v49: the game stops moving the camera vertically once it considers us airborne/jumping,
   so when it does not follow, pin the main camera's Y to flyY + offset ourselves. */
static bool set_cam_y(float y) {
    if (!g_m_camera_main || !g_m_get_transform || !g_m_transform_get_position || !g_m_transform_set_position || !p_runtime_invoke) return false;
    void* exc = nullptr;
    void* cam = p_runtime_invoke(g_m_camera_main, nullptr, nullptr, &exc);
    if (!cam || exc) return false;
    exc = nullptr;
    void* tr = p_runtime_invoke(g_m_get_transform, cam, nullptr, &exc);
    if (!tr || exc) return false;
    exc = nullptr;
    void* v = p_runtime_invoke(g_m_transform_get_position, tr, nullptr, &exc);
    if (!v || exc) return false;
    float* f = (float*)((char*)v + 16);
    float pos3[3] = { f[0], y, f[2] };
    void* args[1] = { pos3 };
    exc = nullptr;
    p_runtime_invoke(g_m_transform_set_position, tr, args, &exc);
    return exc == nullptr;
}

// 鏈変簺瑙掕壊绫讳笂鏈
// [frag] isMainCharacter锛圕haracterController/CharacterControllerData锛夛紱鏈夊氨璋冪敤锛岃繑鍥
// [frag] -1 琛ㄧず娌℃湁璇ユ柟娉
static int call_is_main_character(void* rootobj) {
    if (!rootobj || !p_runtime_invoke) return -1;
    void* klass = *(void**)rootobj;
    if (!klass) return -1;
    void* m = find_named(klass, "get_isMainCharacter");
    if (!m) return -1;
    void* exc = nullptr;
    void* r = p_runtime_invoke(m, rootobj, nullptr, &exc);
    if (!r || exc) return -2;
    return *(unsigned char*)((char*)r + 16) ? 1 : 0;
}

static size_t find_field_off(void* klass, const char* name) {
    if (!p_class_get_fields || !p_field_get_name || !p_field_get_offset) return (size_t)-1;
    void* iter = nullptr;
    while (void* f = p_class_get_fields(klass, &iter)) {
        const char* fn = p_field_get_name(f);
        if (fn && strcmp(fn, name) == 0) return p_field_get_offset(f);
    }
    return (size_t)-1;
}

static void dump_fields(void* klass) {
    if (!p_class_get_fields || !p_field_get_name || !p_field_get_offset) { logf("fields api missing"); return; }
    void* iter = nullptr; int n = 0;
    while (void* f = p_class_get_fields(klass, &iter)) {
        if (n++ > 90) break;
        logf("FIELD %s off=0x%zx", p_field_get_name(f), p_field_get_offset(f));
    }
}

static bool call_is_player(void* self) {
    if (!g_m_isPlayerControlled || !p_runtime_invoke) return false;
    void* exc = nullptr;
    void* r = p_runtime_invoke(g_m_isPlayerControlled, self, nullptr, &exc);
    if (exc) { logf("isPlayer: exception %p", exc); return false; }
    if (!r) return false;
    return *(unsigned char*)((char*)r + 16) != 0;   // boxed bool 鐨勬暟鎹尯
}

// v34: isPlayerControlled is a constant property of a MovementComponent instance -> memoize per pointer.
// Avoids N il2cpp_runtime_invoke calls every repick / every flight loop.
static void* g_ip_cache[128];
static unsigned char g_ip_val[128];
static int g_ip_n = 0;
static bool cached_is_player(void* c) {
    for (int i = 0; i < g_ip_n; ++i) if (g_ip_cache[i] == c) return g_ip_val[i] != 0;
    bool v = call_is_player(c);
    if (g_ip_n < 128) { g_ip_cache[g_ip_n] = c; g_ip_val[g_ip_n] = v ? 1 : 0; ++g_ip_n; }
    return v;
}

// 椋炶绾跨▼锛
// [frag]  鍒囨崲椋炶锛涢琛屼腑 鎸変綇 宸lt 涓婂崌锛
// [frag] m/s锛夛紝鎸変綇 宸trl 涓嬮檷锛
// [frag] m/s锛夛紝鏉惧紑鎮仠銆
// 鍐嶆寜 0 鍏抽棴椋炶 鈫
// [frag] 绔嬪嵆鎭㈠娓告垙閲嶅姏锛堟棤缂撻檷锛夈€
static void* pick_player_from_seen(float* outDist) {
    if (g_logicpos_off == (size_t)-1) return nullptr;
    float cp[3]; bool okc = get_cam_pos(cp);
    void* best = nullptr; float bd = 1e30f;
    for (int i = 0; i < g_nseen; ++i) {
        void* c = g_seen[i];
        if (!c || !cached_is_player(c)) continue;
        float d = 0.f;
        if (okc) { float* q = (float*)((char*)c + g_logicpos_off); float dx = q[0]-cp[0], dy = q[1]-cp[1], dz = q[2]-cp[2]; d = sqrtf(dx*dx + dy*dy + dz*dz); }
        if (d < bd) { bd = d; best = c; }
    }
    if (outDist) *outDist = (best ? bd : -1.f);
    return best;
}

static DWORD WINAPI fly_thread(LPVOID) {
    void* domain = p_domain_get();
    if (domain) p_thread_attach(domain);
    /* v32: make the loop tick reliably (default Windows timer = 15.6ms -> Sleep(8) oversleeps; 1ms timer + high priority) */
    timeBeginPeriod(1);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    LARGE_INTEGER freq, last; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    float flyY = 0; bool haveY = false; void* me = nullptr;
    float camOffY = 2.24f; bool camCal = false; bool camTake = false; float camY = 0.f;      /* v49-v51: camera-Y assist state */
    DWORD resyncUntil = 0;   /* v40: until when we pulse the teleported flags */
    int iters = 0; DWORD lastRateT = GetTickCount();
    int flkUp = 0, flkDown = 0;
    for (;;) {
        Sleep(8);
        LARGE_INTEGER now; QueryPerformanceCounter(&now);
        float dt = (float)(now.QuadPart - last.QuadPart) / (float)freq.QuadPart; last = now;
        ++iters;
        { DWORD rt = GetTickCount(); if (rt - lastRateT >= 1000) { logf("FLY rate %d/s", iters); iters = 0; lastRateT = rt; } }
        if (dt > 0.035f) {   /* v32: log scheduling hiccups of our own loop */
            static DWORD lastLag = 0; DWORD lt = GetTickCount();
            if (lt - lastLag >= 200) { lastLag = lt; logf("FLY lag dt=%.1fms", dt * 1000.f); }
        }
        if (dt > 0.25f) dt = 0.25f;
        if ((GetAsyncKeyState('0') & 1) || (GetAsyncKeyState(VK_NUMPAD0) & 1)) {
            if (g_fly_flag) {
                InterlockedExchange((volatile LONG*)&g_fly_flag, 0);
                logf("FLY toggled -> 0 (me=%p g_player_self=%p)", me, g_player_self);
            } else {
                InterlockedExchange((volatile LONG*)&g_fly_flag, 1);
                haveY = false;
                camCal = false;   /* v49: re-measure camera offset on every toggle-on */
                {
                    g_ip_n = 0;   /* v42: re-read isPlayerControlled (a switch flips the property on existing instances) */
                    float bd = 0.f;
                    void* best = pick_player_from_seen(&bd);
                    if (best) { me = best; logf("FLY pick self=%p dist=%.2f at toggle", me, bd); }
                }
                // 寮€鍚椂涓嶆竻绌
// [frag] me锛堣鑹插仠浣
// [frag] 鍦ㄧ┖涓椂娓告垙涓嶄竴瀹氬啀璋冪敤 sweep 鍒锋柊 g_player_self锛
                logf("FLY toggled -> 1 (me=%p g_player_self=%p tmpl=%llu)", me, g_player_self, g_hit_tmpl_ok);
            }
        }
        // ---- DIAG: every distinct sweep caller gets named once ----
        void* cand0 = g_player_self;
        {
            bool known = false;
            for (int i = 0; i < g_nseen; ++i) if (g_seen[i] == cand0) { known = true; break; }
            if (cand0 && !known && g_nseen < 128) {
                g_seen[g_nseen++] = cand0;
                if (!g_m_get_gameObject) init_name_api(domain);
                wchar_t nm[64]; mc_label(cand0, nm, 64);
                bool ip = cached_is_player(cand0);
                float* p = (g_logicpos_off != (size_t)-1) ? (float*)((char*)cand0 + g_logicpos_off) : nullptr;
                const char* rcn = "(none)";
                void* root = *(void**)((char*)cand0 + 0x2a8);
                if (root && (uintptr_t)root > 0x10000) { void* rk = *(void**)root; if (rk) rcn = p_class_get_name(rk); }
                logf("DIAG cand#%d %p name=%ls isPlayer=%d rootclass=%s pos=%.1f,%.1f,%.1f", g_nseen, cand0, nm, (int)ip, rcn,
                     p ? p[0] : 0.f, p ? p[1] : 0.f, p ? p[2] : 0.f);
            }
        }
        // ---- DIAG: once a second log camera pos + pinned object ----
        static DWORD lastDiag = 0;
        DWORD diagTick = GetTickCount();
        if (diagTick - lastDiag >= 1000 && !g_fly_flag) {   /* v32: no DIAG (runtime_invoke storms / many log lines) while flying */
            lastDiag = diagTick;
            if (!g_m_get_gameObject) init_name_api(domain);
            float cp[3] = {0,0,0};
            bool okc = get_cam_pos(cp);
            wchar_t nm[64]; nm[0] = 0;
            if (me) mc_label(me, nm, 64);
            float* mp = (me && g_logicpos_off != (size_t)-1) ? (float*)((char*)me + g_logicpos_off) : nullptr;
            logf("DIAG cam=%d (%.1f,%.1f,%.1f) me=%p name=%ls pos=%.1f,%.1f,%.1f gp=%p flag=%d", (int)okc,
                 cp[0], cp[1], cp[2], me, nm, mp ? mp[0] : 0.f, mp ? mp[1] : 0.f, mp ? mp[2] : 0.f, g_player_self, (int)g_fly_flag);
            float fw[3] = {0,0,0}; bool okf = get_cam_fwd(fw);
            if (okf) logf("DIAG fwd=%.3f,%.3f,%.3f", fw[0], fw[1], fw[2]);
            for (int i = 0; i < g_nseen; ++i) {
                float* q = (g_logicpos_off != (size_t)-1) ? (float*)((char*)g_seen[i] + g_logicpos_off) : nullptr;
                float dist = -1, dot = -9;
                if (q && okc) {
                    float dx = q[0]-cp[0], dy = q[1]-cp[1], dz = q[2]-cp[2];
                    dist = sqrtf(dx*dx + dy*dy + dz*dz);
                    if (okf && dist > 1e-3f) dot = (dx*fw[0] + dy*fw[1] + dz*fw[2]) / dist;
                }
                if (!g_seen_isMainKnown[i]) {
                    void* root = *(void**)((char*)g_seen[i] + 0x2a8);
                    g_seen_isMain[i] = (signed char)((root && (uintptr_t)root > 0x10000) ? call_is_main_character(root) : -99);
                    g_seen_isMainKnown[i] = 1;
                }
                int mc = (int)g_seen_isMain[i];
                logf("DIAG t%d %p pos=%.1f,%.1f,%.1f dist=%.2f dot=%.3f isMain=%d", i + 1, g_seen[i], q ? q[0] : 0.f, q ? q[1] : 0.f, q ? q[2] : 0.f, dist, dot, mc);
            }
        }
        // ---- v20: report captured downward-probe results / arm a capture while not flying ----
        static unsigned long long lastSeq = 0;
        static DWORD lastDownLog = 0;
        DWORD downT = GetTickCount();
        if (g_dbg_seq != lastSeq && downT - lastDownLog >= 1000) {   /* v32: at most one DOWNCAP line per second */
            lastSeq = g_dbg_seq; lastDownLog = downT;
            logf("DOWNCAP self=%llx isMe=%d ret=%d orig=%d dist=%.3f a5=%llx flag=%d tmpl=%llu",
                 (unsigned long long)g_dbg_self, (g_dbg_self == (unsigned long long)(uintptr_t)me) ? 1 : 0,
                 (int)g_dbg_ret, (int)g_dbg_origeax, (float)g_dbg_dist, (unsigned long long)g_dbg_a5, (int)g_fly_flag, g_hit_tmpl_ok);
        }
        if (!g_fly_flag && g_dbg_armed == 0) {
            static DWORD lastArm = 0;
            if (GetTickCount() - lastArm > 1200) { lastArm = GetTickCount(); g_dbg_armed = 1; }
        }
        if (!g_fly_flag) continue;
        {
            static DWORD lastPick = 0;
            DWORD tk = GetTickCount();
            if (tk - lastPick >= 1000) {   /* v32: was 500ms (runtime_invoke x N candidates) */
                lastPick = tk;
                LARGE_INTEGER p0, p1; QueryPerformanceCounter(&p0);
                g_ip_n = 0;   /* v42: drop the memoized isPlayerControlled values once per repick */
                float bd = 0.f;
                void* best = pick_player_from_seen(&bd);
                QueryPerformanceCounter(&p1);
                {
                    float pms = (float)(p1.QuadPart - p0.QuadPart) * 1000.f / (float)freq.QuadPart;
                    static DWORD lastPms = 0; DWORD pt = GetTickCount();
                    if (pms > 0.5f && pt - lastPms >= 500) { lastPms = pt; logf("FLY pickms=%.2f", pms); }
                }
                if (best && best != me) {
                    void* old = me;
                    me = best; haveY = false;
                    logf("FLY repick self=%p dist=%.2f (old=%p)", me, bd, old);
                }
            }
        }
        void* cand = g_player_self;
        /* v32: g_player_self changes on every sweep caller (companions call sweep too) -> cache the isPlayer answer per pointer,
           so we do NOT runtime_invoke call_is_player every 8ms while flying */
        if (cand && cand != me) {
            if (cached_is_player(cand)) { me = cand; logf("FLY player self=%p", me); }
        }
        if (!me || g_logicpos_off == (size_t)-1) continue;
        float* pos = (float*)((char*)me + g_logicpos_off);
        if (!haveY) { flyY = pos[1]; haveY = true; logf("FLY start y=%.2f", flyY); }
        bool up   = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;    // 宸lt 涓婂崌
        bool down = (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0; // 宸trl 涓嬮檷
        if (up)   flyY += 6.0f * dt;
        if (down) flyY -= 6.0f * dt;
        /* v30: own camera-relative horizontal flight (the game's own air movement does not follow the camera) */
        {
            bool kW = (GetAsyncKeyState('W') & 0x8000) != 0;
            bool kS = (GetAsyncKeyState('S') & 0x8000) != 0;
            bool kA = (GetAsyncKeyState('A') & 0x8000) != 0;
            bool kD = (GetAsyncKeyState('D') & 0x8000) != 0;
            float mf = (kW ? 1.f : 0.f) - (kS ? 1.f : 0.f);
            float mr = (kD ? 1.f : 0.f) - (kA ? 1.f : 0.f);
            if (mf != 0.f || mr != 0.f) {
                /* v32: cache camera-forward (get_cam_fwd is an il2cpp_runtime_invoke - do it every 80ms, not every loop) */
                static DWORD lastFwdT = 0; static float cfx = 0.f, cfz = 1.f;
                DWORD fwdT = GetTickCount();
                if (fwdT - lastFwdT >= 80) {
                    lastFwdT = fwdT;
                    float fw[3] = {0,0,0};
                    if (get_cam_fwd(fw)) {
                        float fl0 = sqrtf(fw[0]*fw[0] + fw[2]*fw[2]);
                        if (fl0 > 1e-4f) { cfx = fw[0] / fl0; cfz = fw[2] / fl0; }
                    }
                }
                {
                    float fx = cfx, fz = cfz;
                    float rx = fz, rz = -fx;                 // camera-right on XZ plane
                    float dx = mf * fx + mr * rx;
                    float dz = mf * fz + mr * rz;
                    float dl = sqrtf(dx*dx + dz*dz);
                    if (dl > 1e-4f) { dx /= dl; dz /= dl; }
                    pos[0] += dx * 6.0f * dt;
                    pos[2] += dz * 6.0f * dt;
                    static DWORD lastMv = 0; DWORD mvT = GetTickCount();
                    if (mvT - lastMv >= 300) { lastMv = mvT; logf("FLY move mf=%.0f mr=%.0f fwdXZ=(%.3f,%.3f) dir=(%.2f,%.2f) pos=%.1f,%.1f,%.1f", mf, mr, fx, fz, dx, dz, pos[0], pos[1], pos[2]); }
                }
            }
        }
        float curYBefore = pos[1];
        {
            float dev = curYBefore - flyY;
            if (dev > 0.05f) flkUp++;
            if (dev < -0.05f) flkDown++;
        }
        if (flyY - curYBefore > 0.15f) {   /* v32: the game pulled y down between our two writes */
            static DWORD lastDip = 0; DWORD dT = GetTickCount();
            if (dT - lastDip >= 300) { lastDip = dT; logf("FLY dip curY=%.3f flyY=%.3f diff=%.3f up=%d down=%d", curYBefore, flyY, flyY - curYBefore, (int)up, (int)down); }
        }
        float fsBefore = (g_fallspeed_off != (size_t)-1) ? *(float*)((char*)me + g_fallspeed_off) : 0.0f;
        pos[1] = flyY;
        /* v50: jitter fix — write +GRAV_COMP instead of 0. The game's own movement tick adds its gravity impulse
           (-1.333 m/s per tick @60fps) to fallingSpeed and then integrates y; writing 0 left that impulse to pull
           y down ~5 cm between our writes (two writers fighting -> 117Hz vertical jitter). Writing +1.333 makes the
           net impulse ~0 so the game itself leaves y where it is. */
        if (g_fallspeed_off != (size_t)-1) *(float*)((char*)me + g_fallspeed_off) = GRAV_COMP;
        if (g_coyote_off != (size_t)-1) *(float*)((char*)me + g_coyote_off) = 0.5f;
        static DWORD lastMon = 0;
        DWORD nowTick = GetTickCount();
        /* v41: mark the frame as teleported every loop (same as v39 -> game re-syncs root/visual/camera to logicPos) */
        if (g_tele_off != (size_t)-1) *(unsigned char*)((char*)me + g_tele_off) = 1;
        if (g_softtele_off != (size_t)-1) *(unsigned char*)((char*)me + g_softtele_off) = 1;
        /* v51: camera-Y assist — leave the camera to the game while it follows on its own (|gap| <= 0.6 m).
           Once the game's camera has stopped following vertically (gap > 0.6 m), take over y for the rest of this
           flight: track flyY+offset from the camera's current y at <= 8 m/s (smooth, rate-limited; no jump). */
        {
            static DWORD lastCamLog = 0;
            float cp[3] = {0,0,0};
            if (get_cam_pos(cp)) {
                if (!camCal) {
                    float o = cp[1] - flyY;
                    camOffY = (o > 0.5f && o < 6.0f) ? o : 2.24f;
                    camCal = true; camTake = false;
                    logf("FLY camsoft on off=%.2f (cam=%.1f flyY=%.1f)", camOffY, cp[1], flyY);
                }
                float want = flyY + camOffY;
                if (!camTake) {
                    float gap = want - cp[1];
                    if (fabsf(gap) > 0.6f) {
                        camTake = true; camY = cp[1];
                        logf("FLY camtake gap=%.2f cam=%.1f want=%.1f", gap, cp[1], want);
                    }
                } else {
                    float d = want - camY;
                    float maxStep = 8.0f * dt; if (maxStep < 0.02f) maxStep = 0.02f;
                    if (d > maxStep) d = maxStep;
                    if (d < -maxStep) d = -maxStep;
                    camY += d;
                    set_cam_y(camY);
                    DWORD ct = GetTickCount();
                    if (ct - lastCamLog >= 500) { lastCamLog = ct; logf("FLY camtake cam=%.1f want=%.1f gap=%.2f", camY, want, want - camY); }
                }
            }
        }
        if (nowTick - lastMon >= 500) { lastMon = nowTick; logf("FLY mon curY=%.3f flyY=%.3f fs=%.3f up=%d down=%d og=%llu zr=%llu dy=%.3f dev=%.3f flk=%d/%d", curYBefore, flyY, fsBefore, (int)up, (int)down, g_dbg_orig, g_dbg_zero, g_dbg_dy, curYBefore - flyY, flkUp, flkDown); flkUp = 0; flkDown = 0;
            /* v40: camera height vs our flyY (light: 3 invokes per 500 ms); if the camera is left far below, start a resync burst */
            float cpv[3] = {0,0,0};
            bool okv = get_cam_pos(cpv);
            logf("FLY vis ok=%d cam=%.1f,%.1f,%.1f camMinusFly=%.2f", (int)okv, cpv[0], cpv[1], cpv[2], cpv[1] - flyY);
            if (okv && (flyY - cpv[1]) > 6.0f) {
                if (nowTick >= resyncUntil) logf("FLY resync trigger cam=%.1f flyY=%.1f gap=%.1f", cpv[1], flyY, flyY - cpv[1]);
                resyncUntil = nowTick + 1200;
            }
        }
    }
    return 0;
}

static bool hook_named(void* klass, const char* name, void* hook) {
    void* iter = nullptr;
    while (void* m = p_class_get_methods(klass, &iter)) {
        const char* mn = p_method_get_name(m);
        if (mn && strcmp(mn, name) == 0) {
            void* mp = method_pointer(m);
            if (!mp) return false;
            if (!write_pointer(m, hook)) return false;
            logf("HOOK %s: methodPointer %p -> %p", name, mp, hook);
            return true;
        }
    }
    return false;
}

static void* find_named(void* klass, const char* name) {
    void* iter = nullptr;
    while (void* m = p_class_get_methods(klass, &iter)) {
        const char* mn = p_method_get_name(m);
        if (mn && strcmp(mn, name) == 0) return m;
    }
    return nullptr;
}

// 鎵撳嵃鍊欓€夋柟娉曠殑瀹屾暣绛惧悕锛堣繑鍥炵被鍨
// [frag] + 鍙傛暟绫诲瀷鍚嶏級
static void dump_sig(const char* name) {
    // (klass 閫氳繃鍙傛暟浼犲叆澶暟鍡︼紝杩欓噷鐩存帴鎵弿 g_klass)
}

static void sig_of(void* klass, const char* name) {
    void* m = find_named(klass, name);
    if (!m) { logf("SIG %s: (missing)", name); return; }
    void* rt = p_method_get_return_type(m);
    const char* rn = rt ? p_type_get_name(rt) : nullptr;
    std::string s = "SIG ";
    s += name;
    s += " ret=";
    s += rn ? rn : "?";
    s += " params=";
    if (p_method_get_param) {
        uint32_t pc = p_method_get_param_count(m);
        for (uint32_t i = 0; i < pc; ++i) {
            void* pt = p_method_get_param(m, i);
            const char* pn = pt ? p_type_get_name(pt) : nullptr;
            if (i) s += ", ";
            s += pn ? pn : "?";
        }
    }
    logf("%s", s.c_str());
}

// 鎶
// [frag] methodPointer 鎸囧悜鐨勫師鐢熶唬鐮佸紑澶存敼鍐欐垚鍥哄畾杩斿洖鍊硷紙鍘熺敓浠ｇ爜琛ヤ竵锛岀粫杩囩洿鎺ヨ皟鐢ㄤ笉缁忚繃 methodPointer 鐨勯棶棰橈級
extern "C" void* g_orig_char_sweep = nullptr;   // 鍘
// [frag] CharacterCollisionSweep 鍘熺敓鍏ュ彛锛坅sm 璺虫澘灏捐烦鐢級
extern "C" void sweep_tramp();                  // sweep_tramp.S

// 鍦ㄥ師鐢熷嚱鏁板叆鍙ｅ啓缁濆璺宠浆锛
// [frag] 8 B8 <imm64> FF E0 90 90  (mov rax, target ; jmp rax ; nop nop)锛屽叡 14 瀛楄妭銆
// 锛堟垜浠殑 DLL 涓
// [frag] GameAssembly 鐩歌窛瓒呰繃 2GB锛宺el32 鏀句笉涓嬶紝蹇呴』鐢ㄧ粷瀵硅烦杞級
// 璇ュ嚱鏁板叆鍙ｅ墠 14 瀛楄妭鏄浐瀹氱殑 5 鏉℃寚浠わ細
//   40 55            push rbp
//   53               push rbx
//   57               push rdi
//   41 56            push r14
//   48 8D AC 24 68 FE FF FF   lea rbp,[rsp-0x198]     (14 瀛楄妭鍒拌繖閲岀殑涓嬩竴鏉℃寚浠よ竟鐣

// 璺虫澘鍦ㄨ烦鍥炲師鐢熷嚱鏁板墠浼氬師鏍烽噸鏀捐繖 5 鏉℃寚浠わ紝鎵€浠
// [frag] g_orig_char_sweep = entry + 14銆
static bool patch_jmp(void* method, void* target) {
    void* mp = method_pointer(method);
    if (!mp || !target) return false;
    static const unsigned char expect[14] = { 0x40,0x55,0x53,0x57,0x41,0x56,0x48,0x8D,0xAC,0x24,0x68,0xFE,0xFF,0xFF };
    if (memcmp(mp, expect, 14) != 0) {
        logf("patch_jmp: entry bytes mismatch, refuse to patch:");
        unsigned char* b = (unsigned char*)mp; char hx[200]; int pos = 0;
        for (int i = 0; i < 32 && pos < 160; ++i) pos += snprintf(hx + pos, sizeof(hx) - pos, "%02X ", b[i]);
        logf("HEX got: %s", hx);
        return false;
    }
    // v20: build a callable trampoline copy: first 14 bytes + mov rax, mp+14 ; jmp rax
    {
        unsigned char* buf = (unsigned char*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!buf) { logf("patch_jmp: VirtualAlloc tramp failed err=%lu", GetLastError()); return false; }
        memcpy(buf, mp, 14);
        unsigned char tj[12] = { 0x48, 0xB8, 0,0,0,0,0,0,0,0, 0xFF, 0xE0 };
        uint64_t t14 = (uint64_t)((unsigned char*)mp + 14);
        memcpy(tj + 2, &t14, 8);
        memcpy(buf + 14, tj, 12);
        FlushInstructionCache(GetCurrentProcess(), buf, 26);
        g_orig_char_sweep = buf;
    }
    unsigned char code[14] = { 0x48, 0xB8, 0,0,0,0,0,0,0,0, 0xFF, 0xE0, 0x90, 0x90 };
    uint64_t t = (uint64_t)target;
    memcpy(code + 2, &t, 8);
    DWORD old = 0;
    if (!VirtualProtect(mp, sizeof(code), PAGE_EXECUTE_READWRITE, &old)) {
        logf("VirtualProtect(jmp %p) failed err=%lu", mp, GetLastError());
        return false;
    }
    memcpy(mp, code, sizeof(code));
    VirtualProtect(mp, sizeof(code), old, &old);
    FlushInstructionCache(GetCurrentProcess(), mp, sizeof(code));
    logf("PATCH-JMP %s @ %p -> %p (abs, orig=%p)", p_method_get_name(method), mp, target, g_orig_char_sweep);
    return true;
}

static bool patch_ret_const(void* method, uint64_t value) {
    void* mp = method_pointer(method);
    if (!mp) return false;
    // x64: mov rax, imm64 ; ret   -> 48 B8 <8瀛楄妭> C3
    unsigned char code[11] = { 0x48, 0xB8, 0,0,0,0,0,0,0,0, 0xC3 };
    memcpy(code + 2, &value, 8);
    DWORD old = 0;
    if (!VirtualProtect(mp, sizeof(code), PAGE_EXECUTE_READWRITE, &old)) {
        logf("VirtualProtect(code %p) failed err=%lu", mp, GetLastError());
        return false;
    }
    memcpy(mp, code, sizeof(code));
    VirtualProtect(mp, sizeof(code), old, &old);
    FlushInstructionCache(GetCurrentProcess(), mp, sizeof(code));
    logf("PATCH-CODE %s @ %p -> ret 0x%llX", p_method_get_name(method), mp, (unsigned long long)value);
    return true;
}

static void do_install(void* klass, const std::string& mode) {
    logf("=== class %s::%s @ %p, mode=%s ===", p_class_get_namespace(klass), p_class_get_name(klass), klass, mode.c_str());

    // 鍏堝垪鍑哄叏閮ㄦ柟娉曞悕锛堜竴娆℃€э級锛屾柟渚挎帓鏌
    {
        void* iter = nullptr; std::string all;
        while (void* m = p_class_get_methods(klass, &iter)) {
            const char* mn = p_method_get_name(m);
            if (mn) { all += mn; all += ' '; }
        }
        logf("methods: %s", all.c_str());
    }

    void* mWalk = find_named(klass, "get_walkableLayers");
    void* mCol  = find_named(klass, "get_collidableLayers");
    void* mOvl  = find_named(klass, "get_overlapLayers");
    void* mBase = find_named(klass, "get_baseOverlapLayers");
    void* mSweep= find_named(klass, "SphereCollisionSweep");
    auto rtn = [&](void* m) -> const char* {
        if (!m) return "(missing)";
        void* rt = p_method_get_return_type(m);
        const char* t = rt ? p_type_get_name(rt) : nullptr;
        return t ? t : "?";
    };
    logf("get_walkableLayers=%p ret=%s | get_collidableLayers=%p ret=%s | get_overlapLayers=%p ret=%s | get_baseOverlapLayers=%p ret=%s | SphereCollisionSweep=%p ret=%s",
         mWalk, rtn(mWalk), mCol, rtn(mCol), mOvl, rtn(mOvl), mBase, rtn(mBase), mSweep, rtn(mSweep));

    // 鍊欓€夊嚱鏁扮殑瀹屾暣绛惧悕锛堝彧鎵撲竴娆★紝鏂逛究鍒ゆ柇璇ユ€庝箞鏀癸級
    {
        const char* sigs[] = { "SphereCollisionSweep","CharacterCollisionSweep","CharacterCollisionOverlap","CharacterCollisionRaycast",
                               "_CheckIfColliderValidForCollisions","TryMoveCapsule","IsPositionWalkable","ComputeFloorDist","FindFloor",
                               "GetFloorLayerMask","_GetFloorLayerMask","HandleInitialOverlap","_CheckCollisionForPush",
                               "get_setting","get_bodySetting","get_config" };
        for (auto s : sigs) sig_of(klass, s);
    }

    if (mode == "off") { logf("mode=off, nothing hooked"); return; }

    // 鍘熺敓浠ｇ爜琛ヤ竵瀹為獙锛氳 SphereCollisionSweep 鐨勫師鐢熷嚱鏁颁綋鐩存帴 return 0 (false)
    if (mode == "code_sweep") {
        void* m = find_named(klass, "SphereCollisionSweep");
        if (m) patch_ret_const(m, 0);
        else logf("code_sweep: SphereCollisionSweep not found");
        logf("code_sweep mode done");
        return;
    }

    // 鍘熺敓浠ｇ爜琛ヤ竵瀹為獙 2锛氭妸涓変釜 CharacterCollision* 鏌ヨ鐨勫師鐢熷嚱鏁颁綋鏀规垚 return 0锛堟棤鍛戒腑锛
    if (mode == "code_char" || mode == "code_all") {
        const char* names[] = { "CharacterCollisionSweep", "CharacterCollisionOverlap", "CharacterCollisionRaycast" };
        for (auto n : names) {
            void* m = find_named(klass, n);
            if (m) patch_ret_const(m, 0); else logf("code_char: %s not found", n);
        }
        if (mode == "code_all") {
            const char* extra[] = { "SphereCollisionSweep", "_CheckIfColliderValidForCollisions", "_CheckCollisionForPush", "IsPositionWalkable" };
            for (auto n : extra) {
                void* m = find_named(klass, n);
                if (m) {
                    // IsPositionWalkable 杩斿洖 false 浼氳鈥滄澶勪笉鍙璧扳€濓紝杩欓噷涓
// [frag] patch 瀹
                    if (strcmp(n, "IsPositionWalkable") == 0) continue;
                    patch_ret_const(m, 0);
                } else logf("code_all: %s not found", n);
            }
        }
        logf("%s mode done", mode.c_str());
        return;
    }

    // 鏂瑰悜鎰熺煡璺虫澘锛氭按骞虫壂鎺犺繑鍥
// [frag] 0锛堜笉鎸¤矾锛夛紝鍚戜笅鎵帬灏捐烦鍘熷嚱鏁帮紙淇濈暀鍦伴潰妫€娴嬶級
    if (mode == "dir") {
        dump_fields(klass);
        void* ms = find_named(klass, "CharacterCollisionSweep");
        if (ms) {
            {
                unsigned char* b = (unsigned char*)method_pointer(ms);
                char hx[200]; int pos = 0;
                for (int i = 0; i < 32 && pos < 160; ++i) pos += snprintf(hx + pos, sizeof(hx) - pos, "%02X ", b[i]);
                logf("HEX Entry %s @ %p : %s", p_method_get_name(ms), (void*)b, hx);
            }
            patch_jmp(ms, (void*)&sweep_tramp);
        } else logf("dir: CharacterCollisionSweep not found");
        void* mo = find_named(klass, "CharacterCollisionOverlap");
        if (mo) patch_ret_const(mo, 0); else logf("dir: CharacterCollisionOverlap not found");
        g_logicpos_off = find_field_off(klass, "m_logicPos");
        if (g_logicpos_off == (size_t)-1) g_logicpos_off = find_field_off(klass, "logicPos");
        g_rootpos_off  = find_field_off(klass, "rootPos");
        g_fallspeed_off = find_field_off(klass, "<fallingSpeed>k__BackingField");
        g_coyote_off = find_field_off(klass, "m_remainingCoyoteTime");
        g_rootcomp_off = find_field_off(klass, "m_rootComp");
        g_tele_off = find_field_off(klass, "<teleportedThisFrame>k__BackingField");
        if (g_tele_off == (size_t)-1) g_tele_off = find_field_off(klass, "teleportedThisFrame");
        g_softtele_off = find_field_off(klass, "<softTeleportedThisFrame>k__BackingField");
        if (g_softtele_off == (size_t)-1) g_softtele_off = find_field_off(klass, "softTeleportedThisFrame");
        logf("v39: tele off=0x%zx softtele off=0x%zx", g_tele_off, g_softtele_off);
        g_m_isPlayerControlled = find_named(klass, "get_isPlayerControlled");
        logf("dir: m_logicPos off=0x%zx rootPos off=0x%zx fallingSpeed off=0x%zx coyote off=0x%zx rootComp off=0x%zx get_isPlayerControlled=%p",
             g_logicpos_off, g_rootpos_off, g_fallspeed_off, g_coyote_off, g_rootcomp_off, g_m_isPlayerControlled);
        // ---- grounded pose experiment: force isMovingOnGround=true / isInAir=false ----
        {
            /* v29: 两个 grounded getter 补丁全部撤掉（v26 改 isMovingOnGround、v28 留 isInAir 都会干扰移动/方向），回到 v25 的纯 sweep+pin 方案 */
            logf("v29: grounded getter patches disabled");
        }
        if (g_orig_char_sweep && g_logicpos_off != (size_t)-1) {
            HANDLE ht = CreateThread(nullptr, 0, fly_thread, nullptr, 0, nullptr);
            if (ht) CloseHandle(ht);
            logf("fly thread started (0 toggle, Space up, LCtrl down)");
        } else logf("dir: patch or logicPos missing -> fly not started");
        logf("dir mode done");
        return;
    }

    // 绾琛屾ā寮忥細涓嶆敼浠讳綍纰版挒浠ｇ爜锛堝姞杞
// [frag] 骞虫椂瀹屽叏鍘熸牱锛夛紝鍙惎鍔
// [frag] F6 椋炶绾跨▼锛堝啓 m_logicPos.y 鎮仠 + 绌烘牸/Ctrl 鍗囬檷锛
    if (mode == "fly") {
        g_logicpos_off = find_field_off(klass, "m_logicPos");
        if (g_logicpos_off == (size_t)-1) g_logicpos_off = find_field_off(klass, "logicPos");
        g_fallspeed_off = find_field_off(klass, "<fallingSpeed>k__BackingField");
        g_m_isPlayerControlled = find_named(klass, "get_isPlayerControlled");
        logf("fly: m_logicPos off=0x%zx fallingSpeed off=0x%zx get_isPlayerControlled=%p",
             g_logicpos_off, g_fallspeed_off, g_m_isPlayerControlled);
        if (g_logicpos_off != (size_t)-1) {
            HANDLE ht = CreateThread(nullptr, 0, fly_thread, nullptr, 0, nullptr);
            if (ht) CloseHandle(ht);
            logf("fly thread started (0 toggle, Space up, LCtrl down)");
        } else logf("fly: m_logicPos missing -> fly not started");
        logf("fly mode done");
        return;
    }

    if (mode == "sweep") {
        if (mSweep) { if (hook_named(klass, "SphereCollisionSweep", (void*)&hk_sweep)) logf("sweep mode hooked"); }
        else logf("SphereCollisionSweep not found");
        return;
    }

    // ---- 榛樿 layers 妯″紡锛氫繚浣忓湴闈
    if (mWalk) {
        g_walkable = method_pointer(mWalk);
        logf("walkable getter ptr = %p", g_walkable);
    } else {
        logf("get_walkableLayers not found -> cannot do layers mode");
    }
    if (g_walkable) {
        if (mCol)  { g_orig_collidable  = method_pointer(mCol);  hook_named(klass, "get_collidableLayers", (void*)&hk_collidableLayers); }
        else logf("get_collidableLayers not found");
        if (mOvl)  { g_orig_overlap     = method_pointer(mOvl);  hook_named(klass, "get_overlapLayers", (void*)&hk_overlapLayers); }
        if (mBase) { g_orig_baseoverlap = method_pointer(mBase); hook_named(klass, "get_baseOverlapLayers", (void*)&hk_baseOverlapLayers); }
        logf("layers mode done (collidable->walkable).");
    }
}

static void worker() {
    std::string mode = read_mode();
    logf("======== worker started (v2), mode=%s ========", mode.c_str());
    for (int i = 0; i < 240 && !GetModuleHandleA("GameAssembly.dll"); ++i) Sleep(500);
    if (!GetModuleHandleA("GameAssembly.dll")) { logf("GameAssembly.dll not loaded, abort"); return; }
    Sleep(3000);
    if (!resolve_api()) { logf("resolve_api failed"); return; }
    logf("API resolved");

    for (int attempt = 0; attempt < 180; ++attempt) {
        void* domain = p_domain_get();
        if (!domain) { Sleep(1000); continue; }
        p_thread_attach(domain);

        void* klass = nullptr;
        void* asm_ = p_domain_assembly_open(domain, "Assembly-CSharp.dll");
        void* image = asm_ ? p_assembly_get_image(asm_) : nullptr;
        if (image) {
            const char* nss[] = { "Beyond.Gameplay.Core", "Beyond.Gameplay", "" };
            for (auto ns : nss) { klass = p_class_from_name(image, ns, "MovementComponent"); if (klass) break; }
        }
        if (!klass) {
            size_t n = 0; void** asms = p_domain_get_assemblies(domain, &n);
            for (size_t i = 0; i < n && !klass; ++i) {
                void* img = p_assembly_get_image(asms[i]);
                uint32_t cc = p_image_get_class_count(img);
                for (uint32_t j = 0; j < cc; ++j) {
                    void* k = p_image_get_class(img, j);
                    const char* kn = p_class_get_name(k);
                    if (kn && strcmp(kn, "MovementComponent") == 0) { logf("found via scan in %s", p_image_get_name(img)); klass = k; break; }
                }
            }
        }
        if (klass) { do_install(klass, mode); return; }
        if (attempt % 10 == 0) logf("attempt %d: MovementComponent not found yet (domain=%p)", attempt, domain);
        Sleep(2000);
    }
    logf("gave up: class not found");
}

static DWORD WINAPI worker_entry(LPVOID) { worker(); return 0; }

extern "C" void start_worker() {
    log_start_async();   // v34: all log I/O runs on the low-priority flusher thread
    HANDLE h = CreateThread(nullptr, 0, worker_entry, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}
