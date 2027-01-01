#!/bin/bash
# MoGLi end to end, driven by a MOG_GTK_SCRIPT (see gtk/mog_gtk.c) on a
# headless X server with OpenGL (xvnc.sh), so nothing appears on the
# desktop.
#   mog_gtk.sh path/to/mog sample.mog workdir
# Exit 77 (skipped) if Xvnc is not installed.
set -u
PROG=$1 SAMPLE=$2 WORK=$3

HERE=$(cd "$(dirname "$0")" && pwd)
rm -rf "$WORK"
mkdir -p "$WORK" && cd "$WORK" || exit 1
cp "$SAMPLE" mol.mog
export XDG_RUNTIME_DIR=$WORK/run
# MoGLi's preferences and macros here, not the user's
export MOG_GTK_PREFS=$WORK/config/mogli/preferences
export MOG_GTK_MACROS=$WORK/config/mogli/macros
# The display at the size the clicks below were measured on, whatever
# the screen's size
export MOG_GTK_DISPLAY=270x158
mkdir -m 700 run

# A headless X server with OpenGL
source "$HERE/xvnc.sh"

# Hydrogens of naphthalene as first drawn: (23,52) and (23,82), in a
# 270 x 158 display (MOG_GTK_DISPLAY)
cat > script.txt <<'EOF'
command OPENMOG mol.mog
png start.png
menu Calculate/Distance
click 23 52
click 23 82
menu Calculate/Distance
menu Display/Labels/All Atoms
png labels.png
menu Display/Labels/Off
menu Display/Depth Cue
menu Display/Depth Cue
entry 0 30
menu Display/Step Size
button 1 3
png rotated.png
menu Display/Set View
png view.png
entry 12 C1
toggle 5 1
entry 14 #FF0000
dialog apply
menu Render/Style and Colours
png colour.png
menu Calculate/Coordinates
click 23 52
file out.ps
choice 0 3
dialog ok
menu File/Plot
file out.png
choice 0 0
dialog ok
menu File/Plot
file out.cssr
menu File/Export Coordinates/Save As/CSSR File
menu Display/Depth Cue
png before.png
drag left 60 0
png roty.png
drag left -60 0
png roty0.png
drag left 0 60
png rotx.png
drag left 0 -60
png rotx0.png
drag left+shift 60 0
png rotz.png
drag left+shift -60 0
png rotz0.png
drag right 40 -20
png trans.png
drag right -40 20
png trans0.png
drag middle 0 -50
png zoom.png
drag middle 0 50
png zoom0.png
drag right+ctrl 0 -50
png zoomr.png
drag right+ctrl 0 50
png zoomr0.png
wheel -5
png zoomw.png
wheel 5
png zoomw0.png
drag right+shift 0 40
png transz.png
drag right+shift 0 -40
png transz0.png
menus
answer cancel
close
answer ok
close
EOF

MOG_GTK_SCRIPT=script.txt \
   timeout 60 "$PROG" > out.txt 2> err.txt
rc=$?
cat out.txt

fail() { echo "FAIL: $*"; cat err.txt; exit 1; }
[ $rc -eq 0 ]                                   || fail "exit code $rc"
grep -qx 'COMMAND: OPENMOG mol.mog' out.txt || fail "file not opened"
grep -q '^RESULT: status: .* Distance: 2\.451Å$' out.txt || fail "Distance"
grep -qx 'DIALOG: Set Step Sizes -> OK' out.txt  || fail "Step Size dialog"
grep -qx 'DIALOG: Style and Colours -> Apply' out.txt ||
   fail "Style and Colours"
grep -q  '^RESULT: status: .*-H9 Coordinates: ' out.txt \
                                                 || fail "Coordinates pick"
grep -qx 'MENU: Calculate/Coordinates \[x\]' out.txt \
                                                 || fail "check mark"
grep -qx 'MESSAGE: Quit-Are you sure? -> Cancel' out.txt || fail "quit cancel"
grep -qx 'MESSAGE: Quit-Are you sure? -> OK' out.txt     || fail "quit"
for f in start labels rotated view colour out; do
   [ -s $f.png ] || fail "no $f.png"
done
! cmp -s start.png labels.png  || fail "labels not drawn"
! cmp -s start.png rotated.png || fail "X+ button did not rotate"
cmp -s start.png view.png      || fail "Set View (identity) != start view"
! cmp -s start.png colour.png  || fail "Style and Colours changed nothing"
# (MoG files are not written: Export As > CSSR File's atoms and bonds)
[ "$(python3 -I "$(dirname "$0")/bonds.py" out.cssr)" = \
  "$(python3 -I "$(dirname "$0")/bonds.py" mol.mog)" ] ||
   fail "Export As changed the molecule"
head -1 out.ps | grep -q '^%!PS' || fail "no PostScript"
# Mouse drags: each moves the molecule, and the opposite drag brings it
# back (to within a pixel or two: positions are rounded to pixels).
# Depth cueing on, so that moving in Z changes the picture
diff() { python3 -I "$(dirname "$0")/pngdiff.py" "$1" "$2"; }
for f in roty rotx rotz trans zoom zoomr zoomw transz; do
   [ "$(diff before.png $f.png)" -gt 100 ] || fail "drag $f did nothing"
   [ "$(diff before.png ${f}0.png)" -le 20 ] || fail "drag $f not undone"
done
# The three zooms are the same zoom: 50 pixels up, 5 wheel notches up
[ "$(diff zoom.png zoomr.png)" -le 20 ] || fail "right+Ctrl zoom differs"
[ "$(diff zoom.png zoomw.png)" -le 20 ] || fail "wheel zoom differs"

# Torsion mode: the panel's Torsion buttons (6 and 7: -, +) spin the
# torsion, greyed out except in Torsion mode; drags and the Z buttons
# (12, 13) move the whole molecule, in Torsion mode too. Butane: C1, C2,
# C3, C4 as first drawn. 30 steps of + (1 degree each) spin it; 30 of
# - undo them; before Torsion mode they do nothing
cp "$(dirname "$SAMPLE")/butane.mog" butane.mog
cat > torsion.txt <<'EOF'
command OPENMOG butane.mog
sensitive
panel
png tor0.png
button 24 5
png torx.png
menu Modify/Torsion
click 114 31
click 113 63
click 156 94
click 151 128
sensitive
panel
status
png tor1.png
button 24 30
status
png tor2.png
button 23 30
status
png tor3.png
drag left 40 0
drag left -40 0
png tor4.png
button 24 90
status
menu Modify/Torsion
sensitive
panel
status
quit 0
EOF
MOG_GTK_SCRIPT=torsion.txt \
   timeout 60 "$PROG" > torsion.out 2> err.txt || fail "torsion run"
# (buttons 5, 14, 23 and 24: Z+ of Rotate, Slab's -, the two Torsion
# buttons; 01.01.27: the panel Rotate, Translate, Zoom, Slab, Clip and
# Torsion, Torsion shown in Torsion mode alone)
[ "$(grep '^SENSITIVE:' torsion.out | cut -d' ' -f7,16,25,26 | tr '\n' '/')" = \
  "1 1 0 0/1 1 1 1/1 1 0 0/" ] ||
   fail "Torsion buttons not greyed only outside Torsion mode: $(grep '^SENSITIVE:' torsion.out | tr '\n' '/')"
# ((scrolls): the test's small display)
[ "$(grep '^PANEL:' torsion.out | sed 's/ (scrolls)//' | tr '\n' '/')" = \
  "PANEL: Rotate Translate Zoom Slab Clip/PANEL: Rotate Translate Zoom Slab Clip Torsion/PANEL: Rotate Translate Zoom Slab Clip/" ] ||
   fail "Torsion shown not only in Torsion mode: $(grep '^PANEL:' torsion.out | tr '\n' '/')"
# Clip's buttons (17-22): with no clip, only its +s greyed out
[ "$(grep '^SENSITIVE:' torsion.out | head -1 | cut -d' ' -f19-24)" = \
  "1 1 0 1 1 0" ] || fail "Clip's +s not greyed out, with no clip"
[ "$(diff tor0.png torx.png)" -le 20 ] || fail "Torsion + outside Torsion mode moved something"
[ "$(diff tor1.png tor2.png)" -gt 100 ] || fail "Torsion + did nothing"
[ "$(diff tor1.png tor3.png)" -le 20 ]  || fail "Torsion - did not undo +"
# a left drag (there and back) turns the whole molecule, not the group:
# the picture's torsion is as it was
[ "$(diff tor3.png tor4.png)" -le 20 ]  || fail "drag there and back in Torsion mode"
# the Torsion buttons' speed: 2 steps a second, after 2 seconds 10: a
# 12-step hold takes 4 x 0.5 + 8 x 0.1 = 2.8 s more than none (10 a
# second throughout: 1.2; 2 a second: 6)
torhold() {
   sed '/^button 24 30$/,$d' torsion.txt > torh.txt
   [ -n "$1" ] && echo "$1" >> torh.txt
   echo 'quit 0' >> torh.txt
   local s=$(date +%s%N)
   MOG_GTK_SCRIPT=torh.txt \
      timeout 60 "$PROG" > /dev/null 2>&1 || fail "torsion speed run"
   echo $(( ($(date +%s%N) - s) / 1000000 ))
}
t0=$(torhold); t1=$(torhold 'button 24 12')
[ $((t1 - t0)) -ge 2300 ] && [ $((t1 - t0)) -le 4500 ] ||
   fail "Torsion button speed: 12 steps took $((t1 - t0)) ms more (2800 wanted)"
rm -f torh.txt
# the status bar: the torsion angle, as it changes (30 steps of 1
# degree: 30 either way round, modulo 360), and back; none after
st=$(grep '^STATUS:' torsion.out)
{ [ "$(echo "$st" | wc -l)" = 5 ] && [ "$(echo "$st" | sed -n 5p)" = "STATUS: " ] &&
  ! echo "$st" | sed -n 1,4p | grep -vq '^STATUS: Torsion angle: -\?[0-9]*\.[0-9][0-9]°$'; } ||
   fail "torsion status: $(echo "$st" | tr '\n' '/')"
echo "$st" | sed -n 1,3p | awk -F'[: °]+' '
   { a[NR] = $4 }
   END { d = a[2] - a[1]; if(d < 0) d = -d; if(d > 180) d = 360 - d
         exit !(d > 29.9 && d < 30.1 && a[3] == a[1]) }' ||
   fail "torsion status not following the torsion: $(echo "$st" | tr '\n' '/')"
# held over 10 seconds, 20 degree steps: 90 steps, 84 of 1 degree (to
# 10 s: 0, 0.5 ... 2, then every 0.1) and 6 of 20: +204 (+223 if one
# more came after 10 s, the machine slow), modulo 360
echo "$st" | sed -n 3,4p | awk -F'[: °]+' '
   { a[NR] = $4 }
   END { d = a[2] - a[1]; while(d < 0) d += 360; while(d >= 360) d -= 360
         exit !((d > 203.9 && d < 204.1) || (d > 222.9 && d < 223.1)) }' ||
   fail "Torsion button held over 10 s: not 20 degree steps: $(echo "$st" | sed -n 3,4p | tr '\n' '/')"
# Torsion mode colours the moving group, and everything else as the
# fixed side: a second molecule, not bonded to butane (a group of its
# own to MakeGroups()), too; so the same colours as butane alone
{ echo "   16"; sed -n 2,16p butane.mog
  echo "  -0.800  -3.300   0.000    1    0    0    0 X1   Xx      2 0"
  echo "  -0.200  -3.300   0.000    0    0    0    0 X2   Xx      2 0"; } > two.mog
sed -n '/^command OPENMOG butane.mog$/,/^click 151 128$/p' torsion.txt |
   sed 's/^command OPENMOG butane.mog$/command OPENMOG two.mog/' > two.txt
printf 'png two.png\nquit 0\n' >> two.txt
MOG_GTK_SCRIPT=two.txt \
   timeout 60 "$PROG" > two.out 2>&1 || fail "torsion two-molecule run"
colours() {
   python3 -I - "$1" "$(dirname "$0")/pngdiff.py" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
print(' '.join(sorted({p.hex().upper() for r in rows for p in r})))
EOS
}
[ "$(colours two.png)" = "$(colours tor1.png)" ] ||
   fail "Torsion colours with a second molecule: $(colours two.png), butane alone: $(colours tor1.png)"
rm -f two.mog two.txt two.out two.png
# Turned or zoomed while Torsion waits for its atoms (MoGLi's first
# Torsion: no group or torsion atoms yet): drawn as usual, not black on
# black (group 0) with "Tor: nan"; then Torsion as usual
cat > nan.txt <<'EOF'
command OPENMOG butane.mog
png nan0.png
menu Modify/Torsion
drag right+ctrl 0 -10
png nan1.png
click 114 31
click 113 63
click 156 94
click 151 128
status
quit 0
EOF
MOG_GTK_SCRIPT=nan.txt \
   timeout 60 "$PROG" > nan.out 2>&1 || fail "torsion zoom-while-picking run"
[ "$(colours nan1.png)" = "$(colours nan0.png)" ] ||
   fail "zoomed while picking Torsion's atoms: colours $(colours nan1.png), not $(colours nan0.png)"
grep -q '^STATUS: Torsion angle: -176.07°$' nan.out ||
   fail "Torsion after a zoom while picking: $(grep '^STATUS' nan.out)"
rm -f nan.txt nan.out nan0.png nan1.png
# Modify > Kill Unlinked: butane and a lone atom, first or last: as
# butane alone once killed (its bonds renumbered). Under valgrind,
# where there is one: it wrote a row past the end of its list of
# bonds, corrupting the heap ("corrupted size vs. prev_size", an abort)
lone='  -0.800  -3.300   0.000    0    0    0    0 X1   Xx      2 0'
{ echo "   15"; sed -n 2p butane.mog; echo "$lone"; sed -n 3,16p butane.mog; } > k1.mog
{ echo "   15"; sed -n 2,16p butane.mog; echo "$lone"; } > k2.mog
printf 'command OPENMOG butane.mog\nfile k0.out.cssr\nmenu File/Export Coordinates/Save As/CSSR File\nquit 0\n' > k.txt
MOG_GTK_SCRIPT=k.txt \
   timeout 60 "$PROG" > /dev/null 2>&1 || fail "Kill Unlinked: butane run"
vg=""
# (only invalid reads and writes count: valgrind also reports
# uninitialised bytes sent by GTK and Mesa, not MoGLi's. Mesa's
# OpenGL in software is slow under valgrind, compiling its shaders:
# a minute or two a run, its threads off)
command -v valgrind > /dev/null && vg="valgrind -q"
for k in k1 k2; do
   printf 'command OPENMOG %s.mog\nmenu Modify/Kill Unlinked\nanswer ok\nfile %s.out.cssr\nmenu File/Export Coordinates/Save As/CSSR File\nquit 0\n' $k $k > k.txt
   LP_NUM_THREADS=0 MOG_GTK_SCRIPT=k.txt \
      timeout 400 $vg "$PROG" > k.out 2>&1 &&
   ! grep -q 'Invalid \(write\|read\)\|corrupted' k.out ||
      fail "Kill Unlinked ($k): $(grep -m1 -A3 'Invalid\|corrupted' k.out | tr '\n' '/')"
   cmp -s k0.out.cssr $k.out.cssr ||
      fail "Kill Unlinked ($k): not as butane: $(command diff k0.out.cssr $k.out.cssr | head -4 | tr '\n' '/')"
done
rm -f k.txt k.out k0.out.cssr k1.mog k2.mog k1.out.cssr k2.out.cssr
# Atom labels stay on while the molecule turns: a frame of a held
# Rotate button (pngframe: before the button is let go, when
# EndDisplay() puts them up) with C1 labelled differs from one without
for v in a b; do
   { echo "command OPENMOG butane.mog"
     [ $v = a ] && echo "click 114 31"
     echo "pngframe lf$v.png"; echo "button 1 3"; echo "quit 0"; } > lf.txt
   MOG_GTK_SCRIPT=lf.txt \
      timeout 60 "$PROG" > /dev/null 2>&1 || fail "label frame run"
done
[ -f lfa.png ] && [ -f lfb.png ] && [ "$(diff lfa.png lfb.png)" -gt 20 ] ||
   fail "atom label not drawn while turning"
rm -f lf.txt lfa.png lfb.png
# Display > Recentre, after Centre on atom: on the centre of geometry,
# however far the molecule was moved first (so the same picture), and
# a second time moves it no further
for v in a b; do
   { echo "command OPENMOG butane.mog"
     [ $v = b ] && { echo "button 6 4"; echo "button 9 3"; echo "button 11 3"; }
     echo "menu Display/Recentre"; echo "png r$v.png"
     echo "menu Display/Recentre"; echo "quit 0"; } > r.txt
   MOG_GTK_SCRIPT=r.txt \
      timeout 60 "$PROG" > r$v.out 2>&1 || fail "Recentre run"
done
[ "$(grep -c '^RECENTRE: ' rb.out)" = 2 ] || fail "Recentre: $(cat rb.out)"
grep -m1 '^RECENTRE: ' rb.out | grep -q '^RECENTRE: [-0. ]*$' &&
   fail "Recentre: the moved molecule not moved back: $(grep RECENTRE rb.out)"
grep '^RECENTRE: ' rb.out | tail -1 | grep -qx 'RECENTRE: -\?0.000 -\?0.000 -\?0.000' ||
   fail "Recentre twice moved it again: $(grep RECENTRE rb.out)"
[ -f ra.png ] && [ -f rb.png ] && [ "$(diff ra.png rb.png)" -le 20 ] ||
   fail "Recentre: not the same picture after a move ($(diff ra.png rb.png) pixels)"
printf 'menus\nquit 0\n' > r.txt
MOG_GTK_SCRIPT=r.txt \
   timeout 60 "$PROG" 2>&1 | grep -A4 '^MENU: Display/Centre on atom$' | tr '\n' ' ' |
   grep -q 'MENU: Display/Recentre MENU: Display/Reset View MENU: Display/Orientate MENU: Display/Set View' ||
   fail "no Display/Recentre, Reset View and Orientate after Centre on atom"
rm -f r.txt ra.out rb.out ra.png rb.png

# Display > Reset View: turned, moved, zoomed and recentred, then
# reset, the view (and picture, Ball and Stick kept) as when read;
# mog.resetview() the same after a turn and zoom; greyed out in Move
# Group mode, where RESETVIEW is an error and does nothing
printf 'mog.rotate("x", 40)\nmog.zoom(50)\nmog.resetview()\n' > rv.lua
printf 'RESETVIEW\n' > rv.def
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'menu Render/Display As/Ball and Stick' 'view' 'png rv0.png' \
   'button 1 3' 'button 6 2' 'button 13 2' 'menu Display/Recentre' \
   'view' 'menu Display/Reset View' 'view' 'png rv1.png' \
   'file rv.lua' 'menu Macros/Run' 'view' \
   'menu Modify/Move Group' 'click 114 31' 'menus' \
   'file rv.def' 'menu Macros/Run' 'view' 'menu Modify/Move Group' \
   'menus' 'quit 0' > rv.txt
MOG_GTK_SCRIPT=rv.txt timeout 60 "$PROG" > rv.out 2>&1 ||
   fail "Reset View run"
rvview() { awk -v n="$1" '/^VIEW: OpenGL/{k++} k==n && /^VIEW: [0-9]/' \
           rv.out; }
[ -n "$(rvview 1)" ] && [ "$(rvview 1)" != "$(rvview 2)" ] &&
   [ "$(rvview 1)" = "$(rvview 3)" ] &&
   [ "$(rvview 1)" = "$(rvview 4)" ] &&
   [ "$(rvview 1)" = "$(rvview 5)" ] ||
   fail "Reset View: not the view as read: $(grep '^VIEW: 0 ' rv.out | tr '\n' '/')"
[ "$(diff rv0.png rv1.png)" -le 20 ] ||
   fail "Reset View: not the same picture ($(diff rv0.png rv1.png) pixels)"
[ "$(grep '^MENU: Display/Reset View' rv.out | tr '\n' '/')" = \
  "MENU: Display/Reset View (off)/MENU: Display/Reset View/" ] &&
   grep -q '^not while in Move Group or Torsion mode' rv.out ||
   fail "Reset View in Move Group: $(grep 'Reset View\|Move Group or' rv.out)"
rm -f rv.lua rv.def rv.txt rv.out rv0.png rv1.png

# Display > Orientate (31.12.26): crambin's CAs' longest principal axis
# along Y (their view coordinates' covariance diagonal, Y's the
# largest, then X's), the N-terminus (the first CA) above their
# centre, the C-terminus to its right, the centre at the display's;
# the same view after a turn and a move; butane (no CAs) a message;
# greyed out in Move Group mode
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" orc.pdb
printf '%s\n' 'file orc.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Display/Orientate' 'view' 'png or0.png' 'drag left 40 25' \
   'button 4 3' 'menu Display/Orientate' 'png or1.png' \
   'menu Modify/Move Group' 'click 135 79' 'menus' 'quit 0' > or.txt
MOG_GTK_SCRIPT=or.txt timeout 60 "$PROG" > or.out 2>&1 ||
   fail "Orientate run"
awk '/^ATOM/ { k++ } /^ATOM/ && substr($0, 13, 4) == " CA " {
        print k - 1 }' orc.pdb |
   awk 'NR == FNR { ca[$1] = 1; next }
        /^VIEW: OpenGL/ { m++ }
        m == 1 && /^VIEW: [0-9]/ && ca[$2] && !seen[$2]++ {
           n++; x[n] = $3; y[n] = $4; z[n] = $5 }
        END {
           for(i = 1; i <= n; i++) { cx += x[i]; cy += y[i]; cz += z[i] }
           cx /= n; cy /= n; cz /= n
           for(i = 1; i <= n; i++)
           {
              dx = x[i] - cx; dy = y[i] - cy; dz = z[i] - cz
              xx += dx * dx; yy += dy * dy; zz += dz * dz
              xy += dx * dy; xz += dx * dz; yz += dy * dz
           }
           off = (xy < 0 ? -xy : xy) + (xz < 0 ? -xz : xz)
           off += (yz < 0 ? -yz : yz)
           ok = n == 46 && off < 0.01 * yy && yy > xx && xx > zz
           ok = ok && y[1] > cy && x[n] > cx && cx * cx + cy * cy < 0.01
           print ok ? "ok" : sprintf("n %d x %g y %g z %g off %g " \
                 "centre %g %g first %g last %g", n, xx, yy, zz, off,
                 cx, cy, y[1], x[n])
        }' - or.out > or.res
[ "$(cat or.res)" = ok ] || fail "Orientate: $(cat or.res)"
[ "$(grep -c '^ORIENTATE: Y' or.out)" = 2 ] &&
   [ "$(diff or0.png or1.png)" -le 20 ] ||
   fail "Orientate: not the same after a turn and move ($(diff or0.png or1.png) pixels)"
grep -qx 'MENU: Display/Orientate (off)' or.out ||
   fail "Orientate: not greyed out in Move Group"
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'menu Display/Orientate' 'quit 0' > or.txt
MOG_GTK_SCRIPT=or.txt timeout 60 "$PROG" 2>&1 |
   grep -q "^MESSAGE: Orientate needs 3 or more amino acids' CAs" ||
   fail "Orientate: no message without CAs"
rm -f orc.pdb or.txt or.out or.res or0.png or1.png

# Render > Settings: CPK's spheres lit otherwise by its sliders 4-7
# (shininess, ambient light, the light's position) and by SHININESS,
# AMBIENTLIGHT and LIGHTPOSITION; Cancel after Apply puts it back as
# it was; Reset gives the defaults; mog.shininess() and the like back to
# the defaults give the first picture again; a value out of range is
# an error
printf 'SHININESS 0\nAMBIENTLIGHT 60\nLIGHTPOSITION 45 -30\n' > sf.def
printf 'mog.shininess(50)\nmog.ambientlight(25)\n' > sf.lua
printf 'mog.lightposition(-22, 25)\n' >> sf.lua
printf 'LIGHTPOSITION 100 0\nSHININESS 101\n' > sfbad.def
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'menu Render/Display As/Spacefill' 'png sf0.png' 'entry 4 100' \
   'entry 6 60' 'dialog ok' 'menu Render/Settings' 'png sf1.png' \
   'entry 4 0' 'entry 5 90' 'dialog apply' 'dialog cancel' \
   'menu Render/Settings' 'png sf5.png' \
   'file sf.def' 'menu Macros/Run' 'png sf2.png' 'action Reset' \
   'dialog ok' 'menu Render/Settings' 'png sf6.png' 'file sf.lua' \
   'menu Macros/Run' 'png sf3.png' 'file sfbad.def' 'menu Macros/Run' \
   'png sf4.png' 'quit 0' > sf.txt
MOG_GTK_SCRIPT=sf.txt timeout 60 "$PROG" > sf.out 2>&1 ||
   fail "Render Settings run"
grep -qx 'DIALOG: Render Settings -> OK' sf.out ||
   fail "Render Settings: no requester"
[ "$(diff sf0.png sf1.png)" -gt 1000 ] ||
   fail "Render Settings: the requester changed nothing"
grep -qx 'DIALOG: Render Settings -> Apply' sf.out &&
   grep -qx 'DIALOG: Render Settings -> Cancel' sf.out &&
   [ "$(diff sf1.png sf5.png)" -le 20 ] ||
   fail "Render Settings: Cancel after Apply not as before ($(diff sf1.png sf5.png) pixels)"
[ "$(diff sf0.png sf6.png)" -le 20 ] ||
   fail "Render Settings: Reset not the defaults ($(diff sf0.png sf6.png) pixels)"
[ "$(diff sf0.png sf2.png)" -gt 1000 ] &&
   [ "$(diff sf1.png sf2.png)" -gt 1000 ] ||
   fail "SHININESS, AMBIENTLIGHT, LIGHTPOSITION: nothing changed"
[ "$(diff sf0.png sf3.png)" -le 20 ] ||
   fail "mog.shininess() and the like: not the defaults' picture"
grep -qx 'each angle must be -90 to 90 -> OK' sf.out &&
   [ "$(diff sf0.png sf4.png)" -le 20 ] ||
   fail "LIGHTPOSITION 100 0: not an error ($(grep -A1 MESSAGE sf.out))"
rm -f sf.def sf.lua sfbad.def sf.txt sf.out sf0.png sf1.png sf2.png \
   sf3.png sf4.png sf5.png sf6.png

# Cancel after Apply (or Style and Colours' Reset) puts back what the
# requester changed, as it was when it was opened (the picture as
# before); Apply then OK keeps it (31.12.26): Render > Style and
# Colours (butane's carbons red, entries 12 and 14 with Set, toggle
# 5; its carbons CPK, entries 12-13), Display > Labels >
# Style (the labels' colour, entry 0, and size, entry 3) and Render >
# Surface (Connolly's, choice 0 3)
cancelled() {          # cancelled NAME MENU SETTING...: Apply, Cancel
   local name=$1 menu=$2 end
   shift 2
   for end in cancel ok; do
      printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
         'menu Display/Labels/All Atoms' "png ${name}0.png" "$@" \
         'dialog apply' "dialog $end" "menu $menu" \
         "png ${name}_$end.png" 'quit 0' > "$name.txt"
      MOG_GTK_SCRIPT=$name.txt timeout 60 "$PROG" > "$name.out" 2>&1 ||
         fail "$menu: Cancel after Apply run"
   done
   [ "$(diff ${name}0.png ${name}_ok.png)" -gt 20 ] &&
      [ "$(diff ${name}0.png ${name}_cancel.png)" -le 20 ] ||
      fail "$menu: Cancel after Apply not as before ($(diff ${name}0.png ${name}_ok.png), $(diff ${name}0.png ${name}_cancel.png) pixels)"
   rm -f "$name.txt" "$name.out" "${name}0.png" "${name}_ok.png" \
      "${name}_cancel.png"
}
cancelled cc 'Render/Style and Colours' 'entry 12 C*' 'toggle 5 1' \
   'entry 14 #FF0000'
