<div align="center">
  <img src="assets/hopewm-banner.svg" alt="hopewm — a spring-physics wayland compositor" width="720"/>

  <h1>hopewm</h1>

  <p>A spring-physics Wayland compositor, built on <a href="https://github.com/DreamMaoMao/mangowc">MangoWC</a>.</p>

<a href="https://github.com/azazel21t/hopewm/stargazers"><img src="https://img.shields.io/github/stars/azazel21t/hopewm?style=flat&color=orange" alt="Stars"/></a>
<a href="https://github.com/azazel21t/hopewm/blob/main/LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-blue?style=flat" alt="License"/></a>
<img src="https://img.shields.io/badge/version-0.20.0-purple?style=flat" alt="Version"/>

</div>

---

https://github.com/user-attachments/assets/67489d7b-ec87-44e4-a022-c5f46dd9ece0

*Peer physics in motion: springs, drag fling and dwindle reflows.*

## What makes hopewm different

hopewm started as a debloated MangoWC and grew its own identity:

- **Peer physics** — window motion is driven by a real damped-spring solver,
  not fixed easing curves. Windows overshoot and settle naturally, and every
  window's motion is independent, so relayouts feel alive instead of uniform.
- **Fling** — throw a floating window and it coasts into its tile with the
  pointer's momentum.
- **Dwindle by default** — Hyprland-style binary tree tiling with smart
  splitting, per-tag state, and manual split controls.
- **Adaptive effects** — blur and shadows degrade gracefully under load or on
  battery, and freed heap is returned to the OS continuously.
- **Fast paths everywhere** — per-output frame scheduling, per-frame resize
  throttling, and a drag input path with zero scene-graph picks.

Everything that made MangoWC good is still here: tags instead of workspaces,
excellent XWayland support (scaling without blur), scroller and grid layouts,
workspace overview, and a rich IPC.

## Build

```bash
git clone https://github.com/azazel21t/hopewm
cd hopewm
meson setup build --buildtype=release
ninja -C build
sudo ninja -C build install
```

Dependencies follow MangoWC's (wlroots 0.20, scenefx). Note: wlroots 0.20
requires GBM, so on NVIDIA GPUs you need the open `nouveau` driver or a
GBM-capable proprietary driver (495+).

## Configuration

Copy `assets/config.conf` to `~/.config/hopewm/config.conf`. Highlights:

```conf
animation_curve_move=spring      # spring physics for window motion
animation_curve_open=spring      # spring physics for open pop
animation_spring_stiffness=170   # higher = snappier
animation_spring_damping=20      # lower = bouncier (zeta ~ 0.77 default)
physics_fling=1                  # drag-release momentum
dwindle_smart_split=1            # split axis follows window shape
adaptive_effects=1               # auto-degrade blur/shadows under pressure
blur=1                           # scenefx blur
```

## Lineage

hopewm is a fork of [MangoWC](https://github.com/DreamMaoMao/mangowc) by
DreamMaoMao — nearly all of the compositor's foundation is their work, and the
full history is preserved here on purpose. Please support upstream, and if you
find hopewm useful, [star MangoWC](https://github.com/DreamMaoMao/mangowc)
too.

Licensed under [GPL-3.0](LICENSE), as MangoWC is.

## AI attribution

hopewm's initial development (v0.20.0) was co-developed with **Mistral Vibe**,
Mistral AI's coding agent, working under azazel21t's direction. All commit
authorship belongs to the directing developer.
