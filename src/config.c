#include "config.h"
#include <stdio.h>
#include <string.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

Config cfg;

static int get_int(lua_State *L, const char *name, int fallback) {
    lua_getglobal(L, name);
    int val = lua_isinteger(L, -1) ? (int)lua_tointeger(L, -1) : fallback;
    lua_pop(L, 1);
    return val;
}

static void get_field_str(lua_State *L, const char *field, char *dst, size_t len) {
    lua_getfield(L, -1, field);
    if (lua_isstring(L, -1))
        snprintf(dst, len, "%s", lua_tostring(L, -1));
    else
        dst[0] = '\0';
    lua_pop(L, 1);
}

static int get_field_int(lua_State *L, const char *field, int fallback) {
    lua_getfield(L, -1, field);
    int val = lua_isinteger(L, -1) ? (int)lua_tointeger(L, -1) : fallback;
    lua_pop(L, 1);
    return val;
}

void config_load(const char *path) {
    /* Defaults if config.lua is missing or omits a field */
    memset(&cfg, 0, sizeof(cfg));
    // cfg.border_width  = 1;
    // cfg.border_active = 0xaa4400;
    // cfg.border_normal = 0x444444;
    // cfg.num_desktops  = 4;

    lua_State *L = luaL_newstate();
    luaL_openlibs(L);

    if (luaL_dofile(L, path) != LUA_OK) {
        fprintf(stderr, "dwmb: lua error: %s\n", lua_tostring(L, -1));
        lua_pop(L, 1);
        lua_close(L);
        return;
    }

    // cfg.border_width  = get_int(L, "border_width",  cfg.border_width);
    // cfg.border_active = (uint32_t)get_int(L, "border_active", (int)cfg.border_active);
    // cfg.border_normal = (uint32_t)get_int(L, "border_normal", (int)cfg.border_normal);
    // cfg.num_desktops  = get_int(L, "num_desktops",  cfg.num_desktops);

    /* Read autostart array */
    lua_getglobal(L, "autostart");
    if (lua_istable(L, -1)) {
        int n = (int)lua_rawlen(L, -1);
        for (int i = 1; i <= n && cfg.num_autostart < MAX_AUTOSTART; i++) {
            lua_rawgeti(L, -1, i);
            if (lua_isstring(L, -1)) {
                snprintf(cfg.autostart[cfg.num_autostart++],
                         sizeof(cfg.autostart[0]), "%s", lua_tostring(L, -1));
            }
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);

    /* Read keys array of tables */
    lua_getglobal(L, "keys");
    if (lua_istable(L, -1)) {
        int n = (int)lua_rawlen(L, -1);
        for (int i = 1; i <= n && cfg.num_keys < MAX_KEYS; i++) {
            lua_rawgeti(L, -1, i);
            if (lua_istable(L, -1)) {
                KeyBind *kb = &cfg.keys[cfg.num_keys++];
                get_field_str(L, "mod",    kb->mod,    sizeof(kb->mod));
                get_field_str(L, "key",    kb->key,    sizeof(kb->key));
                get_field_str(L, "action", kb->action, sizeof(kb->action));
                get_field_str(L, "cmd",    kb->cmd,    sizeof(kb->cmd));
                kb->arg = get_field_int(L, "arg", 0);
            }
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);

    lua_close(L);
}
