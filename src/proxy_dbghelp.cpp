// proxy_dbghelp.cpp (v3) — 冒充游戏目录下的 dbghelp.dll，转发给 System32 里真正的 dbghelp.dll。
// 导出集合 = 全游戏目录所有 PE 从 dbghelp.dll 静态导入的函数并集（不全会弹「无法定位程序输入点」）：
//   GameAssembly.dll                : SymInitialize, SymFromAddr
//   Qt5WebEngineCore.dll            : SymGetSearchPathW, SymSetOptions, SymSetSearchPathW, SymFromAddr, SymInitialize, SymCleanup, SymGetLineFromAddr64
//   sl.interposer.dll               : MiniDumpWriteDump
//   UnityCrashHandler64.exe         : SymRegisterFunctionEntryCallback64, SymLoadModuleEx
//   AntiCheatExpert\ACE-Base64.dll  : ImageDirectoryEntryToData
//   AntiCheatExpert\ACE-Service64.exe: ImageDirectoryEntryToData
//   CefView\libcef.dll              : StackWalk64, SymCleanup, SymFromAddr, SymFunctionTableAccess64, SymGetLineFromAddr64, SymGetModuleBase64, SymGetSearchPathW, SymInitialize, SymSetOptions, SymSetSearchPathW
//   Endfield_Data\Plugins\x86_64\CrashSight64.dll : MiniDumpWriteDump
//   Endfield_Data\Plugins\x86_64\NamedPipeClient.dll : SymFromAddr
// 作用：这些模块加载本 DLL -> DllMain -> start_worker() -> il2cpp_noclip.cpp 的 hook 线程。
//
// 构建：
//   g++ -std=c++17 -O2 -shared -static -o dbghelp.dll proxy_dbghelp.cpp il2cpp_noclip.cpp -Wl,--kill-at

#include <windows.h>

extern "C" void start_worker();

static HMODULE g_real = nullptr;
static FARPROC get_real(const char* name) {
    HMODULE h = g_real;
    if (!h) {
        h = LoadLibraryW(L"C:\\Windows\\System32\\dbghelp.dll");
        if (!h) return nullptr;
        InterlockedCompareExchangePointer((PVOID volatile*)&g_real, h, nullptr);
    }
    return GetProcAddress(h, name);
}

// x64 调用约定下整型/指针参数全部走寄存器，多传几个参数无害。
// 统一用 9 个指针宽参数转发，返回值统一 void*（调用方按 eax/rax 读取 BOOL/DWORD/PVOID 均可）。
typedef void* (*gen_fn_t)(void*, void*, void*, void*, void*, void*, void*, void*, void*);

// v34: each export memoizes its resolved target (was LoadLibrary/GetProcAddress check on every call).
#define FWD(name) \
    extern "C" __declspec(dllexport) void* WINAPI name(void* a0, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7, void* a8) { \
        static gen_fn_t _fn = nullptr; \
        gen_fn_t f = _fn; \
        if (!f) { f = (gen_fn_t)get_real(#name); _fn = f; } \
        return f ? f(a0, a1, a2, a3, a4, a5, a6, a7, a8) : nullptr; \
    }

FWD(SymInitialize)
FWD(SymFromAddr)
FWD(SymGetSearchPathW)
FWD(SymSetOptions)
FWD(SymSetSearchPathW)
FWD(SymCleanup)
FWD(SymGetLineFromAddr64)
FWD(SymGetLineFromAddr)
FWD(MiniDumpWriteDump)
FWD(SymLoadModuleEx)
FWD(SymRegisterFunctionEntryCallback64)
FWD(ImageDirectoryEntryToData)
FWD(StackWalk64)
FWD(SymFunctionTableAccess64)
FWD(SymGetModuleBase64)

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        start_worker();   // 只创建线程，不在 loader lock 里干活
    }
    return TRUE;
}
