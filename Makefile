PROJECT_NAME := dwmb
VERSION      := 0.1.0

SRCS   := main.c client.c desktop.c
OUTS   := build
TARGET := $(OUTS)/$(PROJECT_NAME)
OBJS   := $(patsubst %.c,$(OUTS)/%.o,$(SRCS))
DEPS   := $(OBJS:.o=.d)

CFLAGS  := -Wall -Wextra -Iinclude -MMD -MP \
           -DPROJECT_NAME=\"$(PROJECT_NAME)\" \
           -DVERSION=\"$(VERSION)\" \
           $(shell pkg-config --cflags xcb xcb-keysyms xcb-cursor)
LDFLAGS := $(shell pkg-config --libs xcb xcb-cursor xcb-keysyms)

.PHONY: default build test clean rebuild

default: build

build: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) -o $@ $^ $(LDFLAGS)

$(OUTS)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

-include $(DEPS)

test: build
	Xephyr -ac -br -noreset -screen 800x600 :1 & \
	sleep 1; \
	DISPLAY=:1 xsetroot -cursor_name left_ptr & \
	sleep 0.5; \
	DISPLAY=:1 xwallpaper --zoom im_so_loser.jpg & \
	sleep 0.5; \
	DISPLAY=:1 ./$(TARGET) & \
	sleep 0.5; \
	DISPLAY=:1 xclock &

clean:
	rm -rf $(OUTS)

rebuild: clean build