cancelled cs 'Render/Style and Colours' 'entry 12 C*' 'entry 13 3'
cancelled cl 'Display/Labels/Style' 'entry 0 #FF0000' 'entry 3 20'
cancelled cu 'Render/Surface' 'choice 0 3'

# File > Preferences, before Quit; the animation speed: 20 frames
# of a held button take 1.9 s at 10 fps (the default), 0.38 s at 50
prun() {
   AMIGA_ROOT=$PWD/amiga \
      MOG_GTK_SCRIPT=$1 timeout 60 "$PROG" 2>&1
}
# The atoms' colours (31.12.26, in place of Ray Trace > Run CPK's file,
# which is gone): SAVECOLS, script lines saving the session to
# cols.mogli (File > Save As); colours, each atom's colour in it
# (ATOMCOLOUR first last colour), in atom order: RRGGBB, or CPK (its
# element's)
SAVECOLS='file cols.mogli\nmenu File/View/Save As\n'
colours() {
   awk '$1 == "ATOMCOLOUR" {
           c = $4; sub(/^#/, "", c)
           for(i = $2; i <= $3; i++) printf "%s ", c }' cols.mogli \
      2>/dev/null
}
# count of atoms in colour RRGGBB
ncolour() {
   colours | tr ' ' '\n' | grep -cx "$1"
}
# (the time has a floor, 19 frame gaps; how far above depends on how
# busy the machine is, so a faster speed is checked by the speed MoGLi
# says it is using)
hold() {
   printf 'command OPENMOG mol.mog\nwait\nbutton 1 20\nquit 0\n' > hold.txt
   local s=$(date +%s%N)
   MOG_GTK_DEBUG=1 prun hold.txt > hold.out || fail "held button run"
   echo $(( ($(date +%s%N) - s) / 1000000 ))
}
mkdir -p amiga
printf 'menus\nquit 0\n' > menus.txt
prun menus.txt | grep -A2 '^MENU: File/About$' | tr '\n' ' ' |
   grep -q 'File/Preferences MENU: File/Quit' ||
   fail "no File/Preferences before Quit"
# File: no MoG File (Open Coordinates' too, 01.01.27), User, Set
# Convert, Convert or Defaults (hidden, their code unused), and Ctrl+S
# (Export > MoG File's) does nothing
prun menus.txt | grep '^MENU: File/' |
   grep 'MoG File\|User\|Convert\|Defaults' &&
   fail "File: a hidden item shown"
# Ctrl+O: Open Coordinates > PDB File; Ctrl+R: Style and Colours;
# Ctrl+C: Centre on atom (its prompt); Ctrl+X: nothing (01.01.27)
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" ks.pdb
printf 'file ks.pdb\nkey <Control>o\nwait\nfile ks.mog\nkey <Control>s\ndialog cancel\nkey <Control>r\nkey <Control>c\nstatus\nquit 0\n' > ks.txt
ks=$(prun ks.txt)
echo "$ks" | grep -q '^FILE: Read PDB File -> ks.pdb' && [ ! -e ks.mog ] ||
   fail "Ctrl+O opens a PDB file, Ctrl+S does nothing: $ks"
echo "$ks" | grep -qx 'DIALOG: Style and Colours -> Cancel' ||
   fail "Ctrl+R: no Style and Colours"
echo "$ks" | grep -qx 'STATUS: Click on an atom (Escape cancels)' ||
   fail "Ctrl+C: no Centre on atom: $(echo "$ks" | grep '^STATUS:')"
printf 'key <Control>x\nquit 0\n' > ks.txt
MOG_GTK_SCRIPT=ks.txt timeout 60 "$PROG" 2>&1 | grep -q 'no shortcut' ||
   fail "Ctrl+X a shortcut"
rm -f ks.txt ks.mog ks.pdb
ms=$(hold); echo "20 frames at 10 fps: $ms ms"
[ "$ms" -ge 1800 ] || fail "10 fps too fast"
grep -qx 'MoGLi animation: 10 fps' hold.out || fail "10 fps not in use"
printf 'entry 5 50\ndialog cancel\nmenu File/Preferences\nquit 0\n' > p.txt
prun p.txt | grep -qx 'DIALOG: MoGLi Preferences -> Cancel' || fail "Cancel"
[ ! -e config/mogli/preferences ] || fail "Cancel saved the preferences"
printf 'entry 5 50\ndialog ok\nmenu File/Preferences\nquit 0\n' > p.txt
prun p.txt | grep -qx 'DIALOG: MoGLi Preferences -> Save' || fail "Save"
grep -qx 'ANIMSPEED *50' config/mogli/preferences || fail "fps not saved"
ms=$(hold); echo "20 frames at 50 fps: $ms ms"
[ "$ms" -ge 360 ] || fail "50 fps too fast"
grep -qx 'MoGLi animation: 50 fps' hold.out || fail "50 fps not in use"
printf 'entry 5 99\ndialog ok\nmenu File/Preferences\nquit 0\n' > p.txt
prun p.txt | grep -qx 'DIALOG: MoGLi Preferences -> OK' ||
   fail "99 fps (50) not unchanged: OK"
grep -qx 'ANIMSPEED *50' config/mogli/preferences ||
   fail "fps over 50 accepted"
rm -r config
# Without MOG_GTK_PREFS: ~/.config/mogli/preferences, or with MOG_DATA set
# that directory's preferences, read first and always written
printf 'entry 5 30\ndialog ok\nmenu File/Preferences\nquit 0\n' > p.txt
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg prun p.txt > /dev/null)
grep -qx 'ANIMSPEED *30' xdg/mogli/preferences ||
   fail "not saved in ~/.config/mogli"
[ ! -e xdg/mog ] || fail "saved in ~/.config/mog"
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg MOG_DATA=$PWD/data \
   MOG_GTK_DEBUG=1 prun hold.txt > hold.out)
grep -qx 'MoGLi animation: 30 fps' hold.out ||
   fail "~/.config/mogli's preferences not read with no MOG_DATA ones"
printf 'entry 5 20\ndialog ok\nmenu File/Preferences\nquit 0\n' > p.txt
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg MOG_DATA=$PWD/data \
   prun p.txt > /dev/null)
grep -qx 'ANIMSPEED *20' data/preferences  || fail "not saved in MOG_DATA"
grep -qx 'ANIMSPEED *30' xdg/mogli/preferences ||
   fail "~/.config/mogli's changed"
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg MOG_DATA=$PWD/data \
   MOG_GTK_DEBUG=1 prun hold.txt > hold.out)
grep -qx 'MoGLi animation: 20 fps' hold.out || fail "MOG_DATA's not read first"
rm -r xdg data
# ~/.config/mogli/preferences, from before MoG was renamed MoGLi: read
# while there is no ~/.config/mogli, and left as it is when MoGLi saves
mkdir -p xdg/mog && printf '[Animation]\nfps=40\n' > xdg/mog/preferences
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg MOG_GTK_DEBUG=1 \
   prun hold.txt > hold.out)
grep -qx 'MoGLi animation: 40 fps' hold.out ||
   fail "~/.config/mog's preferences not read with no ~/.config/mogli"
printf 'entry 5 25\ndialog ok\nmenu File/Preferences\nquit 0\n' > p.txt
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg prun p.txt > /dev/null)
grep -qx 'ANIMSPEED *25' xdg/mogli/preferences ||
   fail "not saved in ~/.config/mogli"
grep -q '^\[' xdg/mogli/preferences && fail "saved as an .ini file"
grep -qx 'fps=40' xdg/mog/preferences || fail "~/.config/mog's changed"
(unset MOG_GTK_PREFS; XDG_CONFIG_HOME=$PWD/xdg MOG_GTK_DEBUG=1 \
   prun hold.txt > hold.out)
grep -qx 'MoGLi animation: 25 fps' hold.out ||
   fail "~/.config/mogli's preferences not read before ~/.config/mog's"
rm -r xdg

# File > Preferences' defaults, kept in the preferences file as mog.def
# keeps them, in five tabs: Display, entries 0-1 Size (the display), 2
# Background, 3 Drawing colour; Depth cueing, toggles 0 On at the
# start, 1 Gradual dimming, entry 4 Dimming; Animation, 5 Speed, 6-8
# the Rotate, Translate and Zoom steps; Labels, 9 Colour, 10-11 Font
# and Style, 12 Size; Render, 13 Ball radius, 14-16 the Stick,
# Wireframe and CA-trace radii, 17-20 Spacefill (shininess, ambient
# light, the light); Cartoon, 21-24 the helix radius, strand width
# and thickness, coil radius. Reset buttons 0 Size, 1-3 the colours, 4
# the font, 5-7 the steps, 8 the radii, 9 Spacefill, 10 Cartoon. OK
# becomes Save when
# anything changes; Current (at the bottom left) shows the settings
# in use
ppref() {              # ppref FILE SCRIPT: a run with that preferences
   MOG_GTK_PREFS=$PWD/$1 prun "$2"
}
pngcol() {             # pngcol PNG: its size and two commonest colours
                       # (- if there is one)
   python3 -I - "$1" <<'EOS'
import sys, zlib, struct
d = open(sys.argv[1], 'rb').read()
w, h = struct.unpack('>II', d[16:24])
idat, p = b'', 8
while p < len(d):
    n = struct.unpack('>I', d[p:p+4])[0]
    if d[p+4:p+8] == b'IDAT': idat += d[p+8:p+8+n]
    p += 12 + n
raw, bpp = zlib.decompress(idat), d[25] == 6 and 4 or 3
rows, prev, stride = [], bytearray(w * bpp), w * bpp
for y in range(h):
    f, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:
                                                 (y + 1) * (stride + 1)])
    for i in range(stride):
        a = line[i - bpp] if i >= bpp else 0
        b, c = prev[i], prev[i - bpp] if i >= bpp else 0
        if f == 1: line[i] = (line[i] + a) & 255
        elif f == 2: line[i] = (line[i] + b) & 255
        elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
        elif f == 4:
            pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
            pr = a if pa <= pb and pa <= pc else b if pb <= pc else c
            line[i] = (line[i] + pr) & 255
    rows.append(line); prev = line
count = {}
for line in rows:
    for i in range(0, stride, bpp):
        k = '%02X%02X%02X' % tuple(line[i:i + 3])
        count[k] = count.get(k, 0) + 1
top = sorted(count, key=count.get, reverse=True) + ['-']
print('%dx%d %s %s' % (w, h, top[0], top[1]))
EOS
}
mkdir -p pf
printf 'dialog ok\nmenu File/Preferences\nquit 0\n' > pf.txt
ppref pf/a pf.txt | grep -qx 'DIALOG: MoGLi Preferences -> OK' &&
   [ ! -e pf/a ] || fail "Preferences: unchanged, OK saved"
printf '%s\n' 'entry 5 20' 'entry 13 90' 'entry 14 10' 'entry 15 5' \
   'entry 16 30' 'entry 0 500' \
   'entry 1 400' 'entry 2 #102030' 'entry 3 #FF8000' 'entry 9 #FFFF00' \
   'entry 10 1' 'entry 11 3' 'entry 12 12' 'entry 4 50' 'toggle 1 1' \
   'entry 6 5' 'entry 7 2' 'entry 8 1.5' 'entry 17 70' \
   'entry 18 40' 'entry 19 30' 'entry 20 -45' 'entry 21 200' \
   'entry 22 450' 'entry 23 80' 'entry 24 25' 'toggle 2 1' \
   'dialog ok' 'menu File/Preferences' 'quit 0' > pf.txt
ppref pf/b pf.txt | grep -qx 'DIALOG: MoGLi Preferences -> Save' ||
   fail "Preferences: changed, not Save"
cat > pf/want <<'EOS'
! MoGLi preferences (File > Preferences); as mog.def
! DISPLAY: the display's width + 100, and height
ANIMSPEED   20
DISPLAY     600 400
BACKCOLOUR  #102030
COLOUR      #FF8000
LABELPEN    #FFFF00
LABELFONT   Times-BoldItalic
LABELSIZE   12
NODEPTHCUE
DIMMING     50
DIMSTYLE    GRADUAL
ROTSTEP     5
TRANSSTEP   2
MAGSTEP     1.5
BALLRADIUS  0.90
STICKRADIUS 0.10
WIRERADIUS  0.05
BACKBONERADIUS 0.30
SHININESS   70
AMBIENTLIGHT 40
LIGHTPOSITION 30 -45
HELIXRADIUS 2.00
STRANDWIDTH 4.50
STRANDTHICK 0.80
COILRADIUS  0.25
LOWERCOIL
EOS
cmp -s pf/b pf/want || fail "Preferences: not saved as given"
# Read at the start: the same again is no change (OK); one change
# saves the rest as read. The background and drawing colour as they
# say, from the start
cp pf/b pf/c
printf 'dialog ok\nmenu File/Preferences\nquit 0\n' > pf.txt
ppref pf/c pf.txt | grep -qx 'DIALOG: MoGLi Preferences -> OK' ||
   fail "Preferences: not read at the start"
printf 'entry 7 3\ndialog ok\nmenu File/Preferences\nquit 0\n' > pf.txt
ppref pf/c pf.txt > /dev/null
sed 's/^TRANSSTEP   2$/TRANSSTEP   3/' pf/want | cmp -s - pf/c ||
   fail "Preferences: one change did not keep the rest"
printf 'command OPENMOG mol.mog\nwait\npng pf/s.png\nquit 0\n' \
   > pf.txt
ppref pf/c pf.txt > /dev/null
set -- $(pngcol pf/s.png)
[ "$2" = 102030 ] || fail "Preferences: BACKCOLOUR not used ($2)"
grep -q '^COLOUR' pf/c && [ "${3:0:2}" != 00 ] && [ "${3:4:2}" = 00 ] ||
   fail "Preferences: COLOUR not used ($3)"
# LOWERCOIL read at the start: crambin's lower case e, h, g and b
# coil from the first (31.12.26)
printf '%s\n' "file $(dirname "$SAMPLE")/../Examples/crambin.pdb" \
   'menu File/Open Coordinates/PDB File' 'wait' 'menu Display/Window/Sequence' \
   'sequence' 'quit 0' > pf.txt
ppref pf/c pf.txt | grep -qx \
   'SEQSS: - -EEE--HHHHHHHHHHH-----HHHHHHHH--EE-------HHH-E' ||
   fail "Preferences: LOWERCOIL not used"
# Resets: the hard-coded defaults (the display's, what makes the window
# 800 x 600 on this screen: MoGLi's debug line says; black, green and
# white; balls 0.30A, sticks 0; Spacefill's 50%, 25%, 22 degrees left
# and 25 up)
printf '%s\n' 'reset 0' 'reset 1' 'reset 2' 'reset 3' 'reset 4' \
   'reset 5' 'reset 6' 'reset 7' 'reset 8' 'reset 9' 'reset 10' \
   'dialog ok' \
   'menu File/Preferences' 'quit 0' > pf.txt
MOG_GTK_DEBUG=1 ppref pf/c pf.txt > pf/out
size=$(sed -n 's/^MoGLi window: work area.*: display \([0-9]*\) x \([0-9]*\)$/\1 \2/p' \
       pf/out | head -1)
set -- $size
printf '%s\n' '! MoGLi preferences (File > Preferences); as mog.def' \
   "! DISPLAY: the display's width + 100, and height" 'ANIMSPEED   20' \
   "DISPLAY     $(($1 + 100)) $2" 'BACKCOLOUR  #000000' \
   'COLOUR      #00FF00' 'LABELPEN    #FFFFFF' 'LABELFONT   Courier' \
   'LABELSIZE   8' 'NODEPTHCUE' 'DIMMING     50' 'DIMSTYLE    GRADUAL' \
   'ROTSTEP     15' 'TRANSSTEP   1' 'MAGSTEP     1.1' \
   'BALLRADIUS  0.30' 'STICKRADIUS 0.00' 'WIRERADIUS  0.00' \
   'BACKBONERADIUS 0.00' 'SHININESS   50' \
   'AMBIENTLIGHT 25' 'LIGHTPOSITION -22 25' 'HELIXRADIUS 1.50' \
   'STRANDWIDTH 3.00' 'STRANDTHICK 0.50' 'COILRADIUS  0.40' \
   'NOLOWERCOIL' |
   cmp -s - pf/c ||
   fail "Preferences: the Resets"
# Save: those changed take effect now (the display's size, background,
# and the atoms and bonds in the drawing colour)
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'png pf/n0.png' 'entry 0 600' 'entry 1 560' 'entry 2 #402000' \
   'entry 3 #0000FF' 'dialog ok' 'menu File/Preferences' 'wait' \
   'png pf/n1.png' 'quit 0' > pf.txt
ppref pf/d pf.txt > /dev/null
set -- $(pngcol pf/n0.png)
[ "$2" = 000000 ] && [ "${3:0:2}" = 00 ] && [ "${3:4:2}" = 00 ] ||
   fail "Preferences: not black and green at first ($*)"
set -- $(pngcol pf/n1.png)
[ "$1" = 600x560 ] && [ "$2" = 402000 ] && [ "${3:0:4}" = 0000 ] ||
   fail "Preferences: Save did not take effect now ($*)"
# The file's other lines are kept (an .ini file's are not), and
# mog.def, read after it, overrides it
printf '! mine\nATOM CA #FF0000\nANIMSPEED 30\n' > pf/e
printf 'entry 6 30\ndialog ok\nmenu File/Preferences\nquit 0\n' > pf.txt
ppref pf/e pf.txt > /dev/null
grep -qx '! mine' pf/e && grep -qx 'ATOM CA #FF0000' pf/e &&
   grep -qx 'ANIMSPEED   30' pf/e && grep -qx 'ROTSTEP     30' pf/e &&
   [ "$(grep -ci '^ANIMSPEED' pf/e)" = 1 ] ||
   fail "Preferences: the file's other lines not kept"
printf '[Animation]\nfps=40\n' > pf/f
printf 'entry 6 30\ndialog ok\nmenu File/Preferences\nquit 0\n' > pf.txt
ppref pf/f pf.txt > /dev/null
grep -qx 'ANIMSPEED   40' pf/f && ! grep -q 'fps\|^\[' pf/f ||
   fail "Preferences: an .ini file not saved as mog.def's"
mkdir -p pf/dir && printf 'BACKCOLOUR #203040\n' > pf/dir/mog.def
printf 'png s.png\nquit 0\n' > pf/dir/s.txt
(cd pf/dir && MOG_GTK_PREFS=$WORK/pf/c AMIGA_ROOT=$WORK/amiga \
   MOG_GTK_SCRIPT=s.txt timeout 60 "$PROG" > /dev/null 2>&1)
set -- $(pngcol pf/dir/s.png)
[ "$2" = 203040 ] || fail "Preferences: mog.def does not override ($2)"
# Current: the settings in use (as commands have made them; the
# display's size, 270 x 158 here, its height saved as the least, 200),
# saved with Save
printf '%s\n' 'ANIMSPEED 30' 'BACKCOLOUR #304050' 'ROTSTEP 7' \
   'DIMMING 60' 'DEPTHCUE' 'LABELSIZE 14' 'BALLRADIUS 0.5' \
   'WIRERADIUS 0.2' 'SHININESS 80' 'HELIXRADIUS 2.5' \
   'COILRADIUS 0.6' 'LOWERCOIL' > pf/cur.def
printf '%s\n' 'file pf/cur.def' 'menu Macros/Run' 'action Current' \
   'dialog ok' 'menu File/Preferences' 'quit 0' > pf.txt
ppref pf/g pf.txt > pf/out
grep -qx 'ACTION: Current' pf/out &&
   grep -qx 'DIALOG: MoGLi Preferences -> Save' pf/out &&
   grep -qx 'ANIMSPEED   30' pf/g && grep -qx 'DISPLAY     370 200' pf/g &&
   grep -qx 'BACKCOLOUR  #304050' pf/g && grep -qx 'ROTSTEP     7' pf/g &&
   grep -qx 'DIMMING     60' pf/g && grep -qx 'DEPTHCUE' pf/g &&
   grep -qx 'LABELSIZE   14' pf/g && grep -qx 'BALLRADIUS  0.50' pf/g &&
   grep -qx 'WIRERADIUS  0.20' pf/g && grep -qx 'SHININESS   80' pf/g &&
   grep -qx 'HELIXRADIUS 2.50' pf/g && grep -qx 'COILRADIUS  0.60' pf/g &&
   grep -qx 'STRANDWIDTH 3.00' pf/g && grep -qx 'LOWERCOIL' pf/g ||
   fail "Preferences: Current: $(tr '\n' '|' < pf/g)"
rm -r pf pf.txt

# The Macros menu, after Ray Trace, Render last (01.01.27). Macros
# (DEPTHCUE, NODEPTHCUE: seen in Display > Depth Cue's tick) are kept
# in MOG_GTK_MACROS; their
# names end .def, .mog, .mogli, .col or .lua (Lua: still to come), and
# the menu shows them without it. Setup:
# Add Macro copies one there; Delete Macro (one or more ticked), Add to
# Menu (one to five: the links m1...) and Assign (one: the link
# default, Ctrl+M's) are greyed out until enough are ticked; a
# double-click (activate) runs one. Run runs any file. Ctrl+M is no
# longer Modify > Move Group's.
dc() { grep '^MENU: Display/Depth Cue' "$1" | sed -n "${2}p"; }
printf 'DEPTHCUE\n' > on.def
printf 'NODEPTHCUE\n' > off.def
cat > mac.txt << 'EOF'
menus
action Delete Macro
file on.def
action Add Macro
dialog cancel
menu Macros/Setup
file off.def
action Add Macro
file on.def
answer cancel
action Add Macro
dialog cancel
menu Macros/Setup
action Assign
check 0 1
check 1 1
action Assign
action Add to Menu
dialog cancel
menu Macros/Setup
check 1 1
action Assign
dialog cancel
menu Macros/Setup
key <Control>m
menus
activate 0
menu Macros/Setup
menus
menu Macros/on
menus
quit 0
EOF
prun mac.txt > mac.out
[ "$(grep -o '^MENU: [^/]*' mac.out | uniq | head -7 | tr '\n' '|')" = \
  "MENU: File|MENU: Display|MENU: Calculate|MENU: Modify|MENU: Ray Trace|MENU: Macros|MENU: Render|" ] ||
   fail "the menus' order (01.01.27: Ray Trace, Macros, Render): $(grep -o '^MENU: [^/]*' mac.out | uniq | head -7 | tr '\n' '|')"
grep -q '^MENU: Modify/Move Group' mac.out ||
   fail "Macros: no Move Group"
[ "$(grep '^ACTION' mac.out | tr '\n' '|')" = \
  "ACTION: Delete Macro -> inactive|ACTION: Add Macro|ACTION: Add Macro|ACTION: Add Macro|ACTION: Assign -> inactive|ACTION: Assign -> inactive|ACTION: Add to Menu|ACTION: Assign|" ] ||
   fail "Macros: Setup's buttons"
grep -qx 'MESSAGE: There is already a macro called' mac.out &&
   grep -qx 'Replace it? -> Cancel' mac.out ||
   fail "Macros: replacing not asked"
[ -f "$MOG_GTK_MACROS/on.def" ] && [ -f "$MOG_GTK_MACROS/off.def" ] &&
   [ "$(readlink "$MOG_GTK_MACROS/m1")" = off.def ] &&
   [ "$(readlink "$MOG_GTK_MACROS/m2")" = on.def ] &&
   [ ! -e "$MOG_GTK_MACROS/m3" ] &&
   [ "$(readlink "$MOG_GTK_MACROS/default")" = on.def ] ||
   fail "Macros: the files and links"
[ "$(grep '^MENU: Macros/' mac.out | sed -n 1,5p | tr '\n' '|')" = \
  "MENU: Macros/Setup|MENU: Macros/Run|MENU: Macros/Setup|MENU: Macros/Run|MENU: Macros/off|" ] ||
   fail "Macros: the menu's macros"
# Ctrl+M (on.def), the double-click (row 0: off.def), the menu (on.def)
[ "$(dc mac.out 1)" = "MENU: Display/Depth Cue [ ]" ] &&
   [ "$(dc mac.out 2)" = "MENU: Display/Depth Cue [x]" ] &&
   [ "$(dc mac.out 3)" = "MENU: Display/Depth Cue [ ]" ] &&
   [ "$(dc mac.out 4)" = "MENU: Display/Depth Cue [x]" ] ||
   fail "Macros: Ctrl+M, double-click or the menu"
grep -qx 'DIALOG: Macro Setup -> Activate' mac.out ||
   fail "Macros: the double-click"
# Next time: Run and Add Macro refuse x.mac; Run runs x.lua, and Add
# Macro takes it; the menu's macros again; Run; then Delete
# Macro takes the macros, their links and the menu's items; Ctrl+M has
# none to run
printf 'DEPTHCUE\n' > x.mac
printf 'print("LUA: ran")\n' > x.lua
cat > mac.txt << 'EOF'
file x.mac
menu Macros/Run
file x.lua
menu Macros/Run
file x.mac
action Add Macro
file x.lua
action Add Macro
dialog cancel
menu Macros/Setup
menus
file off.def
menu Macros/Run
menus
check 0 1
check 1 1
action Delete Macro
dialog cancel
menu Macros/Setup
menus
key <Control>m
quit 0
EOF
prun mac.txt > mac.out
[ "$(grep '^MENU: Macros/' mac.out | tr '\n' '|')" = \
  "MENU: Macros/Setup|MENU: Macros/Run|MENU: Macros/off|MENU: Macros/on|MENU: Macros/Setup|MENU: Macros/Run|MENU: Macros/off|MENU: Macros/on|MENU: Macros/Setup|MENU: Macros/Run|" ] ||
   fail "Macros: the menu next time, or after Delete Macro"
grep -qx 'FILE: Run Macro -> off.def' mac.out &&
   grep -qx 'MESSAGE: Delete the 2 macros ticked? -> OK' mac.out &&
   grep -q '^MESSAGE: There is no default macro' mac.out ||
   fail "Macros: Run, Delete Macro or Ctrl+M"
