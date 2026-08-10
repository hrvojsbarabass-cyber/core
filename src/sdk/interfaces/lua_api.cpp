#include <core/interfaces/lua.hpp>
#include <core/memory.hpp>
#include "../../console.hpp"
#include <Windows.h>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
namespace Lua {
    constexpr uintptr_t kLuaSharedVersionRva = 0x973A0;
    struct ILuaInterface {
        int          (*GetLuaInterfaceID)(void* self);
        const char*  (*GetLuaInterfaceName)(void* self);
        void*        (*GetLuaInterface)(void* self);
        lua_State*   (*GetLuaState)(void* self);
    };
    static bool         g_attempted = false;
    static lua_State*   g_state = nullptr;
    static bool         g_ready = false;
    static Api          g_api = {};
    static HMODULE      g_luaShared = nullptr;
    static void* GetProc(const char* name) {
        if (!g_luaShared) return nullptr;
        return reinterpret_cast<void*>(GetProcAddress(g_luaShared, name));
    }
    static void InitOnce() {
        if (g_attempted) return;
        g_attempted = true;
        g_luaShared = GetModuleHandleA("lua_shared.dll");
        if (!g_luaShared) {
            Log(LogLevel::Warn, "[lua] lua_shared.dll not loaded yet - Lua plane disabled");
            return;
        }
        const char* version_str =
            reinterpret_cast<const char*>(reinterpret_cast<uintptr_t>(g_luaShared) + kLuaSharedVersionRva);
        if (!Memory::IsValidPtr(reinterpret_cast<uintptr_t>(version_str)) ||
            std::strcmp(version_str, "LUASHARED003") != 0) {
            Log(LogLevel::Error,
                "[lua] LUASHARED003 string mismatch at base+0x%llX - Lua plane disabled",
                (unsigned long long)kLuaSharedVersionRva);
            return;
        }
        auto create_fn = reinterpret_cast<void* (*)(const char*, int*)>(GetProc("CreateInterface"));
        if (!create_fn) {
            Log(LogLevel::Error, "[lua] CreateInterface export missing - Lua plane disabled");
            return;
        }
        void* iface = nullptr;
        __try { iface = create_fn("LUASHARED003", nullptr); }
        __except (EXCEPTION_EXECUTE_HANDLER) { iface = nullptr; }
        if (!iface || !Memory::IsValidPtr(iface)) {
            Log(LogLevel::Error, "[lua] LUASHARED003 interface failed - Lua plane disabled");
            return;
        }
        ILuaInterface lua{};
        lua.GetLuaInterfaceID   = reinterpret_cast<decltype(lua.GetLuaInterfaceID)>(Memory::GetVFunc(iface, 0));
        lua.GetLuaInterfaceName = reinterpret_cast<decltype(lua.GetLuaInterfaceName)>(Memory::GetVFunc(iface, 1));
        lua.GetLuaState         = reinterpret_cast<decltype(lua.GetLuaState)>(Memory::GetVFunc(iface, 3));
        if (!lua.GetLuaState) {
            Log(LogLevel::Error, "[lua] GetLuaState slot invalid - Lua plane disabled");
            return;
        }
        const char* iface_name = nullptr;
        __try {
            if (lua.GetLuaInterfaceName) iface_name = lua.GetLuaInterfaceName(iface);
        } __except (EXCEPTION_EXECUTE_HANDLER) { iface_name = nullptr; }
        if (!iface_name || !Memory::IsValidPtr(reinterpret_cast<uintptr_t>(iface_name)) || !std::strlen(iface_name)) {
            Log(LogLevel::Error, "[lua] interface name slot invalid - Lua plane disabled");
            return;
        }
        lua_State* L = nullptr;
        __try { L = lua.GetLuaState(iface); }
        __except (EXCEPTION_EXECUTE_HANDLER) { L = nullptr; }
        if (!L || !Memory::IsValidPtr(L)) {
            Log(LogLevel::Error, "[lua] GetLuaState returned null state - Lua plane disabled");
            return;
        }
        g_api.lua_gettop       = reinterpret_cast<int    (*)(lua_State*)>(GetProc("lua_gettop"));
        g_api.lua_settop       = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_settop"));
        g_api.lua_pcall        = reinterpret_cast<int    (*)(lua_State*, int, int, int)>(GetProc("lua_pcall"));
        g_api.luaL_loadstring  = reinterpret_cast<int    (*)(lua_State*, const char*)>(GetProc("luaL_loadstring"));
        g_api.luaL_loadfile    = reinterpret_cast<int    (*)(lua_State*, const char*)>(GetProc("luaL_loadfile"));
        g_api.lua_tolstring    = reinterpret_cast<const char* (*)(lua_State*, int, size_t*)>(GetProc("lua_tolstring"));
        g_api.lua_type         = reinterpret_cast<int    (*)(lua_State*, int)>(GetProc("lua_type"));
        g_api.lua_typename     = reinterpret_cast<const char* (*)(lua_State*, int)>(GetProc("lua_typename"));
        g_api.lua_pushcclosure = reinterpret_cast<void   (*)(lua_State*, int (*)(lua_State*), int)>(GetProc("lua_pushcclosure"));
        g_api.lua_pushstring   = reinterpret_cast<void   (*)(lua_State*, const char*)>(GetProc("lua_pushstring"));
        g_api.lua_pushinteger  = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_pushinteger"));
        g_api.lua_pushboolean  = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_pushboolean"));
        g_api.lua_pushnil      = reinterpret_cast<void   (*)(lua_State*)>(GetProc("lua_pushnil"));
        g_api.lua_pushvalue    = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_pushvalue"));
        g_api.lua_getfield     = reinterpret_cast<void   (*)(lua_State*, int, const char*)>(GetProc("lua_getfield"));
        g_api.lua_setfield     = reinterpret_cast<void   (*)(lua_State*, int, const char*)>(GetProc("lua_setfield"));
        g_api.lua_settable     = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_settable"));
        g_api.lua_insert       = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_insert"));
        g_api.lua_remove       = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_remove"));
        g_api.lua_replace      = reinterpret_cast<void   (*)(lua_State*, int)>(GetProc("lua_replace"));
        if (!g_api.lua_gettop || !g_api.lua_pcall || !g_api.luaL_loadstring || !g_api.lua_settop) {
            Log(LogLevel::Error, "[lua] core LuaJIT exports missing - Lua plane disabled");
            return;
        }
        int top = -1;
        __try { top = g_api.lua_gettop(L); }
        __except (EXCEPTION_EXECUTE_HANDLER) { top = -1; }
        if (top < 0 || top > (1 << 24)) {
            Log(LogLevel::Error, "[lua] lua_gettop sanity check failed (top=%d) - Lua plane disabled", top);
            return;
        }
        g_state = L;
        g_ready = true;
        Log(LogLevel::Info, "[lua] bridge ready: state=%p iface='%s' top=%d",
                     L, iface_name, top);
    }
    lua_State* GetState() {
        InitOnce();
        return g_state;
    }
    bool Available() {
        InitOnce();
        return g_ready && g_state != nullptr;
    }
    bool RunString(const char* script, const char* name) {
        InitOnce();
        if (!g_ready || !g_state || !script || !*script) return false;
        if (!g_api.luaL_loadstring || !g_api.lua_pcall) return false;
        lua_State* L = g_state;
        int top = g_api.lua_gettop(L);
        int err = 0;
        __try {
            err = g_api.luaL_loadstring(L, script);
            if (err == 0) err = g_api.lua_pcall(L, 0, 0, 0);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            err = -1;
        }
        if (err != 0) {
            const char* msg = nullptr;
            __try {
                if (g_api.lua_tolstring && g_api.lua_gettop(L) > top) {
                    size_t len = 0;
                    msg = g_api.lua_tolstring(L, -1, &len);
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) { msg = nullptr; }
            Log(LogLevel::Error, "[lua] '%s' failed: %s", name, msg ? msg : "(unknown error)");
            __try { g_api.lua_settop(L, top); }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
            return false;
        }
        __try { g_api.lua_settop(L, top); }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return true;
    }
    bool RunFile(const char* path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) {
            Log(LogLevel::Error, "[lua] cannot open file: %s", path);
            return false;
        }
        std::ostringstream ss;
        ss << f.rdbuf();
        return RunString(ss.str().c_str(), path);
    }
    const Api& GetApi() {
        InitOnce();
        return g_api;
    }
}
