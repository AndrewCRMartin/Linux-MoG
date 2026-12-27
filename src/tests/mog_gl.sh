#!/bin/bash
# MoGLi's OpenGL display (gtk/mog_gl.c, mogli/glview.c) against its own
# drawing (MOG_GL=0), driven by a MOG_GTK_SCRIPT (see gtk/mog_gtk.c) on a
# headless X server (Xvnc with no port: nothing appears on the desktop,
# and nothing can connect to it) with OpenGL (Mesa's, in software):
# every turn, move and zoom must leave the atoms where MoGLi's own maths
# puts them, the pictures must match but for the odd pixel of a line,
# and picking, labels, depth cue, torsion, Move Group and saving must
# work as before.
#   mog_gl.sh path/to/mog butane.mog workdir
# Exit 77 (skipped) if Xvnc is not installed, or its X server has no
# OpenGL for GTK.
set -u
PROG=$(realpath "$1") SAMPLE=$(realpath "$2") WORK=$3
HERE=$(cd "$(dirname "$0")" && pwd)

command -v Xvnc >/dev/null || { echo "no Xvnc: skipped"; exit 77; }
rm -rf "$WORK"
mkdir -p "$WORK" && cd "$WORK" || exit 1
cp "$SAMPLE" butane.mog
unset WAYLAND_DISPLAY
export XDG_RUNTIME_DIR=$WORK/run
export MOG_GTK_PREFS=$WORK/config/mogli/preferences
mkdir -m 700 run

# A free X display
xv=
for n in $(seq 140 179); do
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

fails=0
fail() { echo "FAIL: $*"; fails=$((fails + 1)); }

# run SCRIPT OUT [VAR=VALUE...]: MoGLi, with SCRIPT
run() {
   local script=$1 out=$2
   shift 2
   env "$@" MOG_GTK_DEBUG=1 MOG_GTK_WORKAREA=1200x900 \
       MOG_GTK_SCRIPT=$script timeout 60 "$PROG" >"$out" 2>&1
   echo "exit $?" >>"$out"
}
# both NAME: gl/NAME.txt, with @OUT@ for gl/NAME.gl or gl/NAME.sw, with
# OpenGL and without
both() {
   sed "s#@OUT@#$PWD/$1.gl#g" "$1.txt" > "$1.gl.txt"
   sed "s#@OUT@#$PWD/$1.sw#g" "$1.txt" > "$1.sw.txt"
   run "$PWD/$1.gl.txt" "$1.gl.out"
   run "$PWD/$1.sw.txt" "$1.sw.out" MOG_GL=0
   grep -q '^exit 0$' "$1.gl.out" || fail "$1: OpenGL run: $(tail -1 "$1.gl.out")"
   grep -q '^exit 0$' "$1.sw.out" || fail "$1: software run: $(tail -1 "$1.sw.out")"
}
# views NAME: the atoms after each view command (VIEW: j x y z h dispx
# dispy), the same with OpenGL as without
views() {
   local a b
   a=$(grep '^VIEW: [0-9]' "$1.gl.out")
   b=$(grep '^VIEW: [0-9]' "$1.sw.out")
   [ -n "$b" ] || fail "$1: no views"
   [ "$a" = "$b" ] || fail "$1: the views differ: $(diff <(echo "$a") <(echo "$b") | head -4)"
}
# differ A B: pixels that differ; count PNG RRGGBB: pixels of a colour
differ() { python3 -I "$HERE/pngdiff.py" "$1" "$2"; }
count() {
   python3 -I - "$1" "$HERE/pngdiff.py" "$2" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
c = bytes.fromhex(sys.argv[3])
print(sum(p == c for r in rows for p in r))
EOS
}
# pictures NAME K BACKGROUND: NAME.gl.K.png and NAME.sw.K.png: lines
# drawn, and the same but for a few pixels (llvmpipe's lines and MoGLi's
# own can step at a different pixel, most where two bonds run close:
# under 1 in 10)
pictures() {
   local a=$1.gl.$2.png b=$1.sw.$2.png d bg drawn
   [ -s "$a" ] && [ -s "$b" ] || { fail "$1: no picture $2"; return; }
   d=$(differ "$a" "$b")
   bg=$(count "$b" "$3")
   drawn=$(python3 -I - "$b" "$HERE/pngdiff.py" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
print(w * h)
EOS
)
   drawn=$((drawn - bg))
   [ "$drawn" -gt 300 ] || fail "$1: picture $2: only $drawn pixels drawn"
   [ $((d * 10)) -lt "$drawn" ] ||
      fail "$1: picture $2: $d pixels differ, of $drawn drawn"
}