[ "$(grep -c "^MESSAGE: A macro's name must end .def, .mog, .mogli," mac.out)" = 2 ] &&
   [ "$(grep -c '^LUA: ran$' mac.out)" = 1 ] &&
   [ "$(dc mac.out 1)" = "MENU: Display/Depth Cue [ ]" ] ||
   fail "Macros: .mac or .lua"
[ "$(ls -A "$MOG_GTK_MACROS")" = x.lua ] ||
   fail "Macros: not deleted ($(ls -A "$MOG_GTK_MACROS"))"
rm -f mac.txt mac.out on.def off.def x.mac x.lua

# Lua macros (luamacro.c): every keyword of keywords.c's (MAKEKEY) is a
# function in the table mog, named in lower case; PEN, LINK, 3DLOOK,
# HAM, EHB and NOLACE (the Amiga's) are none; a keyword of no
# parameters takes true or false (DEPTHCUE false is NODEPTHCUE), or
# nothing (on);
# mog.command() does a .def line; the arguments are checked; an error
# is shown
keys=$(grep -o '^ *MAKEKEY(keywords\[KW_[A-Z]*\], *"[A-Z]*"' \
          "$HERE/../mogli/keywords.c" | sed 's/.*"\([A-Z]*\)"$/\1/')
[ "$(echo "$keys" | wc -l)" = 134 ] || fail "Lua: the keywords not read"
{
   echo 'local n = 0'
   for k in $keys; do
      echo "if type(mog[\"$(echo "$k" | tr 'A-Z' 'a-z')\"]) ~= \"function\" then print(\"LUA: no $k\") end"
      echo 'n = n + 1'
   done
   for k in pen link 3dlook ham ehb nolace; do
      echo "if mog[\"$k\"] ~= nil then print(\"LUA: $k\") end"
   done
   echo 'print("LUA: checked " .. n)'
   echo 'mog.depthcue(true)'
} > keys.lua
printf 'mog.command("NODEPTHCUE")\nmog.showcoords(true)\n' > cmd.lua
printf 'mog.atom("CA")\n' > args.lua
printf 'mog.rotstep("fast")\n' > num.lua
printf 'mog.depthcue(\n' > syntax.lua
printf 'mog.depthcue(false)\nmog.showcoords(false)\nmog.depthcue(1)\nprint("LUA: after")\n' > late.lua
printf 'mog.preview(false)\n' > off.lua
printf 'mog.rotate("w", 10)\n' > axis.lua
printf 'mog.zone("1", "2", "red")\n' > colour.lua
printf 'mog.command("HAM")\n' > ham.lua
cat > lua.txt << 'EOF'
file keys.lua
menu Macros/Run
menus
file cmd.lua
menu Macros/Run
menus
file args.lua
menu Macros/Run
file num.lua
menu Macros/Run
file syntax.lua
menu Macros/Run
file late.lua
menu Macros/Run
menus
file off.lua
menu Macros/Run
file axis.lua
menu Macros/Run
file colour.lua
menu Macros/Run
file ham.lua
menu Macros/Run
quit 0
EOF
prun lua.txt > lua.out
[ "$(grep '^LUA: ' lua.out)" = "LUA: checked 134" ] ||
   { grep '^LUA: ' lua.out; fail "Lua: the keywords' functions"; }
sc() { grep '^MENU: Calculate/Coordinates' "$1" | sed -n "${2}p"; }
[ "$(dc lua.out 1)" = "MENU: Display/Depth Cue [x]" ] &&
   [ "$(dc lua.out 2)" = "MENU: Display/Depth Cue [ ]" ] &&
   [ "$(sc lua.out 2)" = "MENU: Calculate/Coordinates [x]" ] &&
   [ "$(dc lua.out 3)" = "MENU: Display/Depth Cue [ ]" ] &&
   [ "$(sc lua.out 3)" = "MENU: Calculate/Coordinates [ ]" ] ||
   fail "Lua: true, false or mog.command()"
for e in 'args.lua:1: mog.atom: 2 arguments expected, 1 given' \
         'syntax.lua:2: unexpected symbol near <eof>' \
         'late.lua:3: mog.depthcue: true or false expected' \
         'off.lua:1: mog.preview: it cannot be off' \
         'axis.lua:1: mog.rotate: the axis must be X, Y or Z' \
         'colour.lua:1: mog.zone: a colour is #RRGGBB or CPK' \
         'ham.lua:1: mog.command: not a command'; do
   grep -qxF "$e -> OK" lua.out || fail "Lua: no error \"$e\""
done
grep -q '^num.lua:1: bad argument #1 to .rotstep. (number expected' \
   lua.out && ! grep -q '^LUA: after' lua.out ||
   fail "Lua: rotstep's number, or late.lua went on"
[ "$(grep -c '^MESSAGE: Error in Lua macro:$' lua.out)" = 8 ] ||
   fail "Lua: errors"

# The menus' and requesters' commands (commands.c; 31.12.26), on
# crambin. Lua's DISTANCE, ANGLE and TORSION return the measurement
# (in the results too); SETTORSION turns a torsion to the angle given.
# A command file of the rest: no error; Atom Selection, Surface, the
# view's, and the files written (plots, exports) as their items do
# them; a command refused while its item is greyed out (Display As in
# Move Group mode); a keyword in full though it begins another (LABEL,
# AMBIENT), an abbreviation of two still an error (LAB, in each of the
# 9 runs); RUN, a macro running itself refused 8 deep
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" cmd.pdb
cat > cm1.lua << 'EOF'
print(string.format("LUA: %.3f %.3f %.3f", mog.distance("1:CA", "2:CA"),
      mog.angle("1:CA", "2:CA", "3:CA"),
      mog.torsion("1:N", "1:CA", "1:C", "2:N")))
mog.settorsion("1:N", "1:CA", "1:C", "2:N", -60)
print(string.format("LUA: %.3f", mog.torsion("1:N", "1:CA", "1:C",
      "2:N")))
EOF
cat > cm2.mogli << 'EOF'
LABELS ALL
LABEL 1:CA
UNLABEL 1:CA
LABELS OFF
CENTRE 10:CA
RECENTRE
ORIENTATE
SETVIEW 1 0 0 0 1 0 0 0 1
DISPLAYAS BALLSTICK
COLOURBY CHAIN
ZONESTYLE 1-10 CARTOON ALL
TYPESTYLE CYS CPK UNCHANGED
ATOMSTYLE CA BALLSTICK
STYLE - 1-20 - CA CPK UNCHANGED CPK
RESETSTYLES
SELECT CA
SELECT ALL
NOHYDROGENS
HYDROGENS
PROBE 1.2
TRANSPARENCY 30
SURFACECOLOUR ATOMS
SURFACE VDW
SURFACE NONE
PAPER A4 LANDSCAPE
MARGIN 10
PNGSIZE 400 300
PLOT PDF cm.pdf
PLOT PNG cm.png
PLOT HPGL cm.hpgl
EXPORTPDB cmo.pdb
BOND 1:CA 3:CA
UNBOND 1:CA 3:CA
AMBIENT 0.2 0.2 0.2
MOVEGROUP 5:CA
DISPLAYAS CPK
ENDGROUP
EOF
printf 'LAB 3\nRUN cm3.mogli\n' > cm3.mogli
printf '%s\n' 'file cmd.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file cm1.lua' 'menu Macros/Run' 'file cm2.mogli' 'menu Macros/Run' \
   'file cm3.mogli' 'menu Macros/Run' 'quit 0' > cm.txt
prun cm.txt > cm.out || fail "Commands run"
[ "$(grep '^LUA: ' cm.out | tr '\n' '|')" = \
  "LUA: 3.794 123.871 147.660|LUA: -60.000|" ] ||
   fail "Commands: Lua's measurements $(grep '^LUA: ' cm.out)"
grep -q '^RESULT: .*THR 1-CA / THR 2-CA Distance: 3.794' cm.out ||
   fail "Commands: DISTANCE not in the results"
[ "$(grep '^SELECTION: ' cm.out | sed 's/,.*//' | tr '\n' '|')" = \
  "SELECTION: All atoms|SELECTION: CA atoms|SELECTION: All atoms|" ] ||
   fail "Commands: SELECT $(grep '^SELECTION: ' cm.out)"
grep -q '^SURFACE: van der Waals, probe 1.20, 327 atoms' cm.out ||
   fail "Commands: SURFACE, PROBE"
grep -q '^RECENTRE: ' cm.out && grep -q '^ORIENTATE: ' cm.out ||
   fail "Commands: RECENTRE, ORIENTATE"
for f in 'Write PDF File -> cm.pdf' 'Write PNG Picture -> cm.png' \
         'Write HPGL File -> cm.hpgl' 'Write PDB File -> cmo.pdb'; do
   grep -qxF "FILE: $f" cm.out || fail "Commands: no $f"
done
[ "$(head -c 4 cm.pdf)" = '%PDF' ] && [ -s cm.hpgl ] &&
   grep -q '^ATOM ' cmo.pdb || fail "Commands: the files written"
python3 -I -c 'import struct,sys
d = open("cm.png", "rb").read(24)
sys.exit(struct.unpack(">II", d[16:24]) != (400, 300))' ||
   fail "Commands: PNGSIZE 400 300"
grep -q 'MESSAGE: This is a very long bond!' cm.out ||
   fail "Commands: BOND's question not answered"
[ "$(grep -c '^MESSAGE: Error in command file -> OK$' cm.out)" = 9 ] &&
   grep -qF 'cannot be done now (greyed out): Render/Display As/Spacefill' \
      cm.out ||
   fail "Commands: errors $(grep '^MESSAGE: Error' -A1 cm.out)"
grep -qF 'macros run within macros too deep: cm3.mogli' cm.out ||
   fail "Commands: RUN itself not stopped"
rm -f cmd.pdb cm1.lua cm2.mogli cm3.mogli cm.txt cm.out cm.pdf cm.png \
   cm.hpgl cmo.pdb

# File > Load, Save and Save As (session.c; 31.12.26): a session file,
# commands (.mogli) or Lua (.lua), that reads the structure again (its
# file in full) and makes it as it was: the changes since it was read
# (a torsion turned, a bond made and one broken, a label changed: by
# atom number), the view, colours (CPK ones too), styles, labels,
# background and slab, and Atom Selection. Loaded in a new MoGLi, the
# picture is the same, pixel for pixel. Save asks for a name only the
# first time (Save As's then); after Load, Save saves to it.
# A fragment added and moved: read again and moved. Kill Unlinked: the
# molecule saved itself (ses-k.mog) and read. A session whose structure
# is gone stops at its first error (one message; Lua's too). SAVE and
# LOAD; VIEW refuses a matrix that is not a rotation
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" ses.pdb
cat > ses0.mogli << 'EOF'
SETTORSION 40:N 40:CA 40:C 41:N 100
BOND 1:CA 5:CA
UNBOND 2:N 2:CA
CHANGELABEL 3:CA CX GLY 99 a
ROTATE Y 40
ROTATE X 25
ZOOM 30
TRANSLATE X 2
ZONE 1 10 CPK
CHAIN - #00FF00
ZONESTYLE 11-20 BALLSTICK ALL
TYPESTYLE CYS CPK UNCHANGED
LABEL 5:CA
LABEL 30:N
BACKCOLOUR #202040
SLAB 12
CLIP 9 7
EOF
printf 'ADDFRAGMENT mol.mog\nMOVEGROUP #330\nTRANSLATE X 5\nENDGROUP\nROTATE Z 30\nSELECT CA\n' > ses1.mogli
printf 'SELECT ALL\nUNBOND 2:N 2:CA\nUNBOND 2:CA 2:C\nUNBOND 2:CA 2:CB\nKILLUNLINKED\nZOOM -20\n' > ses2.mogli
printf '%s\n' 'file ses.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file ses0.mogli' 'menu Macros/Run' 'png ses0.png' \
   'file ses.mogli' 'menu File/View/Save' 'menu File/View/Save' \
   'file ses.lua' 'menu File/View/Save As' \
   'file ses.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file ses1.mogli' 'menu Macros/Run' 'png ses1.png' \
   'file ses-f.mogli' 'menu File/View/Save As' \
   'file ses.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file ses2.mogli' 'menu Macros/Run' 'png ses2.png' \
   'file ses-k.mogli' 'menu File/View/Save As' 'quit 0' > ses.txt
prun ses.txt > ses.out || fail "Sessions: saved"
[ "$(grep -c '^FILE: Save Session' ses.out)" = 4 ] ||
   fail "Sessions: Save asked again $(grep '^FILE: Save' ses.out)"
here=$(pwd -P)
grep -qx "OPENPDB $here/ses.pdb" ses.mogli &&
   grep -qx "mog.openpdb(\"$here/ses.pdb\")" ses.lua &&
   grep -q '^ATOMXYZ 280 ' ses.mogli && grep -qx 'BOND #2 #28' ses.mogli &&
   grep -qx 'UNBOND #8 #9' ses.mogli &&
   grep -qx 'CHANGELABEL #16 CX GLY 99 a' ses.mogli &&
   grep -qx 'ATOMCOLOUR 1 15 CPK' ses.mogli &&
   grep -qx 'LABEL #28' ses.mogli && grep -qx 'SLAB 12' ses.mogli &&
   grep -qx 'CLIP 9 7' ses.mogli &&
   grep -q '^VIEW 0.7660444' ses.mogli ||
   fail "Sessions: the file $(grep -v '^ATOM' ses.mogli | head -40)"
grep -qx "ADDFRAGMENT $here/mol.mog" ses-f.mogli &&
   grep -qx 'SELECT CA' ses-f.mogli &&
   grep -qx "OPENMOG $here/ses-k.mog" ses-k.mogli && [ -s ses-k.mog ] ||
   fail "Sessions: the fragment's and Kill Unlinked's"
for s in ses.mogli:ses0 ses.lua:ses0 ses-f.mogli:ses1 ses-k.mogli:ses2; do
   printf '%s\n' "file ${s%%:*}" 'menu File/View/Load' "png ${s##*:}b.png" \
      'menu File/View/Save' 'quit 0' > ses.txt
   prun ses.txt > ses.out || fail "Sessions: $s loaded"
   [ "$(diff "${s##*:}.png" "${s##*:}b.png")" = 0 ] ||
      fail "Sessions: ${s%%:*}'s picture not the same"
   ! grep -q '^MESSAGE: Error\|^FILE: Save' ses.out ||
      fail "Sessions: ${s%%:*} $(grep '^MESSAGE\|^FILE' ses.out)"
   rm -f "${s##*:}b.png"
done
sed 's|ses\.pdb|gone.pdb|' ses.mogli > gone.mogli
sed 's|ses\.pdb|gone.pdb|' ses.lua > gone.lua
printf 'SAVE ses.txt\nVIEW 2 0 0 0 1 0 0 0 1 0 0 0 1\n' > bad.mogli
printf '%s\n' 'file gone.mogli' 'menu File/View/Load' 'file gone.lua' \
   'menu File/View/Load' 'file bad.mogli' 'menu Macros/Run' 'quit 0' > ses.txt
prun ses.txt > ses.out || fail "Sessions: errors run"
[ "$(grep -c '^MESSAGE: Error in command file parameter' ses.out)" = 3 ] &&
   grep -q "^gone.lua:[0-9]*: mog.openpdb: no such file: $here/gone.pdb" \
      ses.out &&
   grep -qF 'a session file'"'"'s name ends .mogli or .lua' ses.out &&
   grep -qF 'the matrix is not a rotation' ses.out ||
   fail "Sessions: errors $(grep -A1 '^MESSAGE' ses.out)"
rm -f ses.pdb ses0.mogli ses1.mogli ses2.mogli ses.txt ses.out ses.mogli \
   ses.lua ses-f.mogli ses-k.mogli ses-k.mog ses0.png ses1.png ses2.png \
   gone.mogli gone.lua bad.mogli

# ROTATE (axis, degrees), TRANSLATE (axis, Angstroms) and ZOOM (percent)
# at once, from a file; ANIMROTATE, ANIMTRANSLATE (axis, the same) and
# ANIMZOOM (IN or OUT, how many times bigger or smaller), frame by
# frame at the animation's speed, from Lua: undoing them, the view is
# as it was; done from a file, as the ones at once left it; the frames
# take their time (90 degrees by ROTSTEP's 15, 2A by 1, 2 times by
# 1.1 a frame: 16 frames each way, at 10 a second); a bad axis is an
# error in a parameter. SLAB (A each way; 0.3 made 0.5, the least: -
# greyed out), SLAB 2 (- and + both on) and ANIMSLAB 0 (none: +
# greyed out): the Slab buttons (8 and 10)
printf 'ROTATE y 90\nTRANSLATE X 2\nZOOM 100\n' > mv.def
printf 'mog.animzoom("out", 2)\nmog.animtranslate("x", -2)\n' > back.lua
printf 'mog.animrotate("Y", -90)\n' >> back.lua
printf 'ANIMROTATE y 90\nANIMTRANSLATE X 2\nANIMZOOM IN 2\n' > anim.def
printf 'ANIMROTATE q 1\n' >> anim.def
printf 'mog.slab(0.3)\n' > slab1.lua
printf 'SLAB 2\n' > slab2.def
printf 'ANIMSLAB 0\n' > slab3.def
cat > mv.txt << 'EOF'
command OPENMOG mol.mog
wait
view
file mv.def
menu Macros/Run
view
file back.lua
menu Macros/Run
view
file anim.def
menu Macros/Run
view
file slab1.lua
menu Macros/Run
sensitive
file slab2.def
menu Macros/Run
sensitive
file slab3.def
menu Macros/Run
sensitive
quit 0
EOF
t0=$(date +%s%N)
prun mv.txt > mv.out
t1=$(date +%s%N)
views() { awk -v n="$2" '/^VIEW: OpenGL/{k++} k==n && /^VIEW: [0-9]/' \
          "$1"; }
# two views alike: each atom's x, y, z and scale within 0.002, its
# place on the display within a pixel (the ANIM commands' steps add up
# to the whole but for rounding)
alike() {
   paste -d' ' <(views mv.out "$1") <(views mv.out "$2") | awk '
      function off(a, b, e) { return (a - b > e || b - a > e) }
      off($3, $11, 0.002) || off($4, $12, 0.002) ||
      off($5, $13, 0.002) || off($6, $14, 0.002) ||
      off($7, $15, 1) || off($8, $16, 1) { bad++ }
      END { exit(bad || NR == 0) }'
}
alike 1 3 || fail "ROTATE, TRANSLATE, ZOOM: not undone"
# ROTATE Y 90 then TRANSLATE X 2: x, y, z to 2 - z, y, x; ZOOM 100:
# the scale (Angstroms a pixel) halved
paste -d' ' <(views mv.out 1) <(views mv.out 2) | awk '
   function off(a, b) { return (a - b > 0.002 || b - a > 0.002) }
   off($11, 2 - $5) || off($12, $4) || off($13, $3) ||
   off($14, $6 / 2) { bad++ }
   END { exit(bad || NR != 18) }' ||
   fail "ROTATE, TRANSLATE, ZOOM: not as given"
alike 2 4 || fail "ANIMROTATE and the like: not as ROTATE and the like"
[ $(( (t1 - t0) / 1000000 )) -ge 2500 ] ||
   fail "ANIMROTATE and the like: $(( (t1 - t0) / 1000000 )) ms"
[ "$(grep '^SENSITIVE:' mv.out | cut -d' ' -f16,18 | tr '\n' '/')" = \
  "0 1/1 1/1 0/" ] ||
   fail "SLAB, ANIMSLAB: $(grep '^SENSITIVE:' mv.out | tr '\n' '/')"
grep -q '^MESSAGE: Error in command file parameter$' mv.out &&
   grep -qx 'the axis must be X, Y or Z -> OK' mv.out ||
   fail "ANIMROTATE: a bad axis not refused"
# Escape stops a macro (LxMacroStopped(), mog_gtk.c): a command file of
# long ANIMROTATEs, a Lua loop of them, a Lua loop of nothing and a
# long ANIMSLAB, each stopped half a second in (all four in well
# under 10 seconds, where each would take a minute or more): nothing
# after the stop is done (no LUA: line, no ROTATE), no error shown,
# MACRO: stopped and the status bar say so; the slab left where it
# got to (- and + both on); Escape after it does as before; the status
# bar's message there until a mouse button is pressed (on a panel
# button: then empty)
printf 'ANIMROTATE y 3600\nANIMROTATE x 3600\nROTATE z 90\n' > long.def
printf 'for i = 1, 100 do mog.animrotate("y", 360) end\n' > long.lua
printf 'print("LUA: not stopped")\n' >> long.lua
printf 'local n = 0\nwhile true do n = n + 1 end\n' > spin.lua
printf 'ANIMSLAB 0.5\n' > lslab.def
printf '%s\n' 'command OPENMOG mol.mog' 'wait' 'view' \
   'file long.def' 'menu Macros/Run' 'wait 500' 'key Escape' \
   'wait 200' 'status' 'view' 'press 0' 'status' \
   'file long.lua' 'menu Macros/Run' 'wait 500' 'key Escape' 'wait 200' \
   'file spin.lua' 'menu Macros/Run' 'wait 500' 'key Escape' 'wait 200' \
   'file lslab.def' 'menu Macros/Run' 'wait 100' 'key Escape' \
   'wait 200' 'sensitive' 'key Escape' 'quit 0' > esc_macro.txt
t0=$(date +%s%N)
prun esc_macro.txt > esc_macro.out
t1=$(date +%s%N)
[ "$(grep -c '^MACRO: stopped$' esc_macro.out)" = 4 ] &&
   grep -qx 'STATUS: Macro stopped (Escape)' esc_macro.out ||
   fail "Escape: macros not stopped: $(grep '^MACRO\|^STATUS' esc_macro.out | tr '\n' '|')"
[ "$(grep '^STATUS:' esc_macro.out | tr '\n' '|')" = \
  "STATUS: Macro stopped (Escape)|STATUS: |" ] ||
   fail "Escape: the stop message: $(grep '^STATUS:' esc_macro.out | tr '\n' '|')"
grep -q '^LUA: not stopped\|^MESSAGE:' esc_macro.out &&
   fail "Escape: a stopped macro went on, or an error was shown"
[ $(( (t1 - t0) / 1000000 )) -lt 10000 ] ||
   fail "Escape: macros stopped late: $(( (t1 - t0) / 1000000 )) ms"
[ "$(grep '^SENSITIVE:' esc_macro.out | cut -d' ' -f16,18)" = "1 1" ] ||
   fail "Escape: ANIMSLAB not left part way"
rm -f long.def long.lua spin.lua lslab.def esc_macro.txt esc_macro.out
# SLEEP seconds and mog.sleep() (31.12.26): four SLEEP 0.5 and two
# mog.sleep(0.5) take 3 seconds or more; SLEEP 60 and mog.sleep(60)
# each stopped by Escape half a second in (nothing after done: no
# ROTATE, no LUA: line); SLEEP 0.05 refused (under 0.1 seconds)
printf 'SLEEP 0.5\nSLEEP 0.5\nSLEEP 0.5\nSLEEP 0.5\n' > sl.def
printf 'mog.sleep(0.5)\nmog.sleep(0.5)\n' > sl.lua
printf 'SLEEP 60\nROTATE z 90\n' > sllong.def
printf 'mog.sleep(60)\nprint("LUA: not stopped")\n' > sllong.lua
printf 'SLEEP 0.05\n' > slbad.def
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'file sl.def' 'menu Macros/Run' 'file sl.lua' 'menu Macros/Run' \
   'quit 0' > sl.txt
t0=$(date +%s%N)
prun sl.txt > sl.out
t1=$(date +%s%N)
[ $(( (t1 - t0) / 1000000 )) -ge 3000 ] && ! grep -q '^MESSAGE:' sl.out ||
   fail "SLEEP 0.5: $(( (t1 - t0) / 1000000 )) ms $(grep '^MESSAGE' sl.out)"
printf '%s\n' 'command OPENMOG mol.mog' 'wait' 'view' \
   'file sllong.def' 'menu Macros/Run' 'wait 500' 'key Escape' \
   'wait 200' 'view' \
   'file sllong.lua' 'menu Macros/Run' 'wait 500' 'key Escape' \
   'wait 200' 'file slbad.def' 'menu Macros/Run' 'quit 0' > sl.txt
t0=$(date +%s%N)
prun sl.txt > sl.out
t1=$(date +%s%N)
v=$(grep '^VIEW:' sl.out) n=$(grep -c '^VIEW:' sl.out)
[ $(( (t1 - t0) / 1000000 )) -lt 10000 ] &&
   [ "$(grep -c '^MACRO: stopped$' sl.out)" = 2 ] &&
   ! grep -q '^LUA: not stopped' sl.out && [ "$n" -gt 0 ] &&
   [ "$(echo "$v" | head -n $((n / 2)))" = \
     "$(echo "$v" | tail -n $((n / 2)))" ] ||
   fail "SLEEP: Escape did not stop it: $(( (t1 - t0) / 1000000 )) ms $(grep '^MACRO\|^LUA\|^VIEW' sl.out | tr '\n' '|')"
grep -qx 'the time must be 0.1 seconds or more -> OK' sl.out ||
   fail "SLEEP 0.05: not refused: $(grep -A1 '^MESSAGE' sl.out)"
rm -f sl.def sl.lua sllong.def sllong.lua slbad.def sl.txt sl.out
rm -f keys.lua cmd.lua args.lua num.lua syntax.lua late.lua off.lua \
   axis.lua colour.lua ham.lua lua.txt lua.out mv.def back.lua anim.def \
   slab1.lua slab2.def slab3.def mv.txt mv.out

# Ray Trace (was Space Fill) > QTree (Setup until 01.01.27;
# raytrace.c): its requester. OK keeps what it was given (Aspect Ratio
# too), for
# the next time; Cancel does not; Reset (then OK) brings back the
# defaults. Pictured (shots) as it opens again: after OK, not as at
# first; after Cancel or Reset, as at first. Ray Trace > Run CPK is
# gone (31.12.26)
mkdir -p rt0 rt1 rt2 rt3
rtrun() {
   { printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
        'entry 0 55' 'choice 0 1' 'toggle 0 1' 'entry 6 #FF0000' \
        'entry 8 L1-L10' 'entry 10 3' 'choice 1 0' 'choice 2 2' "dialog $1" \
        'menu Ray Trace/QTree'
     [ "${3:-}" = reset ] && printf '%s\n' 'action Reset' 'dialog ok' \
        'menu Ray Trace/QTree'
     printf '%s\n' "shots $2" 'dialog cancel' 'menu Ray Trace/QTree' \
        'quit 0'; } > rt.txt
   prun rt.txt > rt.out || fail "Ray Trace > QTree: $1"
}
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'shots rt0' 'dialog cancel' 'menu Ray Trace/QTree' 'quit 0' > rt.txt
prun rt.txt > rt.out || fail "Ray Trace > QTree"
grep -qx 'DIALOG: QTree -> Cancel' rt.out ||
   fail "Ray Trace > QTree: $(grep '^DIALOG' rt.out)"
rtrun ok rt1
grep -qx 'DIALOG: QTree -> OK' rt.out ||
   fail "Ray Trace > QTree: OK $(grep '^DIALOG' rt.out)"
rtrun cancel rt2
rtrun ok rt3 reset
[ "$(diff 'rt0/QTree.png' 'rt1/QTree.png')" != 0 ] ||
   fail "Ray Trace > QTree: OK did not keep the settings"
[ "$(diff 'rt0/QTree.png' 'rt2/QTree.png')" = 0 ] ||
   fail "Ray Trace > QTree: Cancel kept the settings"
[ "$(diff 'rt0/QTree.png' 'rt3/QTree.png')" = 0 ] ||
   fail "Ray Trace > QTree: Reset did not bring back the defaults"
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'menu Ray Trace/Run CPK' 'quit 0' > rt.txt
prun rt.txt | grep -qx 'MoGLi script: no menu item Ray Trace/Run CPK' ||
   fail "Ray Trace > Run CPK still there"
rm -rf rt0 rt1 rt2 rt3
rm -f rt.txt rt.out
# Ray Trace > QTree's Run (31.12.26): the picture made by qtree, here a
# stand-in in the PATH that keeps what it is given and writes a PNG.
# qtree -c ctrlfile -r resol -s width resol -f png in.pdb out.png (width
# resol times Aspect Ratio's, rounded: 16:9 of 256, 455; Save's 1:1): the
# control file CPK (ATOM), the view's matrix as Calculate > View
# gives it (XMATRIX), the display's background (BACKGROUND), then the
# requester's: the Top and Bottom background, AMBIENT (/100),
# SPECULAR, PHONG (shine /100, metallic), LIGHT; a ZONE for each residue (L1; 1.26 in the
# numeric chain 1), but those left CPK; a HIGHLIGHT for each of
# Highlight's comma-separated ranges (a residue alone, res res), and
# BORDERWIDTH; resol Resolution's; in.pdb the atoms shown. The PNG is
# shown in the picture window; qtree's own files are gone. A Highlight
# that is not residues: a message, and qtree not run. Save: the
# picture saved to a file. A qtree that fails: a message
mkdir -p qt/bin
cat > qt/bin/qtree <<EOS
#!/bin/sh
echo "\$@" > $PWD/qt/args
cp "\$2" $PWD/qt/ctrl && cp "\${10}" $PWD/qt/in.pdb
[ -e $PWD/qt/fail ] && { echo "qtree: no" >&2; exit 1; }
cp $PWD/qt/pic.png "\${11}"
EOS
chmod +x qt/bin/qtree
printf 'png qt/pic.png\nquit 0\n' > qt.txt
prun qt.txt > /dev/null || fail "Ray Trace: the stand-in's picture"
# crambin, residues 1-20 chain L, 21-46 chain 1
awk '/^ATOM/ { c = substr($0, 23, 4) + 0 <= 20 ? "L" : "1";
               $0 = substr($0, 1, 21) c substr($0, 23) } { print }' \
   "$(dirname "$SAMPLE")/../Examples/crambin.pdb" > qt.pdb
printf 'ROTATE Y 40\nZONE L1 L10 #FF00FF\nZONE 1.21 1.25 CPK\n' > qt.mogli
qtrun() {
   printf '%s\n' 'file qt.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
      'file qt.mogli' 'menu Macros/Run' 'entry 0 55' 'choice 0 1' \
      'entry 1 40' 'entry 2 12' 'entry 3 3' 'entry 4 4' 'entry 5 6' \
      'toggle 0 1' 'entry 6 #FF0000' 'entry 7 #0000FF' "entry 8 $1" \
      'entry 9 #FFFF00' 'entry 10 3' 'choice 1 2' 'choice 2 3' \
      'dialog 11' \
      'menu Ray Trace/QTree' 'image qt/shown.png' 'menu Calculate/View' \
      'quit 0' > qt.txt
   PATH=$PWD/qt/bin:$PATH prun qt.txt > qt.out || fail "Ray Trace: Run"
}
qtrun 'L2-L5, 1.30'
grep -qx 'DIALOG: QTree -> Run' qt.out &&
   grep -q '^-c /[^ ]*/ctrlfile -r 256 -s 455 256 -f png /[^ ]*/in.pdb /[^ ]*/out.png$' \
      qt/args ||
   fail "Ray Trace: qtree's arguments $(cat qt/args)"
[ "$(head -4 qt/ctrl | tr '\n' '|')" = \
  "ATOM C* 1.0 1.0 1.0|ATOM N* 0.0 0.0 1.0|ATOM O* 1.0 0.0 0.0|ATOM H* 0.7 0.7 0.7|" ] &&
   grep -qx 'XMATRIX 0.766044 -*0.000000 -0.642788 0.000000 1.000000 0.000000 0.642788 -*0.000000 0.766044' \
      qt/ctrl ||
   fail "Ray Trace: the control file's start $(tr '\n' '|' < qt/ctrl)"
[ "$(grep -v '^ATOM\|^XMATRIX\|^ZONE' qt/ctrl | tr '\n' '|')" = \
  "BACKGROUND 0.000 0.000 0.000 0.000 0.000 0.000|BACKGROUND 1.000 0.000 0.000 0.000 0.000 1.000|AMBIENT 0.55|SPECULAR ON|PHONG 0.40 12|LIGHT 3 4 6|HIGHLIGHT L2 L5 1.000 1.000 0.000|HIGHLIGHT 1.30 1.30 1.000 1.000 0.000|BORDERWIDTH 3|" ] ||
   fail "Ray Trace: the settings $(grep -v '^ATOM\|^ZONE' qt/ctrl | tr '\n' '|')"
grep -qx 'ZONE L1 L1 1.000 0.000 1.000' qt/ctrl &&
   grep -qx 'ZONE L11 L11 0.000 1.000 0.000' qt/ctrl &&
   grep -qx 'ZONE 1.26 1.26 0.000 1.000 0.000' qt/ctrl &&
   [ "$(grep -c '^ZONE' qt/ctrl)" = 41 ] &&
   ! grep -q '^ZONE 1\.2[1-5] ' qt/ctrl ||
   fail "Ray Trace: the zones $(grep '^ZONE' qt/ctrl | tr '\n' '|')"
[ "$(grep -c '^ATOM  ' qt/in.pdb)" = 327 ] &&
   grep -q '^ATOM      2  CA  THR L   1      16.967  12.784   4.338' qt/in.pdb &&
   grep -q '^ATOM  .\{15\}1  21  ' qt/in.pdb ||
   fail "Ray Trace: in.pdb $(head -3 qt/in.pdb)"
[ "$(diff qt/pic.png qt/shown.png)" = 0 ] ||
   fail "Ray Trace: the picture not shown"
grep -q "^MESSAGE: Rotation matrix" qt.out && ! ls -d /tmp/mogli-qtree-* \
   2>/dev/null | grep -q "$(sed 's|^-c \(/[^ ]*\)/ctrlfile.*|\1|' qt/args)" ||
   fail "Ray Trace: qtree's files not removed"
rm qt/args
qtrun 'L2-L5, L7-'
[ ! -e qt/args ] &&
   grep -A1 '^MESSAGE: Highlight: not a residue or residues res1-res2:$' \
      qt.out | grep -qx 'L7- -> OK' ||
   fail "Ray Trace: a bad Highlight $(grep -A1 '^MESSAGE' qt.out)"
# Save (dialog 12): a file asked for (.png added), then qtree's picture
# saved to it, as Run makes it; not shown
printf '%s\n' 'file qt.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'choice 1 2' 'file qt/saved' 'dialog 12' 'menu Ray Trace/QTree' \
   'quit 0' > qt.txt
rm -f qt/args
PATH=$PWD/qt/bin:$PATH prun qt.txt > qt.out || fail "Ray Trace: Save"
grep -qx 'DIALOG: QTree -> Save' qt.out &&
   grep -q '^-c /[^ ]*/ctrlfile -r 256 -s 256 256 -f png ' qt/args &&
   cmp -s qt/pic.png qt/saved.png && ! grep -q '^MESSAGE' qt.out &&
   ! ls -d /tmp/mogli-qtree-* 2>/dev/null |
      grep -q "$(sed 's|^-c \(/[^ ]*\)/ctrlfile.*|\1|' qt/args)" ||
   fail "Ray Trace: Save $(grep '^DIALOG\|^MESSAGE' qt.out | tr '\n' '|')"
touch qt/fail
qtrun L2
grep -A1 '^MESSAGE: qtree did not make the picture$' qt.out | grep -qx 'qtree: no -> OK' ||
   fail "Ray Trace: a qtree that fails $(grep '^MESSAGE' qt.out)"
rm -rf qt qt.txt qt.out qt.pdb qt.mogli

# Insertion codes and chains: version 2's columns 81 and 83, read in
# fixed columns, each optional; kept in each atom's ENTRY and written
# by Export As (PDB File). (A line may stop before a blank one.)
cat > ins.mog <<'EOS'
VERSION 2.0
    4
   0.000   3.600   0.000   0.000   0.000   0.000
   0.000   0.000   0.000    1    0    0    0    0    0    0    0 CA   GLY   215   L
   1.200   0.000   0.000    1    0    0    0    0    0    0    0 CA   HIS   215 A L
   2.400   0.000   0.000    1    0    0    0    0    0    0    0 CA   SER   216 B
   3.600   0.000   0.000    0    0    0    0    0    0    0    0 CA   THR   217
EOS
printf 'command OPENMOG ins.mog\nwait\nfile ins2.pdb\nmenu File/Export Coordinates/Save As/PDB File\nquit 0\n' > ins.txt
prun ins.txt > /dev/null
[ "$(grep '^ATOM' ins2.pdb | cut -c13-27 | tr '\n' '|')" = \
  " CA  GLY L 215 | CA  HIS L 215A| CA  SER   216B| CA  THR   217 |" ] ||
   fail "insertion codes and chains not kept: $(grep '^ATOM' ins2.pdb | tr '\n' '/')"
rm -f ins.mog ins2.pdb ins.txt

# A clicked atom's label (and Calculate > Coordinates' message) has its chain
# and insertion code, if it has either: "HIS L215A-CA", a numeric chain
# with a '.' ("ALA 1.214A-CA"); with neither, as before. The plots'
# labels are the same
cat > lab.mog <<'EOS'
VERSION 2.0
    4
  -1.200   1.200   0.000   0.000   0.000   0.000
  -1.200   0.000   0.000    1    0    0    0    0    0    0    0 CA   GLY   215   L
   0.000   0.000   0.000    1    0    0    0    0    0    0    0 CA   HIS   215 A L
   1.200   0.000   0.000    0    0    0    0    0    0    0    0 CA   SER   216
   0.000   0.000   9.000    0    0    0    0    0    0    0    0 CA   ALA   214 A 1
EOS
printf 'command OPENMOG lab.mog\nwait\nmenu Calculate/Coordinates\nclick 135 79\nclick 247 79\nmenu Display/Labels/All Atoms\nfile lab.ps\nchoice 0 3\ndialog ok\nmenu File/Plot\nquit 0\n' > lab.txt
prun lab.txt > lab.out
grep -qx 'RESULT: status: HIS L215A-CA Coordinates: 0.000, 0.000, 0.000' lab.out ||
   fail "clicked atom: no chain and insertion code: $(grep RESULT lab.out)"
grep -qx 'RESULT: status: SER 216-CA Coordinates: 1.200, 0.000, 0.000' lab.out ||
   fail "clicked atom with neither: not as before"
[ "$(grep ') show$' lab.ps | tr '\n' '|')" = \
  "(GLY L215-CA) show|(HIS L215A-CA) show|(SER  216-CA) show|(ALA 1.214A-CA) show|" ] ||
   fail "plot labels: $(grep ') show$' lab.ps | tr '\n' ' ')"
rm -f lab.mog lab.txt lab.out lab.ps

# Render > Style and Colours' Zone: residue specifications (bioplib's
# blParseResSpec()), with chains and insertion codes: 24, L24, 1.24,
# L24B, 1.24A. Each atom is coloured red if in the zone; the session
# saved (colours) gives each atom's colour, its x (1.5 apart, from 0)
# telling which
{  echo 'VERSION 2.0'; echo '   11'
   echo '   0.000  15.000   0.000   0.000   0.000   0.000'
   at=0
   for r in 'L 23 ' 'L 24 ' 'L 24 A' 'L 25 ' 'L 30 ' 'L 30 A' 'H 24 ' \
            'H 25 ' '  24 ' '1 24 A' '1 25 '; do
      set -- $r
      if [ "${r:0:1}" = ' ' ]; then c=' ' num=$1 ins=${2:- }
      else c=$1 num=$2 ins=${3:- }; fi
      awk -v x="$at" -v c="$c" -v r="$num" -v i="$ins" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", x * 1.5, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", "CA", "ALA", r, i, c }'
      at=$((at + 1))
   done; } > zone.mog
# zone RES1 RES2 [ANSWER]: the x of each atom coloured red (Zone,
# entry 4, Res1-Res2, Set, toggle 2, its colour entry 7; ANSWER after
# Apply: cancel, for a zone that is refused, keeping it open)
zone() {
   rm -f cols.mogli
   printf 'command OPENMOG %s\nwait\nentry 4 %s-%s\ntoggle 2 1\nentry 7 #FF0000\ndialog apply\n%bmenu Render/Style and Colours\n%bquit 0\n' "${ZMOG:-zone.mog}" "$1" "$2" "${3:+dialog $3\n}" "$SAVECOLS" > zone.txt
   prun zone.txt > zone.out
   colours | tr ' ' '\n' |
      awk '$1 == "FF0000" { printf "%g ", (NR - 1) * 1.5 }'
}
[ "$(zone L24 L30)"   = "1.5 3 4.5 6 " ]       || fail "zone L24-L30: $(zone L24 L30)"
# (BUGFIX: the rest are the drawing colour, green; Run CPK gave every
# atom black until the palette had been used)
[ "$(ncolour 00FF00)" = 7 ] ||
   fail "the other atoms not the drawing colour: $(colours)"
# A residue with no chain is one with no chain, not one in every chain
# (31.12.26: was 1.5 3 9 12 13.5)
[ "$(zone 24 24A)"    = "12 " ]                || fail "zone 24-24A: $(zone 24 24A)"
[ "$(zone 1.24A 1.25)" = "13.5 15 " ]          || fail "zone 1.24A-1.25: $(zone 1.24A 1.25)"
[ "$(zone L24B L25)"  = "4.5 " ]               || fail "zone L24B-L25: $(zone L24B L25)"
[ "$(zone L24 H25 cancel)" = "" ] && grep -q '^MESSAGE: Zone L24-H25 has Res1 and Res2 in different chains' zone.out ||
   fail "zone L24-H25: not refused"
# ... nor a chain in one, none in the other (31.12.26: was chain L's)
[ "$(zone L24 25 cancel)" = "" ] && grep -q '^MESSAGE: Zone L24-25 has Res1 and Res2 in different chains' zone.out ||
   fail "zone L24-25: not refused"
# A chain's case kept (31.12.26): chains L, l, 1 and none, residue 24
# each (x 0, 1.5, 3, 4.5): L24, l24, 1.24 and 24 each only its own;
# a colour file's ZONE l24 l24, and CHAIN l, only chain l's
{  echo 'VERSION 2.0'; echo '    4'
   echo '   0.000  15.000   0.000   0.000   0.000   0.000'
   at=0
   for c in L l 1 ' '; do
      awk -v x="$at" -v c="$c" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", x * 1.5, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", "CA", "ALA", 24, " ", c }'
      at=$((at + 1))
   done; } > zonec.mog
