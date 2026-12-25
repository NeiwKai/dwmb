#include "config.h"
#include <stdio.h>
#include <string.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <X11/keysym.h>

// Lookup helper function (turn string keymap into keysyms)
static uint16_t parse_mod(const char *s) {
    uint16_t mask = 0;
    if (strstr(s, "alt"))   mask |= XCB_MOD_MASK_1;
    if (strstr(s, "super")) mask |= XCB_MOD_MASK_4;
    if (strstr(s, "ctrl"))  mask |= XCB_MOD_MASK_CONTROL;
    if (strstr(s, "shift")) mask |= XCB_MOD_MASK_SHIFT;
    return mask;
}

static xcb_keysym_t parse_key(const char *s) {
    /* Single printable ASCII character: "t" -> 't', "1" -> '1', etc. */
    if (s[0] != '\0' && s[1] == '\0')
        return (xcb_keysym_t)(unsigned char)s[0];

    /* Named keys lookup table */
    if (strcmp(s, "Return") == 0) return XK_Return;
    if (strcmp(s, "Tab")    == 0) return XK_Tab;
    if (strcmp(s, "Escape") == 0) return XK_Escape;
    if (strcmp(s, "space")  == 0) return XK_space;
    return XK_VoidSymbol;
}

static Action parse_action(const char *s) {
    if (strcmp(s, "spawn")              == 0) return ACT_SPAWN;
    if (strcmp(s, "kill_client")        == 0) return ACT_KILL_CLIENT;
    if (strcmp(s, "minimize_client")    == 0) return ACT_MINIMIZE_CLIENT;
    if (strcmp(s, "maximize_client")    == 0) return ACT_MAXIMIZE_CLIENT;
    if (strcmp(s, "switch_desktop")     == 0) return ACT_SWITCH_DESKTOP;
    if (strcmp(s, "sendto_desktop")     == 0) return ACT_SENDTO_DESKTOP;
    return ACT_NONE;
}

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
                char mod_str[32], key_str[32], act_str[32];

                get_field_str(L, "mod",    mod_str,    sizeof(mod_str));
                get_field_str(L, "key",    key_str,    sizeof(key_str));
                get_field_str(L, "action", act_str, sizeof(act_str));
                get_field_str(L, "cmd",    kb->cmd,    sizeof(kb->cmd));

                kb->mod = parse_mod(mod_str);
                kb->key = parse_key(key_str);
                kb->action = parse_action(act_str);
                kb->arg = get_field_int(L, "arg", 0);
            }
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);

    lua_close(L);
}
