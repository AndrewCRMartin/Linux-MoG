#!/bin/bash
# MoGLi's display, drawn by OpenGL alone (gtk/mog_gl.c, mogli/glview.c),
# driven by a MOG_GTK_SCRIPT (see gtk/mog_gtk.c) on a headless X server
# with OpenGL, Mesa's in software (xvnc.sh). Every turn, move and zoom
# must leave the atoms where MoGLi's own maths put them before OpenGL
# drew alone (gl/*.view: the atoms' coordinates and pixels, as MoGLi's
# software drawing made them), torsion and Move Group must turn and
# save as they did (gl/tor.*, gl/group.pdb), and the pictures, labels,
# depth cue and Display As's spheres (shaded, zoomed, CPK) be drawn,
# and Render > Surface's surfaces (their areas, transparency, turned
# with the atoms, not during Move Group), and the panel's Slab.
# Without OpenGL (an X server with no GLX) MoGLi must say so and stop.
#   mog_gl.sh path/to/mog butane.mog workdir
# Exit 77 (skipped) if Xvnc is not installed, or its X server has no
# OpenGL for GTK.
#
# 27.12.26 OpenGL alone: against gl/ (made by the software drawing,
#          before it went), not MOG_GL=0  By: CLAUDE
# 29.12.26 Render > Surface  By: CLAUDE
# 29.12.26 Render > Surface's All atoms box  By: CLAUDE
# 29.12.26 Render > Surface's Colour by the atoms and Colour
#          By: CLAUDE
# 29.12.26 The Slab buttons (and the panel's buttons renumbered: Slab's
#          are 8-10, Translate's 11-16, Zoom's 17-18)  By: CLAUDE
set -u
PROG=$(realpath "$1") SAMPLE=$(realpath "$2") WORK=$3
HERE=$(cd "$(dirname "$0")" && pwd)
GOLD=$HERE/gl

rm -rf "$WORK"
mkdir -p "$WORK" && cd "$WORK" || exit 1
cp "$SAMPLE" butane.mog
export XDG_RUNTIME_DIR=$WORK/run
export MOG_GTK_PREFS=$WORK/config/mogli/preferences
export MOG_GTK_MACROS=$WORK/config/mogli/macros
mkdir -m 700 run

# A headless X server with OpenGL
source "$HERE/xvnc.sh"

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
# one NAME: NAME.txt, with @OUT@ for NAME (its pictures and files)
one() {
   sed "s#@OUT@#$PWD/$1#g" "$1.txt" > "$1.run.txt"
   run "$PWD/$1.run.txt" "$1.out"
   grep -q '^exit 0$' "$1.out" || fail "$1: $(tail -1 "$1.out")"
}
# views NAME: the atoms after each view command (VIEW: j x y z h dispx
# dispy) as MoGLi's own maths put them (gl/NAME.view)
views() {
   local a
   a=$(grep '^VIEW: [0-9]' "$1.out")
   [ -n "$a" ] || fail "$1: no views"
   [ "$a" = "$(cat "$GOLD/$1.view")" ] ||
      fail "$1: the views differ: $(diff <(echo "$a") "$GOLD/$1.view" | head -4)"
}
# differ A B: pixels that differ; count PNG RRGGBB: pixels of a colour;
# ncolours PNG: colours of more than 20 pixels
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
ncolours() {
   python3 -I - "$1" "$HERE/pngdiff.py" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
c = {}
for r in rows:
    for p in r:
        c[p] = c.get(p, 0) + 1
print(sum(n > 20 for n in c.values()))
EOS
}
# pictures NAME K BACKGROUND: NAME.K.png has more than 300 pixels drawn
pictures() {
   local a=$1.$2.png drawn
   [ -s "$a" ] || { fail "$1: no picture $2"; return; }
   drawn=$(python3 -I - "$a" "$HERE/pngdiff.py" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
print(w * h)
EOS
)
   drawn=$((drawn - $(count "$a" "$3")))
   [ "$drawn" -gt 300 ] || fail "$1: picture $2: only $drawn pixels drawn"
}

