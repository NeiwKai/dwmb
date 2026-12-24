#ifndef DESKTOP_H
#define DESKTOP_H

#include <xcb/xcb.h>
#include "config.h"


extern Client clients[MAX_CLIENTS];
extern int current_desktop;


void switch_desktop(xcb_connection_t *conn, int new_desktop);
void sendto_desktop(xcb_connection_t *conn, xcb_key_press_event_t *e, int dst_desktop);

#endif
