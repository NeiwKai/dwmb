#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>


static int l_wm_log(lua_State *L);

void load_lua_config(const char *path);