# ---- OpenGL there
printf 'command OPENMOG butane.mog\nwait\nview\nquit 0\n' > start.txt
one start
grep -q '^MoGLi display: OpenGL' start.out || {
   echo "no OpenGL on this X server: skipped"
   grep '^MoGLi display' start.out
   exit 77
}
grep -q '^VIEW: OpenGL, 14 atoms' start.out ||
   fail "VIEW: OpenGL: $(grep '^VIEW: [a-zA-Z]' start.out)"
views start

# ---- No OpenGL (an X server without GLX): a message, exit status 1
for m in $(seq 200 239); do
   [ -e /tmp/.X11-unix/X$m ] || [ -e /tmp/.X$m-lock ] && continue
   Xvnc ":$m" -SecurityTypes None -rfbport -1 -nolisten tcp \
        -extension GLX -geometry 1024x768 -depth 24 >xvnc2.log 2>&1 &
   xv2=$!
   for i in $(seq 1 30); do
      [ -e /tmp/.X11-unix/X$m ] && break
      kill -0 "$xv2" 2>/dev/null || break
      sleep 0.2
   done
   [ -e /tmp/.X11-unix/X$m ] && kill -0 "$xv2" 2>/dev/null && break
   kill "$xv2" 2>/dev/null; wait "$xv2" 2>/dev/null; xv2=
done
if [ -n "${xv2:-}" ]; then
   DISPLAY=:$m MOG_GTK_SCRIPT=start.txt timeout 60 "$PROG" \
      > nogl.out 2>&1
   rc=$?
   kill "$xv2" 2>/dev/null; wait "$xv2" 2>/dev/null
   [ $rc = 1 ] && grep -q '^MoGLi: MoGLi needs OpenGL' nogl.out ||
      fail "no OpenGL: exit $rc: $(tail -2 nogl.out | tr '\n' '/')"
else
   echo "no second X server: no OpenGL not tried"
fi

# ---- The panel's buttons, held, the mouse's drags and the wheel, then
# Set View, Recentre and a smaller window; the pictures, the window's
# too
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'button 1 5' 'button 3 4' 'button 7 1' 'button 12 2' 'png @OUT@.0.png' 'view' \
   'drag left 50 -40' 'drag left+shift 30 20' 'drag right 10 -10' \
   'drag left+ctrl 0 -10' 'wheel 2' 'png @OUT@.1.png' 'shot @OUT@.w.png' 'view' \
   'button 5 3' 'button 8 2' 'button 10 3' 'button 13 1' 'view' \
   'menu Display/Set View' 'png @OUT@.2.png' 'view' \
   'button 6 2' 'menu Display/Recentre' 'png @OUT@.3.png' 'view' \
   'resize 700 500' 'wait' 'wait' 'button 2 3' 'png @OUT@.4.png' 'view' \
   'quit 0' > move.txt
one move
views move
for k in 0 1 2 3 4; do pictures move $k 000000; done
[ "$(count move.w.png 000000)" -gt 100000 ] ||
   fail "window picture (shot): no OpenGL display in it"

# ---- Labels (on the overlay) while turning, a background and label
# colour, and depth cue (turned on first: the far half of each bond
# dim, so 4 colours, the background and labels' too; then off, 3).
# (Not as ~/.config/amiga/S/mog.def's DEPTHCUE made it, before
# S:mog.def was no longer read)
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'menu Display/Depth Cue' \
   'entry 0 #203040' 'menu Display/Background Colour' \
   'entry 0 #C08040' 'menu Display/Labels/Style' \
   'menu Display/Labels/All Atoms' 'button 3 6' 'png @OUT@.0.png' 'view' \
   'menu Display/Depth Cue' 'button 1 4' 'png @OUT@.1.png' 'view' \
   'quit 0' > look.txt
