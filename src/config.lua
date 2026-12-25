--terminal = "alacritty"
terminal = "st"
launcher = "rofi -show drun -show-icons"


-- Autostart command that run once when dwmb starts
autostart = {
  "xsetroot -cursor_name left_ptr",
  "xwallpaper --zoom im_so_loser.jpg",
  "tint2 -c dwmb-test.tint2rc",
  "xclock"
}

-- Keybindings: modifier, key name, action
-- (Uses simple strings so C maps them to XCB masks / keysyms)
keys = {
    { mod = "alt",       key = "Return", action = "spawn",          cmd = terminal },
    { mod = "alt",       key = "space",  action = "spawn",          cmd = launcher },
    { mod = "alt+shift", key = "q",      action = "kill_client" },
    { mod = "alt+shift", key = "h",      action = "minimize_client" },
    { mod = "alt+shift", key = "f",      action = "maximize_client" },
    { mod = "alt",       key = "1",      action = "switch_desktop", arg = 0 },
    { mod = "alt",       key = "2",      action = "switch_desktop", arg = 1 },
    { mod = "alt",       key = "3",      action = "switch_desktop", arg = 2 },
    { mod = "alt",       key = "4",      action = "switch_desktop", arg = 3 },

    { mod = "alt+shift", key = "1",      action = "sendto_desktop", arg = 0 },
    { mod = "alt+shift", key = "2",      action = "sendto_desktop", arg = 1 },
    { mod = "alt+shift", key = "3",      action = "sendto_desktop", arg = 2 },
    { mod = "alt+shift", key = "4",      action = "sendto_desktop", arg = 3 },
}
