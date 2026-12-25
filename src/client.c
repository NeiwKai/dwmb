#include <xcb/xcb.h>
#include "client.h"


void add_client(xcb_window_t win, int desktop) {
    for (int i = 0; i < num_clients; i++) {
        if (clients[i].win == win) return;
    }
    if (num_clients < MAX_CLIENTS) {
        clients[num_clients++] = (Client){ .win = win, .desktop = desktop };
    }
}

void remove_client(xcb_window_t win) {
    for (int i = 0; i < num_clients; i++) {
        if (clients[i].win == win) {
            clients[i] = clients[--num_clients];
            return;
        }
    }
}

void update_client_list(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh) {
    xcb_window_t list[MAX_CLIENTS];
    for (int i = 0; i < num_clients; i++) {
        list[i] = clients[i].win;
    }
    xcb_ewmh_set_client_list(ewmh, 0, num_clients, list);
    xcb_flush(conn);
}

Client *find_client(xcb_window_t win) {
    for (int i = 0; i < num_clients; i++) {
        if (clients[i].win == win) return &clients[i];
    }
    return NULL;
}