one look
views look
pictures look 0 203040
pictures look 1 203040
[ "$(count look.0.png C08040)" -gt 200 ] ||
   fail "labels: $(count look.0.png C08040) label pixels"
[ "$(ncolours look.0.png)" = 4 ] ||
   fail "depth cue on: $(ncolours look.0.png) colours, not 4"
[ "$(ncolours look.1.png)" = 3 ] ||
   fail "depth cue off: $(ncolours look.1.png) colours, not 3"

# ---- Display As > Ball and Stick: a sphere on each atom, shaded (many
# colours), and zoomed with the molecule; then Wireframe: the bonds
# alone, as at the start; Ball and Stick again, turned, zoomed in and
# out
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'png @OUT@.0.png' 'menu Render/Display As/Ball and Stick' \
   'png @OUT@.1.png' 'menu Render/Display As/Wireframe' \
   'png @OUT@.5.png' 'menu Render/Display As/Ball and Stick' \
   'button 3 6' 'png @OUT@.2.png' 'wheel -2' 'png @OUT@.3.png' \
   'wheel 4' 'png @OUT@.4.png' 'view' 'quit 0' > balls.txt
one balls
views balls
for k in 0 1 2 3 4 5; do pictures balls $k 000000; done
wire=$(count balls.0.png 000000) ball=$(count balls.1.png 000000)
[ $((wire - ball)) -gt 300 ] ||
   fail "Ball and Stick: no spheres ($wire, $ball background)"
[ "$(ncolours balls.1.png)" -gt 20 ] ||
   fail "Ball and Stick: not shaded ($(ncolours balls.1.png) colours)"
# (the zoom: in, more drawn than before; out, less)
[ "$(count balls.3.png 000000)" -lt "$(count balls.2.png 000000)" ] &&
[ "$(count balls.4.png 000000)" -gt "$(count balls.2.png 000000)" ] ||
   fail "Ball and Stick: the spheres not zoomed"
[ "$(differ balls.0.png balls.5.png)" = 0 ] ||
   fail "Wireframe: not the picture without spheres"

# ---- Display As > CPK: van der Waals spheres, shaded, turned and
# zoomed out; bigger than Ball and Stick's
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'wheel 3' 'menu Render/Display As/Spacefill' 'png @OUT@.0.png' \
   'menu Render/Display As/Ball and Stick' 'png @OUT@.2.png' \
   'menu Render/Display As/Spacefill' \
   'button 1 4' 'wheel 2' 'png @OUT@.1.png' 'view' 'quit 0' > cpk.txt
one cpk
pictures cpk 0 000000
pictures cpk 1 000000
[ "$(count cpk.0.png 000000)" -lt "$(count cpk.2.png 000000)" ] ||
   fail "CPK: spheres no bigger than Ball and Stick's"
[ "$(ncolours cpk.0.png)" -gt 20 ] ||
   fail "CPK: not shaded ($(ncolours cpk.0.png) colours)"

# ---- Picking after a turn, and Torsion: the four atoms picked where
# they are shown, a turn about the bond, the torsion angle and the
# file saved as MoGLi's own maths made them (gl/tor.*)
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'button 1 3' 'button 7 2' 'view' 'quit 0' > where.txt
run "$PWD/where.txt" where.out
at() { awk -v j="$1" '$1 == "VIEW:" && $2 == j {print $7, $8}' where.out; }
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'button 1 3' 'button 7 2' 'menu Modify/Torsion' \
   "click $(at 0)" "click $(at 1)" "click $(at 2)" "click $(at 3)" 'view' \
   'button 24 4' 'status' 'button 3 3' 'drag left 20 10' 'button 23 2' 'status' \
   'png @OUT@.0.png' 'view' 'menu Modify/Torsion' \
   'file @OUT@.pdb' 'menu File/Export Coordinates/Save As/PDB File' 'quit 0' > tor.txt