for z in 'L24 0' 'l24 1.5' '1.24 3' '24 4.5'; do
   set -- $z
   r=$(ZMOG=zonec.mog zone "$1" "$1")
   [ "$r" = "$2 " ] || fail "zone $1 (chains L, l, 1, none): $r"
done
printf 'ZONE l24 l24 #FF0000\n' > c.col
printf 'CHAIN l #FF0000\n' > d.col
for col in c.col d.col; do
   rm -f cols.mogli
   printf 'command OPENMOG zonec.mog\nwait\nfile %s\nmenu Macros/Run\n%bquit 0\n' "$col" "$SAVECOLS" > zone.txt
   prun zone.txt > zone.out
   r=$(colours | tr ' ' '\n' |
          awk '$1 == "FF0000" { printf "%g ", (NR - 1) * 1.5 }')
   [ "$r" = "1.5 " ] || fail "colour file $(cat $col): $r, not chain l's"
done
rm -f zonec.mog c.col d.col
# CPK for a colour (31.12.26): ZONE, ATOM, TYPE, STYLE and CHAIN colour
# atoms by element, as Colour By > Atom Type does: N, CA, O and SG
# (ALA L24, GLY L25, SER L26, CYS L27) made magenta, then each CPK by
# another command, or all by CHAIN
{  echo 'VERSION 2.0'; echo '    4'
   echo '   0.000  15.000   0.000   0.000   0.000   0.000'
   at=0
   for r in 'N ALA 24' 'CA GLY 25' 'O SER 26' 'SG CYS 27'; do
      set -- $r
      awk -v x="$at" -v a="$1" -v n="$2" -v r="$3" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", x * 1.5, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", a, n, r, " ", "L" }'
      at=$((at + 1))
   done; } > cpkc.mog
printf 'CHAIN L #FF00FF\nZONE L24 L24 CPK\nATOM CA CPK\nTYPE SER CPK\nSTYLE - L27 - - UNCHANGED UNCHANGED CPK\n' > e.mogli
printf 'CHAIN L #FF00FF\nCHAIN L CPK\n' > f.mogli
cpkcols() {
   rm -f cols.mogli
   printf 'command OPENMOG cpkc.mog\nwait\n%b%bquit 0\n' "$1" "$SAVECOLS" > zone.txt
   prun zone.txt > zone.out
   colours
}
want=$(cpkcols 'menu Render/Colour By/Atom Type\n')
[ "$want" = "CPK CPK CPK CPK " ] ||
   fail "Atom Type colours: $want"
for m in e.mogli f.mogli; do
   r=$(cpkcols "file $m\nmenu Macros/Run\n")
   [ "$r" = "$want" ] && ! grep -q '^MESSAGE: Error' zone.out ||
      fail "CPK colours by $m: $r, not $want"
done
rm -f cpkc.mog e.mogli f.mogli
# Style and Colours' buttons: Reset (dialog 10), Apply (was Do It!),
# Cancel, OK (Apply, then close). Reset makes every atom green (the
# drawing colour), after a zone made red
printf 'command OPENMOG zone.mog\nwait\nentry 4 L24-L30\ntoggle 2 1\nentry 7 #FF0000\ndialog apply\ndialog 10\nmenu Render/Style and Colours\n%bquit 0\n' "$SAVECOLS" > zone.txt
rm -f cols.mogli
prun zone.txt > zone.out
[ "$(grep '^DIALOG: Style and Colours' zone.out | tr '\n' '|')" = \
  "DIALOG: Style and Colours -> Apply|DIALOG: Style and Colours -> Reset|DIALOG: Style and Colours -> OK|" ] ||
   fail "Style and Colours: $(grep '^DIALOG' zone.out | tr '\n' ' ')"
[ "$(ncolour 00FF00)" = 11 ] ||
   fail "Style and Colours Reset: not every atom green: $(colours)"
# OK applies, then closes; Cancel does not apply
printf 'command OPENMOG zone.mog
wait
entry 4 L24-L30
toggle 2 1
entry 7 #FF0000
dialog ok
menu Render/Style and Colours
entry 4 L24-L30
entry 7 #00FF00
dialog cancel
menu Render/Style and Colours
file cols.mogli
menu File/View/Save As
quit 0
' > zone.txt
rm -f cols.mogli
prun zone.txt > zone.out
[ "$(grep -c '^DIALOG: Style and Colours' zone.out)" = 2 ] &&
[ "$(ncolour FF0000)" = 4 ] ||
   fail "Style and Colours OK, then cancelled: $(grep '^DIALOG' zone.out | tr '\n' ' ')"
# Set not ticked: the row's colour is not used (its style alone)
printf 'command OPENMOG zone.mog\nwait\nentry 4 L24-L30\nentry 7 #FF0000\ndialog ok\nmenu Render/Style and Colours\n%bquit 0\n' "$SAVECOLS" > zone.txt
rm -f cols.mogli
prun zone.txt > zone.out
[ -s cols.mogli ] && [ "$(ncolour FF0000)" = 0 ] ||
   fail "Style and Colours: a colour used without Set"
# No pens: colours are any of 16.7M (#RRGGBB; numbers 0-15 are the 16
# standard colours). count FILE RRGGBB: pixels of that colour in a png
count() {
   python3 -I - "$1" "$(dirname "$0")/pngdiff.py" "$2" <<'EOS'
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
c = bytes.fromhex(sys.argv[3])
print(sum(p == c for r in rows for p in r))
EOS
}
# Style and Colours' colour buttons: a zone in #123456, as the atoms'
# colours and the screen show it
printf 'command OPENMOG zone.mog\nwait\nentry 4 L24-L30\ntoggle 2 1\nentry 7 #123456\ndialog apply\nmenu Render/Style and Colours\npng any.png\n%bquit 0\n' "$SAVECOLS" > zone.txt
rm -f cols.mogli
prun zone.txt > zone.out
[ "$(ncolour 123456)" = 4 ] ||
   fail "Style and Colours #123456: $(colours)"
[ "$(count any.png 123456)" -gt 0 ] || fail "Style and Colours #123456: not on the screen"
# Style and Colours' Chain (entries 0 and 3, Set toggle 0) colours a
# whole chain, before
# the other rows, so a zone in the same Apply colours part of it.
# chain RUN...: the atoms' colours, in atom order, as RRGGBB
chain() {
   rm -f cols.mogli
   { printf 'command OPENMOG %s\nwait\n' "${CMOG:-zone.mog}"
     printf '%s\n' "$@"
     printf '%bquit 0\n' "$SAVECOLS"; } > zone.txt
   prun zone.txt > zone.out
   colours
}
o=00FF00                                      # green, as loaded
[ "$(chain 'entry 0 L' 'toggle 0 1' 'entry 3 #AA0000' 'dialog apply' 'menu Render/Style and Colours')" = \
  "AA0000 AA0000 AA0000 AA0000 AA0000 AA0000 $o $o $o $o $o " ] ||
   fail "chain L: $(chain 'entry 0 L' 'toggle 0 1' 'entry 3 #AA0000' 'dialog apply' 'menu Render/Style and Colours')"
[ "$(chain 'entry 0 H' 'toggle 0 1' 'entry 3 #00AA00' 'entry 4 H25' 'toggle 2 1' 'entry 7 #0000AA' 'dialog apply' 'menu Render/Style and Colours')" = \
  "$o $o $o $o $o $o 00AA00 0000AA $o $o $o " ] ||
   fail "chain H with zone H25: $(chain 'entry 0 H' 'toggle 0 1' 'entry 3 #00AA00' 'entry 4 H25' 'toggle 2 1' 'entry 7 #0000AA' 'dialog apply' 'menu Render/Style and Colours')"
[ "$(chain 'entry 0 1' 'toggle 0 1' 'entry 3 #ABCDEF' 'dialog apply' 'menu Render/Style and Colours')" = \
  "$o $o $o $o $o $o $o $o $o ABCDEF ABCDEF " ] || fail "chain 1"
[ "$(chain 'entry 0 X' 'toggle 0 1' 'entry 3 #ABCDEF' 'dialog apply' 'menu Render/Style and Colours')" = \
  "$o $o $o $o $o $o $o $o $o $o $o " ] &&
   grep -q '^MESSAGE: Chain: no atoms in chain X' zone.out || fail "chain X: not refused"
# Chain's CPK colours (toggle 1): chain L by element (CA: carbon,
# white on black)
[ "$(chain 'entry 0 L' 'toggle 0 1' 'toggle 1 1' 'dialog apply' 'menu Render/Style and Colours')" = \
  "FFFFFF FFFFFF FFFFFF FFFFFF FFFFFF FFFFFF $o $o $o $o $o " ] ||
   fail "chain L in CPK colours"
# And (choice 0 1): chain L and atom CA, in the top row's (Chain's)
# colour; the Atom row's own (Set too) not used
[ "$(chain 'choice 0 1' 'entry 0 L' 'toggle 0 1' 'entry 3 #AA0000' 'entry 12 CA' 'toggle 5 1' 'entry 14 #0000AA' 'dialog apply' 'menu Render/Style and Colours')" = \
  "AA0000 AA0000 AA0000 AA0000 AA0000 AA0000 $o $o $o $o $o " ] ||
   fail "And: $(chain 'choice 0 1' 'entry 0 L' 'toggle 0 1' 'entry 3 #AA0000' 'entry 12 CA' 'toggle 5 1' 'entry 14 #0000AA' 'dialog apply' 'menu Render/Style and Colours')"
# Colour files' CHAIN chain colour (#RRGGBB or 0-15): a
# whole chain, then each line in order (here a zone in it: L24, not
# L24A); a chain with
# no atoms colours nothing, as an ATOM with none; a bad colour is an
# error
printf 'CHAIN L #AA0000\nZONE L24 L24 #0000AA\nCHAIN 1 #0000FF\nCHAIN X #FFFFFF\n' > c.col
want="AA0000 0000AA AA0000 AA0000 AA0000 AA0000 $o $o $o 0000FF 0000FF "
[ "$(chain 'file c.col' 'menu Macros/Run')" = "$want" ] ||
   fail "colour file CHAIN: $(chain 'file c.col' 'menu Macros/Run')"
grep -q '^MESSAGE' zone.out && fail "colour file CHAIN: $(grep '^MESSAGE' zone.out)"
printf 'CHAIN H red\n' > c.col
[ "$(chain 'file c.col' 'menu Macros/Run')" = \
  "$o $o $o $o $o $o $o $o $o $o $o " ] &&
   grep -q '^MESSAGE: Error in command file parameter' zone.out ||
   fail "colour file CHAIN H red: not an error"
# No pens: a colour is #RRGGBB, never a pen's number (ATOM CA 3 is an
# error in a parameter, colouring nothing), and PEN is no command
printf 'ATOM CA 3\n' > c.col
[ "$(chain 'file c.col' 'menu Macros/Run')" = \
  "$o $o $o $o $o $o $o $o $o $o $o " ] &&
   grep -q '^MESSAGE: Error in command file parameter' zone.out ||
   fail "colour file ATOM CA 3: a pen's number not an error"
printf 'PEN 1 15 0 0\n' > c.col
[ "$(chain 'file c.col' 'menu Macros/Run')" = \
  "$o $o $o $o $o $o $o $o $o $o $o " ] &&
   grep -q '^MESSAGE: Error in command file -> ' zone.out ||
   fail "colour file PEN: not an error"
rm -f c.col
# Render > Colour By > Chain: each chain, as they come (L, H, the blank
# chain, 1), the next of the colour chooser's middle row (less its two
# greys): blue, green, yellow, orange, red, purple, brown, then round
# again (9 chains, A-I)
b=3584E4 g=33D17A y=F6D32D r=FF7800
[ "$(chain 'menu Render/Colour By/Chain')" = "$b $b $b $b $b $b $g $g $y $r $r " ] ||
   fail "Colour By Chain: $(chain 'menu Render/Colour By/Chain')"
cp zone.mog zone0.mog
{  echo 'VERSION 2.0'; echo '    9'
   echo '   0.000   0.000   0.000   0.000   0.000   0.000'
   at=0
   for c in A B C D E F G H I; do
      awk -v x="$at" -v c="$c" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", x * 1.5, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", "CA", "ALA", 1, " ", c }'
      at=$((at + 1))
   done; } > zone.mog
[ "$(chain 'menu Render/Colour By/Chain')" =   "$b $g $y $r E01B24 9141AC 986A44 $b $g " ] ||
   fail "Colour By Chain, 9 chains: $(chain 'menu Render/Colour By/Chain')"
mv zone0.mog zone.mog
# Render > Colour By > Residue: each amino acid by its type (Ala green,
# Cys yellow, ...); others (a water) as they were (green, as loaded)
cp zone.mog zone0.mog
res='ALA CYS ASP GLU PHE GLY HIS ILE LYS LEU MET ASN PRO GLN ARG SER THR VAL TRP TYR HOH'
{  echo 'VERSION 2.0'; echo '   21'
   echo '   0.000   0.000   0.000   0.000   0.000   0.000'
   at=0
   for rn in $res; do
      awk -v x="$at" -v rn="$rn" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", x * 1.5, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", "CA", rn, x + 1, " ", "A" }'
      at=$((at + 1))
   done; } > zone.mog
want='33D17A F6D32D E01B24 E01B24 FF00FF 00FF00 99C1F1 986A44 3584E4 986A44 F6D32D FF7800 8FF0A4 FF7800 3584E4 9141AC 9141AC 986A44 FF00FF FF99FF 00FF00 '
[ "$(chain 'menu Render/Colour By/Residue')" = "$want" ] ||
   fail "Colour By Residue: $(chain 'menu Render/Colour By/Residue')"
mv zone0.mog zone.mog
# Render > Colour By > Atom Type: by the name's first letter (after
# digits): C white on a dark background, black on a light one (as it is
# when chosen: a later change leaves them), N blue, O red, S yellow, P
# magenta, others (Fe, H) green
cp zone.mog zone0.mog
{  echo 'VERSION 2.0'; echo '   10'
   echo '   0.000   0.000   0.000   0.000   0.000   0.000'
   at=0
   for an in N CA C O SG P FE 1HB OXT CB; do
      awk -v x="$at" -v an="$an" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", x * 1.5, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", an, "CYS", 1, " ", "A" }'
      at=$((at + 1))
   done; } > zone.mog
# (31.12.26: the session saved gives a run of atoms each in its
# element's colour as CPK; an atom alone, lone NAME SCRIPT-LINE..., in
# the colour itself)
at_want() { echo "3584E4 $1 $1 E01B24 F6D32D FF00FF 33D17A 33D17A E01B24 $1 "; }
cpk10=$(printf 'CPK %.0s' 1 2 3 4 5 6 7 8 9 10)
lone() {
   an=$1; shift
   {  echo 'VERSION 2.0'; echo '    1'
      echo '   0.000   0.000   0.000   0.000   0.000   0.000'
      awk -v an="$an" 'BEGIN {
         printf "%8.3f%8.3f%8.3f", 0, 0, 0
         for(k = 0; k < 8; k++) printf "%5d", 0
         printf " %-4s %-4s%5d %s %s\n", an, "CYS", 1, " ", "A" }'
   } > lone.mog
   CMOG=lone.mog chain "$@"
}
[ "$(chain 'menu Render/Colour By/Atom Type')" = "$cpk10" ] ||
   fail "Colour By Atom Type: $(chain 'menu Render/Colour By/Atom Type')"
atw=($(at_want FFFFFF)) k=0
for an in N CA C O SG P FE 1HB OXT CB; do
   r=$(lone "$an" 'menu Render/Colour By/Atom Type')
   [ "$r" = "${atw[$k]} " ] ||
      fail "Colour By Atom Type, black background: $an $r, not ${atw[$k]}"
   k=$((k + 1))
