---
title: Quick Start
description: Basic configuration and first steps with hopewm.
---

Now that you have hopewm installed, let's get your environment set up.

## Initial Setup

1. **Create Configuration Directory**

   hopewm looks for configuration files in `~/.config/hopewm/`.

   ```bash
   mkdir -p ~/.config/hopewm
   ```

2. **Copy Default Config**

   A default configuration file is provided at `/etc/hopewm/config.conf`. Copy it to your local directory to start customizing.

   ```bash
   cp /etc/hopewm/config.conf ~/.config/hopewm/config.conf
   ```

3. **Launch hopewm**

   You can now start the compositor from your TTY.

   ```bash
   hopewm
   ```

   Optional: To specify a custom config file path:

   ```bash
   hopewm -c /path/to/your/config.conf
   ```

## Essential Keybindings

hopewm uses the following keybinds by default:

| Key Combination | Action |
| :--- | :--- |
| `Alt` + `Return` | Open Terminal (defaults to `foot`) |
| `Alt` + `Space` | Open Launcher (defaults to `rofi`) |
| `Alt` + `Q` | Close (Kill) the active window |
| `Super` + `M` | Quit hopewm |
| `Super` + `F` | Toggle Fullscreen |
| `Alt` + `Arrow Keys` | Move focus (Left, Right, Up, Down) |
| `Ctrl` + `1-9` | Switch to Tag 1-9 |
| `Alt` + `1-9` | Move window to Tag 1-9 |

> **Warning:** Some default bindings rely on specific tools like `foot` (terminal) and `rofi` (launcher). Ensure you have them installed or update your `config.conf` to use your preferred alternatives.

## Recommended Tools

To get a fully functional desktop experience, we recommend installing the following components:

| Category | Recommended Tools |
| :--- | :--- |
| Application Launcher | rofi, bemenu, wmenu, fuzzel |
| Terminal Emulator | foot, wezterm, alacritty, kitty, ghostty |
| Status Bar | waybar, eww, quickshell, ags |
| Desktop Shell | Noctalia, DankMaterialShell |
| Wallpaper Setup | awww(swww), swaybg |
| Notification Daemon | swaync, dunst, mako |
| Desktop Portal | xdg-desktop-portal, xdg-desktop-portal-wlr, xdg-desktop-portal-gtk |
| Clipboard | wl-clipboard, wl-clip-persist, cliphist |
| Gamma Control / Night Light | wlsunset, gammastep |
| Miscellaneous | xfce-polkit, wlogout |

## Example Configuration

Check out the [example configuration](https://github.com/azazel21t/hopewm) by the creator of hopewm, including complete setups for hopewm, Waybar, Rofi, and more.

```bash
git clone https://github.com/azazel21t/hopewm.git ~/.config/hopewm
```

## Next Steps

Now that you are up and running, dive deeper into customizing hopewm:

- [Configure Monitors](/wm/configuration/monitors) — Set up resolution, scaling, and multi-monitor layouts.
- [Window Rules](/wm/window-management/rules#window-rules) — Define how specific applications should behave.
- [Appearance](/wm/visuals/theming) — Customize colors, borders, gaps, and effects.