one tor
views tor
pictures tor 0 000000
[ "$(grep '^STATUS: Torsion angle' tor.out)" = "$(cat "$GOLD/tor.status")" ] ||
   fail "torsion: $(grep '^STATUS: Torsion angle' tor.out | tr '\n' '/')"
cmp -s tor.pdb "$GOLD/tor.pdb" || fail "torsion: the file saved differs"

# ---- Move Group: a second molecule (an atom), picked, turned and
# moved alone; its new place saved (gl/group.pdb)
{ echo "   15"; sed -n 2,16p butane.mog
  echo '  -0.800  -3.300   0.000    0    0    0    0 X1   Xx      2 0'; } > two.mog
printf '%s\n' 'command OPENMOG two.mog' 'wait' 'view' 'quit 0' > where.txt
run "$PWD/where.txt" where.out
printf '%s\n' 'command OPENMOG two.mog' 'wait' \
   'menu Modify/Move Group' "click $(at 14)" 'button 7 5' 'button 9 3' \
   'button 1 4' 'drag right 40 -60' 'wheel -2' 'png @OUT@.0.png' 'view' \
   'menu Modify/Move Group' 'button 3 6' 'png @OUT@.1.png' 'view' \
   'file @OUT@.pdb' 'menu File/Export Coordinates/Save As/PDB File' 'quit 0' > group.txt
one group
views group
pictures group 0 000000
pictures group 1 000000
cmp -s group.pdb "$GOLD/group.pdb" || fail "Move Group: the file saved differs"
# ATOMS: the coordinates of those atoms (sed's line numbers), in the
# PDB file saved and in two.mog (after its 2 header lines)
saved() { grep '^ATOM' group.pdb | sed -n "$1p" | cut -c31-54 |
             awk '{print $1, $2, $3}'; }
mog() { sed 1,2d two.mog | sed -n "$1p" | awk '{print $1, $2, $3}'; }
[ "$(saved 15)" != "$(mog 15)" ] || fail "Move Group: the atom did not move"
[ "$(saved 1,14)" = "$(mog 1,14)" ] ||
   fail "Move Group: butane moved in the file"

# ---- Render > Surface: a carbon atom's van der Waals, solvent
# accessible and Connolly surfaces' areas (4 pi r^2: r 1.8A, 1.8 + 1.4A
# and 1.8A) within 3%; butane's, Connolly's the least, solvent
# accessible's the most
printf '%s\n' '    1' '   0.000   0.000   0.000   1.000   0.000   1.000' \
   '   0.000   0.000   0.000    0    0    0    0 C1   Xx      1 0' > one.mog
surfaces() {
   printf '%s\n' "command OPENMOG $1" 'wait' \
      'choice 0 1' 'dialog ok' 'menu Render/Surface' \
      'choice 0 2' 'dialog ok' 'menu Render/Surface' \
      'choice 0 3' 'dialog ok' 'menu Render/Surface' 'quit 0' > "$2.txt"
   one "$2"
   grep '^SURFACE:' "$2.out" | sed 's/.*area //'
}
areas=$(surfaces one.mog surf1 | tr '\n' ' ')
echo "$areas" | awk '{pi = 3.14159265
   if($1 < 0.97*4*pi*1.8^2 || $1 > 1.03*4*pi*1.8^2 ||
      $2 < 0.97*4*pi*3.2^2 || $2 > 1.03*4*pi*3.2^2 ||
      $3 < 0.97*4*pi*1.8^2 || $3 > 1.03*4*pi*1.8^2) exit 1}' ||
   fail "Surface: a carbon atom's areas $areas, not 40.7 128.7 40.7"
areas=$(surfaces butane.mog surf2 | tr '\n' ' ')
echo "$areas" | awk '{if(!($3 < $1 && $1 < $2)) exit 1}' ||
   fail "Surface: butane's areas $areas (vdW, accessible, Connolly)"