done
for an in CA C CB; do
   r=$(lone "$an" 'entry 0 #FFFFFF' 'menu Display/Background Colour' \
          'menu Render/Colour By/Atom Type')
   [ "$r" = "000000 " ] ||
      fail "Colour By Atom Type, white background: $an $r"
done
[ "$(lone CA 'entry 0 #FFFFFF' 'menu Display/Background Colour' 'menu Render/Colour By/Atom Type' 'entry 0 #000000' 'menu Display/Background Colour')" = "000000 " ] ||
   fail "Colour By Atom Type: carbons changed with the background"
# Style and Colours' Zone with CPK colours ticked (toggle 3): the zone
# by element as Colour By > Atom Type, Zone's colour (entry 7) not
# used; unticked, Zone's colour
z=('entry 4 A1' 'toggle 2 1' 'entry 7 #0000AA')
[ "$(chain "${z[@]}" 'toggle 3 1' 'dialog apply' 'menu Render/Style and Colours')" = "$cpk10" ] &&
   [ "$(lone CA "${z[@]}" 'toggle 3 1' 'dialog apply' 'menu Render/Style and Colours')" = "FFFFFF " ] ||
   fail "Zone in CPK colours: $(chain "${z[@]}" 'toggle 3 1' 'dialog apply' 'menu Render/Style and Colours')"
[ "$(chain "${z[@]}" 'toggle 3 0' 'dialog apply' 'menu Render/Style and Colours')" = "$(printf '0000AA %.0s' 1 2 3 4 5 6 7 8 9 10)" ] ||
   fail "Zone unticked: $(chain "${z[@]}" 'toggle 3 0' 'dialog apply' 'menu Render/Style and Colours')"
# Kept ticked from one Style and Colours to the next, as the colours
# are
[ "$(lone CA "${z[@]}" 'toggle 3 1' 'dialog ok' 'menu Render/Style and Colours' 'entry 0 #FFFFFF' 'menu Display/Background Colour' "${z[@]}" 'dialog ok' 'menu Render/Style and Colours')" = "000000 " ] ||
   fail "Zone's CPK colours not kept ticked"
mv zone0.mog zone.mog
rm -f lone.mog
# Only the zone: L24-L30's CA atoms white (carbon, on black), the rest
# green, as loaded
[ "$(chain 'entry 4 L24-L30' 'toggle 2 1' 'toggle 3 1' 'dialog apply' 'menu Render/Style and Colours')" = \
  "$o FFFFFF FFFFFF FFFFFF FFFFFF $o $o $o $o $o $o " ] ||
   fail "Zone L24-L30 in CPK colours: $(chain 'entry 4 L24-L30' 'toggle 2 1' 'toggle 3 1' 'dialog apply' 'menu Render/Style and Colours')"
# The Render menu: no palette (Set, Save, Load Palette) and no Read
# Colour File (Macros > Run; 31.12.26); 01.01.27: Style and Colours
# (Set Colours' place too), Colour By, Display As, Surface, Atom
# Selection, Waters and Settings (Label Colour is Display > Labels >
# Style; Background Colour is Display)
printf 'menus\nquit 0\n' > cm.txt
prun cm.txt | grep '^MENU: Render/' | sed 's/^MENU: //' > colmenu.txt
rmenu=$(printf 'Render/%s\n' 'Style and Colours' 'Colour By/Chain' \
   'Colour By/Residue' 'Colour By/Atom Type' 'Colour By/Sequence' \
   'Display As/Ball and Stick' \
   'Display As/Spacefill' 'Display As/Wireframe' 'Display As/Cartoon' \
   'Display As/Worms' 'Surface' \
   'Atom Selection/All atoms [x]' 'Atom Selection/CA atoms [ ]' \
   'Atom Selection/N, CA, C atoms [ ]' \
   'Atom Selection/N, CA, C, O atoms [ ]' 'Atom Selection/Hydrogens [x]' \
   'Waters [x]' 'Settings')
echo "$rmenu" |
   cmp -s - colmenu.txt || fail "Render menu: $(tr '\n' ' ' < colmenu.txt)"
# Background Colour and Label Style's colour (entry 0)
printf 'command OPENMOG mol.mog\nwait\nentry 0 #203040\nmenu Display/Background Colour\nentry 0 #C08040\nmenu Display/Labels/Style\nmenu Display/Labels/All Atoms\npng bl.png\nquit 0\n' > bl.txt
prun bl.txt > bl.out
grep -q '^DIALOG: Background Colour -> OK' bl.out &&
grep -q '^DIALOG: Label Style -> OK' bl.out || fail "Background, Label Style: $(grep '^DIALOG' bl.out | tr '\n' ' ')"
[ "$(count bl.png 203040)" -gt 20000 ] || fail "Background Colour: not the background"
[ "$(count bl.png 000000)" = 0 ] || fail "Background Colour: black left"
[ "$(count bl.png C08040)" -gt 50 ] || fail "Label Style: no labels in it"
# Display > Background Colour (Render's before). Style and Colours
# has no Background: (its Dimming is entry 15, below)
printf 'menus\nquit 0\n' > sb.txt
prun sb.txt > sb.out
grep -q '^MENU: Display/Background Colour$' sb.out &&
   ! grep -q '^MENU: Render/Background Colour' sb.out ||
   fail "Background Colour: not in Display"
rm -f sb.txt sb.out
# Display > Labels > All residues: each amino acid's CA labelled with
# its residue alone (not a calcium, an atom CA in a residue CA), in the
# plots too; All Atoms after it labels every atom with its own
cat > res.mog <<'EOS'
VERSION 2.0
    5
   0.000   0.000   0.000   0.000   0.000   0.000
   0.000   0.000   0.000    2    0    0    0    0    0    0    0 N    ALA     1   L
   1.400   0.000   0.000    1    3    0    0    0    0    0    0 CA   ALA     1   L
   2.400   1.000   0.000    2    4    0    0    0    0    0    0 C    ALA     1   L
   3.600   1.000   0.000    3    0    0    0    0    0    0    0 CA   GLY     2
   6.000   0.000   0.000    0    0    0    0    0    0    0    0 CA   CA    101   L
EOS
printf '%s\n' 'command OPENMOG res.mog' 'wait' \
   'menu Display/Labels/All residues' 'png res0.png' 'file res0.ps' \
   'choice 0 2' 'dialog ok' 'menu File/Plot' 'menu Display/Labels/Off' \
   'png res1.png' 'menu Display/Labels/All Atoms' 'file res2.ps' \
   'choice 0 2' 'dialog ok' 'menu File/Plot' 'quit 0' > res.txt
prun res.txt > res.out || fail "All residues: run"
[ "$(grep -o '^(.*) show' res0.ps | tr '\n' '/')" = "(ALA L1) show/(GLY    2) show/" ] ||
   fail "All residues: $(grep -o '^(.*) show' res0.ps | tr '\n' '/')"
cmp -s res0.png res1.png && fail "All residues: no labels on the screen"
[ "$(grep -c '^(.*-.*) show' res2.ps)" = 5 ] ||
   fail "All residues, All Atoms: $(grep -o '^(.*) show' res2.ps | tr '\n' '/')"
rm -f res.mog res.txt res.out res0.png res1.png res0.ps res2.ps
# ... and the same from mog.def's BACKCOLOUR and LABELPEN, at the start
mkdir -p bldef && cp mol.mog bldef/ &&
   printf 'LABELPEN #C08040\nBACKCOLOUR #203040\n' > bldef/mog.def
printf 'command OPENMOG mol.mog\nwait\nmenu Display/Labels/All Atoms\npng bl2.png\nquit 0\n' > bldef/bl.txt
( cd bldef && prun bl.txt > bl.out )
[ "$(count bldef/bl2.png 203040)" -gt 20000 ] &&
   [ "$(count bldef/bl2.png C08040)" -gt 50 ] ||
   fail "mog.def: BACKCOLOUR and LABELPEN not read"
rm -rf bldef
# Display > Labels > Style's font (entry 1: Sans, Serif, Monospace),
# style (entry 2: Regular, Bold, Italic, Bold Italic) and size (entry
# 3, points): the PostScript plot's font (Courier 8 at first) and the
# screen's labels; mog.def's LABELFONT and LABELSIZE at the start, the
# screen's as the requester's
lsrun() {
   printf 'command OPENMOG mol.mog\nwait\n%bmenu Display/Labels/All Atoms\npng ls.png\nfile ls.ps\nchoice 0 2\ndialog ok\nmenu File/Plot\nquit 0\n' "$1" > ls.txt
   prun ls.txt > ls.out
   grep -m1 findfont ls.ps
}
[ "$(lsrun '')" = '/Courier findfont 8 scalefont setfont' ] ||
   fail "Label Style: not Courier 8 at first: $(lsrun '')"
mv ls.png ls0.png
[ "$(lsrun 'entry 1 0\nentry 2 3\nentry 3 14\ndialog ok\nmenu Display/Labels/Style\n')" = \
  '/Helvetica-BoldOblique findfont 14 scalefont setfont' ] ||
   fail "Label Style: Sans Bold Italic 14: $(grep -m1 findfont ls.ps)"
! cmp -s ls0.png ls.png || fail "Label Style: the screen's labels unchanged"
lsrun 'entry 1 1\nentry 2 2\nentry 3 12\ndialog ok\nmenu Display/Labels/Style\n' > /dev/null
mv ls.png ls1.png
mkdir -p lsdef && cp mol.mog lsdef/ &&
   printf 'LABELFONT Times-Italic\nLABELSIZE 12\n' > lsdef/mog.def
[ "$(cd lsdef && lsrun '')" = '/Times-Italic findfont 12 scalefont setfont' ] ||
   fail "mog.def LABELFONT, LABELSIZE: $(grep -m1 findfont lsdef/ls.ps)"
cmp -s ls1.png lsdef/ls.png || fail "mog.def LABELFONT: not the screen's font"
rm -rf lsdef ls.txt ls.out ls.ps ls.png ls0.png ls1.png
# No label cut off at the right (lx_text() measuring it narrower than
# it draws it: TYR H59-CD lost its D at 8 points): each family and
# style, at sizes of a whole and not a whole number of pixels
{ printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
     'menu Display/Labels/All Atoms'
  for f in 0 1 2; do
     for t in 0 1 2 3; do
        for z in 7 8 9 13; do
           printf '%s\n' "entry 1 $f" "entry 2 $t" "entry 3 $z" \
              'dialog ok' 'menu Display/Labels/Style'
        done
     done
  done
  echo 'quit 0'; } > cut.txt
MOG_GTK_DEBUG=1 prun cut.txt > cut.out || fail "labels cut off: run"
[ "$(grep -c '^DIALOG: Label Style -> OK' cut.out)" = 48 ] ||
   fail "labels cut off: not 48 styles"
grep -q 'text cut off' cut.out &&
   fail "labels cut off: $(grep -m3 'text cut off' cut.out | tr '\n' '/')"
rm -f cut.txt cut.out
# A colour file (Macros > Run; Render > Read Colour File before
# 31.12.26): #RRGGBB; a zone across
# chains is an error
printf 'ZONE L24 L30 #00FF80\nZONE 1.24A 1.25 #0000FF\nZONE L24 H25 #FFFFFF\n' > z.col
printf 'command OPENMOG zone.mog\nwait\nfile z.col\nmenu Macros/Run\n%bquit 0\n' "$SAVECOLS" > zone.txt
rm -f cols.mogli
prun zone.txt > zone.out
[ "$(ncolour 00FF80)" = 4 ] && [ "$(ncolour 0000FF)" = 2 ] &&
[ "$(ncolour FFFFFF)" = 0 ] ||
   fail "colour file: $(colours)"
grep -q '^MESSAGE: Error in command file parameter' zone.out ||
   fail "colour file: ZONE L24 H25 not an error"
# Depth cueing: a bond behind the centre in 2/3 of its colour (#C06030:
# #804020), the one in front as it is
cat > dc.mog <<'EOS'
VERSION 2.0
    4
   0.000   0.000   0.000   0.000   0.000   0.000
   0.000   0.000   5.000    1    0    0    0    0    0    0    0 CA   ALA     1    
   3.000   0.000   5.000    0    0    0    0    0    0    0    0 CA   ALA     2    
   0.000   3.000  -5.000    1    0    0    0    0    0    0    0 CA   ALA     3    
   3.000   3.000  -5.000    0    0    0    0    0    0    0    0 CA   ALA     4    
EOS
printf 'command OPENMOG dc.mog\nwait\nentry 12 CA\ntoggle 5 1\nentry 14 #C06030\ndialog apply\nmenu Render/Style and Colours\npng dc0.png\nmenu Display/Depth Cue\npng dc1.png\nquit 0\n' > dc.txt
prun dc.txt > dc.out
a0=$(count dc0.png C06030) b0=$(count dc0.png 804020)
a1=$(count dc1.png C06030) b1=$(count dc1.png 804020)
[ "$b0" = 0 ] && [ "$a1" -gt 0 ] && [ "$b1" -gt 0 ] && [ $((a1 + b1)) = "$a0" ] ||
   fail "depth cue: off $a0 + $b0, on $a1 + $b1"
# Style and Colours' Dimming (entry 15, 0-100%, 33% at first: 2/3
# above): 50%
# (#603018 behind), 0% (as no depth cueing), 100% (black); Cancel keeps
# what was set; the slider starts where it is set (an Apply with it as
# it opens keeps 50%. Not a shot: that crashed broadwayd, once used)
dim() {
   printf 'command OPENMOG dc.mog\nwait\nentry 12 CA\ntoggle 5 1\nentry 14 #C06030\ndialog apply\nmenu Render/Style and Colours\nmenu Display/Depth Cue\n%b\npng dd.png\nquit 0\n' "$1" > dc.txt
   prun dc.txt > dc.out
   echo "$(count dd.png C06030) $(count dd.png 603018) $(count dd.png 804020)"
}
[ "$(dim 'entry 15 50\ndialog apply\nmenu Render/Style and Colours')" = "$a1 $b1 0" ] ||
   fail "Dimming 50%: $(dim 'entry 15 50\ndialog apply\nmenu Render/Style and Colours')"
[ "$(dim 'entry 15 0\ndialog ok\nmenu Render/Style and Colours')" = "$a0 0 0" ] ||
   fail "Dimming 0%: $(dim 'entry 15 0\ndialog ok\nmenu Render/Style and Colours')"
[ "$(dim 'entry 15 100\ndialog ok\nmenu Render/Style and Colours')" = "$a1 0 0" ] ||
   fail "Dimming 100%: $(dim 'entry 15 100\ndialog ok\nmenu Render/Style and Colours')"
[ "$(dim 'entry 15 0\ndialog cancel\nmenu Render/Style and Colours')" = "$a1 0 $b1" ] ||
   fail "Dimming, Cancel: $(dim 'entry 15 0\ndialog cancel\nmenu Render/Style and Colours')"
[ "$(dim 'entry 15 50\ndialog ok\nmenu Render/Style and Colours\ndialog apply\nmenu Render/Style and Colours')" = "$a1 $b1 0" ] ||
   fail "Dimming: the slider did not start at 50%"
# DIMMING percent (mog.def, at the start); beyond 0-100, kept to it
mkdir -p dimdef && cp dc.mog dimdef/ && printf 'DIMMING 50\n' > dimdef/mog.def
( cd dimdef && dim '' ) > dimdef/got || true
[ "$(cat dimdef/got)" = "$a1 $b1 0" ] || fail "mog.def DIMMING 50: $(cat dimdef/got)"
printf 'DIMMING 150\n' > dimdef/mog.def
( cd dimdef && dim '' ) > dimdef/got || true
[ "$(cat dimdef/got)" = "$a1 0 0" ] || fail "mog.def DIMMING 150: $(cat dimdef/got)"
rm -rf dimdef
# Style and Colours' Gradual dimming (toggle 6): five bonds at depths
# 5, 2.5, 0, -2.5 and -5A, Dimming 50%: graded, 100%, 87.5%, 75%,
# 62.5% and
# 50% of #C06030, alike in size; as a step (unticked, at first), the
# two in front and the middle as they are, those behind 50%; Cancel
# keeps the step; DIMSTYLE GRADUAL (mog.def at the start); the PDF
# plot graded too
{ printf 'VERSION 2.0\n   10\n   0.000   0.000   0.000   0.000   0.000   0.000\n'
  n=1
  for z in 5.000 2.500 0.000 -2.500 -5.000; do
     y=$((n / 2))
     printf '   0.000   %d.000  %6s    1    0    0    0    0    0    0    0 CA   ALA %5d    \n' $y $z $n
     printf '   3.000   %d.000  %6s    0    0    0    0    0    0    0    0 CA   ALA %5d    \n' $y $z $((n + 1))
     n=$((n + 2))
  done; } > gd.mog
GD='C06030 A8542A 904824 783C1E 603018'
gd() {
   printf 'command OPENMOG gd.mog\nwait\nentry 12 CA\ntoggle 5 1\nentry 14 #C06030\nentry 15 50\ndialog ok\nmenu Render/Style and Colours\nmenu Display/Depth Cue\n%b\npng gd.png\nquit 0\n' "$1" > gd.txt
   prun gd.txt > gd.out
   for c in $GD; do printf '%s ' "$(count gd.png $c)"; done
}
g=$(gd 'toggle 6 1\ndialog ok\nmenu Render/Style and Colours\nfile gd.pdf\nchoice 0 1\ndialog ok\nmenu File/Plot')
set -- $g
[ "$1" -gt 0 ] && [ "$1" = "$2" ] && [ "$2" = "$3" ] && [ "$3" = "$4" ] &&
   [ "$4" = "$5" ] || fail "Gradual dimming: $g"
st=$(gd '')
[ "$st" = "$(( $1 * 3 )) 0 0 0 $(( $1 * 2 )) " ] || fail "step dimming: $st"
[ "$(gd 'toggle 6 1\ndialog cancel\nmenu Render/Style and Colours')" = "$st" ] ||
   fail "Gradual dimming, Cancel"
mkdir -p gddef && cp gd.mog gddef/ && printf 'DIMSTYLE GRADUAL\n' > gddef/mog.def
( cd gddef && gd '' ) > gddef/got || true
[ "$(cat gddef/got)" = "$g" ] || fail "mog.def DIMSTYLE GRADUAL: $(cat gddef/got)"
if command -v gs >/dev/null; then
   gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=png16m -r72 \
      -sOutputFile=gdp.png gd.pdf
   for c in $GD; do
      [ "$(count gdp.png $c)" -gt 0 ] || fail "PDF plot: no #$c (graded)"
   done
fi
rm -rf gd.mog gd.txt gd.out gd.png gd.pdf gdp.png gddef
# Bonds in halves: each half in its nearer atom's colour. One bond, N
# (front, z +5, where the bond is stored) to C (behind, z -5): N red
# makes half red, half green (C's, as loaded); C red, the other half;
# depth cued, only C's half darker; the PDF plot as the screen
cat > hb.mog <<'EOS'
VERSION 2.0
    2
   0.000   0.000   0.000   0.000   0.000   0.000
   0.000   0.000   5.000    1    0    0    0    0    0    0    0 N    ALA     1    
   9.000   0.000  -5.000    0    0    0    0    0    0    0    0 C    ALA     1    
EOS
half() {
   printf 'command OPENMOG hb.mog\nwait\n%b\npng hb.png\nfile hb.pdf\nchoice 0 1\ndialog ok\nmenu File/Plot\nquit 0\n' "$1" > hb.txt
   prun hb.txt > hb.out
   echo "$(count hb.png FF0000) $(count hb.png 00FF00) $(count hb.png 00AA00) $(count hb.png AA0000)"
}
read -r rd og dog drd <<< "$(half 'entry 12 N\ntoggle 5 1\nentry 14 #FF0000\ndialog ok\nmenu Render/Style and Colours')"
[ "$rd" -gt 5 ] && [ "$og" -gt 5 ] && [ $((rd - og)) -le 2 ] && [ $((og - rd)) -le 2 ] ||
   fail "bond halves, N red: red $rd, green $og"
if command -v gs >/dev/null; then
   gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=ppmraw -r72 -sOutputFile=hb.ppm hb.pdf
   python3 - hb.ppm <<'EOS' || fail "bond halves: the PDF plot not in both colours"
import sys
d = open(sys.argv[1], 'rb').read()
head, n = [], 0
while len(head) < 4:
   e = d.index(b'\n', n)
   line = d[n:e]; n = e + 1
   if not line.startswith(b'#'): head += line.split()
px = d[n:]
seen = {bytes(px[i:i + 3]) for i in range(0, len(px) - 2, 3)}
sys.exit(0 if b'\xff\x00\x00' in seen and b'\x00\xff\x00' in seen else 1)
EOS
fi
read -r rd2 og2 x x <<< "$(half 'entry 12 C\ntoggle 5 1\nentry 14 #FF0000\ndialog ok\nmenu Render/Style and Colours')"
[ "$rd2" = "$og" ] && [ "$og2" = "$rd" ] || fail "bond halves, C red: red $rd2, green $og2"
read -r rd3 og3 dog3 drd3 <<< "$(half 'entry 12 N\ntoggle 5 1\nentry 14 #FF0000\ndialog ok\nmenu Render/Style and Colours\nmenu Display/Depth Cue')"
[ "$rd3" = "$rd" ] && [ "$og3" = 0 ] && [ "$dog3" = "$og" ] && [ "$drd3" = 0 ] ||
   fail "bond halves, depth cued: red $rd3, green $og3, dark green $dog3, dark red $drd3"
rm -f hb.mog hb.txt hb.out hb.png hb.pdf hb.ppm
# No LINK: Style and Colours has no Link: row (Chain: is entries 0 and
# 3, as the chain tests above use it), and a colour file's LINK is an
# "Error
# in command file", colouring nothing
printf 'LINK C1 C2 #FF0000\n' > lk.col
printf 'command OPENMOG mol.mog\nwait\nfile lk.col\nmenu Macros/Run\npng lk.png\nquit 0\n' > lk.txt
prun lk.txt > lk.out
grep -q '^MESSAGE: Error in command file -> ' lk.out || fail "LINK: not refused: $(grep -v ^MENU lk.out)"
[ "$(count lk.png FF0000)" = 0 ] || fail "LINK: coloured $(count lk.png FF0000) pixels red"
rm -f lk.txt lk.out lk.col lk.png
rm -f any.png cm.txt colmenu.txt bl.txt bl.out bl.png z.col \
      dc.mog dc.txt dc.out dc0.png dc1.png dd.png
rm -rf zone.mog zone.txt zone.out cols.mogli

# File > Quit and Ctrl-Q quit at once; only the window's close
# button asks "Quit-Are you sure?" (above). (quit 3: not quit)
for how in 'menu File/Quit' 'key <Control>q'; do
   printf '%s\nquit 3\n' "$how" > q.txt
   prun q.txt > q.out; rc=$?
   [ $rc -eq 0 ] || fail "$how: did not quit ($rc)"
   grep -q 'Are you sure' q.out && fail "$how: asked"
done
rm -f q.txt q.out

# File > Plot's PDF: the PostScript plot in the screen's colours,
# made a PDF by Ghostscript. With EPSF set (File > Plot's toggle 1, or
# here mog.def), the page is cropped to the picture. File > Plot is
# one item (its requester), then Print; no Paper
printf 'menus\nquit 0\n' > pm.txt
prun pm.txt | grep -E '^MENU: File/(Plot|Print|Paper)' |
   sed 's/^MENU: //' > plotmenu.txt
printf 'File/Plot\nFile/Print\n' |
   cmp -s - plotmenu.txt || fail "File > Plot: $(tr '\n' ' ' < plotmenu.txt)"
# File > Plot's requester (src/mogli/plot.c): the PostScript's page
# (setpagedevice) and picture (xpicsize ...: inches) as it gives them.
# Entries: Paper 0 (A3 A4 A5 B4 B5 Letter Legal Tabloid Custom),
# Orientation 1, Units 2 (mm, inches), Page 3-4, Margin 5, Picture
# 6-7, Offset 8-9, Pixels 10, Size 11-12; toggles: Fit 0, EPSF 1,
# Outline 2, Black outlines round the atoms 3, Background colour 4
# Each run: the page, and the picture (width height x y, points)
pagerun() {
   printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
      'file pg.ps' "$@" 'choice 0 2' 'dialog ok' 'menu File/Plot' \
      'quit 0' > pg.txt
   prun pg.txt > pg.out
   python3 -I - pg.ps <<'EOS'
import re, sys
t = open(sys.argv[1]).read()
v = lambda n: float(re.search('/' + n + r' +([-0-9.]+) def', t).group(1))
m = re.search(r'/PageSize \[([0-9.]+) ([0-9.]+)\]', t)
page = '%s x %s' % m.groups() if m else 'none'
print(page, ' '.join('%.1f' % (v(n) * 72) for n in
                     ('xpicsize', 'ypicsize', 'xoffset', 'yoffset')))
EOS
}
# A4 portrait at first, the picture fitted inside 15 mm, the window's
# shape (270 x 158), centred
[ "$(pagerun)" = "595.28 x 841.89 510.2 298.6 42.5 271.6" ] ||
   fail "Plot, A4: $(pagerun)"
# Letter, landscape: inside the margin, touching it one way, the
# window's shape, centred
r=$(pagerun 'entry 0 5' 'entry 1 1')
python3 -I - "$r" <<'EOS' || fail "Plot, Letter landscape: $r"
import sys
p = sys.argv[1].replace(' x ', ' ').split()
w, h, pw, ph, x, y = map(float, p)
m = 15 * 72 / 25.4
assert (w, h) == (792.0, 612.0)
assert pw <= w - 2 * m + 0.2 and ph <= h - 2 * m + 0.2
assert min(w - 2 * m - pw, h - 2 * m - ph) < 0.2
assert abs(x - (w - pw) / 2) < 0.2 and abs(y - (h - ph) / 2) < 0.2
assert abs(pw / ph - 270 / 158) < 0.01
EOS
# Custom, in mm, then in inches (the units first: the page's fields
# shown in them)
[ "$(pagerun 'entry 0 8' 'entry 3 100' 'entry 4 150' | cut -d' ' -f1-3)" = \
   "283.46 x 425.20" ] || fail "Plot, Custom 100 x 150 mm"
[ "$(pagerun 'entry 2 1' 'entry 0 8' 'entry 3 5' 'entry 4 7' |
     cut -d' ' -f1-3)" = "360.00 x 504.00" ] ||
   fail "Plot, Custom 5 x 7 inches"
# Fit unticked: the picture's size and offset as typed in (inches)
[ "$(pagerun 'entry 2 1' 'entry 6 2' 'entry 7 1' 'entry 8 0.5' \
     'entry 9 0.25' 'toggle 0 0')" = \
   "595.28 x 841.89 144.0 72.0 36.0 18.0" ] ||
   fail "Plot, not fitted: $(pagerun 'entry 2 1' 'entry 6 2' \
      'entry 7 1' 'entry 8 0.5' 'entry 9 0.25' 'toggle 0 0')"
# ... and mog.def's SIZE (inches) unticks it
mkdir -p pgdef && cp mol.mog pgdef/ && echo 'SIZE 3 2' > pgdef/mog.def
( cd pgdef && pagerun > ../pg.res ) && cp pgdef/pg.ps .
[ "$(cut -d' ' -f4-5 pg.res)" = "216.0 144.0" ] ||
   fail "Plot, mog.def SIZE: $(cat pg.res)"
rm -rf pgdef pg.res
# EPSF: no page, a bounding box
pagerun 'toggle 1 1' > /dev/null
grep -q '^%!PS-Adobe-3.0 EPSF-3.0' pg.ps && grep -q '^%%BoundingBox' pg.ps &&
   ! grep -q setpagedevice pg.ps || fail "Plot, EPSF: a page"
# Cancel: no file
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'file cn.ps' 'dialog cancel' 'menu File/Plot' 'quit 0' > pg.txt
prun pg.txt > pg.out
grep -qx 'DIALOG: Plot -> Cancel' pg.out && [ ! -e cn.ps ] ||
   fail "Plot, Cancel: wrote cn.ps"
