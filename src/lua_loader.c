#include <stdio.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include "lua_loader.h"

/* A C function exposed to Lua */
static int l_wm_log(lua_State *L) {
    const char *msg = luaL_checkstring(L, 1); /* read 1st arg */
    printf("[lua] %s\n", msg);
    return 0; /* number of return values pushed to Lua */
}

void load_lua_config(const char *path) {
    lua_State *L = luaL_newstate();
    luaL_openlibs(L);

    /* Expose C function as global `wm_log` in Lua */
    lua_register(L, "wm_log", l_wm_log);

    /* Load and execute config.lua */
    if (luaL_dofile(L, path) != LUA_OK) {
        fprintf(stderr, "lua error: %s\n", lua_tostring(L, -1));
        lua_pop(L, 1);
        lua_close(L);
        return;
    }

    /* Read a global integer */
    lua_getglobal(L, "border_width");
    if (lua_isinteger(L, -1)) {
        int bw = (int)lua_tointeger(L, -1);
        printf("border_width = %d\n", bw);
    }
    lua_pop(L, 1);

    /* Read a global string */
    lua_getglobal(L, "terminal");
    if (lua_isstring(L, -1)) {
        const char *term = lua_tostring(L, -1);
        printf("terminal = %s\n", term);
    }
    lua_pop(L, 1);

    /* Call a Lua function */
    lua_getglobal(L, "on_startup");
    if (lua_isfunction(L, -1)) {
        if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
            fprintf(stderr, "lua error: %s\n", lua_tostring(L, -1));
            lua_pop(L, 1);
        }
    } else {
        lua_pop(L, 1);
    }

    lua_close(L); /* omit if you keep L alive for runtime keybind callbacks */
}