# ---- Render > Surface drawn over Ball and Stick: opaque, hiding more
# than the spheres did; 100% transparent, not seen; 50%, the spheres
# seen through it; made once (transparency alone and a turn do not
# make it again), turned with the atoms
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'wheel 8' 'menu Render/Display As/Ball and Stick' 'png @OUT@.0.png' \
   'choice 0 3' 'entry 1 0' 'dialog ok' 'menu Render/Surface' \
   'png @OUT@.1.png' \
   'entry 1 100' 'dialog ok' 'menu Render/Surface' 'png @OUT@.2.png' \
   'entry 1 50' 'dialog ok' 'menu Render/Surface' 'png @OUT@.3.png' \
   'button 1 4' 'png @OUT@.4.png' 'quit 0' > seen.txt
one seen
for k in 0 1 2 3 4; do pictures seen $k 000000; done
[ "$(grep -c '^SURFACE: Connolly' seen.out)" = 1 ] ||
   fail "Surface: made $(grep -c '^SURFACE:' seen.out) times, not once"
[ "$(count seen.1.png 000000)" -lt "$(count seen.0.png 000000)" ] ||
   fail "Surface: opaque, no more drawn than the spheres"
[ "$(differ seen.0.png seen.2.png)" = 0 ] ||
   fail "Surface: 100% transparent, but seen"
[ "$(differ seen.3.png seen.0.png)" -gt 300 ] &&
[ "$(differ seen.3.png seen.1.png)" -gt 300 ] ||
   fail "Surface: 50% transparent, as no surface or an opaque one"
[ "$(differ seen.3.png seen.4.png)" -gt 300 ] ||
   fail "Surface: not turned with the atoms"

# ---- Render > Surface: a probe radius that is not a number refused
# (the requester again, cancelled); none switched on during Move Group
# (the message); one already on hidden during it and made again after
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'choice 0 2' 'entry 0 abc' 'dialog ok' 'dialog cancel' \
   'menu Render/Surface' 'quit 0' > probe.txt
one probe
grep -q '^MESSAGE: The probe radius must be a number' probe.out &&
! grep -q '^SURFACE:' probe.out || fail "Surface: probe radius abc taken"
printf '%s\n' 'command OPENMOG two.mog' 'wait' 'view' 'quit 0' > where.txt
run "$PWD/where.txt" where.out
printf '%s\n' 'command OPENMOG two.mog' 'wait' \
   'menu Modify/Move Group' "click $(at 14)" \
   'choice 0 1' 'dialog ok' 'menu Render/Surface' 'menu Modify/Move Group' \
   'choice 0 1' 'dialog ok' 'menu Render/Surface' \
   'menu Modify/Move Group' "click $(at 14)" 'button 7 5' \
   'png @OUT@.0.png' 'menu Modify/Move Group' 'png @OUT@.1.png' \
   'quit 0' > sgroup.txt
one sgroup
grep -q '^MESSAGE: Finish Move Group or Torsion first' sgroup.out ||
   fail "Surface: switched on during Move Group"
[ "$(grep -c '^SURFACE:' sgroup.out)" = 2 ] ||
   fail "Surface: made $(grep -c '^SURFACE:' sgroup.out) times, not twice"
[ "$(differ sgroup.0.png sgroup.1.png)" -gt 300 ] ||
   fail "Surface: shown during Move Group"

