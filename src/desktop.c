#include <stdio.h>

#include "client.h"
#include "desktop.h"

void switch_desktop(xcb_connection_t *conn, int new_desktop) {
    if (new_desktop == current_desktop || new_desktop < 0 || new_desktop >= NUM_DESKTOPS)
        return;

    for (int i = 0; i < num_clients; i++) {
        if (clients[i].desktop == current_desktop) {
            xcb_unmap_window(conn, clients[i].win);
        } else if (clients[i].desktop == new_desktop) {
            xcb_map_window(conn, clients[i].win);
        }
    }
    current_desktop = new_desktop;
    printf("Switched to desktop %d\n", current_desktop + 1);
    fflush(stdout);
}
