#include "crashlog.hpp"
#include "console.hpp"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <algorithm>
#pragma region State
static Stage g_Stage = Stage::None;
static const char* g_Hook = "none";
static const char* g_Func = "none";
static PVOID g_VeHandle = nullptr;
static bool g_InCrashHandler = false;
bool SuppressCrashLog = false;
#pragma endregion
#pragma region Helpers
static const char* ModuleFromAddr(void* addr, char* buf, size_t bufsz, uintptr_t* offset_out) {
    HMODULE hMod;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)addr, &hMod)) {
        char path[MAX_PATH];
        GetModuleFileNameA(hMod, path, sizeof(path));
        char* last = strrchr(path, '\\');
        const char* name = last ? last + 1 : path;
        strncpy_s(buf, bufsz, name, _TRUNCATE);
        if (offset_out) *offset_out = (uintptr_t)addr - (uintptr_t)hMod;
        return buf;
    }
    strncpy_s(buf, bufsz, "???", _TRUNCATE);
    if (offset_out) *offset_out = (uintptr_t)addr;
    return buf;
}
static void WriteHeader(FILE* f, EXCEPTION_POINTERS* ex) {
    fprintf(f, "========================================\n");
    fprintf(f, "  core.dll CRASH LOG\n");
    fprintf(f, "========================================\n\n");
    char timebuf[64] = {};
    time_t now = time(nullptr);
    struct tm local;
    localtime_s(&local, &now);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", &local);
    fprintf(f, "Time:      %s\n", timebuf);
    DWORD code = ex->ExceptionRecord->ExceptionCode;
    fprintf(f, "Exception: 0x%08X", code);
    switch (code) {
        case EXCEPTION_ACCESS_VIOLATION: fprintf(f, " (ACCESS VIOLATION)\n"); break;
        case EXCEPTION_ILLEGAL_INSTRUCTION: fprintf(f, " (ILLEGAL INSTRUCTION)\n"); break;
        case EXCEPTION_INT_DIVIDE_BY_ZERO:  fprintf(f, " (DIVIDE BY ZERO)\n"); break;
        case EXCEPTION_STACK_OVERFLOW:      fprintf(f, " (STACK OVERFLOW)\n"); break;
        case EXCEPTION_BREAKPOINT:          fprintf(f, " (BREAKPOINT)\n"); break;
        default:                            fprintf(f, "\n"); break;
    }
    if (code == EXCEPTION_ACCESS_VIOLATION) {
        fprintf(f, "  Oper:     %s\n",
            ex->ExceptionRecord->ExceptionInformation[0] ? "WRITE" : "READ");
        fprintf(f, "  Addr:     0x%p\n",
            (void*)ex->ExceptionRecord->ExceptionInformation[1]);
    }
    void* crash_addr = ex->ExceptionRecord->ExceptionAddress;
    char modbuf[MAX_PATH];
    uintptr_t offset;
    ModuleFromAddr(crash_addr, modbuf, sizeof(modbuf), &offset);
    fprintf(f, "\nCrash at:  %s+0x%llX\n", modbuf, (unsigned long long)offset);
    fprintf(f, "  Address: %p\n", crash_addr);
}
static void WriteRegisters(FILE* f, CONTEXT* ctx) {
    if (!ctx) return;
    fprintf(f, "\nRegisters:\n");
    fprintf(f, "  RIP: %p    RSP: %p    RBP: %p\n",
        (void*)ctx->Rip, (void*)ctx->Rsp, (void*)ctx->Rbp);
    fprintf(f, "  RAX: %p    RBX: %p    RCX: %p    RDX: %p\n",
        (void*)ctx->Rax, (void*)ctx->Rbx, (void*)ctx->Rcx, (void*)ctx->Rdx);
    fprintf(f, "  RSI: %p    RDI: %p\n",
        (void*)ctx->Rsi, (void*)ctx->Rdi);
    fprintf(f, "  R8:  %p    R9:  %p    R10: %p    R11: %p\n",
        (void*)ctx->R8, (void*)ctx->R9, (void*)ctx->R10, (void*)ctx->R11);
    fprintf(f, "  R12: %p    R13: %p    R14: %p    R15: %p\n",
        (void*)ctx->R12, (void*)ctx->R13, (void*)ctx->R14, (void*)ctx->R15);
}
#pragma endregion
#pragma region Stack Walk (x64 via ntdll)
typedef struct _UNWIND_HISTORY_TABLE_EX {
    ULONG Count;
    UCHAR LocalHint;
    UCHAR GlobalHint;
    UCHAR Search;
    UCHAR Once;
    ULONG64 LowPC[32];
    ULONG64 HighPC[32];
} UNWIND_HISTORY_TABLE_EX;
typedef PRUNTIME_FUNCTION (*RtlLookupFunctionEntryFn)(DWORD64, PDWORD64, UNWIND_HISTORY_TABLE_EX*);
typedef VOID (*RtlVirtualUnwindFn)(ULONG, DWORD64, DWORD64, PRUNTIME_FUNCTION, PCONTEXT, PVOID*, PDWORD64, PKNONVOLATILE_CONTEXT_POINTERS);
static RtlLookupFunctionEntryFn pRtlLookupFunctionEntry = nullptr;
static RtlVirtualUnwindFn pRtlVirtualUnwind = nullptr;
static void InitNtdllWalk() {
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    if (!ntdll) return;
    pRtlLookupFunctionEntry = (RtlLookupFunctionEntryFn)GetProcAddress(ntdll, "RtlLookupFunctionEntry");
    pRtlVirtualUnwind = (RtlVirtualUnwindFn)GetProcAddress(ntdll, "RtlVirtualUnwind");
}
static void WriteStackTrace(FILE* f, CONTEXT* ctx) {
    if (!pRtlLookupFunctionEntry || !pRtlVirtualUnwind) {
        fprintf(f, "\nStack trace: ntdll functions not resolved\n");
        return;
    }
    fprintf(f, "\nStack:\n");
    CONTEXT walk_ctx = *ctx;
    DWORD64 image_base;
    UNWIND_HISTORY_TABLE_EX history = {};
    for (int i = 0; i < 48; i++) {
        PRUNTIME_FUNCTION func_entry = pRtlLookupFunctionEntry(walk_ctx.Rip, &image_base, &history);
        if (!func_entry) {
            if (i == 0)
                fprintf(f, "  [%02d] ??? (leaf function)\n", i);
            break;
        }
        PVOID handler_data = nullptr;
        DWORD64 establisher_frame;
        pRtlVirtualUnwind(0, image_base, walk_ctx.Rip, func_entry, &walk_ctx,
                          &handler_data, &establisher_frame, nullptr);
        if (!walk_ctx.Rip) break;
        char modbuf[MAX_PATH];
        uintptr_t offset;
        ModuleFromAddr((void*)walk_ctx.Rip, modbuf, sizeof(modbuf), &offset);
        fprintf(f, "  [%02d] %s+0x%llX\n", i, modbuf, (unsigned long long)offset);
    }
}
#pragma endregion
#pragma region VEH Handler
static LONG CALLBACK VectoredHandler(PEXCEPTION_POINTERS ex) {
    if (SuppressCrashLog) return EXCEPTION_CONTINUE_SEARCH;
    if (g_InCrashHandler) return EXCEPTION_CONTINUE_SEARCH;
    g_InCrashHandler = true;
    DWORD code = ex->ExceptionRecord->ExceptionCode;
    switch (code) {
        case EXCEPTION_ACCESS_VIOLATION:
        case EXCEPTION_ILLEGAL_INSTRUCTION:
        case EXCEPTION_INT_DIVIDE_BY_ZERO:
        case EXCEPTION_STACK_OVERFLOW:
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
        case EXCEPTION_DATATYPE_MISALIGNMENT:
        case EXCEPTION_FLT_DIVIDE_BY_ZERO:
        case EXCEPTION_FLT_INVALID_OPERATION:
        case EXCEPTION_FLT_OVERFLOW:
        case EXCEPTION_FLT_STACK_CHECK:
        case EXCEPTION_PRIV_INSTRUCTION:
        case EXCEPTION_NONCONTINUABLE_EXCEPTION:
            break;
        default:
            g_InCrashHandler = false;
            return EXCEPTION_CONTINUE_SEARCH;
    }
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    char* last = strrchr(path, '\\');
    if (last) *last = 0;
    strcat_s(path, "\\core_crash.log");
    FILE* f = nullptr;
    fopen_s(&f, path, "w");
    if (!f) { g_InCrashHandler = false; return EXCEPTION_CONTINUE_SEARCH; }
    WriteHeader(f, ex);
    WriteRegisters(f, ex->ContextRecord);
    WriteStackTrace(f, ex->ContextRecord);
    fprintf(f, "\nLast Stage:   %s\n", StageStr(g_Stage));
    fprintf(f, "Last Hook:    %s\n", g_Hook);
    fprintf(f, "Last Func:    %s\n", g_Func);
    fprintf(f, "\n========================================\n");
    fclose(f);
    g_InCrashHandler = false;
    return EXCEPTION_CONTINUE_SEARCH;
}
#pragma endregion
#pragma region API
void Init() {
    if (g_VeHandle) return;
    InitNtdllWalk();
    g_VeHandle = AddVectoredExceptionHandler(1, VectoredHandler);
    Log(LogLevel::Info,"VEH: %s", g_VeHandle ? "installed" : "FAILED");
}
void Shutdown() {
    if (g_VeHandle) {
        RemoveVectoredExceptionHandler(g_VeHandle);
        g_VeHandle = nullptr;
    }
}
void SetStage(Stage s) {
    g_Stage = s;
}
const char* StageStr(Stage s) {
    switch (s) {
        case Stage::None:        return "None";
        case Stage::WaitModules: return "WaitModules";
        case Stage::MH_Init:     return "MH_Init";
        case Stage::SDK_Init:    return "SDK_Init";
        case Stage::Detours:     return "Detours";
        case Stage::Menu:        return "Menu";
        case Stage::D3D9:        return "D3D9";
        case Stage::CreateMove:  return "CreateMove";
        case Stage::Shutdown:    return "Shutdown";
    }
    return "???";
}
void SetHook(const char* name) {
    g_Hook = name ? name : "none";
}
void SetFunc(const char* name) {
    g_Func = name ? name : "none";
}
#pragma endregion