# ---- OpenGL there, and not with MOG_GL=0
printf 'file butane.mog\nmenu File/Open/MoG File\nwait\nview\nquit 0\n' > start.txt
both start
grep -q '^MoGLi display: OpenGL' start.gl.out || {
   echo "no OpenGL on this X server: skipped"
   grep '^MoGLi display' start.gl.out
   exit 77
}
grep -q '^VIEW: OpenGL, 14 atoms' start.gl.out || fail "VIEW: OpenGL: $(grep '^VIEW: [a-zA-Z]' start.gl.out)"
grep -q '^MoGLi display: software (MOG_GL=0)' start.sw.out ||
   fail "MOG_GL=0: $(grep '^MoGLi display' start.sw.out)"
grep -q '^VIEW: software, 14 atoms' start.sw.out || fail "VIEW: software"
views start

# ---- The panel's buttons, held, the mouse's drags and the wheel, then
# Set View, Recentre and a smaller window; the pictures, the window's
# too
printf '%s\n' 'file butane.mog' 'menu File/Open/MoG File' 'wait' \
   'button 1 5' 'button 3 4' 'button 9 1' 'button 14 2' 'png @OUT@.0.png' 'view' \
   'drag left 50 -40' 'drag left+shift 30 20' 'drag right 10 -10' \
   'drag left+ctrl 0 -10' 'wheel 2' 'png @OUT@.1.png' 'shot @OUT@.w.png' 'view' \
   'button 5 3' 'button 10 2' 'button 12 3' 'button 15 1' 'view' \
   'menu Modify/Set View' 'png @OUT@.2.png' 'view' \
   'button 8 2' 'menu Display/Recentre' 'png @OUT@.3.png' 'view' \
   'resize 700 500' 'wait' 'wait' 'button 2 3' 'png @OUT@.4.png' 'view' \
   'quit 0' > move.txt
both move
views move
for k in 0 1 2 3 4; do pictures move $k 000000; done
[ "$(count move.gl.w.png 000000)" -gt 100000 ] ||
   fail "window picture (shot): no OpenGL display in it"

# ---- Labels (on the overlay) while turning, a background and label
# colour, and depth cue (on at the start: the far half of each bond
# dim; then off)
printf '%s\n' 'file butane.mog' 'menu File/Open/MoG File' 'wait' \
   'entry 0 #203040' 'menu Colour/Background Colour' \
   'entry 0 #C08040' 'menu Colour/Label Colour' \
   'menu Display/Labels/All Atoms' 'button 3 6' 'png @OUT@.0.png' 'view' \
   'menu Display/Depth Cue' 'button 1 4' 'png @OUT@.1.png' 'view' \
   'quit 0' > look.txt
both look
views look
pictures look 0 203040
pictures look 1 203040

# ---- Display As > Ball and Stick: a sphere on each atom, the same
# drawn by OpenGL (triangles, scaled by the zoom) as by MoGLi; then
# Wireframe: the bonds alone, as at the start; Ball and Stick again,
# turned, zoomed in and out
printf '%s\n' 'file butane.mog' 'menu File/Open/MoG File' 'wait' \
   'png @OUT@.0.png' 'menu Display/Display As/Ball and Stick' \
   'png @OUT@.1.png' 'menu Display/Display As/Wireframe' \
   'png @OUT@.5.png' 'menu Display/Display As/Ball and Stick' \
   'button 3 6' 'png @OUT@.2.png' 'wheel -2' 'png @OUT@.3.png' \
   'wheel 4' 'png @OUT@.4.png' 'view' 'quit 0' > balls.txt
both balls
views balls
for k in 0 1 2 3 4 5; do pictures balls $k 000000; done
for m in gl sw; do
   wire=$(count balls.$m.0.png 000000)
   ball=$(count balls.$m.1.png 000000)
   [ $((wire - ball)) -gt 300 ] ||
      fail "Ball and Stick ($m): no spheres ($wire, $ball background)"
done
# (the zoom: in, more drawn than before; out, less)
[ "$(count balls.gl.3.png 000000)" -lt "$(count balls.gl.2.png 000000)" ] &&
[ "$(count balls.gl.4.png 000000)" -gt "$(count balls.gl.2.png 000000)" ] ||
   fail "Ball and Stick: the spheres not zoomed with OpenGL"
for m in gl sw; do
   [ "$(differ balls.$m.0.png balls.$m.5.png)" = 0 ] ||
      fail "Wireframe ($m): not the picture without spheres"
