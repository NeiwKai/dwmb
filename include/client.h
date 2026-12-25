#ifndef CLIENT_H
#define CLIENT_H

#include <xcb/xcb.h>
#include <xcb/xcb_ewmh.h>
#include "config.h"

typedef struct {
    xcb_window_t win;
    int desktop;
} Client;

extern Client clients[MAX_CLIENTS];
extern int num_clients;

void add_client(xcb_window_t win, int desktop);

void remove_client(xcb_window_t win);

void update_client_list(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh);

Client *find_client(xcb_window_t win);

#endif
