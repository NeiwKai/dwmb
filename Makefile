SRCS		:= main.c client.c desktop.c
OBJS		:= $(SRCS:.c=.o)
CFLAGS := -Wall -Wextra -Iinclude $(shell pkg-config --cflags xcb xcb-keysyms xcb-cursor)
LDFLAGS := $(shell pkg-config --libs xcb xcb-cursor xcb-keysyms)

.PHONY: build test clean

default: build
	echo "Building..."

build: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

test: build
	Xephyr -ac -br -noreset -screen 800x600 :1 & \
	sleep 1; \
	DISPLAY=:1 xsetroot -cursor_name left_ptr & \
	sleep 0.5; \
	DISPLAY=:1 xwallpaper --zoom im_so_loser.jpg & \
	sleep 0.5; \
	DISPLAY=:1 ./build & \
	sleep 0.5; \
	DISPLAY=:1 xclock & 

clean:
	rm -f $(OBJS) build

rebuild: clean build