done
a=$(count look.gl.0.png C08040) b=$(count look.sw.0.png C08040)
[ "$b" -gt 200 ] && [ $(( (a - b) * (a - b) * 100 )) -lt $((b * b)) ] ||
   fail "labels: $a label pixels with OpenGL, $b without"
# colours (more than 20 pixels of each) GL SW N: the same with OpenGL
# as without, N of them
colours() {
   python3 -I - "$1" "$2" "$HERE/pngdiff.py" "$3" <<'EOS'
import sys
exec(open(sys.argv[3]).read().split('\n(w1, h1, a)')[0])
cols = []
for f in sys.argv[1:3]:
    w, h, rows = pixels(f)
    c = {}
    for r in rows:
        for p in r:
            c[p] = c.get(p, 0) + 1
    cols.append({p for p, n in c.items() if n > 20})
if cols[0] != cols[1] or len(cols[0]) != int(sys.argv[4]):
    print(sorted(p.hex() for p in cols[0]), sorted(p.hex() for p in cols[1]))
    sys.exit(1)
EOS
}
c=$(colours look.gl.0.png look.sw.0.png 4) || fail "depth cue on: colours $c"
c=$(colours look.gl.1.png look.sw.1.png 3) || fail "depth cue off: colours $c"

# ---- Picking after a turn with OpenGL, and Torsion: the four atoms
# picked where MoGLi's own maths shows them, a turn about the bond, the
# torsion angle and the file saved
printf '%s\n' 'file butane.mog' 'menu File/Open/MoG File' 'wait' \
   'button 1 3' 'button 9 2' 'view' 'quit 0' > where.txt
run "$PWD/where.txt" where.out MOG_GL=0
at() { awk -v j="$1" '$1 == "VIEW:" && $2 == j {print $7, $8}' where.out; }
printf '%s\n' 'file butane.mog' 'menu File/Open/MoG File' 'wait' \
   'button 1 3' 'button 9 2' 'menu Modify/Torsion' \
   "click $(at 0)" "click $(at 1)" "click $(at 2)" "click $(at 3)" 'view' \
   'button 7 4' 'status' 'button 3 3' 'drag left 20 10' 'button 6 2' 'status' \
   'png @OUT@.0.png' 'view' 'menu Modify/Torsion' \
   'file @OUT@.mog' 'menu File/Save As/MoG File' 'quit 0' > tor.txt
both tor
views tor
pictures tor 0 000000
a=$(grep '^STATUS: Torsion angle' tor.gl.out) b=$(grep '^STATUS: Torsion angle' tor.sw.out)
[ "$(echo "$b" | wc -l)" = 2 ] || fail "torsion: picked? $(grep -c '^STATUS' tor.sw.out) status lines"
[ "$a" = "$b" ] || fail "torsion: $a, not $b"
cmp -s tor.gl.mog tor.sw.mog || fail "torsion: the files saved differ"
cmp -s tor.gl.mog butane.mog && fail "torsion: the file saved is unchanged"

# ---- Move Group: a second molecule (an atom), picked, turned and
# moved alone; its new place saved
{ echo "   15"; sed -n 2,16p butane.mog
  echo '  -0.800  -3.300   0.000    0    0    0    0 X1   Xx      2 0'; } > two.mog
printf '%s\n' 'file two.mog' 'menu File/Open/MoG File' 'wait' 'view' 'quit 0' > where.txt
run "$PWD/where.txt" where.out MOG_GL=0
printf '%s\n' 'file two.mog' 'menu File/Open/MoG File' 'wait' \
   'menu Modify/Move Group' "click $(at 14)" 'button 9 5' 'button 11 3' \
   'button 1 4' 'drag right 40 -60' 'wheel -2' 'png @OUT@.0.png' 'view' \
   'menu Modify/Move Group' 'button 3 6' 'png @OUT@.1.png' 'view' \
   'file @OUT@.mog' 'menu File/Save As/MoG File' 'quit 0' > group.txt
both group
views group
pictures group 0 000000
pictures group 1 000000
cmp -s group.gl.mog group.sw.mog || fail "Move Group: the files saved differ"
# saved FILE LINES: atoms' coordinates (the file saved has a VERSION
# line, and more link columns)
saved() { grep -v '^VERSION' "$1" | sed -n "$2p" | awk '{print $1, $2, $3}'; }
[ "$(saved group.gl.mog 17)" != "$(saved two.mog 17)" ] ||
   fail "Move Group: the atom did not move"
[ "$(saved group.gl.mog 3,16)" = "$(saved two.mog 3,16)" ] ||
   fail "Move Group: butane moved in the file"

[ "$fails" = 0 ] || { echo "$fails failed"; exit 1; }
echo "OpenGL display: all the same as MoGLi's own"