rm -f pg.txt pg.out pg.ps cn.ps
# PNG: as the window (its picture, as the script's png), twice it, or
# Custom (300 x 100: the view 100/158 as big, centred); the window as
# it was after
pngsize() { python3 -I -c "import struct, sys
d = open(sys.argv[1], 'rb').read(24)
print('%d x %d' % struct.unpack('>II', d[16:24]))" "$1"; }
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'menu Display/Labels/All Atoms' 'png pw0.png' \
   'file pw1.png' 'choice 0 0' 'dialog ok' 'menu File/Plot' \
   'file pw2.png' 'choice 0 0' 'entry 10 1' 'dialog ok' 'menu File/Plot' \
   'file pw3.png' 'choice 0 0' 'entry 10 5' 'entry 11 300' \
   'entry 12 100' 'dialog ok' 'menu File/Plot' 'png pw4.png' \
   'quit 0' > pw.txt
prun pw.txt > pw.out || fail "Plot, PNG: run"
cmp -s pw0.png pw1.png || fail "Plot, PNG as the window: not its picture"
[ "$(pngsize pw2.png)" = "540 x 316" ] ||
   fail "Plot, PNG twice the window: $(pngsize pw2.png)"
[ "$(pngsize pw3.png)" = "300 x 100" ] ||
   fail "Plot, PNG 300 x 100: $(pngsize pw3.png)"
cmp -s pw0.png pw4.png || fail "Plot, PNG: the window changed"
# Twice the window: the molecule and labels drawn twice as big (3 to
# 6 times the pixels not the background: lines twice as wide too)
python3 -I - pw0.png pw2.png "$(dirname "$0")/pngdiff.py" <<'EOS' ||
import sys
exec(open(sys.argv[3]).read().split('\n(w1, h1, a)')[0])
w0, h0, a = pixels(sys.argv[1])
w2, h2, b = pixels(sys.argv[2])
ink = lambda rows: sum(1 for r in rows for p in r if p != (0, 0, 0))
assert 3 * ink(a) < ink(b) < 6 * ink(a), (ink(a), ink(b))
EOS
   fail "Plot, PNG twice: not drawn twice as big"
rm -f pw.txt pw.out pw0.png pw1.png pw2.png pw3.png pw4.png
# File > Print (and Ctrl+P): under a script, to Print to File, A4,
# on white paper (the corner white), fitted
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'file pr1.pdf' 'menu File/Print' 'file pr2.pdf' 'key <Control>p' \
   'wait' 'quit 0' > pr.txt
prun pr.txt > pr.out || fail "Print: run"
[ "$(grep -c '^PRINT: Print to File -> pr[12].pdf$' pr.out)" = 2 ] ||
   fail "Print: $(grep PRINT pr.out | tr '\n' ' ')"
for f in pr1.pdf pr2.pdf; do
   head -c 5 $f | grep -q '^%PDF-' || fail "Print: $f is no PDF"
done
if command -v gs >/dev/null; then
   [ "$(gs -q -dNODISPLAY -dNOSAFER -c "(pr1.pdf) (r) file runpdfbegin 1 pdfgetpage /MediaBox pget pop == quit" 2>/dev/null)" = \
     "[0 0 595.28 841.89]" ] || fail "Print: not A4"
   gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=ppmraw -r10 \
      -sOutputFile=pr.ppm pr1.pdf
   python3 -I - pr.ppm <<'EOS' || fail "Print: not on white paper"
import sys
d = open(sys.argv[1], 'rb').read()
head, n = [], 0                       # P6 width height maxval, # lines
while len(head) < 4:
   e = d.index(b'\n', n)
   if not d[n:e].startswith(b'#'):
      head += d[n:e].split()
   n = e + 1
w, h = int(head[1]), int(head[2])
px = d[n:n + w * h * 3]
assert px[:3] == b'\xff\xff\xff'                      # the corner
assert any(px[i:i + 3] != b'\xff\xff\xff' for i in range(0, len(px), 3))
EOS
   rm -f pr.ppm
fi
rm -f pr.txt pr.out pr1.pdf pr2.pdf
if command -v gs >/dev/null; then
   pdfrun() {
      printf 'command OPENMOG mol.mog\nwait\nentry 12 C1\ntoggle 5 1\nentry 14 #FF0000\ndialog apply\nmenu Render/Style and Colours\nfile %s\nchoice 0 1\ndialog ok\nmenu File/Plot\nquit 0\n' "$1" > pdf.txt
      prun pdf.txt > /dev/null
   }
   pdfrun pl.pdf
   # (EPSF in mog.def, read at the start)
   mkdir -p epdef && cp mol.mog epdef/ && echo EPSF > epdef/mog.def
   ( cd epdef && pdfrun ../ep.pdf )
   rm -rf epdef
   for f in pl ep; do
      head -c 5 $f.pdf | grep -q '^%PDF-' || fail "Plot > PDF: $f.pdf is no PDF"
      [ "$(gs -q -dNODISPLAY -dNOSAFER -c "($f.pdf) (r) file runpdfbegin pdfpagecount = quit" 2>/dev/null)" = 1 ] ||
         fail "Plot > PDF: $f.pdf is not one page"
   done
   box() { gs -q -dNODISPLAY -dNOSAFER -c "($1) (r) file runpdfbegin 1 pdfgetpage /MediaBox pget pop == quit" 2>/dev/null; }
   [ "$(box pl.pdf)" != "$(box ep.pdf)" ] || fail "Plot > PDF: EPSF did not crop ($(box ep.pdf))"
   ls "${TMPDIR:-/tmp}"/mog-*.ps 2>/dev/null | grep -q . && fail "Plot > PDF left its .ps"
   # The screen's colours: the background (black), the bonds (green),
   # C1's (red, by Style and Colours) and the outline (the
   # labels' colour, white)
   gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=ppmraw -r72 -sOutputFile=pl.ppm pl.pdf
   python3 - pl.ppm <<'EOS' || fail "Plot > PDF: not the screen's colours"
import sys
d = open(sys.argv[1], 'rb').read()
head, n = [], 0                       # P6 width height maxval, # comments
while len(head) < 4:
   e = d.index(b'\n', n)
   line = d[n:e]; n = e + 1
   if not line.startswith(b'#'): head += line.split()
w, h = int(head[1]), int(head[2])
px = d[n:n + w * h * 3]
seen = {bytes(px[i:i + 3]) for i in range(0, len(px), 3)}
want = [b'\x00\x00\x00', b'\x00\xff\x00', b'\xff\x00\x00', b'\xff\xff\xff']
missing = [c.hex() for c in want if c not in seen]
print('missing colours:', missing) if missing else None
sys.exit(1 if missing else 0)
EOS
   rm -f pl.pdf pl.ppm ep.pdf
fi
# File > Plot's Black outlines round the atoms (toggle 3; 31.12.26):
# with Ball and Stick, on at first, each of PostScript > Colour's and
# Black & White's spheres outlined (a shfill and a 0 360 arc each);
# off, none, and still off for the next plot
printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
   'menu Render/Display As/Ball and Stick' \
   'file ao.ps' 'choice 0 2' 'dialog ok' 'menu File/Plot' \
   'file aom.ps' 'choice 0 3' 'dialog ok' 'menu File/Plot' \
   'file an.ps' 'choice 0 2' 'toggle 3 0' 'dialog ok' 'menu File/Plot' \
   'file anm.ps' 'choice 0 3' 'dialog ok' 'menu File/Plot' \
   'quit 0' > ao.txt
prun ao.txt > ao.out || fail "atom outlines run"
for f in ao.ps aom.ps an.ps anm.ps; do
   s=$(grep -c shfill $f) a=$(grep -c ' 0 360 arc ' $f)
   case $f in
      ao*) [ "$s" -gt 0 ] && [ "$a" = "$s" ] ;;
      *)   [ "$s" -gt 0 ] && [ "$a" = 0 ] ;;
   esac || fail "Black outlines round the atoms, $f: $s spheres, $a outlines"
done
# File > Plot's Background colour (toggle 4; 31.12.26): on at first,
# PostScript > Colour on the black background, as the PDF is; off, the
# PDF on white paper, and PostScript > Colour too (still off)
if command -v gs >/dev/null; then
   printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
      'file bgon.ps' 'choice 0 2' 'dialog ok' 'menu File/Plot' \
      'file bgoff.pdf' 'choice 0 1' 'toggle 4 0' 'dialog ok' \
      'menu File/Plot' \
      'file bgoff.ps' 'choice 0 2' 'dialog ok' 'menu File/Plot' \
      'quit 0' > bg.txt
   prun bg.txt > bg.out || fail "Background colour run"
   for f in bgon.ps bgoff.pdf bgoff.ps; do
      gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=ppmraw -r36 \
         -sOutputFile="$f.ppm" "$f" > /dev/null 2>&1 ||
         fail "Background colour, $f: Ghostscript"
   done
   python3 -I - <<'EOS' || fail "Plot: Background colour not as set"
import sys
def counts(f):
    d = open(f, 'rb').read()
    head, n = [], 0
    while len(head) < 4:
        e = d.index(b'\n', n)
        line = d[n:e]; n = e + 1
        if not line.startswith(b'#'): head += line.split()
    w, h = int(head[1]), int(head[2])
    px = d[n:n + w * h * 3]
    c = {}
    for i in range(0, len(px), 3):
        c[px[i:i + 3]] = c.get(px[i:i + 3], 0) + 1
    return c
on, off, off2 = (counts(f + '.ppm') for f in
                 ('bgon.ps', 'bgoff.pdf', 'bgoff.ps'))
black, white = b'\0\0\0', b'\xff\xff\xff'
bad = []
if on.get(black, 0) < 5000: bad.append('bgon.ps: no black background')
for f, c in (('bgoff.pdf', off), ('bgoff.ps', off2)):
    if c.get(black, 0) > 2000: bad.append(f + ': a black background')
print('\n'.join(bad)) if bad else None
sys.exit(1 if bad else 0)
EOS
   rm -f bg.txt bg.out bgon.ps bgoff.pdf bgoff.ps ./*.ppm
fi
# The PDF and PostScript of what only OpenGL draws (31.12.26): with
# crambin as a Cartoon, each plot a picture of the display (an image,
# no spheres drawn): Colour PostScript in colour on the background
# (black), Black & White in greys on white, the PDF on the background,
# File > Print's on white paper; the cartoon (green) in each
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" crp.pdb
printf '%s\n' 'file crp.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Cartoon' \
   'file cpc.ps' 'choice 0 2' 'dialog ok' 'menu File/Plot' \
   'file cpm.ps' 'choice 0 3' 'dialog ok' 'menu File/Plot' \
   'file cpp.pdf' 'choice 0 1' 'dialog ok' 'menu File/Plot' \
   'file cpr.pdf' 'menu File/Print' 'wait' 'quit 0' > cpl.txt
prun cpl.txt > cpl.out || fail "Cartoon plots run"
grep -q '/DeviceRGB setcolorspace' cpc.ps && grep -qx '>> image' cpc.ps &&
   ! grep -q shfill cpc.ps ||
   fail "Cartoon, Colour PostScript: not a picture of the display"
grep -q '/DeviceGray setcolorspace' cpm.ps && grep -qx '>> image' cpm.ps ||
   fail "Cartoon, Black & White PostScript: not a grey picture"
grep -qx 'PRINT: Print to File -> cpr.pdf' cpl.out ||
   fail "Cartoon, Print: $(grep PRINT cpl.out)"
if command -v gs >/dev/null; then
   for f in cpc.ps cpm.ps cpp.pdf cpr.pdf; do
      gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=ppmraw -r36 \
         -sOutputFile="$f.ppm" "$f" > /dev/null 2>&1 ||
         fail "Cartoon plot, $f: Ghostscript"
   done
   python3 -I - <<'EOS' || fail "Cartoon plots: pictures"
import sys
def pixels(f):
    d = open(f, 'rb').read()
    head, n = [], 0
    while len(head) < 4:
        e = d.index(b'\n', n)
        line = d[n:e]; n = e + 1
        if not line.startswith(b'#'): head += line.split()
    px = d[n:]
    return [tuple(px[i:i + 3]) for i in range(0, len(px) - 2, 3)]
bad = []
for f, bg, grey in (('cpc.ps', 'black', False), ('cpm.ps', 'white', True),
                    ('cpp.pdf', 'black', False),
                    ('cpr.pdf', 'white', False)):
    p = pixels(f + '.ppm')
    green = sum(1 for r, g, b in p if g > r + 60 and g > b + 60)
    black = sum(1 for q in p if q == (0, 0, 0))
    if grey:
        if any(r != g or g != b for r, g, b in p):
            bad.append(f + ': not in greys')
        if sum(1 for q in p if q[0] < 200) < 200:
            bad.append(f + ': no cartoon')
    elif green < 200:
        bad.append('%s: no cartoon (%d green)' % (f, green))
    if bg == 'black' and black < 5000:
        bad.append(f + ': not on the black background')
    if bg == 'white' and (p[0] != (255, 255, 255) or black > 2000):
        bad.append(f + ': not on white paper')
print('\n'.join(bad)) if bad else None
sys.exit(1 if bad else 0)
EOS
fi
rm -f crp.pdb cpl.txt cpl.out cpc.ps cpm.ps cpp.pdf cpr.pdf ./*.ppm
# The slab (SLAB 3, from a macro) in the plots (31.12.26): crambin in
# Wireframe, its HPGL plot fewer lines than with none (the bonds cut
# by the slab, as the display cuts them; none left out wholly, so some
# still drawn); the Colour PostScript and the PDF pictures of the
# display (the slab as OpenGL draws it)
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" slp.pdb
printf 'SLAB 3\n' > slp.def
printf '%s\n' 'file slp.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Wireframe' \
   'file sla.hpgl' 'choice 0 4' 'dialog ok' 'menu File/Plot' \
   'file slp.def' 'menu Macros/Run' \
   'file slb.hpgl' 'choice 0 4' 'dialog ok' 'menu File/Plot' \
   'file slc.ps' 'choice 0 2' 'dialog ok' 'menu File/Plot' \
   'file sld.pdf' 'choice 0 1' 'dialog ok' 'menu File/Plot' \
   'quit 0' > slp.txt
prun slp.txt > slp.out || fail "Slab plots run"
whole=$(grep -o PD sla.hpgl | wc -l)
cut=$(grep -o PD slb.hpgl | wc -l)
[ "$cut" -gt 4 ] && [ "$cut" -lt $((whole / 2)) ] ||
   fail "Slab, HPGL: $cut lines with SLAB 3, $whole with none"
grep -qx '>> image' slc.ps ||
   fail "Slab, Colour PostScript: not a picture of the display"
if command -v gs >/dev/null; then
   gs -q -dSAFER -dNODISPLAY -dNOPAUSE -dBATCH sld.pdf > /dev/null 2>&1 ||
      fail "Slab, PDF: Ghostscript"
fi
rm -f slp.pdb slp.def slp.txt slp.out sla.hpgl slb.hpgl slc.ps sld.pdf
# File > Plot > PostScript > Colour and > Black & White, and PDF, in
# each of Display As's modes. Ball and Stick and CPK: shaded spheres
# (psballs.c), which Ghostscript renders without error; Colour and PDF
# in the screen's colours (many: shaded), Colour on white paper
# (Background colour, toggle 4, off), PDF on the black background (on); Black & White in greys only (as before);
# CPK's spheres cover more than Ball and Stick's. Wireframe: no
# spheres, as before, Colour's bonds in colour, Black & White's black.
# Every PostScript plot: PostScript 3.0, LanguageLevel 3
if command -v gs >/dev/null; then
   C=('choice 0 2' 'toggle 4 0' 'dialog ok' 'menu File/Plot')
   M=('choice 0 3' 'dialog ok' 'menu File/Plot')
   printf '%s\n' 'command OPENMOG mol.mog' 'wait' \
      'file sw.ps' "${C[@]}" 'file swm.ps' "${M[@]}" \
      'menu Render/Display As/Ball and Stick' \
      'file sb.ps' "${C[@]}" 'file sbm.ps' "${M[@]}" \
      'file sb.pdf' 'choice 0 1' 'toggle 4 1' 'dialog ok' \
      'menu File/Plot' \
      'menu Render/Display As/Spacefill' \
      'file sc.ps' "${C[@]}" 'file scm.ps' "${M[@]}" \
      'file sc.pdf' 'choice 0 1' 'toggle 4 1' 'dialog ok' \
      'menu File/Plot' 'quit 0' > sp.txt
   prun sp.txt > sp.out || fail "spheres plot run"
   grep -q 'no menu item' sp.out &&
      fail "Plot: $(grep 'no menu' sp.out)"
   for f in sw.ps swm.ps; do
      grep -q shfill $f && fail "Plot, Wireframe: spheres in $f"
   done
   for f in sw.ps swm.ps sb.ps sbm.ps sc.ps scm.ps; do
      [ "$(head -1 $f)" = '%!PS-Adobe-3.0' ] &&
      grep -qx '%%LanguageLevel: 3' $f ||
         fail "Plot, $f: header $(head -1 $f)"
   done
   for f in sw.ps swm.ps sb.ps sbm.ps sb.pdf sc.ps scm.ps sc.pdf; do
      case $f in
         sw*) ;;
         *.ps) grep -q shfill $f || fail "Plot, $f: no spheres" ;;
      esac
      gs -q -dSAFER -dBATCH -dNOPAUSE -sDEVICE=ppmraw -r72 \
         -sOutputFile="$f.ppm" "$f" > "$f.gs" 2>&1 ||
         fail "Plot, $f: Ghostscript: $(head -3 "$f.gs" | tr '\n' '/')"
   done
   python3 -I - <<'EOS' ||
import sys
def ppm(f):
    d = open(f, 'rb').read()
    head, n = [], 0
    while len(head) < 4:
        e = d.index(b'\n', n)
        line = d[n:e]; n = e + 1
        if not line.startswith(b'#'): head += line.split()
    w, h = int(head[1]), int(head[2])
    px = d[n:n + w * h * 3]
    return [bytes(px[i:i + 3]) for i in range(0, len(px), 3)]
WHITE, BLACK = b'\xff\xff\xff', b'\0\0\0'
bad, counts = [], {}
for f in ['sw.ps', 'swm.ps', 'sb.ps', 'sbm.ps', 'sb.pdf', 'sc.ps',
          'scm.ps', 'sc.pdf']:
    c = {}
    for q in ppm(f + '.ppm'):
        c[q] = c.get(q, 0) + 1
    counts[f] = c
    many = [q for q, n in c.items() if n > 3]
    colour = any(q[0] != q[1] or q[1] != q[2] for q in many)
    if not f.startswith('sw') and len(many) < 20:
        bad.append('%s: %d colours, not shaded' % (f, len(many)))
    if 'm.' in f and colour:
        bad.append('%s: Black & White, but in colour' % f)
    if 'm.' not in f and not colour:
        bad.append('%s: no colour, only greys' % f)
    if f.endswith('.pdf') and BLACK not in c:
        bad.append('%s: no black background' % f)
    if f.endswith('.ps') and max(c, key=c.get) != WHITE:
        bad.append('%s: not on white paper' % f)
# drawn: not the paper's white (PostScript) or the background (PDF)
def drawn(f, bg):
    return sum(n for q, n in counts[f].items() if q != bg)
for b, s, bg in [('sb.ps', 'sc.ps', WHITE), ('sbm.ps', 'scm.ps', WHITE),
                 ('sb.pdf', 'sc.pdf', BLACK)]:
    if drawn(s, bg) <= drawn(b, bg):
        bad.append('%s: CPK no bigger than Ball and Stick' % s)
print('\n'.join(bad)) if bad else None
sys.exit(1 if bad else 0)
EOS
      fail "Plot with spheres: pictures"
   rm -f sp.txt sp.out sw.ps swm.ps sb.ps sbm.ps sb.pdf sc.ps scm.ps \
         sc.pdf ./*.ppm ./*.gs
fi
# No Ghostscript: a message, no PDF and no .ps left
printf 'command OPENMOG mol.mog\nwait\nfile ng.pdf\nchoice 0 1\ndialog ok\nmenu File/Plot\nquit 0\n' > pdf.txt
AMIGA_ROOT=$PWD/amiga \
   MOG_GTK_SCRIPT=pdf.txt timeout 60 env PATH=/nonexistent "$PROG" 2>&1 |
   grep -qx 'MESSAGE: PDF needs Ghostscript (gs), which is not installed -> OK' ||
   fail "Plot > PDF with no gs: no message"
[ ! -e ng.pdf ] || fail "Plot > PDF with no gs made ng.pdf"
rm -f pm.txt plotmenu.txt pdf.txt

# Calculate > Distance, Angle and Torsion: ticks, one at a time, that
# stay on (a measurement after every 2, 3 or 4 atoms) until chosen again.
# Butane's C1-C4 as first drawn (as above); the values from its file
cat > measure.txt <<'EOF'
command OPENMOG butane.mog
menu Calculate/Distance
click 114 31
click 113 63
click 113 63
click 156 94
click 114 31
click 114 31
click 156 94
menu Calculate/Angle
click 114 31
click 113 63
click 156 94
menu Calculate/Torsion
click 114 31
click 113 63
click 156 94
click 151 128
menus
menu Calculate/Torsion
click 114 31
click 113 63
click 156 94
click 151 128
menus
quit 0
EOF
prun measure.txt > measure.out || fail "measure run"
python3 -I - butane.mog > measure.want <<'EOF'
import math, sys
l = open(sys.argv[1]).read().splitlines()[2:]
c = [tuple(float(x[k:k+8]) for k in (0, 8, 16)) for x in l[:4]]
def sub(a, b): return [a[i] - b[i] for i in range(3)]
def dot(a, b): return sum(a[i] * b[i] for i in range(3))
def cross(a, b): return [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]
def dist(i, j): return math.sqrt(dot(sub(c[i], c[j]), sub(c[i], c[j])))
def ang(i, j, k):
    u, v = sub(c[i], c[j]), sub(c[k], c[j])
    return math.degrees(math.acos(dot(u, v) / math.sqrt(dot(u, u) * dot(v, v))))
def tor(i, j, k, m):
    b1, b2, b3 = sub(c[j], c[i]), sub(c[k], c[j]), sub(c[m], c[k])
    n1, n2 = cross(b1, b2), cross(b2, b3)
    x = dot(n1, n2)
    y = dot(cross(n1, n2), b2) / math.sqrt(dot(b2, b2))
    return math.degrees(math.atan2(y, x))
for d in (dist(0, 1), dist(1, 2), dist(0, 2)):
    print('Distance %.3f' % d)
print('Angle %.3f' % ang(0, 1, 2))
print('Torsion %.3f' % tor(0, 1, 2, 3))
EOF
sed -n 's/^RESULT: status: .* \(Distance\|Angle\|Torsion\): \([-0-9.]*\).*/\1 \2/p' \
   measure.out > measure.got
command diff measure.want measure.got || fail "Calculate values"
grep '^MENU: Calculate/\(Distance\|Angle\|Torsion\)' measure.out |
   tr '\n' ' ' > measure.ticks
[ "$(cat measure.ticks)" = "MENU: Calculate/Distance [ ] MENU: Calculate/Angle [ ] MENU: Calculate/Torsion [x] MENU: Calculate/Distance [ ] MENU: Calculate/Angle [ ] MENU: Calculate/Torsion [ ] " ] ||
   { cat measure.ticks; fail "Calculate ticks"; }

# Display > Window > Results (Popout Results before 30.12.26): a
# window as wide as MoGLi's, 100 high, in which Calculate's results are
# listed (Distance, Calculate > View's matrix too) while the status bar
# keeps the instructions; closed, the results go to the status bar
# again; at most 1000 lines kept (1003 Coordinates clicks: the first 3
# gone). Ticked while it is open
{
   printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
      'results' 'menu Display/Window/Results' 'results' 'menus' \
      'menu Calculate/Distance' 'click 114 31' 'click 113 63' 'status' \
      'menu Calculate/Distance' 'menu Calculate/View' 'results' \
      'close results' 'results' 'menus' \
      'menu Calculate/Distance' 'click 114 31' 'click 113 63' 'status' \
      'menu Calculate/Distance' 'menu Display/Window/Results' \
      'menu Calculate/Coordinates'
   for k in $(seq 1003); do echo 'click 114 31'; done
   printf '%s\n' 'results' 'quit 0'
} > pop.txt
prun pop.txt > pop.out || fail "Results window run"
res() { grep '^RESULTS: \(open\|closed\)' pop.out | sed -n "${1}p"; }
[ "$(res 1)" = "RESULTS: closed" ] &&
   res 2 | grep -q '^RESULTS: open \([0-9]*\) 100 0 main \1$' &&
   res 3 | grep -q '^RESULTS: open \([0-9]*\) 100 5 main \1$' &&
   [ "$(res 4)" = "RESULTS: closed" ] &&
   res 5 | grep -q '^RESULTS: open [0-9]* [0-9]* 1000 main ' ||
   fail "Popout Results: the window: $(grep '^RESULTS: [oc]' pop.out | tr '\n' '|')"
[ "$(grep -c '^RESULT: window: [^/]* / [^/]* Distance: ' pop.out)" = 1 ] &&
   grep -q '^RESULTS: View: rotation matrix$' pop.out &&
   [ "$(grep -c '^RESULT: status: [^/]* / [^/]* Distance: ' pop.out)" = 1 ] ||
   fail "Popout Results: Distance and View not where they should be"
[ "$(grep '^STATUS:' pop.out | sed -n 1p)" = \
  "STATUS: Distance: click on 2 atoms (Escape or Calculate > Distance again to stop)" ] &&
   grep '^STATUS:' pop.out | sed -n 2p | grep -q ' Distance: [0-9.]*Å$' ||
   fail "Popout Results: the status bar: $(grep '^STATUS:' pop.out | tr '\n' '|')"
[ "$(grep -c '^RESULTS: .* Coordinates: ' pop.out)" = 1000 ] ||
   fail "Results window: not 1000 lines kept"
[ "$(grep '^MENU: Display/Window/Results' pop.out | tr '\n' '|')" = \
  "MENU: Display/Window/Results [x]|MENU: Display/Window/Results [ ]|" ] ||
   fail "Results window: not ticked while open: $(grep '^MENU: Display/Window/Results' pop.out | tr '\n' '|')"

# Display > Window > Sequence (30.12.26): each protein chain shown a
# row of 1-letter codes, named at the left, ticked over its residues
# numbered 10, 20, ... (as read: none where 110 is missing) and, with no
# number, over those with an insertion code (100A); no water. As wide
# as the results window at first, and high enough for two rows (31.12.26)
# but not three, nor chain A's length: both scroll bars. Motif Search lights each run
# matching (S, then SAS); a residue's tooltip is its label; a click on
# one, or Label (the SAS runs, 90 residues), labels them in the
# display. Ticked while open; unticked by its close button, and
# closed by choosing it again
awk 'BEGIN {
   split("SER ALA SER GLY", a, " ");
   for(i = 1; i <= 120; i++)
      printf("ATOM  %5d  CA  %s A%4d    %8.3f%8.3f%8.3f  1.00  0.00\n",
             i, a[(i - 1) % 4 + 1], i, i * 3.8, 0, 0);
   split("ALA CYS ASP GLU PHE GLY", b, " ");
   split("98 99 100 100 101 105", n, " ");
   split("  _ _ _ A _ _", c, " ");
   for(i = 1; i <= 6; i++)
      printf("ATOM  %5d  CA  %s B%4d%s   %8.3f%8.3f%8.3f  1.00  0.00\n",
             120 + i, b[i], n[i], c[i] == "_" ? " " : c[i], i * 3.8,
             10, 0);
   printf("HETATM  127  O   HOH B 201    %8.3f%8.3f%8.3f  1.00  0.00\n",
          0, 20, 0);
   for(i = 1; i <= 3; i++)
      printf("ATOM  %5d  CA  GLY C%4d    %8.3f%8.3f%8.3f  1.00  0.00\n",
             127 + i, i, i * 3.8, 30, 0);
   print "END" }' > seq.pdb
