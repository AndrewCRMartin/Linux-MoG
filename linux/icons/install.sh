#!/bin/bash
# Install MoGLi's icon and a desktop launcher for this user (no root):
#   linux/icons/install.sh [--desktop] [--uninstall]
# The icons go in ~/.local/share/icons/hicolor (all sizes, and the SVG),
# the launcher in ~/.local/share/applications/mogli.desktop, running this
# checkout's bin/mogli (build it first). Add --desktop to put a copy of
# the launcher on the desktop too. A launcher from before MoG was renamed
# MoGLi (mog.desktop, running this checkout's bin/mog) is taken out, with
# its icons (apps/mog.*), either way.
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

# The old MoG launcher and icons, if the launcher is this checkout's
if grep -qxF "Exec=$bin/mog %f" "$apps/mog.desktop" 2>/dev/null; then
   if grep -qxF "Exec=$bin/mog %f" "$desktop/mog.desktop" 2>/dev/null; then
      rm -fv "$desktop/mog.desktop"
   fi
   rm -fv "$apps/mog.desktop"
   for f in "$here"/hicolor/*/apps/mogli.*; do
      rel=${f#"$here/hicolor/"}
      rel=${rel%/mogli.*}/mog.${f##*.}
      rm -fv "$icons/$rel"
   done
fi

if [ $uninstall = 1 ]; then
   rm -fv "$apps/mogli.desktop" "$desktop/mogli.desktop"
   for f in "$here"/hicolor/*/apps/mogli.*; do
      rel=${f#"$here/hicolor/"}
      rm -fv "$icons/$rel"
   done
else
   [ -x "$bin/mogli" ] || echo "warning: $bin/mogli is not built yet" >&2
   for f in "$here"/hicolor/*/apps/mogli.*; do
      rel=${f#"$here/hicolor/"}
      install -Dm644 "$f" "$icons/$rel"
   done
   mkdir -p "$apps"
   sed "s|@BIN@|$bin|g" "$here/mogli.desktop.in" > "$apps/mogli.desktop"
   chmod 644 "$apps/mogli.desktop"
   echo "installed $apps/mogli.desktop and $icons/*/apps/mogli.*"
   if [ $todesktop = 1 ] && [ -d "$desktop" ]; then
      install -m755 "$apps/mogli.desktop" "$desktop/mogli.desktop"
      # GNOME asks before running an untrusted launcher: trust this one
      gio set "$desktop/mogli.desktop" metadata::trusted true 2>/dev/null || true
      echo "installed $desktop/mogli.desktop"
   fi
fi
gtk-update-icon-cache -q -t "$icons" 2>/dev/null || true
update-desktop-database -q "$apps" 2>/dev/null || true
