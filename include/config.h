#ifndef CONFIG_H
#define CONFIG_H

#define NUM_DESKTOPS    4
#define MAX_CLIENTS     64
#define MAX_AUTOSTART   16
#define MAX_KEYS        64

#include <stdint.h>
#include <xcb/xcb.h>
#include <xcb/xcb_keysyms.h>

typedef enum {
  ACT_NONE = 0,
  ACT_SPAWN,
  ACT_KILL_CLIENT,
  ACT_MINIMIZE_CLIENT,
  ACT_MAXIMIZE_CLIENT,
  ACT_SWITCH_DESKTOP,
  ACT_SENDTO_DESKTOP,
} Action;

typedef struct {
  uint16_t      mod;
  xcb_keysym_t  key;
  Action        action;
  char          cmd[128];
  int           arg;
} KeyBind;

typedef struct {
  char    autostart[MAX_AUTOSTART][256];
  int     num_autostart;
  KeyBind keys[MAX_KEYS];
  int     num_keys;
} Config;

extern Config cfg;

void config_load(const char *path);

#endif
