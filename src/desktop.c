#include <stdio.h>

#include <xcb/xcb_ewmh.h>
#include "client.h"
#include "desktop.h"

void switch_desktop(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh, int new_desktop) {
    if (new_desktop == current_desktop || new_desktop < 0 || new_desktop >= NUM_DESKTOPS)
        return;
    
    current_desktop = new_desktop;

    for (int i = 0; i < num_clients; i++) {
        if (clients[i].desktop == current_desktop && !clients[i].minimized) {
            xcb_map_window(conn, clients[i].win);
        } else {
            xcb_unmap_window(conn, clients[i].win);
        }
    }

    xcb_ewmh_set_current_desktop(ewmh, 0, current_desktop);
    xcb_flush(conn);
}

// void sendto_desktop(xcb_connection_t *conn, xcb_key_press_event_t *e, int dst_desktop) {
//   Client *c = find_client(e->child);
//   if (c && c->desktop != dst_desktop) {
//     c->desktop = dst_desktop;
//     xcb_unmap_window(conn, c->win);
//   }
// }
void sendto_desktop(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh,
                    xcb_key_press_event_t *e, int dst_desktop) {
    Client *c = find_client(e->child);
    if (c && c->desktop != dst_desktop) {
        c->desktop = dst_desktop;
        xcb_ewmh_set_wm_desktop(ewmh, c->win, dst_desktop);
        if (dst_desktop != current_desktop) {
            xcb_unmap_window(conn, c->win);
        }
        xcb_flush(conn);
    }
}
