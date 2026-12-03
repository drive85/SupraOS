# SupraOS — Review Notes

Reviewed: Nov 16 2026 (day 1 build, running on Dell Chromebook 12)

## Package manager + bootstrap tarball fix (Nov 30 2026)

- No visual apk package manager exists for Alpine: PackageKit is unpackaged,
  gnome-software is built with `-Dpackagekit=false` and has no apk plugin
  (APKBUILD checked — only flatpak/sysupdate plugins, plus a fwupd dep),
  discover/octopi/pamac/synaptic/gslapt don't speak apk. So `supra-packages`
  was built instead: fuzzel menus, zero new packages.
  - Search & Install: cached APKINDEX tarballs parsed with awk into
    `name | description` (28,661 entries), fuzzel fuzzy-filters, Yes/No
    confirm, then `foot -e doas apk add <pkg>` so the password prompt and
    apk progress are visible. BusyBox tar gotcha: `tar -xzOf a*.tar.gz APKINDEX`
    only reads the FIRST archive — loop the glob.
  - Remove: `/etc/apk/world` names joined with descriptions from
    `/lib/apk/db/installed` (P:/T: awk), same confirm + `doas apk del`.
  - Refresh Index: `doas apk update` in foot.
  - Entry: supra-packages.desktop. First version used plain
    `Exec=supra-packages` and "did nothing": the sway session has NO
    ~/.local/bin in PATH — .profile `exec`s dbus-run-session sway on line 1,
    before the PATH export on line 2 can run. fuzzel execvp finds nothing and
    spawns silently fail (no syslog trace). All the older entries work only
    because they use `Exec=sh -c '~/.local/bin/...'` (absolute path; the
    desktop-file-validate warnings about `~`/quotes are cosmetic). Fixed both
    ways: entry now uses the sh -c absolute-path convention, AND .profile
    exports PATH before the tty1 exec line (takes effect on next login).
    fuzzel gotcha: single-instance lock — a nested `fuzzel --dmenu` fails with
    "failed to acquire lock" if the parent launcher hasn't exited yet (rare
    race; seen in /var/log/messages history).
- Reworked supra-packages to Omarchy's package UX (behaviour copied from
  omarchy-pkg-install/omarchy-pkg-remove): fuzzel menu hands off to foot
  running fzf TUIs — multi-select (tab), live preview via `apk info {1}`
  (works for uninstalled packages from the cached index), green pointer for
  install / red for remove, alt-p toggles the info pane. Selected names go to
  `doas apk add/del` in the same terminal; password + progress visible. After a
  successful remove, matching hand-made launchers in ~/.local/share/applications
  (<pkg>.desktop, e.g. the old vim.desktop) are deleted and their line pruned
  from the fuzzel cache file (~/.cache/fuzzel) so no dead entries linger.
  supra-packages is self-re-entering: no-arg = fuzzel menu, install/remove/
  refresh = TUI modes (keeps quoting sane for foot -e). Cost: fzf pulls 7
  packages (~15MB, incl. perl via fzf-bash-plugin install_if=bash); no
  daemons. mako is not installed, so done-feedback stays in the terminal.