seqA=$(for k in $(seq 30); do printf SASG; done)
printf 'NOHIDELABELS\n' > seq.def
printf '%s\n' 'file seq.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file seq.def' 'menu Macros/Run' 'menu Display/Window/Sequence' \
   'menus' 'sequence' 'motif S' 'sequence' 'motif SAS' 'sequence' \
   'seqtip 1 3' 'seqtip 0 9' 'png sq0.png' 'seqclick 1 2' 'png sq1.png' \
   'seqlabel' 'png sq2.png' 'close sequence' 'menus' 'sequence' \
   'menu Display/Window/Sequence' 'sequence' \
   'menu Display/Window/Sequence' 'sequence' 'menus' 'quit 0' > seq.txt
prun seq.txt > seq.out || fail "Sequence window run"
sq() { grep "^$1" seq.out | sed -n "${2}p"; }
sq 'SEQUENCE: open' 1 | grep -q '^SEQUENCE: open [0-9]* [0-9]* hscroll 1 vscroll 1 rows 2$' &&
   [ "$(sq 'SEQUENCE: C ' 1)" = "SEQUENCE: C GGG" ] &&
   [ "$(sq 'SEQUENCE: A ' 1)" = "SEQUENCE: A $seqA" ] &&
   [ "$(sq 'SEQUENCE: B ' 1)" = "SEQUENCE: B ACDEFG" ] &&
   [ "$(sq 'SEQTICKS: A' 1)" = "SEQTICKS: A $(seq -s ' ' 10 10 120)" ] &&
   [ "$(sq 'SEQTICKS: B' 1)" = "SEQTICKS: B 100 [100A]" ] ||
   fail "Sequence window: the rows: $(grep '^SEQ[UT]' seq.out | head -4 | tr '\n' '|')"
[ "$(sq 'SEQLIT: A' 1)" = "SEQLIT: A $(printf '.%.0s' $(seq 120))" ] &&
   [ "$(sq 'SEQLIT: A' 2)" = "SEQLIT: A $(for k in $(seq 60); do printf '^.'; done)" ] &&
   [ "$(sq 'SEQLIT: A' 3)" = "SEQLIT: A $(for k in $(seq 30); do printf '^^^.'; done)" ] &&
   [ "$(sq 'SEQLIT: B' 3)" = "SEQLIT: B ......" ] ||
   fail "Sequence window: Motif Search: $(grep '^SEQLIT: A' seq.out | cut -c1-30 | tr '\n' '|')"
[ "$(grep '^SEQTIP:' seq.out | tr '\n' '|')" = \
  "SEQTIP: GLU B100A|SEQTIP: ALA A10|" ] ||
   fail "Sequence window: tooltips: $(grep '^SEQTIP:' seq.out | tr '\n' '|')"
[ "$(diff sq0.png sq1.png)" -gt 50 ] &&
   [ "$(diff sq1.png sq2.png)" -gt "$(diff sq0.png sq1.png)" ] ||
   fail "Sequence window: labels: click $(diff sq0.png sq1.png), Label $(diff sq1.png sq2.png) pixels"
[ "$(grep '^MENU: Display/Window/Sequence' seq.out | tr '\n' '|')" = \
  "MENU: Display/Window/Sequence [x]|MENU: Display/Window/Sequence [ ]|MENU: Display/Window/Sequence [ ]|" ] &&
   [ "$(grep -c '^SEQUENCE: closed' seq.out)" = 2 ] ||
   fail "Sequence window: ticks or closing: $(grep '^MENU: Display/Window/Sequence\|^SEQUENCE: [oc]' seq.out | tr '\n' '|')"
# The sequence window's Colour (31.12.26): the residues highlighted
# (CD: B99 and B100) in the colour chosen; a right click on a residue
# highlighted (SAS) offers Label and Colour for that match alone (the
# match from residue 4 coloured: residues 4-6); none on one that is not
# (residue 3, G). The session saved gives the atoms' colours
rm -f cols.mogli
printf '%s\n' 'file seq.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file seq.def' 'menu Macros/Run' 'menu Display/Window/Sequence' \
   'motif SAS' 'png sc0.png' 'seqmenu 0 1 label' 'png sc1.png' \
   'seqmenu 0 3' 'entry 0 #FF0000' 'seqmenu 0 5 colour' 'motif cd' \
   'entry 0 #0000FF' 'seqcolour' 'file cols.mogli' 'menu File/View/Save As' \
   'quit 0' > seqc.txt
prun seqc.txt > seqc.out ||
   fail "Sequence window: Colour run"
want=$(for k in $(seq 130); do
          case $k in 5|6|7) printf 'FF0000 ';; 122|123) printf '0000FF ';;
                     *) printf '00FF00 ';; esac; done)
got=$(colours)
[ "$got" = "$want" ] ||
   fail "Sequence window: Colour: $got"
[ "$(grep '^SEQMENU:' seqc.out | tr '\n' '|')" = \
  "SEQMENU: 0 0|SEQMENU: none|SEQMENU: 0 4|" ] &&
   [ "$(grep -c '^DIALOG: Motif Colour -> OK' seqc.out)" = 2 ] ||
   fail "Sequence window: a match's menu: $(grep '^SEQMENU:\|^DIALOG:' seqc.out | tr '\n' '|')"
[ "$(diff sc0.png sc1.png)" -gt 50 ] ||
   fail "Sequence window: a match's Label: $(diff sc0.png sc1.png) pixels"
rm -rf seqc.txt seqc.out sc0.png sc1.png
rm -f seq.pdb seq.def seq.txt seq.out sq0.png sq1.png sq2.png

# Render > Colour By > Sequence (31.12.26): each chain's amino acids
# blue (N-terminus), cyan, green, yellow, red (C-terminus) by their
# place in it, every atom of each (N and CA here); a water as it was
# (green, as loaded); a chain of one residue blue. The session saved
# gives the atoms' colours
awk 'BEGIN {
   n = 0;
   for(i = 1; i <= 5; i++)
      for(k = 1; k <= 2; k++)
         printf("ATOM  %5d  %-3s ALA A%4d    %8.3f%8.3f%8.3f  1.00  0.00\n",
                ++n, k == 1 ? "N" : "CA", i, i * 3.8 + k, 0, 0);
   printf("HETATM%5d  O   HOH A 101    %8.3f%8.3f%8.3f  1.00  0.00\n",
          ++n, 0, 10, 0);
   printf("ATOM  %5d  CA  GLY B   1    %8.3f%8.3f%8.3f  1.00  0.00\n",
          ++n, 0, 20, 0);
   print "END" }' > cseq.pdb
rm -f cols.mogli
printf '%s\n' 'file cseq.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Colour By/Sequence' 'file cols.mogli' \
   'menu File/View/Save As' 'quit 0' > cseq.txt
prun cseq.txt > cseq.out ||
   fail "Colour By Sequence run"
got=$(colours)
[ "$got" = "0000FF 0000FF 00FFFF 00FFFF 00FF00 00FF00 FFFF00 FFFF00 FF0000 FF0000 00FF00 0000FF " ] ||
   fail "Colour By Sequence: $got"
rm -rf cseq.pdb cseq.txt cseq.out cols.mogli
rm -f pop.txt pop.out

# Render > Display As > Cartoon (31.12.26), on crambin: the secondary
# structure as pdbsecstr gives it (BiopLib's blCalcSecStrucPDB(); H,
# h, G, g helix, E, e, B strand; but 41-45, gGGGg, 3-10 alone next to
# a bridge, B, coil), made as it is read (the sequence window's
# SEQSS); the cartoon in place of the atoms, the same for Set
# Style's Zone (all 46 residues) set to Cartoon (Style 4); a helix
# radius from Render > Settings (entry 8, hundredths of an A) changes
# it; the whole Modify menu greyed out with a cartoon (and CPK), not
# with Ball and Stick
cp "$(dirname "$SAMPLE")/../Examples/crambin.pdb" crn.pdb
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Display/Window/Sequence' 'sequence' 'png ctw.png' \
   'menu Render/Display As/Cartoon' 'png ctc.png' 'menus' \
   'entry 8 300' 'dialog ok' 'menu Render/Settings' 'png cth.png' \
   'menu Render/Display As/Spacefill' 'menus' \
   'menu Render/Display As/Ball and Stick' 'menus' 'quit 0' > ct.txt
prun ct.txt > ct.out || fail "Cartoon run"
grep -qx 'SEQSS: - EEEE-HHHHHHHHHHHHH---HHHHHHHHHH-EEE----------E' \
   ct.out || fail "Cartoon: secondary structure: $(grep SEQSS ct.out)"
[ "$(diff ctw.png ctc.png)" -gt 100 ] || fail "Cartoon: not drawn"
[ "$(diff ctc.png cth.png)" -gt 20 ] ||
   fail "Cartoon: the helix radius did nothing"
modify=$(grep -c '^MENU: Modify/' ct.out)
[ "$modify" -gt 15 ] &&
   [ "$(grep -c '^MENU: Modify/.* (off)$' ct.out)" = $((modify / 3 * 2)) ] &&
   [ "$(grep -c '^MENU: Modify/\(Torsion\|Move Group\) \[ \]$' \
      ct.out)" = 2 ] ||
   fail "Cartoon: the Modify menu greyed out wrongly"
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'entry 4 1-46' 'entry 5 4' 'dialog ok' \
   'menu Render/Style and Colours' 'png cts.png' 'quit 0' > cts.txt
prun cts.txt > cts.out || fail "Style and Colours Cartoon run"
[ "$(diff ctc.png cts.png)" -le 20 ] ||
   fail "Style and Colours Cartoon differs from Display As Cartoon"
# Render > Settings' Lower case e, h, g and b as coil (toggle 0;
# 31.12.26): those residues coil (the Sequence window's line), the
# cartoon drawn again; with CA atoms alone shown too; off as before;
# mog.lowercoil(false) and LOWERCOIL the same
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Display/Window/Sequence' 'menu Render/Display As/Cartoon' \
   'toggle 0 1' 'dialog ok' 'menu Render/Settings' 'sequence' \
   'png ctl.png' 'toggle 0 0' 'dialog ok' 'menu Render/Settings' \
   'sequence' 'png ctk.png' 'menu Render/Atom Selection/CA atoms' \
   'toggle 0 1' 'dialog ok' 'menu Render/Settings' 'sequence' \
   'menu Render/Atom Selection/All atoms' 'sequence' \
   'file ctl.lua' 'menu Macros/Run' 'sequence' \
   'file ctl.def' 'menu Macros/Run' 'sequence' 'png ctj.png' \
   'quit 0' > ctl.txt
printf 'mog.lowercoil(false)\n' > ctl.lua
printf 'LOWERCOIL\n' > ctl.def
prun ctl.txt > ctl.out || fail "Lower case as coil run"
lower='SEQSS: - -EEE--HHHHHHHHHHH-----HHHHHHHH--EE-------HHH-E'
[ "$(grep -c '^SEQSS: ' ctl.out)" = 6 ] &&
   [ "$(grep '^SEQSS: ' ctl.out | sed -n 1p)" = "$lower" ] &&
   grep -qx 'SEQSS: - EEEE-HHHHHHHHHHHHH---HHHHHHHHHH-EEE----------E' \
      ctl.out &&
   [ "$(grep -cx "$lower" ctl.out)" = 4 ] &&
   [ "$(grep '^SEQSS: ' ctl.out | sed -n 5p)" != "$lower" ] &&
   [ "$(grep '^SEQSS: ' ctl.out | sed -n 6p)" = "$lower" ] ||
   fail "Lower case as coil: $(grep SEQSS ctl.out | tr '\n' ' ')"
[ "$(diff ctc.png ctl.png)" -gt 100 ] ||
   fail "Lower case as coil: the cartoon not drawn again"
[ "$(diff ctc.png ctk.png)" -le 20 ] ||
   fail "Lower case as coil off: the cartoon not as before"
[ "$(diff ctl.png ctj.png)" -le 20 ] ||
   fail "LOWERCOIL: the cartoon not drawn as Render > Settings' does"
# Render > Display As > Worms (31.12.26): the cartoon's coil through
# every CA, whatever the secondary structure (not the cartoon, not
# the atoms); the Modify menu greyed out; Style and Colours' Zone (all
# 46
# residues) set to Worms (Style 5) the same; Worms and Cartoon zones
# side by side are both drawn
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Worms' 'png ctm.png' 'menus' \
   'entry 4 1-46' 'entry 5 2' 'dialog ok' \
   'menu Render/Style and Colours' 'entry 4 1-46' 'entry 5 5' \
   'dialog ok' 'menu Render/Style and Colours' 'png ctn.png' \
   'entry 4 1-20' 'entry 5 4' 'dialog ok' \
   'menu Render/Style and Colours' 'png ctx.png' 'quit 0' > ctm.txt
prun ctm.txt > ctm.out || fail "Worms run"
[ "$(diff ctw.png ctm.png)" -gt 100 ] &&
   [ "$(diff ctc.png ctm.png)" -gt 100 ] ||
   fail "Worms: as the atoms or the cartoon"
[ "$(grep -c '^MENU: Modify/.* (off)$' ctm.out)" -gt 5 ] ||
   fail "Worms: the Modify menu not greyed out"
[ "$(diff ctm.png ctn.png)" -le 20 ] ||
   fail "Style and Colours Worms differs from Display As Worms"
[ "$(diff ctx.png ctm.png)" -gt 100 ] &&
   [ "$(diff ctx.png ctc.png)" -gt 100 ] ||
   fail "Worms and Cartoon zones: not both drawn"
# Worms between Ball and Stick (31.12.26): the worm's tube goes on to
# the residue before's C and the residue after's N, a point more at
# each end. Its size (MOG_GTK_DEBUG's CARTOON: vertices triangles) is
# the same for each point of its spline, so with residues 10-30, 10-31
# and all 46 (the chain's ends: nothing to go on to) 23 points, 24 and
# 46: the third is 23 times the step from the first to the second
# more than the first (25 times if nothing were joined)
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'entry 4 1-46' 'entry 5 2' 'dialog ok' \
   'menu Render/Style and Colours' 'entry 4 10-30' 'entry 5 5' \
   'dialog ok' 'menu Render/Style and Colours' 'entry 4 1-46' \
   'entry 5 2' 'dialog ok' 'menu Render/Style and Colours' \
   'entry 4 10-31' 'entry 5 5' 'dialog ok' \
   'menu Render/Style and Colours' 'entry 4 1-46' 'entry 5 5' \
   'dialog ok' 'menu Render/Style and Colours' 'quit 0' > ctj.txt
