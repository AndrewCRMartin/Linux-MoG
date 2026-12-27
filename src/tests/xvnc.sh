# Sourced by the GTK tests (mog_gtk.sh, mog_gl.sh, companions_gtk.sh):
# a headless X server with OpenGL (Mesa's, in software) for MoGLi,
# which draws its molecule with OpenGL only. Xvnc with no port: nothing
# appears on the desktop, and nothing can connect to it. Sets DISPLAY
# and GDK_BACKEND, and n (the display's number); stops the server when
# the test ends. Exit 77 (skipped) if Xvnc is not installed.
#
# 27.12.26 Original   By: CLAUDE

command -v Xvnc >/dev/null || { echo "no Xvnc: skipped"; exit 77; }
unset WAYLAND_DISPLAY
xv=
for n in $(seq 140 199); do
   [ -e /tmp/.X11-unix/X$n ] || [ -e /tmp/.X$n-lock ] && continue
   Xvnc ":$n" -SecurityTypes None -rfbport -1 -nolisten tcp \
        -geometry 1280x1024 -depth 24 >xvnc.log 2>&1 &
   xv=$!
   for i in $(seq 1 30); do
      [ -e /tmp/.X11-unix/X$n ] && break
      kill -0 "$xv" 2>/dev/null || break
      sleep 0.2
   done
   if [ -e /tmp/.X11-unix/X$n ] && kill -0 "$xv" 2>/dev/null; then break; fi
   kill "$xv" 2>/dev/null; wait "$xv" 2>/dev/null; xv=
done
[ -n "$xv" ] || { echo "no free X display"; exit 1; }
trap 'kill $xv 2>/dev/null; wait $xv 2>/dev/null' EXIT
export DISPLAY=:$n GDK_BACKEND=x11
