#ifndef CONFIG_H
#define CONFIG_H

#define NUM_DESKTOPS    4
#define MAX_CLIENTS     64
#define MAX_AUTOSTART   16
#define MAX_KEYS        64

#include <stdint.h>

typedef struct {
  char  mod[32];
  char  key[32];
  char  action[32];
  char  cmd[128];
  int   arg;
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
