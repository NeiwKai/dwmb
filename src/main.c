#include <xcb/xcb.h>
#include <xcb/xcb_keysyms.h>
#include <xcb/xcb_cursor.h>
#include <xcb/xcb_ewmh.h>
#include <X11/keysym.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>

#include "config.h"
#include "client.h"
#include "desktop.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))

Client clients[MAX_CLIENTS];
int num_clients = 0;
int current_desktop = 0;

/* Helper function */
static void raise_client_keep_dock(xcb_connection_t *conn, xcb_window_t win, xcb_window_t dock_win, int is_fullscreen) {
    uint32_t stack[] = { XCB_STACK_MODE_ABOVE };
    xcb_configure_window(conn, win, XCB_CONFIG_WINDOW_STACK_MODE, stack);
    if (dock_win != XCB_NONE && !is_fullscreen) {
        xcb_configure_window(conn, dock_win, XCB_CONFIG_WINDOW_STACK_MODE, stack);
    }
}

int main(void) {
    xcb_connection_t *conn = xcb_connect(NULL, NULL);
    if (xcb_connection_has_error(conn)) {
        fprintf(stderr, "Failed to connect to X server\n");
        return 1;
    }

    xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(conn)).data;
    xcb_window_t root = screen->root;

    // 1. Claim WM role
    uint32_t root_mask = XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT |
                         XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY |
                         XCB_EVENT_MASK_BUTTON_PRESS;
    xcb_void_cookie_t cookie = xcb_change_window_attributes_checked(
        conn, root, XCB_CW_EVENT_MASK, &root_mask);

    if (xcb_request_check(conn, cookie) != NULL) {
        fprintf(stderr, "Another window manager is already running!\n");
        xcb_disconnect(conn);
        return 1;
    }

    // 2. Initialize EWMH atoms and ICCCM WM_CHANGE_STATE
    xcb_ewmh_connection_t ewmh;
    xcb_intern_atom_cookie_t *ewmh_cookies = xcb_ewmh_init_atoms(conn, &ewmh);
    if (!xcb_ewmh_init_atoms_replies(&ewmh, ewmh_cookies, NULL)) {
        fprintf(stderr, "Failed to initialize EWMH atoms\n");
    }

    xcb_atom_t wm_change_state = XCB_NONE;
    xcb_intern_atom_cookie_t ac = xcb_intern_atom(conn, 0, 15, "WM_CHANGE_STATE");
    xcb_intern_atom_reply_t *ar = xcb_intern_atom_reply(conn, ac, NULL);
    if (ar) {
        wm_change_state = ar->atom;
        free(ar);
    }

    xcb_atom_t supported[] = {
        ewmh._NET_SUPPORTED,
        ewmh._NET_NUMBER_OF_DESKTOPS,
        ewmh._NET_CURRENT_DESKTOP,
        ewmh._NET_CLIENT_LIST,
        ewmh._NET_ACTIVE_WINDOW,
        ewmh._NET_WM_DESKTOP,
        ewmh._NET_WM_WINDOW_TYPE,
        ewmh._NET_WM_WINDOW_TYPE_DOCK,
        ewmh._NET_WM_STATE,
        ewmh._NET_WM_STATE_FULLSCREEN,
        ewmh._NET_WM_STATE_MAXIMIZED_VERT,
        ewmh._NET_WM_STATE_MAXIMIZED_HORZ,
        ewmh._NET_WM_STATE_HIDDEN,
        ewmh._NET_CLOSE_WINDOW,
    };

    xcb_ewmh_set_supported(&ewmh, 0, sizeof(supported) / sizeof(supported[0]), supported);
    xcb_ewmh_set_number_of_desktops(&ewmh, 0, NUM_DESKTOPS);
    xcb_ewmh_set_current_desktop(&ewmh, 0, current_desktop);
    update_client_list(conn, &ewmh);

    // 3. Set default left_ptr cursor using xcb-cursor
    xcb_cursor_context_t *ctx;
    if (xcb_cursor_context_new(conn, screen, &ctx) >= 0) {
        xcb_cursor_t cursor = xcb_cursor_load_cursor(ctx, "left_ptr");
        if (cursor != XCB_CURSOR_NONE) {
            uint32_t cursor_val[] = { cursor };
            xcb_change_window_attributes(conn, root, XCB_CW_CURSOR, cursor_val);
        }
        xcb_cursor_context_free(ctx);
    }

    // 4. Reap child processes and load config + autostart
    signal(SIGCHLD, SIG_IGN);
    // config_load("src/config.lua");
    char config_path[512];
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");

    if (xdg && xdg[0] != '\0') {
        snprintf(config_path, sizeof(config_path), "%s/dwmb/config.lua", xdg);
    } else if (home && home[0] != '\0') {
        snprintf(config_path, sizeof(config_path), "%s/.config/dwmb/config.lua", home);
    } else {
        snprintf(config_path, sizeof(config_path), "src/config.lua");
    }

    /* Fallback to repo config during development if the user config doesn't exist */
    if (access(config_path, R_OK) == 0) {
        printf("Use the holy .config path\n");
        config_load(config_path);
    } else {
        printf("Fall back to src/config.lua\n");
        config_load("src/config.lua");
    }

    for (int i = 0; i < cfg.num_autostart; i++) {
        if (fork() == 0) {
            setsid();
            execl("/bin/sh", "sh", "-c", cfg.autostart[i], (char *)NULL);
            _exit(1);
        }
    }

    // 5. Allocate keysyms table and grab keys
    xcb_key_symbols_t *syms = xcb_key_symbols_alloc(conn);
    uint16_t numlock_mask = XCB_MOD_MASK_2;
    uint16_t ign_mods[] = {
        0,
        numlock_mask,
        XCB_MOD_MASK_LOCK,
        numlock_mask | XCB_MOD_MASK_LOCK
    };

    for (int i = 0; i < cfg.num_keys; i++) {
        xcb_keycode_t *keycodes = xcb_key_symbols_get_keycode(syms, cfg.keys[i].key);
        if (!keycodes) continue;
        for (int j = 0; keycodes[j] != XCB_NO_SYMBOL; j++) {
            for (int l = 0; l < 4; l++) {
                xcb_grab_key(conn, 0, screen->root,
                             cfg.keys[i].mod | ign_mods[l],
                             keycodes[j],
                             XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC);
            }
        }
        free(keycodes);
    }

    // 6. Grab Alt + Left/Right click for move/resize
    for (int m = 0; m < 4; m++) {
        xcb_grab_button(conn, 0, root,
                        XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION,
                        XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC,
                        root, XCB_NONE, XCB_BUTTON_INDEX_1, XCB_MOD_MASK_1 | ign_mods[m]);
        xcb_grab_button(conn, 0, root,
                        XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION,
                        XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC,
                        root, XCB_NONE, XCB_BUTTON_INDEX_3, XCB_MOD_MASK_1 | ign_mods[m]);
    }

    xcb_flush(conn);

    xcb_window_t active_win = XCB_NONE;
    xcb_window_t dock_win = XCB_NONE;
    int16_t start_x = 0, start_y = 0, win_x = 0, win_y = 0;
    uint16_t win_w = 0, win_h = 0;
    uint8_t button = 0;

    xcb_generic_event_t *ev;
    while ((ev = xcb_wait_for_event(conn)) != NULL) {
        switch (ev->response_type & ~0x80) {
            case XCB_MAP_REQUEST: {
                xcb_map_request_event_t *e = (xcb_map_request_event_t *)ev;

                xcb_ewmh_get_atoms_reply_t type;
                if (xcb_ewmh_get_wm_window_type_reply(&ewmh,
                        xcb_ewmh_get_wm_window_type(&ewmh, e->window), &type, NULL)) {
                    int is_dock = 0;
                    for (uint32_t i = 0; i < type.atoms_len; i++) {
                        if (type.atoms[i] == ewmh._NET_WM_WINDOW_TYPE_DOCK) {
                            is_dock = 1;
                            break;
                        }
                    }
                    xcb_ewmh_get_atoms_reply_wipe(&type);
                    if (is_dock) {
                        dock_win = e->window;
                        xcb_map_window(conn, e->window);
                        uint32_t stack[] = { XCB_STACK_MODE_ABOVE };
                        xcb_configure_window(conn, e->window, XCB_CONFIG_WINDOW_STACK_MODE, stack);
                        break;
                    }
                }

                add_client(e->window, current_desktop);
                xcb_ewmh_set_wm_desktop(&ewmh, e->window, current_desktop);
                update_client_list(conn, &ewmh);

                for (int m = 0; m < 4; m++) {
                    xcb_grab_button(conn, 0, e->window,
                                    XCB_EVENT_MASK_BUTTON_PRESS,
                                    XCB_GRAB_MODE_SYNC, XCB_GRAB_MODE_ASYNC,
                                    XCB_NONE, XCB_NONE, XCB_BUTTON_INDEX_1,
                                    ign_mods[m]);
                }

                xcb_map_window(conn, e->window);
                xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, e->window, XCB_CURRENT_TIME);
                xcb_ewmh_set_active_window(&ewmh, 0, e->window);
                break;
            }

            case XCB_DESTROY_NOTIFY: {
                xcb_destroy_notify_event_t *e = (xcb_destroy_notify_event_t *)ev;
                remove_client(e->window);
                update_client_list(conn, &ewmh);
                break;
            }

            case XCB_CONFIGURE_REQUEST: {
                xcb_configure_request_event_t *e = (xcb_configure_request_event_t *)ev;
                Client *c = find_client(e->window);
                if (c && (c->fullscreen || c->maximized)) break;
                uint32_t values[7];
                int i = 0;
                if (e->value_mask & XCB_CONFIG_WINDOW_X)            values[i++] = e->x;
                if (e->value_mask & XCB_CONFIG_WINDOW_Y)            values[i++] = e->y;
                if (e->value_mask & XCB_CONFIG_WINDOW_WIDTH)        values[i++] = e->width;
                if (e->value_mask & XCB_CONFIG_WINDOW_HEIGHT)       values[i++] = e->height;
                if (e->value_mask & XCB_CONFIG_WINDOW_BORDER_WIDTH) values[i++] = e->border_width;
                if (e->value_mask & XCB_CONFIG_WINDOW_SIBLING)      values[i++] = e->sibling;
                if (e->value_mask & XCB_CONFIG_WINDOW_STACK_MODE)   values[i++] = e->stack_mode;
                xcb_configure_window(conn, e->window, e->value_mask, values);
                break;
            }

            case XCB_KEY_PRESS: {
                xcb_key_press_event_t *e = (xcb_key_press_event_t *)ev;
                xcb_keysym_t sym = xcb_key_symbols_get_keysym(syms, e->detail, 0);
                uint16_t clean_state = e->state & ~(XCB_MOD_MASK_LOCK | XCB_MOD_MASK_2);

                for (int i = 0; i < cfg.num_keys; i++) {
                    KeyBind *kb = &cfg.keys[i];
                    if (sym == kb->key && clean_state == kb->mod) {
                        switch (kb->action) {
                            case ACT_SPAWN:
                                if (fork() == 0) {
                                    setsid();
                                    execl("/bin/sh", "sh", "-c", kb->cmd, (char *)NULL);
                                    _exit(1);
                                }
                                break;
                            case ACT_KILL_CLIENT: {
                                xcb_get_input_focus_reply_t *r = xcb_get_input_focus_reply(
                                    conn, xcb_get_input_focus(conn), NULL);
                                if (r) {
                                    if (r->focus != XCB_NONE &&
                                        r->focus != screen->root &&
                                        r->focus != XCB_INPUT_FOCUS_POINTER_ROOT) {
                                        xcb_kill_client(conn, r->focus);
                                    }
                                    free(r);
                                }
                                break;
                            }
                            case ACT_MINIMIZE_CLIENT: {
                                printf("ACT_MINIMIZE_CLIENT!\n");
                                xcb_get_input_focus_reply_t *r = xcb_get_input_focus_reply(
                                    conn, xcb_get_input_focus(conn), NULL);
                                if (r) {
                                  if (r->focus != XCB_NONE &&
                                      r->focus != screen->root &&
                                      r->focus != XCB_INPUT_FOCUS_POINTER_ROOT) {
                                      Client *c = find_client(r->focus);
                                      if (c) {
                                        set_client_minimized(conn, &ewmh, c, !c->minimized);
                                      }
                                  }
                                  free(r);
                                }
                                break;
                            }
                            case ACT_MAXIMIZE_CLIENT: {
                                printf("ACT_MAXIMIZE_CLIENT!\n");
                                xcb_get_input_focus_reply_t *r = xcb_get_input_focus_reply(
                                    conn, xcb_get_input_focus(conn), NULL);
                                if (r) {
                                  if (r->focus != XCB_NONE &&
                                      r->focus != screen->root &&
                                      r->focus != XCB_INPUT_FOCUS_POINTER_ROOT) {
                                      Client *c = find_client(r->focus);
                                      if (c) {
                                        set_client_maximized(conn, &ewmh, screen, dock_win, c, !c->maximized);
                                      }
                                  }
                                  free(r);
                                }
                                break;
                            }
                            case ACT_SWITCH_DESKTOP:
                                switch_desktop(conn, &ewmh, kb->arg);
                                break;
                            case ACT_SENDTO_DESKTOP:
                                sendto_desktop(conn, &ewmh, e, kb->arg);
                                break;
                            default:
                                break;
                        }
                        xcb_flush(conn);
                        break;
                    }
                }
                break;
            }

            case XCB_BUTTON_PRESS: {
                xcb_button_press_event_t *e = (xcb_button_press_event_t *)ev;
                uint16_t clean_state = e->state & ~(XCB_MOD_MASK_LOCK | XCB_MOD_MASK_2);

                if (clean_state == XCB_MOD_MASK_1 && e->child != XCB_NONE && e->child != dock_win) {
                    /* Alt + Left/Right click: start move/resize drag */
                    active_win = e->child;
                    button = e->detail;
                    start_x = e->root_x;
                    start_y = e->root_y;

                    Client *c = find_client(active_win);
                    raise_client_keep_dock(conn, active_win, dock_win, c && c->fullscreen);

                    xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, active_win, XCB_CURRENT_TIME);
                    xcb_ewmh_set_active_window(&ewmh, 0, active_win);

                    // uint32_t stack[] = { XCB_STACK_MODE_ABOVE };
                    // xcb_configure_window(conn, active_win, XCB_CONFIG_WINDOW_STACK_MODE, stack);

                    xcb_get_geometry_reply_t *geom = xcb_get_geometry_reply(
                        conn, xcb_get_geometry(conn, active_win), NULL);
                    if (geom) {
                        win_x = geom->x;
                        win_y = geom->y;
                        win_w = geom->width;
                        win_h = geom->height;
                        free(geom);
                    }
                } else if (clean_state == 0 && e->detail == XCB_BUTTON_INDEX_1) {
                    /* Plain left click: raise + focus, then forward click to the app */
                    xcb_window_t target = (e->event != root) ? e->event : e->child;
                    if (target != XCB_NONE) {
                        uint32_t stack[] = { XCB_STACK_MODE_ABOVE };
                        xcb_configure_window(conn, target, XCB_CONFIG_WINDOW_STACK_MODE, stack);
                        xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, target, XCB_CURRENT_TIME);
                        xcb_ewmh_set_active_window(&ewmh, 0, target);
                    } else {
                        xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, root, XCB_CURRENT_TIME);
                        xcb_ewmh_set_active_window(&ewmh, 0, XCB_NONE);
                    }
                    xcb_allow_events(conn, XCB_ALLOW_REPLAY_POINTER, e->time);
                }
                break;
            }

            case XCB_MOTION_NOTIFY: {
                Client *c = find_client(active_win);
                if (c && (c->fullscreen || c->maximized)) break;

                xcb_motion_notify_event_t *e = (xcb_motion_notify_event_t *)ev;
                if (active_win != XCB_NONE) {
                    int dx = e->root_x - start_x;
                    int dy = e->root_y - start_y;
                    if (button == XCB_BUTTON_INDEX_1) {
                        uint32_t vals[] = { win_x + dx, win_y + dy };
                        xcb_configure_window(conn, active_win,
                                             XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y, vals);
                    } else if (button == XCB_BUTTON_INDEX_3) {
                        uint32_t vals[] = { MAX(10, win_w + dx), MAX(10, win_h + dy) };
                        xcb_configure_window(conn, active_win,
                                             XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, vals);
                    }
                }
                break;
            }

            case XCB_BUTTON_RELEASE:
                active_win = XCB_NONE;
                break;

            case XCB_CLIENT_MESSAGE: {
                xcb_client_message_event_t *e = (xcb_client_message_event_t *)ev;
                Client *c = find_client(e->window);
                printf("MSG win=0x%x type=%u (ACT=%u ST=%u WM_CS=%u) d0=%u d1=%u min=%d\n",
                       e->window, e->type,
                       ewmh._NET_ACTIVE_WINDOW, ewmh._NET_WM_STATE, wm_change_state,
                       e->data.data32[0], e->data.data32[1], c ? c->minimized : -1);

                if (e->type == ewmh._NET_CURRENT_DESKTOP) {
                    switch_desktop(conn, &ewmh, e->data.data32[0]);
                } else if (e->type == ewmh._NET_ACTIVE_WINDOW && c) {
                    if (c->desktop != current_desktop) {
                        switch_desktop(conn, &ewmh, c->desktop);
                    }
                    if (c->minimized) {
                        set_client_minimized(conn, &ewmh, c, 0);
                    }
                    uint32_t stack[] = { XCB_STACK_MODE_ABOVE };
                    xcb_configure_window(conn, c->win, XCB_CONFIG_WINDOW_STACK_MODE, stack);
                    xcb_set_input_focus(conn, XCB_INPUT_FOCUS_POINTER_ROOT, c->win, XCB_CURRENT_TIME);
                    xcb_ewmh_set_active_window(&ewmh, 0, c->win);
                } else if (e->type == ewmh._NET_WM_STATE && c) {
                    uint32_t action = e->data.data32[0]; /* 0=remove, 1=add, 2=toggle */
                    xcb_atom_t prop1 = e->data.data32[1];
                    xcb_atom_t prop2 = e->data.data32[2];

                    if (prop1 == ewmh._NET_WM_STATE_FULLSCREEN || prop2 == ewmh._NET_WM_STATE_FULLSCREEN) {
                        int next = (action == 2) ? !c->fullscreen : (action == 1);
                        set_client_fullscreen(conn, &ewmh, screen, c, next);
                    } else if (prop1 == ewmh._NET_WM_STATE_MAXIMIZED_VERT || prop2 == ewmh._NET_WM_STATE_MAXIMIZED_VERT ||
                               prop1 == ewmh._NET_WM_STATE_MAXIMIZED_HORZ || prop2 == ewmh._NET_WM_STATE_MAXIMIZED_HORZ) {
                        int next = (action == 2) ? !c->maximized : (action == 1);
                        set_client_maximized(conn, &ewmh, screen, dock_win, c, next);
                    } else if (prop1 == ewmh._NET_WM_STATE_HIDDEN || prop2 == ewmh._NET_WM_STATE_HIDDEN) {
                        int next = (action == 2) ? !c->minimized : (action == 1);
                        set_client_minimized(conn, &ewmh, c, next);
                    }
                } else if (e->type == ewmh._NET_CLOSE_WINDOW && c) {
                    xcb_kill_client(conn, c->win);
                } else if (c && wm_change_state != XCB_NONE && e->type == wm_change_state) {
                    if (e->data.data32[0] == 3) {        /* IconicState */
                        set_client_minimized(conn, &ewmh, c, !c->minimized);
                    } else if (e->data.data32[0] == 1) { /* NormalState */
                        set_client_minimized(conn, &ewmh, c, 0);
                    }
                }
                break;
            }
        }

        free(ev);
        xcb_flush(conn);
    }

    xcb_key_symbols_free(syms);
    xcb_ewmh_connection_wipe(&ewmh);
    xcb_disconnect(conn);
    return 0;
}
