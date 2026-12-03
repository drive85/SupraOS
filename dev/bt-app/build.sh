#!/bin/sh
# build + install the bluetooth popup app (needs: gcc musl-dev pkgconf gtk+3.0-dev gtk-layer-shell-dev)
cd "$(dirname "$0")" || exit 1
PKGS="gtk+-3.0 gtk-layer-shell-0"
# word splitting of pkg-config output is intentional
# shellcheck disable=SC2046
cc $(pkg-config --cflags $PKGS) -O2 -Wall -o supra-bluetooth-app bt-app.c $(pkg-config --libs $PKGS) || exit 1
install -m 755 supra-bluetooth-app ~/.local/bin/
echo "installed ~/.local/bin/supra-bluetooth-app"
