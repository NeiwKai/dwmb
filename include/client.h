#ifndef CLIENT_H
#define CLIENT_H

#include <xcb/xcb.h>
#include <xcb/xcb_ewmh.h>
#include <stdint.h>
#include "config.h"

typedef struct {
    xcb_window_t win;
    int desktop;
    int minimized;
    int fullscreen;
    int maximized;
    int16_t orig_x, orig_y;
    uint16_t orig_w, orig_h;
} Client;

extern Client clients[MAX_CLIENTS];
extern int num_clients;
extern int current_desktop;

void add_client(xcb_window_t win, int desktop);

void remove_client(xcb_window_t win);

void update_client_list(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh);

Client *find_client(xcb_window_t win);

void set_client_minimized(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh, Client *c, int minimize);

void set_client_fullscreen(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh, xcb_screen_t *screen, Client *c, int fs);

void set_client_maximized(xcb_connection_t *conn, xcb_ewmh_connection_t *emwh, xcb_screen_t *screen, xcb_window_t dock_win, Client *c, int max);

#endif