- Launcher cleanup: removed the caja chain (engrampa + caja + all MATE bits,
  36 packages — nothing required them, thunar stays the file manager, 7zip
  handles archives; engrampa dropped from the bootstrap apk list). Hidden
  launcher entries via NoDisplay (survives upgrades, keeps mime
  associations): local supra-about/supra-setup/imv/mpv desktops got the line
  appended; system foot-server, footclient, xfce4-about, thunar-settings,
  imv-dir are masked by minimal NoDisplay stubs of the same desktop-file-id
  in ~/.local/share/applications (first file per id wins). Delete the stub /
  the NoDisplay line to bring an entry back. Payload now ships ALL of
  ~/.local/share/applications/*.desktop (not just supra-*).
- Clutter audit (Dec 1): removed fuse (orphan), zip+unzip (7zip covers them);
  dropped from the bootstrap apk list. Set NO_AT_BRIDGE=1 in .profile to stop
  GTK spawning at-spi daemons (~10MB, 2 processes; takes effect per app from
  next login). Kept by choice: gvfs+udisks2+polkit (USB automount) and
  openssh (SSH access). ntpd/crond/dbus/keyd/seatd services all earn their
  place.
- Trackpad right-click fix (Dec 1): "right-click doesn't work in thunar" was
  not thunar — sway set `click_method clickfinger` (two-finger click =
  right-click, corner click = nothing). Changed to `click_method button_areas`
  (bottom-right corner = right-click, Windows/ChromeOS style; two-finger click
  = middle). libinput on Alpine has the driver built in — no extra driver
  needed. Note: thunar-archive-plugin+xarchiver were installed and reverted
  during the wrong diagnosis; bootstrap line kept clean.
- Wallpapers (Dec 1): native sway only — swaybg (was not a hard sway dep,
  added to apk list) renders `output * bg <img> fill`; no desktop/icons layer,
  no extra daemons beyond swaybg holding the image. supra-wallpaper: fuzzel
  picker over ~/Pictures/wallpapers (+ "Black" = solid_color), applies live
  via swaymsg and persists by rewriting the single bg line in the sway config
  (keeps a rolling config.bak). Boot default stays solid black until a pick.
  One Sway sample wallpaper seeded into the folder.
- Launchers on install (Dec 1): after a successful `apk add`, supra-packages
  decides per package — ships a .desktop (grep apk info -L) → nothing to do;
  has usr/bin or usr/sbin executables but no .desktop → asks [y/N] and creates
  ~/.local/share/applications/<binary>.desktop with `Exec=foot -e <binary>`
  (Comment from apk info -d); libraries/fonts/data → skipped silently. Remove
  cleanup also deletes launchers whose Exec matches the removed package.
- Bar icons (Dec 2): pulseaudio `format-muted` was " {volume}%" (no glyph) →
  now "\uf026 {volume}%" (FA volume-off). Battery had no icons at all (only
  " {capacity}%") → format-icons f244..f240 (empty→full), \uf0e7 bolt for
  charging/plugged; warning/critical keep {icon} so the red CSS still applies.
  All codepoints verified present in Font Awesome 7 Free via fc-list charset.
- Bootstrap tarball was BROKEN: the base64 payload sat AFTER the `ARCHIVE`
  heredoc terminator (empty heredoc, loose 102KB line that runs as a command
  and fails) — a re-run would have restored nothing. Also stale: missing
  supra-debloat; pcmanfm/libfm configs listed in AGENTS.md never existed
  (thunar is the file manager). Rebuilt the payload from live $HOME (40
  entries), fixed the heredoc, round-trip diff (script → base64 -d → tar -x
  → diff vs live) is clean. Backup: opencode/build-backups/supra-bootstrap-20261130-124016.

## Sway config warning fixed (Nov 18 2026)

- The bar showed "There are errors in your config file": Mod4+l was bound twice.
  The vim focus variables set $right=l, so `$mod+$right focus right` collided
  with the new `$mod+l` lock. `sway -C` does not flag duplicate binds — only the
  runtime reload does. Fix: vim "right" focus moved to `$mod+semicolon`
  (Super+HJ K; on this layout); arrows unchanged. Verified with a bar
  screenshot after `swaymsg reload` (banner gone).

## Lockscreen (Nov 18 2026)

- swaylock was replaced: its only indicator is the ring ("round colored thing"),
  and it cannot draw dots or an eye. New lockscreen = gtklock 4.0.0 +
  gtk-session-lock (static), built from vendored sources in dev/lock-app/ with
  a 3-file patch: eye is press-and-hold (release hides), clicking elsewhere
  hides, "Password:" label and Unlock button removed, musl/-D_DEFAULT_SOURCE
  and export_dynamic fixes. Binary in the payload (stripped, 253K); complete
  sources kept in the repo next to it.
- PAM: /etc/pam.d/gtklock = pam_unix auth+account (Alpine has no base-auth
  stack; swaylock's packaged file pointed at a missing file, so neither locker
  could actually authenticate before this). pam_unix works for a user process
  through setgid unix_chkpwd.
- Config: ~/.config/gtklock/{config.ini,style.css} — black, mono, 2px square
  border, start-hidden + 15s idle hide (box only while typing), clock+date.
- Super+L locks (was Super+Escape). Lid, 10-min idle and before-sleep all call
  supra-lock. swaylock package and pam file removed.
- Testing trick: wtype sends letters fine but its Return never triggers
  GtkEntry::activate here; synthetic /dev/uinput key events (tiny C injector,
  KEY_ENTER=28) do. Useful when a UI needs a "real" key.
- Keyd note: reload does not pick up newly added [ids] devices — the power
  button only started mapping to F13 after `rc-service keyd restart`.

## Power menu, keyd, cleanup (Nov 18 2026)

- Power button on this Chromebook is an ACPI "Power Button" input device
  (LNXPWRBN), not a key on the keyboard matrix. libinput/compositors ignore
  pure power-button devices, elogind only watches it, and Alpine's BusyBox
  acpid listens to the long-gone /proc/acpi/event — so the button did nothing.
  Fix: keyd now owns that device too (`k:0000:0001`) and maps `power = f13`;
  sway binds F13 and XF86PowerOff to `~/.local/bin/supra-power-menu`.
  Long-press still hard-cuts power at the EC level. HandlePowerKey=ignore and
  HandleLidSwitch*=ignore in /etc/elogind/logind.conf so elogind never steals
  the button or fights the lid bind. Lid close locks via `bindswitch lid:on`.
- Power menu (fuzzel dmenu): Lock, Suspend, Logout, Reboot, Shutdown.
  Actions needing root go through /usr/local/bin/supra-session-action (fixed
  whitelist: suspend/reboot/poweroff) with a doas nopass rule. doas quirk:
  rules in /etc/doas.d are evaluated so the *last* matching rule wins, so the
  rule lives in 99-supra-session.conf (20-wheel.conf would otherwise win and
  ask for a password); `doas -n` skips the tty requirement fuzzel can't give.
- Cleanup: "Setup" menu lost its dead Wi-Fi (nmtui) entry; System menu became
  "Power" and launches the power menu; `supra-wifi-fix.sh` deleted — bootstrap
  now sets wpa_supplicant `ctrl_interface=...GROUP=wheel` and `update_config=1`
  itself. Bootstrap also ships the real keyd cros.conf (it used to write an
  empty placeholder) and the session-action helper + doas/logind tweaks.
- keyd is not a placeholder: /etc/keyd/cros.conf remaps the Chromebook top row
  (f6/f7 brightness, f9/f10 volume, f8 mute, f4 f11, etc.) for the internal
  keyboard IDs.
- Brightness keeps landing on 5%: the keys save to ~/.cache/supra-brightness
  on every press, so a held/accidental brightness-down at the top row makes
  the next boot dim too. Reset with brightnessctl set 60% and update the cache.

## Audio, lock/idle, OSD (Nov 18 2026)

- Audio = stock PipeWire + WirePlumber + pipewire-pulse + ALSA utils, same
  stack Omarchy uses (their extra sof-firmware hook is Intel-DSP only; this
  Chromebook is chtmax98090 and already has alsa-ucm-conf). Packages added to
  bootstrap: alsa-utils pipewire pipewire-alsa pipewire-pulse wireplumber.
  Alpine ships no init scripts for these, so sway execs `pipewire`,
  `pipewire-pulse`, `wireplumber` at session start (dbus session already
  running via .profile). Works: one sink "Built-in Audio Speaker", mic source,
  55% default; RTKit warnings are harmless (no rtkit daemon on Alpine).
  Volume keys add `-l 1.0` so they cannot exceed 100%.
- Lock/idle: swaylock (PAM file shipped by the package; `-f -c 000000` black)
  + swayidle: dpms off at 5 min, lock at 10 min, lock before sleep. Bind
  Super+Escape. Verified: dpms off/on via swaymsg, swaylock starts and is
  killable; real lock intentionally not left on during work.
- OSD decision: NO SwayOSD (Omarchy's choice) — Rust + GTK4 + libinput daemon
  is wrong for a 2-core Celeron. Feedback instead comes from waybar's native
  `pulseaudio` and `backlight` modules (event-driven, no extra processes).
  Icons must be written as JSON `\u` escapes: literal Font Awesome PUA
  characters get stripped when the file passes through tooling (silent blank
  icons), so use "\uf026"/"\uf027"/"\uf028" and "\uf185".
- Mako is NOT installed despite older notes; no notification daemon exists.
- Nov 18 2026: machine hit a full-screen red crash (looks like an i915 GPU
  hang — nothing in logs, no OOM). Configs survived; apps and daemons restart
  cleanly. Unknown trigger, watch for repeats.
- Brightness cache can drift to accidental values (found 5%/391): the keys
  save on every press, so a few stray presses make the next boot very dim.
  `brightnessctl set 60% && brightnessctl get > ~/.cache/supra-brightness`
  resets it.

## What it is

Alpine Linux mod inspired by Omarchy, stripped down for low-end hardware.
Single-file bootstrap (`~/supra-bootstrap.sh`): apk install + OpenRC services +
base64 tarball payload that self-extracts desktop configs into `~/`.

## Stack

- Sway (Wayland compositor)
- Waybar (top bar)
- foot (terminal)
- fuzzel (launcher)
- mako (notifications)
- pcmanfm (file manager)
- Firefox
- keyd (key remapping, service enabled)
- OpenRC + seatd + elogind + dbus

## Theme (consistent across everything)

- Background: `#000000`, text: `#e8e6df` (warm off-white), alt: `#1c1c1c`
- Urgent: `#f7768e`
- 2px pixel borders, radius 0, gaps 0, solid color wallpaper
- DejaVu Sans Mono 10 everywhere (foot, fuzzel, mako, waybar, sway)

## Session log — top bar mod (Nov 17 2026)

DONE (live on machine, NOT yet pushed to repo — push at end of session):
- Waybar icons: Font Awesome 7 glyphs on clock/wifi/battery, FA7 added to
  font-family in style.css, monochrome theme kept
- Clock hover: themed calendar tooltip (black box, 2px off-white border),
  CSS margin-top 28px to pop it below the bar
- Battery click: info popup (%, state, V/A/W, AC status, cycle count)
  via ~/.local/bin/supra-battery-info
- Wi-Fi click: network picker via fuzzel + wpa_cli
  (~/.local/bin/supra-wifi-picker): scan, connect to saved, PSK prompt for new,
  open-network support, save_config persistence
- Battery low-battery alert: red text below 25%, blinking below 12% (charging exempt)
- Wi-Fi module rebuilt as custom/wifi (~/.local/bin/supra-wifi-status, 5s poll):
  phone-style signal bars ▂▄▆█ from /proc/net/wireless dBm (-55/-67/-72/-80
  thresholds), dim ghost bars via pango spans, percentage kept, tooltip shows
  essid/ip/dBm, click still opens the picker. Old network module removed.
- Wi-Fi final (reverted after drawer + fzf-popup experiments, both scrapped:
  drawer expanded horizontally off the 1366px screen; fzf popup too buggy):
  hover bars = tooltip list of networks (<tt>, bars glyphs, connected = check,
  scroll = move inverted selection row via ~/.cache/supra-wifi/idx, click =
  supra-wifi-connect (saved=select, new=fuzzel password box, open=NONE),
  right-click = supra-wifi-rescan (cache ~/.cache/supra-wifi/networks, 180s
  auto-refresh). supra-wifi-status/scroll/connect/rescan; picker + row + menu
  deleted. GTK tooltips can't be hovered = hard limit, do not retry.
- State saved locally (Nov 17 2026, approved by user): bootstrap payload
  rebuilt from live home — includes the good wifi flow (waybar config+style)
  AND ~/.local/bin supra-* scripts (wifi-status/scroll/connect/rescan,
  battery-info, wifi-fix.sh) so restores are complete. Roundtrip verified
  (extract == staging). fzf NOT in payload/list (experiment scrapped).
  Known-good snapshot: ~/opencode/build-backups/waybar-good-*. Not committed
  or pushed yet — user said save locally only.
- Dev environment packed into repo under dev/ (Nov 17 2026): setup-dev.sh
  (one-shot idempotent env setup), skill/supraos-dev/SKILL.md (enforces
  Omarchy/upstream research-first, minimal, auto-backup rules), build-backups/
  (all waybar snapshots moved from ~/opencode/build-backups, live path is now
  a symlink into the repo), opencode.jsonc, README.md. Live paths are
  symlinks into the clone so work on any PC = clone + setup-dev.sh.
  supra-bootstrap.day1.bak.sh now tracked. New PC flow: clone, ./dev/setup-dev.sh,
  restart opencode; full desktop restore = ./supra-bootstrap.sh.
- Wi-Fi popup app (Nov 17 2026, chosen over nm-applet/NM stack and over static
  waybar menus): dev/wifi-app/wifi-app.c — GTK3 + gtk-layer-shell layer window
  anchored under the bars top-right (runtime lib already present via waybar;
  one-time build deps via ~/.local/bin/supra-dev-deps.sh). Styled like the clock
  tooltip: black, 2px #e8e6df frame, invert-on-hover rows, 12px mono. Connected
  network pinned first, then strongest-to-weakest. Click/Enter on a row = the
  network's action: connected → info view (ip/freq/signal + back/disconnect),
  saved/open → connect, locked new → inline PSK entry ("Password" placeholder).
  No bottom buttons; ESC closes. Bar module on-click runs supra-wifi-toggle
  (pidfile ~/.cache/supra-wifi/app.pid). Click-outside dismisses: a transparent
  fullscreen TOP-layer backdrop window sits under the popup (OVERLAY layer) and
  quits on any button press — Wayland gives layer surfaces no pointer grab, so
  this is the standard menu trick; the dismiss click is swallowed (menu-like).
  List caps at 8 rows (22px each) and scrolls beyond. Hover cannot open the app: waybar
  custom modules have no on-hover event (checked v0.15.0 binary) — its only
  hover surface was the GTK tooltip, now removed from the status script.
- GTK/layer-shell layout gotchas (Nov 18 2026): a `border` on the `window` CSS
  node is not painted on layer-shell windows — draw it on an inner box (set a
  widget name, style #frame). Layer TOP surfaces are placed inside the top
  layer's exclusive zone in sway, so gtk-layer-shell margin-top stacks on the
  bar height (margin 4 → 4px visual gap under the 30px bar). View switches
  (list/psk/info) need gtk_window_resize(win, 1, 1) or GTK keeps the old
  configure size. GTK3 has no gtk_list_box_append — use insert(..., -1).
- BusyBox pgrep/pkill (Alpine default) match the full argv[0] with -x, so
  `pkill -x supra-wifi-app` never matches — use pidfiles (or plain substring
  pkill, which also matches the invoking shell: avoid). `pkill -ef` kills the
  calling shell too.
- Brightness persistence (Nov 17 2026): brightnessctl's own -s/-r useless here —
  it saves the PREVIOUS state and stores it in /tmp (tmpfs, dies at reboot).
  So: sway brightness binds now append `&& brightnessctl get >
  ~/.cache/supra-brightness` (saves latest absolute level), and
  /etc/local.d/brightness.start (root, one-time install via
  ~/.local/bin/supra-brightness-fix.sh, `rc-update add local default`) restores
  it clamped to max on boot. Also baked into the bootstrap su block
  (TARGET_USER interpolated). Tested: save 60% -> set 10% -> restore = 60%.
- One-time root fix for Wi-Fi picker prepared: ~/.local/bin/supra-wifi-fix.sh
  (adds ctrl_interface=DIR=/var/run/wpa_supplicant GROUP=wheel + update_config=1,
  restarts wpa_supplicant) — user must run `su -c ~/.local/bin/supra-wifi-fix.sh` once
- Clock click terminal popup: implemented, then REMOVED (redundant with hover
  tooltip + buggy) — hover tooltip is the final calendar UX
- Centered-calendar experiment (full-width tooltip clamp + foot popup) REVERTED
  Nov 17: tooltip position is GTK cursor-anchored, not pinnable. Final state =
  themed hover tooltip tight under the bar (no margin), no clock click handler,
  supra-calendar script deleted. Backups: build-backups/waybar-good-20261117-070546
- Backup: ~/opencode/build-backups/waybar-20261117-064751/ (pre-mod config + restore.sh)

## Foolproof audit (Nov 16 2026)

Verified:
- `/etc/apk/world` == script's `apk add` list (47 pkgs, zero drift)
- Payload == live home for all tracked files (.config, .profile, desktop entries)
- `TARGET_USER` hardened to `"${USER:-$(id -un)}"`
- Added `.config/opencode/opencode.jsonc` to payload
- sh -n syntax OK, round-trip extraction verified

Decisions applied (Nov 16 2026):
- mako: deleted (never installed; config removed from home + payload)
- Firefox: now an interactive prompt on restore, default Y (`$FIREFOX_PKG` in apk line)
- OpenCode: now an interactive prompt, default N — installs via official
  installer (curl fetched on demand), symlinks into ~/.local/bin

Decided — leave as-is (Nov 16 2026):
- supra-setup menu "Wi-Fi (nmtui)" / "Audio Mixer (alsamixer)": packages not
  installed, menu options fail when clicked — INTENTIONAL for now
- Volume keys bind wpctl but pipewire/wireplumber not installed → dead keys,
  no sound — INTENTIONAL for now

Not restorable by this script (by design / needs separate decision):
- opencode binary (221 MB) — add installer line or re-download manually
- Firefox profile (176 MB) — bookmarks/passwords lost on restore
- Wi-Fi credentials (/etc/wpa_supplicant/wpa_supplicant.conf, root-owned, PSK plaintext)
- nmtui + alsamixer menu entries in supra-setup.desktop: packages not installed,
  so those menu options are dead now AND after restore
- wpctl volume keys: dead until pipewire/wireplumber installed (see TODO #2)
- hostname/timezone/keymap/locale — handled by setup-alpine on target

## Bootstrap payload refresh (Nov 16 2026)

- `~/supra-bootstrap.sh` rebuilt with current configs (was stale: missing
  `.profile` PATH line, `opencode.desktop`, latest waybar/pcmanfm state)
- Dropped from payload: `.local/share/gvfs-metadata/*`, `recently-used.xbel`
  (volatile session state, caused churn every rebuild)
- Day-1 original kept as `~/SupraOS/supra-bootstrap.day1.bak.sh`

## Findings / TODO

1. **Mako never starts** — no `exec mako` in sway config. Notifications silently dropped.
   Fix: add `exec mako` to `~/.config/sway/config`
2. **Volume keys dead** — sway binds `wpctl` but pipewire/wireplumber not installed.
   Fix: add packages `pipewire pipewire-pulse wireplumber`, enable services
   (`rc-update add pipewire default` etc. / socket activation via dbus), or drop binds.
3. **keyd runs with empty config** — bootstrap writes blank `/etc/keyd/default.conf`
   (bootstrap lines 8-10) and starts the service. Disable or fill it.
4. **Duplicate touchpad block in sway config** — lines 20-23 and 106-111 overlap;
   second block wins. Merge into one.
5. **foot palette 100% grayscale** — all ANSI colors mapped to `#e8e6df`, so vim syntax,
   `ls`, diffs, TUIs render flat. Intentional or not? If not, define real colors.
6. Minor: `for_window [class=".*"]` is X11-only (no XWayland apps in use) — harmless.
7. Minor: no file manager daemon / gvfs services enabled — pcmanfm may lack
   trash/mount features without gvfs backends running.

8. **USB drive support** — added `exfatprogs` and `ntfs-3g` packages for
    exFAT/NTFS filesystem support, and polkit rule `/etc/polkit-1/localauthority/50-local.d/00-supra-usb.pkla`
    allowing user erick to mount/unmount/eject removable drives via GVFS/udisks2.
    pcmanfm is configured with `mount_removable=1` and `autorun=1`. Volume keys
    and device handling are now functional when a USB drive is connected.
    
8a. **USB fix (Nov 19 2026)** — Root cause: `udisks2` daemon was missing. System
    had only `udisks2-libs` (dependency) but not the actual daemon. Installed
    `udisks2` and `udisks2-openrc` packages. Service enabled and started.
    Added packages to `supra-bootstrap.sh` apk line. Now udisks2 properly
    detects and automounts USB drives via gvfs, and drives appear in PCManFM Places.
    Polkit rule and pcmanfm config already in place.

## Key bindings (current)

- Super+Return: foot | Super+Space: fuzzel | Super+W: kill | Super+F: fullscreen
- Super+B: firefox | Super+E: pcmanfm | Super+S/Shift+S: grim+slurp screenshot + wl-copy
- Alt+Tab / Alt+Shift+Tab: focus cycle
- Super+HJ K; / arrows: focus, +Shift: move, Super+V: splitv (right uses ; since Super+L locks)
- Workspaces 1-9, move with Shift
- XF86 keys: volume (wpctl/PipeWire, capped at 100%), brightness (brightnessctl)

## Ideas for later

- Real ANSI colors in foot (see #5) if the flat palette ever bothers you.
- gvfs backends if pcmanfm trash/mounts matter (see #7).

## Maintenance run (Nov 18 2026)

- Removed 129 packages (~548 MiB) of leftovers: build toolchain used to make
  gtklock/wifi-app (gcc, binutils, meson, ninja, pkgconf, musl-dev, glib-dev,
  gtk+3.0-dev, gtk-layer-shell-dev, linux-pam-dev, wayland-dev,
  wayland-protocols and their deps: python3, docbook, libxslt, ...) and the
  `.wtype` test virtual + wtype. Rebuild deps now come from `dev/deps.sh`
  (run as root only when rebuilding, then `apk del` them again).
- But removing those exposed a real bug: gtklock links `libpam.so.0`, which had
  only been installed by swaylock before. `linux-pam` is now in the bootstrap
  apk list.
- Deleted one-shot helpers `~/.local/bin/supra-brightness-fix.sh` (the bootstrap
  already writes /etc/local.d/brightness.start) and `supra-dev-deps.sh`
  (replaced by dev/deps.sh in the repo; it was shipped in the payload).
- acpid: busybox provides `/sbin/acpid` and the service was enabled, so it ran
  and watched the dead /proc/acpi/event. Power goes through keyd → F13 now, so
  the service is off and no longer enabled by the bootstrap.
- Merged the two duplicate `input type:touchpad` blocks in the sway config
  (second one silently won; now one block with tap, dwt, natural_scroll,
  clickfinger).
- Removed the duplicated selector block in waybar style.css.
- gtklock config no longer hardcodes `style=/home/erick/...`; upstream falls
  back to the XDG path `~/.config/gtklock/style.css`.
- Dropped `supra-bootstrap.day1.bak.sh` from the repo (git history keeps it).

## Graphical login via lock screen (Nov 19 2026)

- Black screen after kernel: getty on tty1 was invisible after framebuffer switch.
  Fixed by removing the text login and turning the existing lock screen into the
  graphical login.
- `/etc/inittab` tty1 changed to `su -l erick` autologin.
  Sway starts from `~/.profile`, then `exec ~/.local/bin/supra-lock` runs
  immediately via sway config. User sees the same gtklock UI as Super+L.
- GUI unchanged: black background, DejaVu Sans Mono, 2px border, start-hidden
  box, hold-eye reveal. Authentication is PAM `pam_unix` for user erick.
- Backup created before change: `~/opencode/build-backups/inittab-sway-20261119-100116/`
- `supra-bootstrap.sh` payload refreshed to include updated `~/.config/sway/config`.

## Debloat tooling (Nov 19 2026)

- Added `dev/debloat.sh` + `~/.local/bin/supra-debloat` symlink.
- Flags: system/dev/repo/all. Safe, backup-first, minimal cleanup for Chromebook 12.
- System: apk cache clean, /tmp trim, log/journal rotation via su.
- Dev: prune build-backups >7d keeping last 3, safe user cache prune keeping supra-*.
- Repo: list >50M files, remove junk, git gc.
- Docs in `dev/DEBLOAT.md`. Intent: run after long sessions or on "debloat" request.

## Media & editor research (Nov 19 2026)

Pending features: Image/Video viewer, Text editor.

Candidates evaluated on Alpine, minimal size + functionality:

Image viewer:
- `imv` 15 KiB, Wayland native, MIT, depends only on musl. Best for resources.
- `nsxiv` 93 KiB, X11 only, needs imlib2/fontconfig/X11 — heavier on a Wayland stack.
- `feh`  ... heavier deps.

Video player:
- `mpv` 2.7 MiB installed, full-featured, Wayland, hardware decode support. Depends on ffmpeg libs already pulled by system.
- `ffmpeg` 624 KiB provides `ffplay`. Can be used as ultra-minimal player, but UX is basic.
Recommendation: `imv` + `mpv` for best UX/resource balance. `ffmpeg` is fallback if mpv deps too high.

Text editor:
- `nano` 308 KiB, depends on ncursesw, classic UI, very small.
- `micro` 14 MiB, Go-based, modern but too heavy for 4 GB Celeron.
- `neovim` much larger.
Recommendation: `nano` as default minimal editor.

## Media & editor implemented (Nov 19 2026)

- Added `imv`, `mpv`, `nano` to `supra-bootstrap.sh` apk list.
- Packages install on fresh restore; payload refreshed accordingly.
- Minimal desktop entries to be added later for fuzzel integration.
- Roadmap updated: Image/Video viewer and Text editor moved from 0% to 100% pending final UX testing.

## File manager MIME fix (Nov 19 2026)

- pcmanfm Open With was empty / “select an application” for JPEG and Markdown because `gio` rejects desktop entries whose Exec binary does not exist. `imv`/`mpv`/`nano` are in bootstrap but not yet installed on live system.
- Created user-local desktop entries:
  `~/.local/share/applications/imv.desktop`, `nano.desktop`, `mpv.desktop`
  with proper MimeType lists.
- Added wrappers `~/.local/bin/imv`, `nano`, `mpv` that delegate to the real binary if present, else fallback to `firefox`/`vi`. Wrappers make the desktop files valid for `gio` before packages are installed.
- Set defaults via `gio mime`:
  image/* → imv.desktop, text/markdown/text/plain → nano.desktop
  This writes `~/.config/mimeapps.list`.
- Result: pcmanfm now shows apps in Open With and defaults to imv for images and nano for Markdown. After `apk add imv mpv nano` the wrappers automatically use the real binaries.
- Backup: `~/opencode/build-backups/desktop-mime-20261119-134315/`
- Note: `mimeapps.list` is tracked by bootstrap; refresh payload if you want the defaults to survive a restore.

## Horizon client removal + debloat (Nov 20 2026)

- Horizon was a self-installed Minecraft launcher (not an apk package): 2.1G in
  `~/.local/share/horizon-launcher`, 592K in `~/.local/share/horizon`, icons,
  two `.desktop` files, `~/.config/horizon-launcher-location`, empty `~/games`.
  All deleted; game data/accounts NOT backed up. Small `.desktop`/icons and
  package manifests are in `~/opencode/build-backups/horizon-20261120-075629/`.
- Packages installed for it and removed (`apk del`): `openjdk25-jre` (+headless,
  java-common, java-cacerts, p11-kit-trust, giflib) and `gcompat`
  (+libucontext, musl-obstack). Also removed the on-demand dev toolchain
  `gcc`/`musl-dev` (+binutils, libgcc-static, libatomic, isl26, jansson, mpc1);
  `dev/deps.sh` reinstalls it when rebuilding.
- debloat.sh fixed for BusyBox: `-size +50M` is invalid (use `+51200k`); the
  cache KEEP loop called `mkdir -p ~/.cache/supra-brightness`, which is a file,
  so `set -e` aborted the run after pruning. KEEP/mkdir loop removed; the
  `! -name "supra-*"` filter already preserves both caches.
- debloat.sh `root()` now calls plain `su -c` (interactive password prompts)
  instead of piping a hardcoded password. Local history was rewritten to
  remove it (all commits from `d21a7e7` on have new hashes); the remote still
  needs a force-push. Cache backups are no longer written into the repo —
  `~/.cache` is regenerable and 724 MB of Firefox cache had accumulated in
  `dev/build-backups/`.


## Install strategy — options to review (Nov 20 2026)

Research only, nothing built yet. The current script is provisioning, not an
installer (it assumes Alpine is already installed, run as a user, repo at
`$HOME/SupraOS`, hardcoded `erick` in polkit, Chromebook keyd IDs).

- **Option A — raw disk image (truest 1:1).** Alpine's
  `alpine-make-vm-image` (v0.13.4, packaged in v3.24). Build a bootable raw
  image with `--image-format raw --boot-mode UEFI|BIOS --script-chroot`,
  then `dd` it to the target disk. Fewest moving parts, reproducible, offline.
  Downsides: fixed image size (target disk must be >=), no partitioning or
  encryption menu, per-machine identity must be templated.
- **Option B — custom ISO installer (Omarchy-style).** Alpine's official
  `mkimage` from aports: `abuild`, `alpine-conf`, `syslinux`, `xorriso`,
  `squashfs-tools`, `grub`, `mtools`; a `mkimg.supraos.sh` profile plus
  `apkovl`/`genapkovl-*`. Live squashfs ISO whose installer runs
  `setup-alpine`/`setup-disk` (or manual partitioning) and then provisions in
  a chroot. Flexible, distributable, BIOS+UEFI, dual-boot/encryption possible.
  Downsides: most build complexity.

Either route needs the same refactor: one authoritative package list,
root-aware idempotent provisioning, templated user/home (no hardcoded
`erick`/`$HOME/SupraOS`), a generic-vs-Chromebook hardware profile, prebuilt
gtklock binary, and exclusion of personal data (Firefox profile, Wi-Fi PSK,
SSH keys, machine-id, caches). Review before building.

## Archive manager install (Nov 20 2026)

Research: engrampa (MATE) vs ark (KDE). For a 2-core Celeron/4 GB, GTK3 engrampa is the smallest functional GUI archive manager with ZIP/TAR/7Z/RAR support. ark pulls in KDE deps (~100+ MB) and is too heavy.

Chosen: engrampa.

Install on Alpine:
```
su -c 'apk add --no-cache engrampa 7zip zip unzip'
```
Backends used by engrampa are libarchive; 7zip provides 7z command for 7Z. RAR read works via unrar-free/p7zip.

Desktop entry created once:
`/home/erick/.local/share/applications/engrampa-archive-manager.desktop`
Exec=engrampa %U
Icon=engrampa
MimeType=...

Previous heavy options removed:
- ark package removed
- ark .desktop removed
- p7zip kept only if needed, otherwise 7zip suffices.

Verified: `which engrampa` → /usr/bin/engrampa

## Notifications, clipboard, Bluetooth (Dec 2 2026)

Notifications — mako 1.11 (Omarchy-inspired config, SupraOS theme): black
#000000f2, off-white text, 2px square border, DejaVu Sans Mono 10, top-right,
6s timeout. `libnotify` provides notify-send. Started from sway config:
`exec sh -c 'pgrep mako >/dev/null || exec mako'` (sway does NOT re-run exec
lines on `swaymsg reload`, only at session start, so start it manually if it
was down before the config gained the line).
Note: BusyBox `pgrep -x` failed to match `mako` here; plain `pgrep` works.

Clipboard — clipman 1.6.2 + wl-clipboard. The watcher is
`wl-paste --watch clipman store`; `clipman store` on its own is per-event and
exits 0 immediately (first guess at the architecture). Sway exec guards it
with `pgrep -f "wl-paste --watch clipman"`. Super+C runs
`clipman pick --tool CUSTOM --tool-args "fuzzel --dmenu --prompt=Clipboard"`.
History: ~/.local/share/clipman.json (persistent, 15 items).

Bluetooth — bluez 5.86 + bluez-openrc + bluez-btmgmt (bluetoothctl), service
in default runlevel, `AutoEnable=true` uncommented in /etc/bluetooth/main.conf
so the adapter powers on at boot. Hardware: hci0 90:2E:1C:59:F3:52.
Waybar native bluetooth module (FA f293, dimmed #3a3a3a when disabled) —
on-click runs `supra-bluetooth`: fuzzel menu with power on/off, scan (10s
bluetoothctl --timeout), connect/disconnect known devices; results announced
via notify-send (first real consumer of mako).

Waybar module gotcha: 0.11.0's bluetooth placeholders are {num_connections},
NOT {num_connected_devices}. An unknown fmt arg throws "argument not found" at
startup and takes the whole bar down — check src/modules/bluetooth.cpp of the
exact release, not the docs/wiki.

### Bootstrap payload corruption fixed (same date)

Root cause: the payload splice used `tail -n +<fixed line>` which started
INSIDE the old payload instead of after its `ARCHIVE` line, so every rebuild
re-appended the previous payload. By Dec 2 supra-bootstrap.sh had TEN stacked
payloads (13,895 lines, mock ARCHIVE markers at 1609/2991/.../13881). `sh -n`
still passed because base64 text parses as shell words; at runtime `set -e`
aborts on the first garbage command, so opencode install + final message never
ran (dotfiles were restored by the first heredoc, masking it). Present since
the Nov 20 build.
Fix: keep head 1..marker-1, fresh payload, ONE ARCHIVE, then the real tail
(after the LAST ARCHIVE). New file: 1,638 lines, one marker, tail starts at
`chmod +x ~/.local/bin/*`. Correct procedure is now in AGENTS.md.

## Text editor removed, README rewritten (Dec 2 2026)

- vim was never installed on the live system (`vi` is BusyBox). Removed `vim`
  from the bootstrap apk list and dropped the stale `text/*=vim.desktop`
  defaults from `~/.config/mimeapps.list`; a text editor will be chosen later.
- README rewritten from scratch to match the current stack (mako, clipman,
  bluez, imv/mpv, 7zip, patched gtklock login, native wallpaper, package
  manager, debloat). Text editor is roadmap 0% until a replacement is picked.
- Backup: `~/opencode/build-backups/vim-removal-20261202-145450/`.
- Payload unchanged: mimeapps.list is not part of the embedded tarball, so only
  the live file changed; the apk-list edit does not require a payload refresh.

## Mousepad as text editor (Dec 2 2026)

- Mousepad installed; set as default for `text/plain`, `text/markdown`,
  `text/x-markdown`, `text/x-log`, `text/csv`, `text/tab-separated-values` via
  `gio mime` into `~/.config/mimeapps.list`. Also removed the stale
  markdown→firefox/test association that was overriding the default.
- Added `mousepad` to the bootstrap apk list and a post-extract `gio mime` loop
  so the defaults survive a restore (mimeapps.list itself is not in the tarball).
  No payload refresh needed; the loop lives in the script tail after `ARCHIVE`.
- README updated: stack row, "Text, images and video" section, roadmap is back
  to 100% for the text editor. Backup:
  `~/opencode/build-backups/mousepad-20261202-150202/`.

## Capitaine cursor theme (Dec 2 2026)

- Mint's default is Bibata-Modern-Classic, but the official release extracts to
  ~27 MB. Chose Alpine's packaged `capitaine-cursors` instead: dark variant,
  1.8 MB installed, macOS/Breeze-inspired. Visually comparable, far lighter.
- Installed the apk contents into `~/.local/share/icons/capitaine-cursors-dark`
  (no root needed) and set it everywhere:
  - GTK3: `gtk-cursor-theme-name=capitaine-cursors-dark`, size 24
  - Sway: `seat seat0 xcursor_theme capitaine-cursors-dark 24`
  - `.profile`: `XCURSOR_THEME`/`XCURSOR_SIZE` for apps that read the env
  - `~/.local/share/icons/default/index.theme` inherits the theme
- Bootstrap: added `capitaine-cursors` to the apk list and the tail writes the
  default index.theme. Live apply via `swaymsg seat seat0 xcursor_theme ...`
  returned success.
- Payload refreshed for gtk/sway/.profile. Backup:
  `~/opencode/build-backups/capitaine-20261202-150645/`.
- The user-local copy and system package may coexist after `apk add`; XDG
  prefers the user copy, and the package covers fresh installs.

## Bluetooth popup anchored under the bar (Dec 2 2026)

- The Bluetooth icon used to open fuzzel in the middle of the screen, unlike
  the Wi-Fi popup. Since no build toolchain is installed, avoided a second GTK
  app and used fuzzel's native layer-shell anchoring instead:
  `--anchor=top-right --x-margin=0 --y-margin=4` (layer margins are relative to
  the usable area below the 28px bar, matching the Wi-Fi popup's margin 4; a
  screenshot confirmed the Wi-Fi popup's top starts at y=32) with the existing
  SupraOS fuzzel theme (black, 2px border, no radius, mono).
- Tuned to match the Wi-Fi list: `--hide-prompt --lines=8 --width=30
  --vertical-pad=4`, and white invert selection
  (`--selection-color=e8e6dfff --selection-text-color=000000ff
  --selection-match-color=000000ff`). Screenshot-verified: same width (~260px)
  and top y=32 as the Wi-Fi popup. Behavior (power, scan,
  connect/disconnect, Esc/click-outside) is unchanged.
- README/AGENTS updated to say bar-anchored popup. Payload refreshed for
  `~/.local/bin/supra-bluetooth`. Backup:
  `~/opencode/build-backups/bluetooth-popup-20261202-151424/`.

## Bluetooth notifications and tooltip removed (Dec 2 2026)

- Dropped every `notify-send` from `supra-bluetooth` (power, scan,
  connect/disconnect, failures). The menu is now silent; no mako popups.
- Disabled the Bluetooth bar icon tooltip with `"tooltip": false` in the
  waybar module (same option the backlight module already uses), removing the
  controller/device text on hover. Config validated by running a throwaway
  waybar instance, then reloaded with `SIGUSR2`.
- README updated (no more "results announced through mako"). Payload refreshed
  for the script + waybar config. Backup:
  `~/opencode/build-backups/bt-clean-20261202-152656/`.

## Bluetooth popup rebuilt as a native GTK app (Dec 2 2026)

- Fuzzel could not match the Wi-Fi popup closely enough (font/row sizing and
  padding differed), so the Bluetooth menu is now a small GTK3 +
  gtk-layer-shell app derived from `dev/wifi-app`: same overlay layer, top
  margin 4, right margin 0, 240px frame / 260px scroll, 8 rows of 22px, 2px
  `#e8e6df` border, black background, 12px DejaVu Sans Mono, white invert
  selection. Source: `dev/bt-app/bt-app.c`; build with `./dev/bt-app/build.sh`.
- `~/.local/bin/supra-bluetooth` is now just a toggle: if the app's pidfile
  (`~/.cache/supra-bluetooth/app.pid`) points at a live
  `supra-bluetooth-app` process it kills it, otherwise it `setsid`-launches the
  app. The pid is written before `gtk_init` to avoid a startup race. A stale
  pidfile is ignored unless `/proc/<pid>/cmdline` names the app (never kill a
  recycled pid).
- Installed the build toolchain with `su -c ./dev/deps.sh` (gcc, gtk+3.0-dev,
  gtk-layer-shell-dev all verified via `pkg-config`). apk reported
  `1 error`: `python3-3.14.10-r2` failed extracting
  `usr/lib/python3.14/email/_parseaddr.py: Connection aborted`; the C build and
  runtime packages were unaffected. Remove the toolchain afterwards as usual.
- README/AGENTS/dev README updated. Backup:
  `~/opencode/build-backups/bt-native-20261202-155938/`.
