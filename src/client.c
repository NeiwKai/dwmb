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

void set_client_minimized(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh, Client *c, int minimize) {
    c->minimized = minimize;
    if (minimize) {
        xcb_unmap_window(conn, c->win);
        xcb_atom_t state = ewmh->_NET_WM_STATE_HIDDEN;
        xcb_ewmh_set_wm_state(ewmh, c->win, 1, &state);
    } else {
        xcb_ewmh_set_wm_state(ewmh, c->win, 0, NULL);
        if (c->desktop == current_desktop) {
            xcb_map_window(conn, c->win);
            xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, c->win, XCB_CURRENT_TIME);
            xcb_ewmh_set_active_window(ewmh, 0, c->win);
        }
    }
    xcb_flush(conn);
}

void set_client_fullscreen(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh, xcb_screen_t *screen, Client *c, int fs) {
    if (c->fullscreen == fs) return;
    c->fullscreen = fs;

    if (fs) {
        /* Save current geometry */
        xcb_get_geometry_reply_t *g = xcb_get_geometry_reply(conn, xcb_get_geometry(conn, c->win), NULL);
        if (g) {
            c->orig_x = g->x;
            c->orig_y = g->y;
            c->orig_w = g->width;
            c->orig_h = g->height;
            free(g);
        }

        uint32_t vals[] = { 0, 0, screen->width_in_pixels, screen->height_in_pixels, 0 };
        xcb_configure_window(conn, c->win,
                             XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
                             XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT |
                             XCB_CONFIG_WINDOW_BORDER_WIDTH, vals);

        uint32_t stack[] = { XCB_STACK_MODE_ABOVE };
        xcb_configure_window(conn, c->win, XCB_CONFIG_WINDOW_STACK_MODE, stack);

        xcb_atom_t state = ewmh->_NET_WM_STATE_FULLSCREEN;
        xcb_ewmh_set_wm_state(ewmh, c->win, 1, &state);
    } else {
        uint32_t vals[] = { c->orig_x, c->orig_y, c->orig_w, c->orig_h };
        xcb_configure_window(conn, c->win,
                             XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
                             XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals);

        xcb_ewmh_set_wm_state(ewmh, c->win, 0, NULL);
    }
    xcb_flush(conn);
}

void set_client_maximized(xcb_connection_t *conn, xcb_ewmh_connection_t *ewmh,
                          xcb_screen_t *screen, xcb_window_t dock_win, Client *c, int max) {
    if (c->maximized == max) return;
    c->maximized = max;

    if (max) {
        xcb_get_geometry_reply_t *g = xcb_get_geometry_reply(conn, xcb_get_geometry(conn, c->win), NULL);
        if (g) {
            c->orig_x = g->x;
            c->orig_y = g->y;
            c->orig_w = g->width;
            c->orig_h = g->height;
            free(g);
        }

        uint32_t left = 0, right = 0, top = 0, bottom = 0;

        if (dock_win != XCB_NONE) {
            xcb_ewmh_wm_strut_partial_t strut;
            if (xcb_ewmh_get_wm_strut_partial_reply(ewmh,
                    xcb_ewmh_get_wm_strut_partial(ewmh, dock_win), &strut, NULL)) {
                left   = strut.left;
                right  = strut.right;
                top    = strut.top;
                bottom = strut.bottom;
            }
        }

        uint32_t vals[] = {
            left,
            top,
            screen->width_in_pixels - left - right,
            screen->height_in_pixels - top - bottom
        };
        xcb_configure_window(conn, c->win,
                             XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
                             XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals);

        xcb_atom_t states[] = {
            ewmh->_NET_WM_STATE_MAXIMIZED_VERT,
            ewmh->_NET_WM_STATE_MAXIMIZED_HORZ,
        };
        xcb_ewmh_set_wm_state(ewmh, c->win, 2, states);
    } else {
        uint32_t vals[] = { c->orig_x, c->orig_y, c->orig_w, c->orig_h };
        xcb_configure_window(conn, c->win,
                             XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
                             XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals);

        xcb_ewmh_set_wm_state(ewmh, c->win, 0, NULL);
    }
    xcb_flush(conn);
}
