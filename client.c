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

Client *find_client(xcb_window_t win) {
    for (int i = 0; i < num_clients; i++) {
        if (clients[i].win == win) return &clients[i];
    }
    return NULL;
}
