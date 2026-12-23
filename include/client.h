#ifndef CLIENT_H
#define CLIENT_H

#include <xcb/xcb.h>
#include "config.h"

typedef struct {
    xcb_window_t win;
    int desktop;
} Client;

extern Client clients[MAX_CLIENTS];
extern int num_clients;

void add_client(xcb_window_t win, int desktop);

void remove_client(xcb_window_t win);

Client *find_client(xcb_window_t win);

#endif