MOG_GTK_DEBUG=1 prun ctj.txt > ctj.out || fail "Worms joined run"
verts=($(grep '^CARTOON: [1-9]' ctj.out | cut -d' ' -f2))
[ ${#verts[@]} = 3 ] &&
   [ $((verts[2] - verts[0])) = $((23 * (verts[1] - verts[0]))) ] ||
   fail "Worms: not joined to the residues either side: ${verts[*]}"
# A right click on the cartoon (31.12.26): on crambin's first helix
# (residues 6-18; the mean of its CAs 9-13's pixels, from VIEW:) a dot
# at each of its 13 CAs (DOTS:), a click on each picking that CA (as
# Calculate > Coordinates says), in a larger display; a right click
# again takes them away (the picture as before), as does a drag
helixAt() {   # a run's VIEW: output: the helix's CAs 9-13's middle
   awk '/^ATOM/ { k++ } /^ATOM/ && substr($0, 13, 4) == " CA " &&
        substr($0, 23, 4) + 0 >= 9 && substr($0, 23, 4) + 0 <= 13 {
        print k - 1 }' crn.pdb |
   awk 'NR == FNR { want[$1] = 1; next }
        /^VIEW: [0-9]/ && want[$2] { x += $7; y += $8; n++ }
        END { if(n) printf "%d %d", x / n, y / n }' - "$1"
}
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Cartoon' 'view' 'quit 0' > ctv.txt
MOG_GTK_DISPLAY=700x550 prun ctv.txt > ctv.out || fail "Cartoon view run"
at=$(helixAt ctv.out)
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Cartoon' 'png ctd0.png' "rclick $at" \
   'png ctd1.png' "rclick $at" 'png ctd2.png' "rclick $at" \
   'drag left 30 0' 'quit 0' > ctd.txt
MOG_GTK_DISPLAY=700x550 prun ctd.txt > ctd.out || fail "Cartoon dots run"
dots=$(grep -m1 '^DOTS: [0-9]' ctd.out | sed 's/^DOTS://')
[ "$(echo $dots | wc -w)" = 13 ] || fail "Cartoon dots: $dots"
[ "$(grep -c '^DOTS: off$' ctd.out)" = 2 ] ||
   fail "Cartoon dots not taken away by a right click and a drag"
[ "$(diff ctd0.png ctd1.png)" -gt 20 ] || fail "Cartoon dots not drawn"
[ "$(diff ctd0.png ctd2.png)" -le 20 ] || fail "Cartoon dots left"
{ printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
     'menu Render/Display As/Cartoon' 'menu Calculate/Coordinates' \
     "rclick $at"
  for d in $dots; do echo "click ${d%,*} ${d#*,}"; done
  echo 'quit 0'; } > ctk.txt
MOG_GTK_DISPLAY=700x550 prun ctk.txt > ctk.out ||
   fail "Cartoon dot clicks"
got=$(sed -n 's/^RESULT: status: [A-Z]* *\([0-9]*\)-CA Coord.*/\1/p' \
         ctk.out | tr '\n' ' ')
[ "$got" = "6 7 8 9 10 11 12 13 14 15 16 17 18 " ] ||
   fail "Cartoon dots: clicks picked $got"
# ... after a turn by the panel's button held for an even number of
# frames (its last frame drawn to the display shown, so not drawn
# again when the turn ends: the cartoon is made again for the click)
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Cartoon' 'button 0 6' 'view' 'quit 0' > ctv.txt
MOG_GTK_DISPLAY=700x550 prun ctv.txt > ctv.out || fail "Cartoon turn run"
at=$(helixAt ctv.out)
printf '%s\n' 'file crn.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Cartoon' 'button 0 6' "rclick $at" \
   'quit 0' > ctd.txt
MOG_GTK_DISPLAY=700x550 prun ctd.txt > ctd.out ||
   fail "Cartoon dots after a turn run"
[ "$(grep -m1 '^DOTS: [0-9]' ctd.out | wc -w)" = 14 ] ||
   fail "Cartoon dots after a turn: $(grep DOTS ctd.out)"
rm -f ctv.txt ctv.out ctd.txt ctd.out ctk.txt ctk.out ctd0.png ctd1.png \
   ctd2.png
rm -f crn.pdb ct.txt ct.out cts.txt cts.out ctw.png ctc.png cth.png \
   cts.png ctm.txt ctm.out ctm.png ctn.png ctx.png

# A click on an atom labels it; a second click on it takes the label
# off (the picture as before), in Calculate > Coordinates mode too (the
# coordinates given both times)
printf '%s\n' 'command OPENMOG butane.mog' 'wait' \
   'png lb0.png' 'click 114 31' 'png lb1.png' 'click 114 31' \
   'png lb2.png' 'menu Calculate/Coordinates' 'click 114 31' \
   'png lb3.png' 'click 114 31' 'png lb4.png' 'quit 0' > lb.txt
prun lb.txt > lb.out || fail "label toggle run"
[ "$(diff lb0.png lb1.png)" -gt 20 ] &&
   [ "$(diff lb0.png lb2.png)" -le 20 ] &&
   [ "$(diff lb1.png lb3.png)" -le 20 ] &&
   [ "$(diff lb0.png lb4.png)" -le 20 ] ||
   fail "a second click does not take the label off"
[ "$(grep -c '^RESULT: status: Bu 1-C1 Coordinates: ' lb.out)" = 2 ] ||
   fail "label toggle: the coordinates not given both times"
rm -f lb.txt lb.out lb0.png lb1.png lb2.png lb3.png lb4.png

# The Escape key cancels picking atoms: Calculate's Torsion (a tick:
# the atoms picked so far dropped, the tick off), and those that wait
# for their atoms (Modify > Torsion, Make Bond, Centre on atom, Change
# Label, Move Group): nothing done, no mode left on. Each time the
# picture is as before (the picked atoms' labels taken off), labels
# that were there before stay, and measuring still works after
cat > esc.txt <<'EOF'
command OPENMOG butane.mog
wait
png esc0.png
menu Calculate/Torsion
click 114 31
click 113 63
key Escape
status
png esc1.png
menu Modify/Torsion
click 114 31
click 113 63
key Escape
status
sensitive
png esc2.png
menu Modify/Make Bond
click 114 31
key Escape
menu Display/Centre on atom
key Escape
menu Modify/Change Label
key Escape
menu Modify/Move Group
key Escape
status
menus
png esc3.png
file esc.cssr
menu File/Export Coordinates/Save As/CSSR File
menu Display/Labels/All Atoms
png esc4.png
menu Calculate/Distance
click 114 31
key Escape
menu Modify/Make Bond
click 114 31
key Escape
png esc5.png
menu Calculate/Distance
click 114 31
click 113 63
quit 0
EOF
prun esc.txt > esc.out || fail "Escape run"
[ "$(grep '^STATUS:' esc.out | tr '\n' '|')" = 'STATUS: |STATUS: |STATUS: |' ] ||
   fail "Escape: status bar not cleared: $(grep '^STATUS:' esc.out | tr '\n' '|')"
grep '^MENU: \(Calculate/\(Distance\|Angle\|Torsion\)\|Modify/\(Torsion\|Move Group\)\) ' esc.out |
   grep -v '\[ \]$' && fail "Escape: a mode left on"
[ "$(grep '^SENSITIVE:' esc.out | cut -d' ' -f25-26)" = "0 0" ] ||
   fail "Escape: Torsion buttons not greyed after Modify > Torsion cancelled"
for k in 1 2 3; do
   cmp -s esc0.png esc$k.png || fail "Escape: picture $k not as before"
done
cmp -s esc4.png esc5.png || fail "Escape: labels there before taken off"
[ "$(python3 -I "$(dirname "$0")/bonds.py" esc.cssr)" = \
  "$(python3 -I "$(dirname "$0")/bonds.py" butane.mog)" ] ||
   fail "Escape: the molecule changed"
grep -q '^RESULT: .* Distance: ' esc.out || fail "Escape: no measuring after"
rm -f esc*.png esc.txt esc.mog

# Render > Display As > CPK: each atom's sphere its van der Waals
# radius, by element: carbon (CA) 1.8A, nitrogen 1.65A, oxygen 1.4A,
# anything else (1HB, a hydrogen) 1.5A; measured across each atom's
# row of the picture, to within a pixel
printf '%s\n' '    4' ' -12.000  12.000   0.000   0.000   0.000   0.000' \
   '  -9.000   0.000   0.000    0    0    0    0 CA   Xx      1 0' \
   '  -3.000   0.000   0.000    0    0    0    0 N    Xx      1 0' \
   '   3.000   0.000   0.000    0    0    0    0 O    Xx      1 0' \
   '   9.000   0.000   0.000    0    0    0    0 1HB  Xx      1 0' \
   > cpk4.mog
printf '%s\n' 'command OPENMOG cpk4.mog' 'wait' \
   'menu Render/Display As/Spacefill' 'png cpk4.png' 'view' 'quit 0' > cpk4.txt
prun cpk4.txt > cpk4.out || fail "CPK run"
python3 -I - cpk4.png cpk4.out "$(dirname "$0")/pngdiff.py" <<'EOS' ||
import sys
exec(open(sys.argv[3]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
want, bad = [1.8, 1.65, 1.4, 1.5], 0
for l in open(sys.argv[2]):
    f = l.split()
    if not (l.startswith('VIEW: ') and f[1].isdigit()):
        continue
    j, s, x, y = int(f[1]), float(f[5]), int(f[6]), int(f[7])
    r = rows[y]
    a = b = x
    while a > 0 and r[a - 1] != r[0]: a -= 1
    while b < w - 1 and r[b + 1] != r[0]: b += 1
    got = (b - a) / 2 * s
    if abs(got - want[j]) > s:
        print('atom %d: radius %.2f, not %.2f' % (j, got, want[j]))
        bad += 1
sys.exit(1 if bad or j != 3 else 0)
EOS
   fail "CPK: the spheres' radii"
rm -f cpk4.mog cpk4.txt cpk4.png

# File > Preferences' Ball radius and Stick radii (entries 13, 14 Ball
# and Stick's, 15 Wireframe's, in hundredths of an A), and mog.def's
# BALLRADIUS and STICKRADIUS. One horizontal bond: Ball and Stick's
# spheres 0.3A at first, its bond a pixel thick (Stick size 0); set to
# 0.6A and 0.25A, measured in the picture (to within a pixel),
# Wireframe's bond 0.15A; mog.def (at start) sets them, kept to 0.1-1A
# and 0-0.75A; Cancel changes nothing. Render > Settings' sliders 0
# and 1 do the same as Preferences' (Cancel after Apply nothing)
printf '%s\n' '    2' ' -12.000  12.000   0.000   0.000   0.000   0.000' \
   '  -1.500   0.000   0.000    1    0    0    0 CA   Xx      1 0' \
   '   1.500   0.000   0.000    0    0    0    0 CB   Xx      1 0' \
   > bs2.mog
printf '%s\n' 'command OPENMOG bs2.mog' 'wait' \
   'menu Render/Display As/Ball and Stick' 'png bsa.png' 'view' \
   'entry 13 60' 'entry 14 25' 'dialog cancel' \
   'menu File/Preferences' 'png bsn.png' \
   'entry 13 60' 'entry 14 25' 'entry 15 15' 'dialog ok' \
   'menu File/Preferences' \
   'png bsb.png' 'menu Render/Display As/Wireframe' 'png bsc.png' \
   'quit 0' > bs2.txt
prun bs2.txt > bs2.out || fail "Ball and Stick sizes run"
rm -r config          # Save wrote the preferences: not for what follows
cmp -s bsa.png bsn.png || fail "Preferences Cancel changed the sizes"
python3 -I - bs2.out "$(dirname "$0")/pngdiff.py" <<'EOS' ||
import sys
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
at = {}
for l in open(sys.argv[1]):
    f = l.split()
    if l.startswith('VIEW: ') and f[1].isdigit():
        at[int(f[1])] = (float(f[5]), int(f[6]), int(f[7]))
s, x0, y = at[0]
x1 = at[1][1]
def run(f, x, y):
    # the drawn pixels up and down from (x, y), in column x
    w, h, rows = pixels(f)
    bg = rows[0][0]
    a = b = y
    while a > 0 and rows[a - 1][x] != bg: a -= 1
    while b < h - 1 and rows[b + 1][x] != bg: b += 1
    return b - a + 1
bad = []
mid = (x0 + x1) // 2
for f, ball, stick in [('bsa.png', 0.3, 0.0), ('bsb.png', 0.6, 0.25),
                       ('bsc.png', None, 0.15)]:
    if ball is not None:
        got = (run(f, x0, y) - 1) / 2 * s
        if abs(got - ball) > s:
            bad.append('%s: ball %.2f, not %.2f' % (f, got, ball))
    want = max(1, 2 * stick / s)
    got = run(f, mid, y)
    if abs(got - want) > 1.01:
        bad.append('%s: stick %d pixels, not %.1f' % (f, got, want))
print('\n'.join(bad)) if bad else None
sys.exit(1 if bad else 0)
EOS
   fail "Ball size and Stick size: the picture"
mkdir -p bsdef && cp bs2.mog bsdef/ &&
   printf 'BALLRADIUS 0.60\nSTICKRADIUS 0.25\n' > bsdef/mog.def
printf '%s\n' 'command OPENMOG bs2.mog' 'wait' \
   'menu Render/Display As/Ball and Stick' 'png bsd.png' 'quit 0' \
   > bsdef/d.txt
( cd bsdef && prun d.txt > d.out ) || fail "mog.def sizes run"
cmp -s bsb.png bsdef/bsd.png || fail "mog.def BALLRADIUS, STICKRADIUS"
# beyond the ranges: drawn as at their ends
printf 'BALLRADIUS 0.01\nSTICKRADIUS 2\n' > bsdef/mog.def
( cd bsdef && prun d.txt > d.out && mv bsd.png bsl.png ) ||
   fail "mog.def sizes beyond their ranges run"
printf 'BALLRADIUS 0.10\nSTICKRADIUS 0.75\n' > bsdef/mog.def
( cd bsdef && prun d.txt > d.out ) || fail "mog.def sizes at their ends run"
cmp -s bsdef/bsl.png bsdef/bsd.png || fail "Sizes not kept to their ranges"
printf 'BALLRADIUS 5\n' > bsdef/mog.def
( cd bsdef && prun d.txt > d.out && mv bsd.png bsl.png ) ||
   fail "mog.def BALLRADIUS 5 run"
printf 'BALLRADIUS 1.00\n' > bsdef/mog.def
( cd bsdef && prun d.txt > d.out ) || fail "mog.def BALLRADIUS 1 run"
cmp -s bsdef/bsl.png bsdef/bsd.png && ! cmp -s bsdef/bsd.png bsb.png ||
   fail "Ball size not up to 1A"
printf '%s\n' 'command OPENMOG bs2.mog' 'wait' \
   'menu Render/Display As/Ball and Stick' 'entry 0 90' 'entry 1 50' \
   'dialog apply' 'dialog cancel' 'menu Render/Settings' 'png bse.png' \
   'entry 0 60' 'entry 1 25' 'dialog ok' 'menu Render/Settings' \
   'png bsf.png' 'quit 0' > bs2.txt
prun bs2.txt > bs2.out || fail "Render Settings sizes run"
cmp -s bsa.png bse.png ||
   fail "Render Settings: Cancel after Apply changed the sizes"
cmp -s bsb.png bsf.png || fail "Render Settings: not Preferences' sizes"
rm -rf bs2.mog bs2.txt bs2.out bs[abcefn].png bsdef

# A CA backbone's sticks (Render > Settings' slider 3; BACKBONERADIUS):
# with Atom Selection's CA atoms alone shown, Ball and Stick's and
# Wireframe's sticks change nothing, a CA backbone's does; with all
# atoms shown again, a CA backbone's changes nothing
cat > ala3.pdb <<'EOF'
ATOM      1  N   ALA A   1      -1.200   0.500   0.000  1.00  0.00           N
ATOM      2  CA  ALA A   1       0.000   0.000   0.000  1.00  0.00           C
ATOM      3  C   ALA A   1       1.200   0.600   0.000  1.00  0.00           C
ATOM      4  O   ALA A   1       1.300   1.800   0.000  1.00  0.00           O
ATOM      5  N   ALA A   2       2.400  -0.500  -0.000  1.00  0.00           N
ATOM      6  CA  ALA A   2       3.600  -0.000  -0.000  1.00  0.00           C
ATOM      7  C   ALA A   2       4.800  -0.600  -0.000  1.00  0.00           C
ATOM      8  O   ALA A   2       4.900  -1.800  -0.000  1.00  0.00           O
ATOM      9  N   ALA A   3       6.000   0.500   0.000  1.00  0.00           N
ATOM     10  CA  ALA A   3       7.200   0.000   0.000  1.00  0.00           C
ATOM     11  C   ALA A   3       8.400   0.600   0.000  1.00  0.00           C
ATOM     12  O   ALA A   3       8.500   1.800   0.000  1.00  0.00           O
END
EOF
printf 'BACKBONERADIUS 0.4\n' > bb.def
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Atom Selection/CA atoms' 'png bb0.png' 'entry 1 40' \
   'entry 2 40' 'dialog ok' 'menu Render/Settings' 'png bb1.png' \
   'file bb.def' 'menu Macros/Run' 'png bb2.png' \
   'menu Render/Atom Selection/All atoms' 'png bb3.png' 'entry 3 0' \
   'dialog ok' 'menu Render/Settings' 'png bb4.png' 'quit 0' > bb.txt
prun bb.txt > bb.out || fail "CA backbone sticks run"
[ "$(diff bb0.png bb1.png)" -le 20 ] &&
   [ "$(diff bb1.png bb2.png)" -gt 1000 ] &&
   [ "$(diff bb3.png bb4.png)" -le 20 ] ||
   fail "CA backbone sticks: $(diff bb0.png bb1.png) $(diff bb1.png bb2.png) $(diff bb3.png bb4.png)"
rm -f bb.def bb.txt bb.out bb0.png bb1.png bb2.png bb3.png bb4.png

# A label is hidden whole when its atom is, and a click picks the atom
# seen (30.12.26): turned edge on and zoomed (ROTATE Y 80, ZOOM 200),
# the farthest atom (ALA A1-N) is behind the others. In Wireframe a
# click on its pixel picks it, and its label shows; as CPK its label
# is gone (no pixel changes when Labels > Off takes it away), and the
# same click picks the atom in front (A3-C). Not turned, ALA A2-N is
# seen: its label is whole as CPK too, though it runs over the nearer
# spheres of its neighbours (as many pixels as in Wireframe). With
# Label Style's "Hide labels of hidden atoms" (toggle 0) off, A1-N's
# label shows as CPK, as before.
printf 'ROTATE Y 80\nZOOM 200\n' > dp.def
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file dp.def' 'menu Macros/Run' 'view' 'quit 0' > dp.txt
read -r _ _ _ _ _ _ dpX dpY <<EOF
$(prun dp.txt | grep '^VIEW: [0-9]' | sort -k5 -g | head -1)
EOF
dpClick="click $dpX $dpY"
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'file dp.def' 'menu Macros/Run' 'png dp0.png' \
   'menu Calculate/Coordinates' \
   "$dpClick" 'png dp1.png' 'menu Render/Display As/Spacefill' 'png dp2.png' \
   'toggle 0 0' 'dialog ok' 'menu Display/Labels/Style' 'png dp4.png' \
   'menu Display/Labels/Off' 'png dp3.png' "$dpClick" 'quit 0' > dp.txt
prun dp.txt > dp.out || fail "label depth run"
[ "$(grep -c '^RESULT: status: ALA A1-N Coord' dp.out)" = 1 ] &&
   [ "$(grep -c '^RESULT: status: ALA A3-C Coord' dp.out)" = 1 ] ||
   fail "a click picks not the atom seen: $(grep '^RESULT:' dp.out | tr '\n' '/')"
[ "$(diff dp0.png dp1.png)" -gt 50 ] &&
   [ "$(diff dp2.png dp3.png)" = 0 ] &&
   [ "$(diff dp4.png dp3.png)" -gt 50 ] ||
   fail "label depth: shown $(diff dp0.png dp1.png), behind spheres $(diff dp2.png dp3.png), not hidden $(diff dp4.png dp3.png) pixels"
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' 'view' \
   'quit 0' > dp.txt
read -r _ _ _ _ _ _ dpX dpY <<EOF
$(prun dp.txt | grep '^VIEW: 4 ')
EOF
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'png dp0.png' "click $dpX $dpY" 'png dp1.png' \
   'menu Display/Labels/Off' 'menu Render/Display As/Spacefill' 'png dp2.png' \
   "click $dpX $dpY" 'png dp3.png' 'quit 0' > dp.txt
prun dp.txt > dp.out || fail "whole label run"
[ "$(diff dp0.png dp1.png)" -gt 50 ] &&
   [ "$(diff dp2.png dp3.png)" = "$(diff dp0.png dp1.png)" ] ||
   fail "a seen atom's label not whole: Wireframe $(diff dp0.png dp1.png), CPK $(diff dp2.png dp3.png) pixels"
# A CPK residue's label shows while any of its atoms is seen: turned
# as above, only A3's C is (its CA is not), so All residues
# shows A3's label alone; NOHIDELABELS (a macro) shows all three
printf 'NOHIDELABELS\n' > dpn.def
printf '%s\n' 'file ala3.pdb' 'menu File/Open Coordinates/PDB File' 'wait' \
   'menu Render/Display As/Spacefill' 'file dp.def' 'menu Macros/Run' \
   'png dp0.png' 'menu Display/Labels/All residues' 'png dp1.png' \
   'file dpn.def' 'menu Macros/Run' 'png dp2.png' 'quit 0' > dp.txt
prun dp.txt > dp.out || fail "residue label run"
[ "$(diff dp0.png dp1.png)" -gt 50 ] &&
   [ "$(diff dp0.png dp2.png)" -gt "$(( $(diff dp0.png dp1.png) * 2 ))" ] ||
   fail "CPK residue labels: hidden $(diff dp0.png dp1.png), not hidden $(diff dp0.png dp2.png) pixels"
rm -f ala3.pdb dp.def dpn.def dp.txt dp.out dp0.png dp1.png dp2.png \
   dp3.png dp4.png

# Export and Export As with no molecule loaded: a message for each, no file
# and no crash (Save As MoG File, now hidden, crashed in WriteCoords())
cat > empty.txt <<'EOF'
file empty.pdb
menu File/Export Coordinates/Save As/PDB File
menu File/Export Coordinates/Save/PDB File
file empty.cssr
menu File/Export Coordinates/Save As/CSSR File
menu File/Export Coordinates/Save/CSSR File
quit 0
EOF
prun empty.txt > empty.out || fail "Save with no molecule: crashed"
[ "$(grep -cx 'MESSAGE: No structure to save. -> OK' empty.out)" = 4 ] ||
   { cat empty.out; fail "Save with no molecule: 4 messages"; }
ls empty.* | grep -qv 'empty\.\(txt\|out\)$' && fail "Save with no molecule: a file"

# Render > Atom Selection > Hydrogens: on at first; off, the H's and
# their bonds are not drawn, labelled, picked or plotted
cat > hyd.txt <<'EOF'
command OPENMOG mol.mog
menus
png h_on.png
menu Display/Labels/All Atoms
png lab_on.png
menu Render/Atom Selection/Hydrogens
png lab_off.png
menu Display/Labels/Off
png h_off.png
menu Calculate/Coordinates
click 23 52
file off.ps
choice 0 3
dialog ok
menu File/Plot
menus
menu Render/Atom Selection/Hydrogens
png h_back.png
click 23 52
file on.ps
choice 0 3
dialog ok
menu File/Plot
quit 0
EOF
prun hyd.txt > hyd.out || fail "Hydrogens run"
[ "$(grep -c '^MENU: Render/Atom Selection/Hydrogens' hyd.out)" = 2 ] &&
   grep '^MENU: Render/Atom Selection/Hydrogens' hyd.out | head -1 |
      grep -q '\[x\]$' &&
   grep '^MENU: Render/Atom Selection/Hydrogens' hyd.out | tail -1 |
      grep -q '\[ \]$' || fail "Hydrogens: on at first, then off"
! cmp -s h_on.png h_off.png     || fail "Hydrogens off: still drawn"
cmp -s h_on.png h_back.png      || fail "Hydrogens back on: not as before"
! cmp -s lab_on.png lab_off.png || fail "Hydrogens off: still labelled"
[ "$(grep -c '^RESULT: .*-H9 Coordinates: ' hyd.out)" = 1 ] ||
   fail "Hydrogens off: H9 picked (or not, on)"
[ "$(wc -l < off.ps)" -lt "$(wc -l < on.ps)" ] ||
   fail "Hydrogens off: still in the PostScript plot"

# MoGLi's own icon (src/icons) on its windows: from the icon theme if
# it is installed, else all 8 sizes beside the build
icon=$(MOG_GTK_DEBUG=1 prun menus.txt | grep '^MoGLi icon:')
echo "$icon"
case $icon in
   "MoGLi icon: 8 sizes from src/icons/hicolor"|\
   "MoGLi icon: mogli, from the icon theme") ;;
   *) fail "MoGLi's icon" ;;
esac

# A panel button's tooltip goes when it is pressed, and comes back once
# the pointer leaves the button
printf 'command OPENMOG mol.mog\nwait\ntooltips\npress 1\ntooltips\nwait\ntooltips\nleave 1\ntooltips\nquit 0\n' > tips.txt
prun tips.txt | grep '^TOOLTIPS:' | cut -d' ' -f2-4 > tips.out
printf '1 1 1\n1 0 1\n1 0 1\n1 1 1\n' | cmp -s - tips.out ||
   { cat tips.out; fail "tooltips"; }

# At the default size (800 x 600, no MOG_GTK_DISPLAY) the panel shows
# whole, with no scroll bar (01.01.27)
printf 'command OPENMOG mol.mog\nwait\npanel\nquit 0\n' > pn.txt
pn=$(MOG_GTK_DISPLAY= prun pn.txt | grep '^PANEL:')
[ "$pn" = "PANEL: Rotate Translate Zoom Slab Clip" ] ||
   fail "panel at the default size: $pn"
rm -f pn.txt

# Opening size: the whole window (menus, display, panel, status bar)
# 800 x 600, or as much as fits on the screen (MOG_GTK_WORKAREA pretends the screen's work area; no
# mog.def here, so no DISPLAY size)
mkdir -p amiga
for wa in 3840x2100 1920x1055 1024x600; do
   echo quit 0 > size.txt
   line=$(AMIGA_ROOT=$PWD/amiga MOG_GTK_DEBUG=1 MOG_GTK_WORKAREA=$wa \
          MOG_GTK_SCRIPT=size.txt \
          timeout 30 "$PROG" 2>&1 >/dev/null | grep '^MoGLi window: work area')
   echo "$wa: $line"
   read -r W H ew eh w h < <(echo "$line" |
      sed 's/.*area \([0-9]*\) x \([0-9]*\), panel and bars \([0-9]*\) x \([0-9]*\): display \([0-9]*\) x \([0-9]*\)/\1 \2 \3 \4 \5 \6/')
   [ -n "$h" ] || fail "no window size for $wa"
   # (16 x 48 for the window manager's frame and title bar)
   [ $((w + ew + 16)) -le "$W" ] && [ $((h + eh + 48)) -le "$H" ] ||
      fail "window too big for $wa"
   { [ $((w + ew)) = 800 ] || [ $((w + ew + 16)) = "$W" ]; } &&
   { [ $((h + eh)) = 600 ] || [ $((h + eh + 48)) = "$H" ]; } ||
      fail "window smaller than need be for $wa"
done
# The logo under the panel: MoGLi's icon (here src/icons', the user's
# installed one hidden by XDG_DATA_HOME) in black and white: greys
# but for its molecule (upper right: bonds blue, the atoms either side
# red and white, the central one black), about 96 pixels square, its
# foot a few pixels above the display's
mkdir -p logoi/data
printf 'shot %s/logoi/win.png\nquit 0\n' "$PWD" > logoi/s.txt
(cd logoi && XDG_DATA_HOME=$PWD/data MOG_GTK_WORKAREA=800x700 \
   MOG_GTK_DEBUG=1 \
   MOG_GTK_SCRIPT=s.txt timeout 30 "$PROG" > out.txt 2>&1) ||
   fail "icon logo run"
grep -q '^MoGLi logo: the icon, in black and white, its molecule in colour$' \
   logoi/out.txt ||
   fail "logo: not the icon: $(grep '^MoGLi' logoi/out.txt | tr '\n' '/')"
python3 -I - logoi/win.png "$(dirname "$0")/pngdiff.py" <<'EOS' ||
import sys, collections
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
y = 100                               # the display's last row
while rows[y + 1][100] == b'\0\0\0':
    y += 1
x = 100                               # the display's last column
while rows[300][x + 1] == b'\0\0\0':
    x += 1
# (from 3 columns right of it: the display's frame is the first)
area = [(i, j) for j in range(y - 110, y + 1) for i in range(x + 3, min(w, x + 121))]
panel = collections.Counter(rows[j][i] for i, j in area).most_common(1)[0][0]
# (not the window's edge: a column not the panel's colour in the status bar)
area = [(i, j) for i, j in area if rows[y + 20][i] == panel]
logo = [(i, j) for i, j in area if rows[j][i] != panel]
grey = lambda p: max(p) - min(p) <= 12
lx0 = min(i for i, j in logo)
ly0 = min(j for i, j in logo)
lw = max(i for i, j in logo) - lx0 + 1
lh = max(j for i, j in logo) - ly0 + 1
# the molecule: in mogli.svg's 256 units, x 164-250, y 14-106 (its
# atoms' edges, antialiased, and the logo's measured size, 95 or 96)
mol = lambda i, j: (164 <= (i - lx0) * 256.0 / lw <= 250 and
                    14 <= (j - ly0) * 256.0 / lh <= 106)
colour = [p for p in (rows[j][i] for i, j in logo if not mol(i, j))
          if not grey(p)]
inmol = [rows[j][i] for i, j in logo if mol(i, j)]
red = sum(1 for p in inmol if p[0] > 150 and p[1] < 110 and p[2] < 110)
blue = sum(1 for p in inmol if p[2] > 150 and p[0] < 90 and p[1] < 130)
at = lambda u, v: rows[ly0 + int(v * lh / 256.0)][lx0 + int(u * lw / 256.0)]
centre, left = at(208, 68), at(181, 35)
foot = y - max(j for i, j in logo)
dark = sum(1 for i, j in logo if rows[j][i][0] < 80)
light = sum(1 for i, j in logo if rows[j][i][0] > 200)
print('icon logo: %d pixels, %d in colour outside its molecule, %dx%d, '
      'foot %d above the display\'s, dark %d, light %d; molecule red %d, '
      'blue %d, centre %s, left %s'
      % (len(logo), len(colour), lw, lh, foot, dark, light, red, blue,
         centre.hex(), left.hex()))
sys.exit(0 if len(logo) > 6000 and not colour and 88 <= lw <= 100 and
         88 <= lh <= 100 and 0 <= foot <= 8 and dark > 200 and light > 200
         and red > 60 and blue > 15 and max(centre) < 40 and
         min(left) > 200 else 1)
EOS
   fail "logo not MoGLi's icon in black and white (its molecule in colour), at the foot of the panel"
# Without MoGLi's icon (a copy of mog-gtk with no src/icons beside it,
# none installed): the Amiga's logo under the panel, lettering the
# panel's background colour on black, whatever the palette (mog.def's pens make pen 15, its
# lettering, pale blue). Found by its edge's dark grey (pen 14: its
# bottom row and right column; its own last row is pen 0, below that).
# Its bottom is level with the display's (the top of the status bar).
# To the display's left: 10 pixels of the panel's colour
mkdir -p logo/amiga logo/data logo/bin
cp "$PROG" logo/bin/mog-gtk
: > logo/mog.def                 # no PEN: the colours are fixed
printf 'shot %s/logo/win.png\nquit 0\n' "$PWD" > logo/s.txt
(cd logo && XDG_DATA_HOME=$PWD/data AMIGA_ROOT=$PWD/amiga \
   MOG_GTK_WORKAREA=800x700 MOG_GTK_DEBUG=1 \
   MOG_GTK_SCRIPT=s.txt \
   timeout 30 ./bin/mog-gtk > out.txt 2>&1) || fail "logo run"
grep -q '^MoGLi logo: the icon' logo/out.txt && fail "logo: an icon found for a lone mog-gtk"
python3 -I - logo/win.png "$(dirname "$0")/pngdiff.py" <<'EOS' ||
import sys, collections
exec(open(sys.argv[2]).read().split('\n(w1, h1, a)')[0])
w, h, rows = pixels(sys.argv[1])
edge = [(x, y) for y in range(h) for x in range(w) if rows[y][x] == b'\x64\x64\x64']
if not edge:
    print('logo: not found'); sys.exit(1)
right, bottom = max(x for x, y in edge), max(y for x, y in edge)
panel = rows[bottom][right + 3]
logo = collections.Counter(p for r in rows[bottom - 101:bottom + 1]
                           for p in r[right - 76:right + 1])
y = 100                               # the display's last row
while rows[y + 1][100] == b'\0\0\0':
    y += 1
x = 100                               # the display's first column
while rows[300][x - 1] == b'\0\0\0':
    x -= 1
left = 0                              # (not past column 0, into -1)
while x - 1 - left >= 0 and rows[300][x - 1 - left] == panel:
    left += 1
print('logo: panel %s, black %d, panel colour %d, pale blue %d; '
      'bottom %d, display bottom %d; left of the display %d' %
      (panel.hex(), logo[b'\0\0\0'], logo[panel], logo[b'\x88\xbb\xff'],
       bottom + 1, y, left))
sys.exit(0 if logo[b'\0\0\0'] > 5000 and logo[panel] > 500 and
         not logo[b'\x88\xbb\xff'] and bottom + 1 == y and left == 10
         else 1)
EOS
   fail "logo not in the panel's colour on black, level with the display; or not 10 pixels left of the display"
# Render > Style and Colours: a style and atoms shown for an atom
# type, a
# residue type, a zone and a chain, on a 13-residue peptide (residues
# 7-19, no chain). Counted in the PostScript > Colour plot (a shfill
# for each sphere, a "lineto stroke" for each bond half it draws) and
# the HPGL plot (a PD for each line, 4 for the frame). Entries: Chain
# 0-3, Zone 4-7 (Res1-Res2), Type 8-11, Atom 12-14 (no Atoms), each
# row's Style (1 Wireframe, 2 Ball and Stick, 3 CPK) and Atoms (1 All,
# 2 No waters, 3 No hydrogens, 4 CA backbone, 5 N, CA, C, 6 N, CA, C,
# O), then its colour; choice 0 Or (0) or And (1) (31.12.26: the rows
# were Atom, Type, Zone with Res1 and Res2, Chain; the colours were
# Set Colours')
cp "$(dirname "$SAMPLE")/../Examples/test.mog" pep.mog
stylerun() {
   printf '%s\n' 'command OPENMOG pep.mog' 'wait' "$@" \
      'file st.ps' 'choice 0 2' 'dialog ok' 'menu File/Plot' \
      'file st.hpgl' 'choice 0 4' 'dialog ok' 'menu File/Plot' 'quit 0' > st.txt
   prun st.txt > st.out || fail "Style and Colours run: $*"
   echo "$(grep -c shfill st.ps) $(grep -c 'lineto stroke$' st.ps)" \
        "$(grep -o PD st.hpgl | wc -l)"
}
grep -qx 'MENU: Render/Style and Colours' out.txt ||
   fail "no Render > Style and Colours"
# Zone 7-9 (20 atoms) CPK, the rest Wireframe
r=$(stylerun 'entry 4 7-9' 'entry 5 3' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 20 ] || fail "Style and Colours zone CPK: $r"
# The whole peptide a CA backbone in Ball and Stick: 13 CAs, 12 links
# in halves; in Wireframe, 12 lines in the HPGL plot
r=$(stylerun 'entry 4 7-19' 'entry 5 2' 'entry 6 4' \
             'dialog ok' 'menu Render/Style and Colours')
[ "$r" = "13 24 16" ] || fail "Style and Colours CA backbone: $r"
r=$(stylerun 'entry 4 7-19' 'entry 5 1' 'entry 6 4' \
             'dialog ok' 'menu Render/Style and Colours')
[ "${r##* }" = 16 ] || fail "Style and Colours CA backbone, HPGL: $r"
# ... kept by Render > Atom Selection's CA atoms
r=$(stylerun 'entry 4 7-19' 'entry 5 2' 'entry 6 4' \
             'dialog ok' 'menu Render/Style and Colours' \
             'menu Render/Atom Selection/CA atoms')
[ "${r%% *}" = 13 ] || fail "Style and Colours, then Atom Selection: $r"
# Type ARG (2 residues) Ball and Stick, N, CA, C only: 6 spheres
r=$(stylerun 'entry 8 arg' 'entry 9 2' 'entry 10 5' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 6 ] || fail "Style and Colours residue type: $r"
# Atom C* (a wildcard; 65 atoms) Ball and Stick
r=$(stylerun 'entry 12 C*' 'entry 13 2' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 65 ] || fail "Style and Colours atom type: $r"
# Zone, then Type, then Atom: zone 7-19 CPK (103 atoms), Type ARG
# Wireframe (22 atoms), Atom CA Ball and Stick (13): 103 - 22 + 2
r=$(stylerun 'entry 4 7-19' 'entry 5 3' 'entry 8 ARG' \
             'entry 9 1' 'entry 12 CA' 'entry 13 2' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 83 ] || fail "Style and Colours, Zone then Type then Atom: $r"
# Reset, and Display As, take the styles away
r=$(stylerun 'entry 4 7-9' 'entry 5 3' 'dialog apply' \
             'dialog 10' 'dialog ok' 'menu Render/Style and Colours')
[ "${r%% *}" = 0 ] || fail "Style and Colours Reset: $r"
r=$(stylerun 'entry 4 7-9' 'entry 5 3' 'dialog ok' \
             'menu Render/Style and Colours' 'menu Render/Display As/Wireframe')
[ "${r%% *}" = 0 ] || fail "Style and Colours, then Display As: $r"
# A chain with no atoms: a message
stylerun 'entry 0 X' 'entry 1 3' 'dialog ok' 'menu Render/Style and Colours' \
   > /dev/null
grep -q '^MESSAGE: Chain: no atoms in chain X' st.out ||
   fail "Style and Colours: no message for chain X"
# A zone in two chains (L24-H25), or with a chain in Res1 alone
# (L24-25), or not a residue: an error, nothing styled, the requester
# open again (cancelled: no spheres)
for z in 'L24-H25' 'L24-25' '7-9, Q'; do
   r=$(stylerun "entry 4 $z" 'entry 5 3' 'dialog ok' 'dialog cancel' \
                'menu Render/Style and Colours')
   [ "$(grep -c '^DIALOG: Style and Colours' st.out)" = 2 ] &&
      grep -q "^MESSAGE: Zone ${z##*, } " st.out && [ "${r%% *}" = 0 ] ||
      fail "Style and Colours: zone $z not an error: $r $(grep 'MESSAGE\|DIALOG' st.out)"
   [ "$z" != L24-H25 ] ||
      grep -q '^MESSAGE: Zone L24-H25 has Res1 and Res2 in different chains' \
      st.out || fail "Style and Colours: zone L24-H25's message"
done
# Lists (31.12.26): zones 7-9, 12 (one residue: 12-12) CPK: 20 + 8
# atoms; atom types N, CA,C (39) and residue types Arg, lys (ARG's 22;
# no LYS) Ball and Stick
r=$(stylerun 'entry 4 7-9, 12' 'entry 5 3' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 28 ] || fail "Style and Colours zone list: $r"
r=$(stylerun 'entry 12 N, CA,C' 'entry 13 2' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 39 ] || fail "Style and Colours atom list: $r"
r=$(stylerun 'entry 8 Arg, lys' 'entry 9 2' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 22 ] || fail "Style and Colours residue type list: $r"
# And (choice 0 1): zone 7-19 and type ARG and atom CA: 2 atoms, in
# the top row's (Chain's) style CPK; Zone's own style not used. Or
# (the same rows, each its own style): the zone CPK, ARG's CA too
r=$(stylerun 'choice 0 1' 'entry 1 3' 'entry 4 7-19' 'entry 5 2' \
             'entry 8 ARG' 'entry 12 CA' 'dialog ok' \
             'menu Render/Style and Colours')
[ "${r%% *}" = 2 ] || fail "Style and Colours And: $r"
r=$(stylerun 'entry 1 3' 'entry 4 7-19' 'entry 5 3' 'entry 8 ARG' \
             'entry 12 CA' 'dialog ok' 'menu Render/Style and Colours')
[ "${r%% *}" = 103 ] || fail "Style and Colours Or: $r"
# Calculate > Coordinates, Distance, Angle and Torsion: one tick at a
# time (Coordinates unticks a measurement, a measurement Coordinates;
# 01.01.27: Coordinates first, then Distance, Angle, Torsion)
printf '%s\n' 'command OPENMOG pep.mog' 'wait' \
   'menu Calculate/Coordinates' 'menu Calculate/Distance' 'menus' \
   'menu Calculate/Coordinates' 'menus' 'menu Calculate/Angle' 'menus' \
   'quit 0' > cx.txt
r=$(prun cx.txt | grep '^MENU: Calculate/[^V]' | grep -o '\[.\]' | tr -d '\n')
[ "$r" = "[ ][x][ ][ ][x][ ][ ][ ][ ][ ][x][ ]" ] ||
   fail "Coordinates not one tick of four: $r"
rm -f cx.txt

rm -f pep.mog st.txt st.out st.ps st.hpgl
echo "mog: all checks passed"
