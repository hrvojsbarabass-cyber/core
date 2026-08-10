#pragma once
#include <cstddef>
struct lua_State;
namespace Lua {
    lua_State* GetState();
    bool Available();
    bool RunString(const char* script, const char* name = "core");
    bool RunFile(const char* path);
    struct Api {
        int          (*lua_gettop)(lua_State*);
        void         (*lua_settop)(lua_State*, int);
        int          (*lua_pcall)(lua_State*, int, int, int);
        int          (*luaL_loadstring)(lua_State*, const char*);
        int          (*luaL_loadfile)(lua_State*, const char*);
        const char*  (*lua_tolstring)(lua_State*, int, size_t*);
        int          (*lua_type)(lua_State*, int);
        const char*  (*lua_typename)(lua_State*, int);
        void         (*lua_pushcclosure)(lua_State*, int (*)(lua_State*), int);
        void         (*lua_pushstring)(lua_State*, const char*);
        void         (*lua_pushinteger)(lua_State*, int);
        void         (*lua_pushboolean)(lua_State*, int);
        void         (*lua_pushnil)(lua_State*);
        void         (*lua_pushvalue)(lua_State*, int);
        void         (*lua_getfield)(lua_State*, int, const char*);
        void         (*lua_setfield)(lua_State*, int, const char*);
        void         (*lua_settable)(lua_State*, int);
        void         (*lua_insert)(lua_State*, int);
        void         (*lua_remove)(lua_State*, int);
        void         (*lua_replace)(lua_State*, int);
    };
    const Api& GetApi();
}