# ---- Render > Surface's All atoms box: on tri-alanine shown as CA
# atoms alone (Render > Atom Selection), the surface around those 3
# atoms; ticked, around all 15; N, CA, C atoms then, the same surface
# kept (moved, not made again: no SURFACE:); unticked, their 9; All
# atoms, 15; Style and Colours' Atoms CA backbone, 3; ticked, 15
cat > ala3.pdb <<'EOF'
ATOM      1  N   ALA A   1      -1.200   0.500   0.000  1.00  0.00           N
ATOM      2  CA  ALA A   1       0.000   0.000   0.000  1.00  0.00           C
ATOM      3  C   ALA A   1       1.200   0.600   0.000  1.00  0.00           C
ATOM      4  O   ALA A   1       1.300   1.800   0.000  1.00  0.00           O
ATOM      5  CB  ALA A   1       0.000  -1.500   0.300  1.00  0.00           C
ATOM      6  N   ALA A   2       2.400  -0.500  -0.000  1.00  0.00           N
ATOM      7  CA  ALA A   2       3.600  -0.000  -0.000  1.00  0.00           C
ATOM      8  C   ALA A   2       4.800  -0.600  -0.000  1.00  0.00           C
ATOM      9  O   ALA A   2       4.900  -1.800  -0.000  1.00  0.00           O
ATOM     10  CB  ALA A   2       3.600   1.500  -0.300  1.00  0.00           C
ATOM     11  N   ALA A   3       6.000   0.500   0.000  1.00  0.00           N
ATOM     12  CA  ALA A   3       7.200   0.000   0.000  1.00  0.00           C
ATOM     13  C   ALA A   3       8.400   0.600   0.000  1.00  0.00           C
ATOM     14  O   ALA A   3       8.500   1.800   0.000  1.00  0.00           O
ATOM     15  CB  ALA A   3       7.200  -1.500   0.300  1.00  0.00           C
END
EOF
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Atom Selection/CA atoms' \
   'choice 0 1' 'dialog ok' 'menu Render/Surface' \
   'choice 0 1' 'toggle 0 1' 'dialog ok' 'menu Render/Surface' \
   'menu Render/Atom Selection/N, CA, C atoms' \
   'choice 0 1' 'toggle 0 0' 'dialog ok' 'menu Render/Surface' \
   'menu Render/Atom Selection/All atoms' \
   'entry 0 A' 'entry 2 4' 'dialog ok' 'menu Render/Style and Colours' \
   'choice 0 1' 'toggle 0 1' 'dialog ok' 'menu Render/Surface' \
   'quit 0' > allatoms.txt
one allatoms
[ "$(sed -n 's/^SURFACE: van der Waals, probe 1.40, \([0-9]*\) atoms.*/\1/p' \
     allatoms.out | tr '\n' ' ')" = "3 15 9 15 3 15 " ] ||
   fail "Surface's All atoms: $(grep '^SURFACE:' allatoms.out | tr '\n' '|')"

# ---- Render > Surface's Colour by the atoms box: butane's
# Connolly surface green, as its atoms; the box cleared and Colour
# #E08020, orange (red over green), the surface not made again; the box
# ticked again, green, as at first
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'choice 0 3' 'entry 1 0' 'dialog ok' 'menu Render/Surface' \
   'png @OUT@.0.png' \
   'toggle 1 0' 'entry 2 #E08020' 'dialog ok' 'menu Render/Surface' \
   'png @OUT@.1.png' \
   'toggle 1 1' 'dialog ok' 'menu Render/Surface' 'png @OUT@.2.png' \
   'quit 0' > scolour.txt
one scolour
for k in 0 1 2; do pictures scolour $k 000000; done
orange() {
   python3 -I - "$1" "$HERE/pngdiff.py" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
print(sum(p[0] > p[1] + 40 for r in rows for p in r))
EOS
}
[ "$(orange scolour.0.png)" -lt 100 ] &&
[ "$(orange scolour.1.png)" -gt 10000 ] ||
   fail "Surface's Colour: not orange ($(orange scolour.0.png), $(orange scolour.1.png))"
[ "$(differ scolour.0.png scolour.2.png)" = 0 ] ||
   fail "Surface's Colour by the atoms again: not as at first"
[ "$(grep -c '^SURFACE:' scolour.out)" = 1 ] ||
   fail "Surface's Colour: the surface made again"

