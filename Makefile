PROJECT_NAME := dwmb
VERSION      := 0.1.0

SRC_DIR := src
OUTS    := build
TARGET  := $(OUTS)/$(PROJECT_NAME)

# SRCS := $(SRC_DIR)/main.c $(SRC_DIR)/client.c $(SRC_DIR)/desktop.c
# or auto-discover every .c file in src/:
SRCS := $(wildcard $(SRC_DIR)/*.c)

OBJS := $(patsubst $(SRC_DIR)/%.c,$(OUTS)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

CFLAGS  := -Wall -Wextra -Iinclude -MMD -MP \
           -DPROJECT_NAME=\"$(PROJECT_NAME)\" \
           -DVERSION=\"$(VERSION)\" 
# LUA_PKG := $(shell pkg-config --exists lua && echo lua || \
#                    pkg-config --exists lua-5.4 && echo lua-5.4 || \
#                    pkg-config --exists lua-5.3 && echo lua-5.3)
#
# PKGS := xcb xcb-keysyms xcb-cursor xcb-ewmh xcb-icccm $(LUA_PKG)
#
# CFLAGS  += $(shell pkg-config --cflags $(PKGS))
# LDFLAGS += $(shell pkg-config --libs $(PKGS))
LUA_PKG := $(shell \
	for p in lua lua5.4 lua-5.4 lua54 lua5.3 lua-5.3; do \
		if pkg-config --exists $$p 2>/dev/null; then echo $$p; break; fi; \
	done)

PKGS := xcb xcb-keysyms xcb-cursor xcb-ewmh xcb-icccm $(LUA_PKG)

CFLAGS  += $(shell pkg-config --cflags $(PKGS))
LDFLAGS += $(shell pkg-config --libs $(PKGS))

.PHONY: default build test clean rebuild

default: build

build: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) -o $@ $^ $(LDFLAGS)

$(OUTS)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

-include $(DEPS)

# test: build
# 	Xephyr -ac -br -noreset -screen 800x600 :1 & \
# 	sleep 1; \
# 	DISPLAY=:1 xsetroot -cursor_name left_ptr & \
# 	sleep 0.5; \
# 	DISPLAY=:1 xwallpaper --zoom im_so_loser.jpg & \
# 	sleep 0.5; \
# 	DISPLAY=:1 ./$(TARGET) & \
# 	sleep 0.5; \
# 	DISPLAY=:1 xclock &

test: build
	Xephyr -ac -br -noreset -screen 800x600 :1 & \
	sleep 1; \
	DISPLAY=:1 ./$(TARGET) &

clean:
	rm -rf $(OUTS)

rebuild: clean build
