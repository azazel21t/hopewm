---
title: Installation
description: Install hopewm on AerynOS, Arch, Fedora, Gentoo, Guix System, NixOS, PikaOS, or build from source.
---

## Package Installation

hopewm is available as a pre-built package on several distributions. Choose your distribution below.

---

### AerynOS

hopewm is available in the **AerynOS package repository**.

You can install it using the `moss` package manager:

```bash
sudo moss install hopewm
```
* The Default config will be located at `/usr/share/defaults/hopewm`.

---

### Arch Linux

hopewm is available in the **Arch Package repository** and the **Arch User Repository (AUR)**.

You can install it using the `pacman` package manager:

```bash
sudo pacman -S hopewm
```

You can also install it using an AUR helper like `yay` or `paru`:

```bash
yay -S hopewm-git
```

> **Tip:** This package pulls the latest git version, ensuring you have the newest features and fixes.

---

### Fedora

The package is in the third-party **Terra repository**. First, add the Terra Repository.

> **Warning:** Both commands require root privileges. Use `sudo` if needed.

```bash
dnf install --nogpgcheck --repofrompath 'terra,https://repos.fyralabs.com/terra$releasever' terra-release
```

Then, install the package:

```bash
dnf install hopewm
```

---

### Gentoo

The package is hosted in the community-maintained **GURU** repository.

1. **Add the GURU repository**

   ```bash
   emerge --ask --verbose eselect-repository
   eselect repository enable guru
   emerge --sync guru
   ```

2. **Unmask packages**
   Add the required packages to your `package.accept_keywords` file:
   - `gui-libs/scenefx`
   - `gui-wm/hopewm`

3. **Install hopewm**
   ```bash
   emerge --ask --verbose gui-wm/hopewm
   ```

---

### Guix System

The package definition is described in the source repository.

1. **Add hopewm channel**
   Add to `$HOME/.config/guix/channels.scm`:

   ```scheme
   (cons (channel
           (name 'hopewm)
           (url "https://github.com/hopewm/hopewm.git")
           (branch "main"))
         %default-channels)
   ```

2. **Install**
   After running `guix pull`, you can install hopewm:

   ```bash
   guix install hopewm
   ```

   Or add it to your system configuration using the hopewm module:

   ```scheme
   (use-modules (hopewm))

   (packages (cons*
               hopewm-git
               ... ;; Other packages
               %base-packages))
   ```

> **Tip:** For more information, see the [Guix System documentation](https://guix.gnu.org/manual/devel/en/html_node/Channels.html).

---

### NixOS

The repository provides a Flake with a NixOS module.

1. **Add flake input**

   ```nix
   # flake.nix
   {
     inputs = {
       nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
       hopewm = {
         url = "github:hopewm/hopewm";
         inputs.nixpkgs.follows = "nixpkgs";
       };
       # other inputs ...
     };
   }
   ```

2. **Import the NixOS module**

   **Option A — Import in `configuration.nix`:**

   ```nix
   # configuration.nix (or any other file that you import)
   {inputs, ...}: {
     imports = [
       inputs.hopewm.nixosModules.hopewm
       # .. other imports ...
     ];

     # ...
   }
   ```

   **Option B — Import directly in flake:**

   ```nix
   # flake.nix
   {
     # ...

     outputs = { self, nixpkgs, hopewm, ...}@inputs: let
       inherit (nixpkgs) lib;
       # ...
     in {
       nixosConfigurations.YourHostName = lib.nixosSystem {
         modules = [
           hopewm.nixosModules.hopewm # or inputs.hopewm.nixosModules.hopewm
           # other imports ...
         ];
       };
     }
   }
   ```

3. **Enable the module**

   ```nix
   # configuration.nix (or any other file that you import)
   {
     programs.hopewm.enable = true;
   }
   ```

4. **Start hopewm on login**

   The following are common examples. Refer to the official NixOS documentation for full configuration options.

   **Option A — greetd:** Autologin on first start; login screen after logout.

   ```nix
   services.greetd = {
     enable = true;
     settings = {
       initial_session = {
         command = "hopewm";
         user = "your-username"; # auto-login on first start, no password required
       };
       default_session = {
         command = "${pkgs.greetd.tuigreet}/bin/tuigreet --cmd hopewm";
         user = "greeter";
       };
     };
   };
   ```

   **Option B — Display manager autologin:** Autologin via an existing display manager (e.g. SDDM, GDM). [`addLoginEntry`](/wm/nix-options#addloginentry) (default: `true`) automatically registers hopewm as a session.

   ```nix
   services.displayManager = {
     defaultSession = "hopewm"; # derived from hopewm.desktop filename
     autoLogin = {
       enable = true;
       user = "your-username";
     };
   };
   ```

   **Option C — getty autologin:** No login screen, boots directly into hopewm on TTY1.

   For bash/zsh:

   ```nix
   services.getty.autologinUser = "your-username";

   environment.loginShellInit = ''
     [ "$(tty)" = /dev/tty1 ] && exec hopewm
   '';
   ```

   For fish:

   ```nix
   services.getty.autologinUser = "your-username";

   programs.fish.loginShellInit = ''
     if test (tty) = /dev/tty1
         exec hopewm
     end
   '';
   ```

5. **All available options**

   See [Nix Module Options](/wm/nix-options) for the full list of NixOS and Home Manager options.

---

### PikaOS

hopewm is available in the **PikaOS package repository**.

You can install it using the `pikman` package manager:

```bash
pikman install hopewm
```

---

### Void Linux

hopewm is available as `mangowc` in the standard **Void Repository**.

You can install it using the `xbps` package manager:

```bash
xbps-install mangowc
```

---

## Building from Source

If your distribution isn't listed above, or you want the latest unreleased changes, you can build hopewm from source.

> **Info:** Ensure the following dependencies are installed before proceeding:
>
> - `wayland`
> - `wayland-protocols`
> - `libinput`
> - `libdrm`
> - `libxkbcommon`
> - `pixman`
> - `libdisplay-info`
> - `libliftoff`
> - `hwdata`
> - `seatd`
> - `pcre2`
> - `pango`
> - `cjson`
> - `xorg-xwayland`
> - `libxcb`

You will need to build `wlroots` and `scenefx` manually as well.

1. **Build wlroots**
   Clone and install the specific version required (check README for latest version).

   ```bash
   git clone -b 0.20.2 https://gitlab.freedesktop.org/wlroots/wlroots.git
   cd wlroots
   meson setup build -Dprefix=/usr
   sudo ninja -C build install
   ```

2. **Build scenefx**
   This library handles the visual effects.

   ```bash
   git clone -b 0.5 https://github.com/wlrfx/scenefx.git
   cd scenefx
   meson setup build -Dprefix=/usr
   sudo ninja -C build install
   ```

3. **Build hopewm**
   Finally, compile the compositor itself.
   ```bash
   git clone https://github.com/hopewm/hopewm.git
   cd hopewm
   meson setup build -Dprefix=/usr
   sudo ninja -C build install
   ```