# ---- The panel's Slab (buttons 14 -, 15 O, 16 +; slab.c), on butane in
# Ball and Stick, zoomed out: + greyed out at first; - held clips the front and back (less drawn), and + then
# active; moved along Z (Translate's Z+, button 11), another part is
# seen; moved back (Z-, button 10); - held long, down to 0.5A each way, where - is greyed out and
# least is drawn; + held long, the whole molecule again (as at first)
# and + greyed out; O, after -, the same at once. A Surface cut away
# in front of the slab. Then the panel no taller than before Slab (526
# pixels)
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'menu Render/Display As/Ball and Stick' 'wheel 6' 'button 1 4' \
   'png @OUT@.0.png' 'sensitive' \
   'button 14 12' 'png @OUT@.1.png' 'sensitive' \
   'button 11 2' 'png @OUT@.2.png' 'button 10 2' \
   'button 14 200' 'png @OUT@.3.png' 'sensitive' \
   'button 16 400' 'png @OUT@.4.png' 'sensitive' \
   'button 14 4' 'button 15 1' 'png @OUT@.5.png' 'sensitive' \
   'button 14 4' 'choice 0 1' 'entry 1 0' 'dialog ok' 'menu Render/Surface' \
   'png @OUT@.6.png' 'button 15 1' 'png @OUT@.7.png' 'quit 0' > slab.txt
one slab
for k in 0 1 2 3 4 5 6 7; do pictures slab $k 000000; done
[ "$(grep '^SENSITIVE:' slab.out | cut -d' ' -f16-18 | tr '\n' '/')" = \
  "1 1 0/1 1 1/0 1 1/1 1 0/1 1 0/" ] ||
   fail "Slab: greyed $(grep '^SENSITIVE:' slab.out | cut -d' ' -f16-18 | tr '\n' '/')"
bg() { count "slab.$1.png" 000000; }
[ "$(bg 1)" -gt $(($(bg 0) + 300)) ] && [ "$(bg 3)" -gt "$(bg 1)" ] ||
   fail "Slab: not clipped ($(bg 0), $(bg 1), $(bg 3) background)"
[ "$(differ slab.1.png slab.2.png)" -gt 300 ] ||
   fail "Slab: moved along Z, the same part seen"
[ "$(differ slab.0.png slab.4.png)" = 0 ] &&
[ "$(differ slab.0.png slab.5.png)" = 0 ] ||
   fail "Slab: + to the end, or O, not the whole molecule"
[ "$(differ slab.6.png slab.7.png)" -gt 300 ] ||
   fail "Slab: the surface not cut away"
height=$(sed -n 's/^MoGLi panel: \([0-9]*\) pixels high$/\1/p' slab.out)
[ -n "$height" ] && [ "$height" -le 526 ] ||
   fail "Slab: the panel ${height:-?} pixels high, over 526"

# ---- The panel's Clip (01.01.27; buttons 17 X-, 18 O, 19 X+, 20 Y-,
# 21 O, 22 Y+; slab.c): whole residues taken away across and up (as
# soon as any atom of one is outside; 02.01.27). Tri-alanine (ala3.pdb,
# above) in Spacefill, centred: residue 2 within 1.25A across, 1 and 3
# from 2.35A to 4.85A; each has an atom 1.8A up or down. X- held
# leaves residue 2 alone (as CLIP 4 0), Y- then none; X+ held to the
# end and Y's O, the whole molecule (as at first). The +s greyed out
# with no clip. CLIP 1.3 0 residue 2 whole (its spheres not cut, as
# CLIP 4 0), CLIP 1.2 0 none; CLIP 0 4.8 all, CLIP 0 1.6 none; CLIP 0
# 0 all. As a cartoon: CLIP 4 0 residue 2's part alone (narrower,
# something drawn), CLIP 1.2 0 none. Wireframe in a van der Waals
# surface: CLIP 4 0 and CLIP 1.3 0 the same (residue 2's surface, not
# cut straight), CLIP 1.2 0 none
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Spacefill' \
   'png @OUT@.0.png' 'sensitive' \
   'button 17 6' 'png @OUT@.1.png' 'sensitive' \
   'button 20 6' 'png @OUT@.2.png' 'sensitive' \
   'button 19 400' 'png @OUT@.3.png' 'sensitive' \
   'button 21 1' 'png @OUT@.4.png' 'sensitive' \
   'command CLIP 1.3 0' 'png @OUT@.5.png' \
   'command CLIP 4 0' 'png @OUT@.6.png' \
   'command CLIP 1.2 0' 'png @OUT@.7.png' \
   'command CLIP 0 4.8' 'png @OUT@.8.png' \
   'command CLIP 0 1.6' 'png @OUT@.9.png' \
   'command CLIP 0 0' 'png @OUT@.10.png' \
   'menu Render/Display As/Cartoon' 'png @OUT@.11.png' \
   'command CLIP 4 0' 'png @OUT@.12.png' \
   'command CLIP 1.2 0' 'png @OUT@.13.png' \
   'command CLIP 0 0' 'menu Render/Display As/Wireframe' \
   'choice 0 1' 'dialog ok' 'menu Render/Surface' \
   'command CLIP 4 0' 'png @OUT@.14.png' \
   'command CLIP 1.3 0' 'png @OUT@.15.png' \
   'command CLIP 1.2 0' 'png @OUT@.16.png' 'quit 0' > clip.txt
