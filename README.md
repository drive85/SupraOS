<p align="center">
  <img src="logo.jpg" alt="SupraOS logo" width="320">
</p>

# SupraOS

A minimal Alpine Linux desktop mod, inspired by [Omarchy](https://github.com/basecamp/omarchy)
and stripped down to the bone for weak hardware. Built on a Dell Chromebook 12
with a 2-core Celeron and 4 GB of RAM.

One script, one tarball, one monochrome theme.

## Philosophy

- **Everything the setup needs lives in one POSIX sh script.** Packages,
  services, groups and every dotfile are restored by running a single file.
- **Nothing you don't need.** No systemd, no display manager, no themes, no
  bling. If it isn't used daily, it isn't installed.
- **One look.** Black `#000000`, warm off-white `#e8e6df`, 2px square borders,
  zero gaps, DejaVu Sans Mono everywhere, dark Capitaine cursor.

## The stack

| Role            | Tool |
|-----------------|------|
| Compositor      | Sway |
| Bar             | Waybar |
| Terminal        | foot |
| Launcher        | fuzzel |
| File manager    | thunar |
| Browser         | Firefox (optional at install) |
| Screenshots     | grim + slurp + wl-copy |
| Image viewer    | imv |
| Video / audio   | mpv |
| Text editor     | Mousepad |
| Cursor theme    | Capitaine (dark) |
| Archives        | 7zip |
| Audio           | PipeWire + WirePlumber |
| Brightness      | brightnessctl |
| Locking / login | gtklock 4.0.0 (patched) + swayidle |
| Notifications   | mako |
| Clipboard       | clipman + wl-clipboard |
| Bluetooth       | bluez + bluetoothctl |
| Wi-Fi           | wpa_supplicant + custom GTK popup |
| USB drives      | gvfs + udisks2 + polkit |
| Hotkeys         | keyd (Chromebook top row) |
| Services        | OpenRC + seatd + elogind + dbus |

## Install

On a fresh Alpine Linux install, run `setup-alpine` first, create a normal
user, and make sure you know the root password.

```sh
wget -O supra-bootstrap.sh https://raw.githubusercontent.com/drive85/SupraOS/main/supra-bootstrap.sh
chmod +x supra-bootstrap.sh
./supra-bootstrap.sh
```

Reboot (or log out and back in) and Sway starts on tty1.

What the script does:

1. Asks two questions: install Firefox? `[Y/n]` and install OpenCode? `[y/N]`
2. Enables the community repository and installs every package (as root via `su`)
3. Writes the keyd, wpa_supplicant, PAM, polkit and brightness helpers
4. Enables the OpenRC services and adds the user to the `seat`, `video`,
   `input` and `audio` groups
5. Extracts every config file into `$HOME`
6. Optionally installs OpenCode into `~/.local/bin`

The script is idempotent and safe to re-run. It only works on Alpine.

## Using it

### Login and lock screen

There is no display manager. tty1 autologins the user and `.profile` starts
Sway under `dbus-run-session`. `supra-lock` runs immediately, so the first
thing you see is the lock screen: pure black, clock and date, and a thin box
that appears once you start typing (one dot per character). Hold the eye icon
to reveal the password, release to hide it.

The same patched gtklock locks on Super+L, lid close, 10 minutes idle, and
before sleep. The patch adds hold-to-reveal and click-away hide. Sources and
build steps live in `dev/lock-app/`.

### Wi-Fi

Click the network icon in the bar. A popup opens underneath with the live
list: connected network first, then strongest to weakest, eight rows tall and
scrolling after that. Enter or click a network to connect, with an inline
password field for new locked networks. Click the connected network to see its
IP, frequency and signal, plus a disconnect button. Click outside or press Esc
to close.

Config lives in `/etc/wpa_supplicant/wpa_supplicant.conf`. There is no
NetworkManager.

### Bluetooth

The bar shows a Bluetooth icon. Click it for a popup anchored under the bar,
positioned and themed exactly like the Wi-Fi menu (a small native GTK3 app
sharing the same window, CSS and margins; source in `dev/bt-app/`). It powers
the adapter on or off, scans for 10 seconds, and connects or disconnects known
devices. The bar icon has no tooltip. The service starts at boot with
`AutoEnable=true`.

### Notifications and clipboard

mako shows notifications top-right in the same monochrome style. `notify-send`
works out of the box.

Clipboard history is stored by clipman. Press Super+C to pick an old entry in
fuzzel; the watcher is `wl-paste --watch clipman store`, started with the
session.

### Wallpaper

`supra-wallpaper` opens a fuzzel picker over `~/Pictures/wallpapers`, plus a
solid-black option. It applies live through `swaymsg` and rewrites the single
`bg` line in the Sway config, so the choice persists. There is no desktop
layer and no extra wallpaper daemon beyond `swaybg`.

### Text, images and video

Mousepad opens text files: plain text, Markdown, CSV, TSV and logs. Images go
to imv, and video/audio to mpv. USB drives mount through gvfs/udisks2.

### Power and boot

The Chromebook power button is remapped through keyd and opens
`supra-power-menu`: lock, suspend, logout, reboot or shutdown. elogind ignores
the power key and lid so it does not fight the session.

GRUB is configured for a quiet boot with a SupraOS splash.
`su -c /usr/local/bin/supra-toggle-boot-logs` switches between the splash and
verbose boot logs.

## Keybinds

| Keys                | Action |
|---------------------|--------|
| Super+Return        | terminal (foot) |
| Super+Space         | launcher (fuzzel) |
| Super+B             | Firefox |
| Super+E             | thunar |
| Super+W             | close window |
| Super+F             | fullscreen |
| Super+Shift+Space   | toggle floating |
| Super+H/J/K/;       | focus left/down/up/right |
| Super+Arrows        | focus left/down/up/right |
| Super+Shift+Arrows  | move window |
| Super+1..9          | switch workspace |
| Super+Shift+1..9    | move window to workspace |
| Super+V             | split vertically |
| Alt+Tab             | cycle focus forward |
| Alt+Shift+Tab       | cycle focus backward |
| Super+S             | screenshot region (also copied) |
| Super+Shift+S       | screenshot full screen (also copied) |
| Super+C             | clipboard history |
| Super+L             | lock screen |
| Super+Shift+C       | reload Sway |
| Super+Shift+E       | exit Sway |
| XF86 brightness     | brightness down/up |
| XF86 volume         | volume down/up/mute |
| Power button        | power menu |

The right focus key is semicolon because Super+L is the lock screen. Volume and
brightness feedback is shown live in the bar.

## Fuzzel menus

Rendered from hand-made `.desktop` entries in `~/.local/share/applications/`:

- **Trigger** — screenshot region/fullscreen, keybinding cheat-sheet
- **Wi-Fi** — open the Wi-Fi popup
- **Bluetooth** — power, scan, connect and disconnect devices
- **Wallpaper** — pick a wallpaper or solid black
- **Packages** — Omarchy-style apk manager
- **Power** — lock, suspend, logout, reboot, shutdown
- **Update** — `apk update && apk upgrade`

The package manager is the biggest one: it parses the cached APKINDEX
(about 28,000 packages) into a fzf TUI with a live `apk info` preview, tab
multi-select, and install/remove in foot so the password prompt and progress
are visible. When a package ships no `.desktop` file but does provide a
terminal binary, it offers to create a launcher for it.

## Repo layout

- `supra-bootstrap.sh` — the whole restore: package list, root-side setup and
  the embedded base64 tarball of every config file
- `dev/` — opencode environment, build backups, `wifi-app/`, `bt-app/`,
  `lock-app/`, `deps.sh` and `debloat.sh`
- `wallpaper/` — boot splash image
- `NOTES.md` — running session log: audit results, decisions, scrapped ideas
- `AGENTS.md` — instructions for AI assistants working on this repo
- `USB_FIX.md` — notes on the USB automount fix
- `LICENSE`, `logo.jpg`

## Dev environment (opencode)

Work on SupraOS from any PC with one command:

```sh
git clone https://github.com/drive85/SupraOS.git && cd SupraOS
./dev/setup-dev.sh   # links the opencode skill + backups into live paths
```

Live paths are symlinks into the clone, so new backups and skill edits land in
the repo and travel with the next push. Details in `dev/README.md`.

The build toolchain (gcc, meson, ninja, `-dev` headers) is deliberately not
installed: run `su -c ./dev/deps.sh` only when rebuilding `wifi-app`,
`bt-app` or `lock-app`, then remove it again to keep the machine lean.
`dev/debloat.sh` handles safe system/cache/repo cleanup.

## Roadmap

Kept current as work lands.

| Feature | Progress |
|---------|----------|
| Bootstrap/restore — one script, whole OS | 100% |
| Top bar — workspace, clock, Wi-Fi, Bluetooth, volume, backlight, battery | 100% |
| Wi-Fi popup — gtk-layer-shell app, live list, inline PSK, info, click-outside/Esc | 100% |
| Audio — PipeWire/WirePlumber, working volume keys | 100% |
| Lock screen / graphical login — patched gtklock, hold-to-reveal | 100% |
| Power menu — lock/suspend/logout/reboot/shutdown on the power button | 100% |
| Package manager — fzf TUIs with preview, multi-select install/remove | 100% |
| Wallpaper — native sway bg + fuzzel picker | 100% |
| Notifications — mako, monochrome, top-right | 100% |
| Clipboard — clipman history in fuzzel on Super+C | 100% |
| Bluetooth — bluez service, waybar icon, bar-anchored popup | 100% |
| keyd — Chromebook top-row remap (brightness/volume/media) | 100% |
| Image / video viewer — imv + mpv | 100% |
| Text editor — Mousepad, default for text files | 100% |
| Installer image / ISO — researched, not built | 0% |

## Known quirks

Honest list, with detail in `NOTES.md`:

- No on-screen volume or brightness overlay: feedback is live in the bar.
  SwayOSD was rejected as a Rust/GTK4 daemon on this hardware.
- The Wi-Fi popup opens on click only; waybar custom modules have no hover
  event. The click that dismisses it is swallowed, like any popup menu.
- The bootstrap restores configs and packages, not personal data: Firefox
  profile, Wi-Fi passwords and the optional OpenCode binary are yours to bring
  back.
- The polkit rule hardcodes user `erick` and the script assumes the repo is at
  `~/SupraOS`. Both need templating before this can be distributed as an
  installer.

## License

Do whatever you want. It's dotfiles and a shell script.
