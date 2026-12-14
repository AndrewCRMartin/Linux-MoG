#!/bin/bash
# Install MoG's icon and a desktop launcher for this user (no root):
#   linux/icons/install.sh [--uninstall]
# The icons go in ~/.local/share/icons/hicolor (all sizes, and the SVG),
# the launcher in ~/.local/share/applications/mog.desktop, running this
# checkout's bin/mog (build it first). Add --desktop to put a copy of
# the launcher on the desktop too.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
bin=$(cd "$here/../../bin" 2>/dev/null && pwd) || bin=$here/../../bin
data=${XDG_DATA_HOME:-$HOME/.local/share}
icons=$data/icons/hicolor
apps=$data/applications
desktop=$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")

uninstall=0 todesktop=0
for a in "$@"; do
   case $a in
   --uninstall) uninstall=1 ;;
   --desktop)   todesktop=1 ;;
   *) echo "usage: $0 [--desktop] [--uninstall]" >&2; exit 2 ;;
   esac
done

if [ $uninstall = 1 ]; then
   rm -fv "$apps/mog.desktop" "$desktop/mog.desktop"
   for f in "$here"/hicolor/*/apps/mog.*; do
      rel=${f#"$here/hicolor/"}
      rm -fv "$icons/$rel"
   done
else
   [ -x "$bin/mog" ] || echo "warning: $bin/mog is not built yet" >&2
   for f in "$here"/hicolor/*/apps/mog.*; do
      rel=${f#"$here/hicolor/"}
      install -Dm644 "$f" "$icons/$rel"
   done
   mkdir -p "$apps"
   sed "s|@BIN@|$bin|g" "$here/mog.desktop.in" > "$apps/mog.desktop"
   chmod 644 "$apps/mog.desktop"
   echo "installed $apps/mog.desktop and $icons/*/apps/mog.*"
   if [ $todesktop = 1 ] && [ -d "$desktop" ]; then
      install -m755 "$apps/mog.desktop" "$desktop/mog.desktop"
      # GNOME asks before running an untrusted launcher: trust this one
      gio set "$desktop/mog.desktop" metadata::trusted true 2>/dev/null || true
      echo "installed $desktop/mog.desktop"
   fi
fi
gtk-update-icon-cache -q -t "$icons" 2>/dev/null || true
update-desktop-database -q "$apps" 2>/dev/null || true