one clip
for k in 0 1 4 5 6 8 10 11 12 14 15; do pictures clip $k 000000; done
[ "$(grep '^SENSITIVE:' clip.out | cut -d' ' -f19-24 | tr '\n' '/')" = \
  "1 1 0 1 1 0/1 1 1 1 1 0/1 1 1 1 1 1/1 1 0 1 1 1/1 1 0 1 1 0/" ] ||
   fail "Clip: greyed $(grep '^SENSITIVE:' clip.out | cut -d' ' -f19-24 | tr '\n' '/')"
# span PNG: the width and height of what is drawn (not background)
span() {
   python3 -I - "$1" "$HERE/pngdiff.py" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
bg = bytes.fromhex('000000')
xs = [x for r in rows for x, p in enumerate(r) if p != bg]
ys = [y for y, r in enumerate(rows) for p in r if p != bg]
print(max(xs) - min(xs) + 1 if xs else 0, max(ys) - min(ys) + 1 if ys else 0)
EOS
}
read -r w0 h0 < <(span clip.0.png)
read -r w1 h1 < <(span clip.1.png)
read -r w11 h11 < <(span clip.11.png)
read -r w12 h12 < <(span clip.12.png)
echo "Clip: spans ${w0}x$h0, ${w1}x$h1; cartoon ${w11}x$h11, ${w12}x$h12"
[ "$w1" -gt $((w0 / 3)) ] && [ "$w1" -lt $((w0 / 2)) ] ||
   fail "Clip: X- not residue 2 alone (${w0}x$h0 to ${w1}x$h1)"
[ "$(differ clip.1.png clip.6.png)" = 0 ] ||
   fail "Clip: X- held not as CLIP 4 0"
[ "$(differ clip.5.png clip.6.png)" = 0 ] ||
   fail "Clip: CLIP 1.3 0 not residue 2 whole"
for k in 2 7 9 13 16; do
   [ -s "clip.$k.png" ] && [ "$(span clip.$k.png)" = "0 0" ] ||
      fail "Clip: clip.$k.png not empty ($(span clip.$k.png))"
done
for k in 4 8 10; do
   [ "$(differ clip.0.png clip.$k.png)" = 0 ] ||
      fail "Clip: clip.$k.png not the whole molecule"
done
[ "$w12" -gt 0 ] && [ "$w12" -lt $((w11 / 2)) ] ||
   fail "Clip: the cartoon not residue 2's alone (${w11} to ${w12})"
[ "$(differ clip.14.png clip.15.png)" = 0 ] ||
   fail "Clip: the surface cut straight (CLIP 1.3 0 not as CLIP 4 0)"

[ "$fails" = 0 ] || { echo "$fails failed"; exit 1; }
echo "OpenGL display: as MoGLi's own maths, and drawn"
