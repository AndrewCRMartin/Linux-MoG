#!/bin/bash
# convert, unconvert and cpk (the GTK builds) end to end, driven by
# MOG_GTK_SCRIPTs (see gtk/mog_gtk.c) on GTK's broadway backend, which
# keeps the windows in memory: nothing appears on the desktop.
#   companions_gtk.sh bin-dir test.pdb workdir
# Exit 77 (skipped) if broadwayd is not installed.
set -u
BIN=$1 PDB=$2 WORK=$3

command -v broadwayd >/dev/null || { echo "no broadwayd: skipped"; exit 77; }
rm -rf "$WORK"
mkdir -p "$WORK" && cd "$WORK" || exit 1
unset DISPLAY WAYLAND_DISPLAY
export XDG_RUNTIME_DIR=$WORK/run
# MoGLi's preferences here, not the user's
export MOG_GTK_PREFS=$WORK/config/mogli/preferences
mkdir -m 700 run

# A free broadway display (each also takes HTTP port 8080 + n)
# GTK's broadway backend draws through files in /dev/shm (bdw-*, 3 MB
# each) that it unlinks only when a window is freed, which a run ended
# by exit() or a timeout never does: at the end, those made since the
# start that nothing has open are removed (else /dev/shm fills, and
# every broadway program then dies of SIGBUS)
shm_start=$PWD/shm.start
touch "$shm_start"
shm_tidy() {
   kill $bw 2>/dev/null
   wait $bw 2>/dev/null
   find /dev/shm -maxdepth 1 -type f -name 'bdw-*' -user "$(id -un)" \
        -newer "$shm_start" 2>/dev/null |
      while read -r f; do fuser -s "$f" 2>/dev/null || rm -f "$f"; done
}
bw=
for n in $(seq 41 79); do
   broadwayd ":$n" >/dev/null 2>&1 &
   bw=$!
   sleep 0.5
   if kill -0 "$bw" 2>/dev/null; then break; fi
   bw=
done
[ -n "$bw" ] || { echo "cannot start broadwayd"; exit 1; }
trap shm_tidy EXIT

fail() { echo "FAIL: $*"; cat err.txt; exit 1; }
# run NAME PROG ARGS...: with script NAME.txt, output in NAME.out
run() {
   local name=$1; shift
   GDK_BACKEND=broadway BROADWAY_DISPLAY=:$n MOG_GTK_SCRIPT=$name.txt \
      timeout 120 "$@" > "$name.out" 2> err.txt
   local rc=$?
   echo "--- $name"; cat "$name.out"
   [ $rc -eq 0 ] || fail "$name: exit code $rc"
}
# Width, height and number of colours of a PNG (8-bit RGB, as cairo
# writes it)
pnginfo() {
   python3 -I - "$1" <<'EOF'
import sys, struct, zlib
d = open(sys.argv[1], 'rb').read()
assert d[:8] == b'\x89PNG\r\n\x1a\n'
i, idat = 8, b''
while i < len(d):
    n, t = struct.unpack('>I4s', d[i:i+8])
    if t == b'IHDR': w, h, depth, ctype = struct.unpack('>IIBB', d[i+8:i+18])
    if t == b'IDAT': idat += d[i+8:i+8+n]
    i += n + 12
bpp = {2: 3, 6: 4}[ctype]
raw, stride, prev, cols = zlib.decompress(idat), w * bpp, None, set()
for y in range(h):
    f, line = raw[y*(stride+1)], bytearray(raw[y*(stride+1)+1:(y+1)*(stride+1)])
    for x in range(stride):
        a = line[x-bpp] if x >= bpp else 0
        b = prev[x] if prev else 0
        c = prev[x-bpp] if prev and x >= bpp else 0
        if f == 1: line[x] = (line[x] + a) & 255
        elif f == 2: line[x] = (line[x] + b) & 255
        elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
        elif f == 4:
            p = a + b - c; pa, pb, pc = abs(p-a), abs(p-b), abs(p-c)
            line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
    cols.update(bytes(line[x:x+3]) for x in range(0, stride, bpp))
    prev = line
print(w, h, len(cols))
EOF
}

# ---- Convert: its dialog, Convert then Cancel
mkdir conv && cp "$PDB" conv/test.pdb && cd conv || exit 1
cat > convert.txt <<'EOF'
shots .
entry 0 test.pdb
dialog apply
dialog cancel
EOF
run convert "$BIN/convert"
grep -qx 'DIALOG: MoG File Creation Utility. V1.02 -> Apply' convert.out ||
   fail "Convert's Convert"
[ "$(head -1 test.mog)" = "VERSION 2.0" ] &&
   [ "$(sed -n 2p test.mog | tr -d ' ')" = 119 ] || fail "test.mog not written"
mv test.mog all.mog
# OK converts too, as the file has not been converted since
cat > convert2.txt <<'EOF'
entry 0 test.pdb
dialog ok
EOF
run convert2 "$BIN/convert"
cmp -s test.mog all.mog || fail "Convert's OK"
cd ..

# ---- UnConvert: OK converts the MoG file back to PDB
mkdir unconv && cp conv/all.mog unconv/test.mog && cd unconv || exit 1
cat > unconvert.txt <<'EOF'
entry 0 test.mog
dialog ok
EOF
run unconvert "$BIN/unconvert"
[ "$(grep -c '^ATOM' test.pdb)" = 119 ] || fail "test.pdb not written"
cd ..

# ---- MoGLi's Project > Open, Save and Save As > PDB/CSSR File (the
# same conversion code):
# PDB in, PDB and CSSR out, the same files as convert then unconvert
mkdir mog && cp "$PDB" mog/test.pdb && cd mog || exit 1
mkdir tools && cp test.pdb tools/ && cp test.pdb test.ent
(cd tools && "$BIN/convert" -q -p test.pdb && cp test.mog s.mog &&
 "$BIN/unconvert" -q -p test.mog && "$BIN/unconvert" -q -s s.mog) ||
   fail "convert/unconvert -q"
cat > mog.txt <<'EOF'
file test.pdb
menu Project/Open/PDB File
file out.pdb
menu Project/Save As/PDB File
file out.cssr
menu Project/Save/CSSR File
file out.cssr
menu Project/Open/CSSR File
file again.pdb
menu Project/Save As/PDB File
file test.ent
menu Project/Open/PDB File
menu Project/Save/PDB File
file ent.mog
menu Project/Save As/MoG File
answer ok
close
EOF
run mog "$BIN/mogli"
grep -qx 'FILE: Read PDB File -> test.pdb' mog.out    || fail "MoGLi open PDB"
grep -qx 'FILE: Read CSSR File -> out.cssr' mog.out   || fail "MoGLi open CSSR"
grep -q '^MESSAGE: File does not have' mog.out && fail "extension asked"
# Save > PDB File: no file chooser, the name Save As last gave
[ "$(grep -c '^FILE: Write PDB File' mog.out)" = 2 ] || fail "Save asked"
cmp -s again.pdb out.pdb        || fail "MoGLi's .ent file (Save)"
grep -qx 'FILE: Write MOG File -> ent.mog' mog.out    || fail "Save As MoG"
[ "$(head -1 ent.mog)" = "VERSION 2.0" ] &&
   [ "$(sed -n 2p ent.mog | tr -d ' ')" = 119 ] || fail "ent.mog"
cmp -s out.pdb tools/test.pdb   || fail "MoGLi's PDB is not unconvert's"
cmp -s out.cssr tools/s.cssr    || fail "MoGLi's CSSR is not unconvert's"
# Through CSSR and back: the same atoms and coordinates
atoms() { grep -E '^(ATOM|HETATM)' "$1" | cut -c13-16,31-54; }
[ "$(atoms again.pdb)" = "$(atoms test.pdb)" ] || fail "CSSR round trip"
ls "${TMPDIR:-/tmp}"/mog-*.mog 2>/dev/null && fail "temporary files left"
cd ..

# ---- Atoms with no position (an x, y or z over 9998.0, as 9999.000)
# are left out of every conversion, both ways, as if not there
mkdir far && cd far || exit 1
python3 -I - "$PDB" <<'EOF'
import sys
lines = open(sys.argv[1]).read().splitlines(True)
idx = [i for i, l in enumerate(lines) if l.startswith(('ATOM', 'HETATM'))]
# x of the first atom, y of the middle one, z of the last
far = {idx[0]: 0, idx[len(idx) // 2]: 1, idx[-1]: 2}
with open('far.pdb', 'w') as f, open('cut.pdb', 'w') as c:
    for i, l in enumerate(lines):
        if i in far:
            k = 30 + 8 * far[i]
            f.write(l[:k] + '9999.000' + l[k + 8:])
        else:
            f.write(l)
            c.write(l)
EOF
bonds() { python3 -I "$(dirname "$0")/bonds.py" "$1"; }
mogs() { cp "$1" "$2" && "$BIN/unconvert" -q "$3" "$2"; }
# PDB -> MoG: as if the atoms were not in the file
"$BIN/convert" -q -p far.pdb && "$BIN/convert" -q -p cut.pdb ||
   fail "convert -q far.pdb"
cmp -s far.mog cut.mog || fail "PDB -> MoG with far atoms"
# A MoG file with its 4th atom's x 9999.000 (as MoGLi writes it)
python3 -I - <<'EOF'
l = open('cut.mog').read().splitlines(True)
i = 6 if l[0].startswith('VERSION') else 5
l[i] = '9999.000' + l[i][8:]
open('farm.mog', 'w').writelines(l)
EOF
# (its name and position: drop; gone leaves it and its bonds out)
drop=$(bonds cut.mog | sed -n 4p | cut -c6-)
gone() { grep -vF "$drop"; }
[ -n "$drop" ] || fail "no 4th atom"
# MoG -> PDB and CSSR: the same atoms (and bonds) but that one
mogs farm.mog farmp.mog -p && mogs cut.mog cutp.mog -p &&
   mogs farm.mog farms.mog -s && mogs cut.mog cuts.mog -s ||
   fail "unconvert -q"
grep -q 9999 farmp.pdb farms.cssr && fail "far atom written"
[ "$(grep -c '^ATOM' farmp.pdb)" = $(( $(grep -c '^ATOM' cutp.pdb) - 1 )) ] ||
   fail "MoG -> PDB with a far atom"
[ "$(bonds farms.cssr)" = "$(bonds cuts.cssr | gone)" ] ||
   fail "MoG -> CSSR with a far atom"
# CSSR -> MoG: the 4th atom's x 9999.00000
python3 -I - <<'EOF'
l = open('cuts.cssr').read().splitlines(True)
f = l[7].split(None, 2)
l[7] = l[7].replace(f[2][:8], '9999.000', 1)
open('farc.cssr', 'w').writelines(l)
EOF
cp cuts.cssr cutc.cssr
"$BIN/convert" -q -s farc.cssr && "$BIN/convert" -q -s cutc.cssr ||
   fail "convert -q -s"
[ "$(bonds farc.mog)" = "$(bonds cutc.mog | gone)" ] ||
   fail "CSSR -> MoG with a far atom"
# MoGLi's Open and Save As do the same
cat > farmog.txt <<'EOF'
file far.pdb
menu Project/Open/PDB File
file fromfar.pdb
menu Project/Save As/PDB File
file cut.pdb
menu Project/Open/PDB File
file fromcut.pdb
menu Project/Save As/PDB File
file farm.mog
menu Project/Open/MoG File
file mog.cssr
menu Project/Save As/CSSR File
answer ok
close
EOF
run farmog "$BIN/mogli"
cmp -s fromfar.pdb fromcut.pdb || fail "MoGLi: Open PDB with far atoms"
cmp -s mog.cssr farms.cssr || fail "MoGLi: Save As CSSR with a far atom"
cd ..

# ---- mogli FILE: read at the start, as its extension says; the same
# molecule as Project > Open gives
mkdir cmdline && cd cmdline || exit 1
cp ../far/cut.pdb p.pdb && cp ../far/cut.pdb E.ENT &&
   cp ../far/cuts.cssr c.cssr && cp ../far/cut.mog m.mog &&
   cp ../far/cut.pdb x.xyz || fail "cmdline files"
"$BIN/mogli" --help | grep -q '^Usage: mogli \[FILE\]' || fail "mogli --help"
"$BIN/mogli" -x 2>/dev/null && fail "mogli -x accepted"
"$BIN/mogli" a.mog b.mog 2>/dev/null && fail "mogli with two files"
printf 'file %s\nmenu Project/Save As/MoG File\nanswer ok\nclose\n' \
   arg.mog > save.txt
for f in m.mog:MoG p.pdb:PDB E.ENT:PDB c.cssr:CSSR; do
   file=${f%%:*} type=${f#*:}
   rm -f arg.mog
   run save "$BIN/mogli" "$file"
   mv arg.mog "$file.arg.mog" 2>/dev/null || fail "mogli $file read nothing"
   printf 'file %s\nmenu Project/Open/%s File\nfile arg.mog\nmenu Project/Save As/MoG File\nanswer ok\nclose\n' \
      "$file" "$type" > open.txt
   run open "$BIN/mogli"
   cmp -s arg.mog "$file.arg.mog" || fail "mogli $file differs from Open"
done
printf 'answer ok\nclose\n' > quit.txt
run quit "$BIN/mogli" x.xyz
grep -q '^MESSAGE: Unknown file type' quit.out || fail "mogli x.xyz"
run quit "$BIN/mogli" missing.mog
grep -q '^MESSAGE: Unable to open file' quit.out || fail "mogli missing.mog"
cd ..

# ---- MoG files, version 2: a first line "VERSION 2.0" and 8
# connection columns (version 1, the old format: no VERSION line, 4).
# Written by default (convert -o, or Write As in Convert's window, writes
# version 1); MoGLi, UnConvert and CPK read both
mkdir mog2 && cd mog2 || exit 1
python3 -I - <<'EOF'
import math
# SF6, sulphur with 6 bonds; and an atom with 9 neighbours, 1 too many
mols = {'sf6': [('S', 0, 0, 0)] + [('F%d' % (i + 1),) + v for i, v in
        enumerate([(1.56, 0, 0), (-1.56, 0, 0), (0, 1.56, 0), (0, -1.56, 0),
                   (0, 0, 1.56), (0, 0, -1.56)])],
        'c9': [('C', 0, 0, 0)] + [('X%d' % (i + 1), 1.5 * math.cos(i * 0.7),
                                   1.5 * math.sin(i * 0.7), 0) for i in range(9)]}
for name, atoms in mols.items():
    with open(name + '.pdb', 'w') as f:
        for i, (n, x, y, z) in enumerate(atoms):
            f.write('HETATM%5d  %-3s MOL A   1    %8.3f%8.3f%8.3f  1.00  0.00\n'
                    % (i + 1, n, x, y, z))
EOF
cp sf6.pdb sf6o.pdb && cp sf6.pdb sf6d.pdb && cp sf6.pdb sf6e.pdb ||
   fail "mog2 files"
"$BIN/convert" -q -p sf6.pdb 2> conv.err &&
   "$BIN/convert" -q -o -p sf6o.pdb 2> convo.err &&
   "$BIN/convert" -q -p c9.pdb 2> c9.err || fail "convert -q"
[ "$(head -1 sf6.mog)" = "VERSION 2.0" ] || fail "sf6.mog: not version 2"
[ "$(sed -n 4p sf6.mog | cut -c25-64)" = \
  "    1    2    3    4    5    6    0    0" ] || fail "SF6: S's 6 bonds"
[ -s conv.err ] && fail "SF6, version 2: $(cat conv.err)"
[ "$(sed -n 3p sf6o.mog | cut -c25-)" = "    1    2    3    4 S    MOL     1 A" ] ||
   fail "SF6, convert -o: not version 1 with S's first 4 bonds"
[ "$(grep -c 'Too many connections!' convo.err)" = 2 ] ||
   fail "SF6, convert -o: 2 too many connections"
[ "$(sed -n 4p c9.mog | cut -c25-64)" = \
  "    1    2    3    4    5    6    7    8" ] || fail "9 bonds: the first 8"
[ "$(grep -c 'Too many connections!' c9.err)" = 1 ] ||
   fail "9 bonds: 1 too many connections"
# Convert's window: Write As (its third choice) MoG 2, or MoG 1
printf 'entry 0 sf6d.pdb\nchoice 2 1\ndialog apply\ndialog cancel\n' > convd.txt
run convd "$BIN/convert"
cmp -s sf6d.mog sf6o.mog || fail "Convert's Write As MoG 1"
printf 'entry 0 sf6e.pdb\ndialog apply\ndialog cancel\n' > conve.txt
run conve "$BIN/convert"
cmp -s sf6e.mog sf6.mog || fail "Convert's window: not version 2"
# UnConvert: both versions; all 6 bonds in CSSR, and back
mogs sf6.mog p2.mog -p && mogs sf6o.mog p1.mog -p && mogs sf6.mog s.mog -s ||
   fail "unconvert -q"
cmp -s p2.pdb p1.pdb || fail "PDB from version 2 != from version 1"
[ "$(bonds s.cssr)" = "$(bonds sf6.mog)" ] || fail "MoG 2 -> CSSR bonds"
[ "$(bonds s.cssr | grep -c '^BOND')" = 6 ] || fail "SF6: not 6 bonds"
rm s.mog && "$BIN/convert" -q -s s.cssr || fail "convert -q -s"
[ "$(bonds s.mog)" = "$(bonds sf6.mog)" ] || fail "CSSR -> MoG 2 bonds"
# Version 2 as first written, "VERSION mog2": read as "VERSION 2.0"
sed '1s/^VERSION 2.0$/VERSION mog2/' sf6.mog > old2.mog
[ "$(head -1 old2.mog)" = "VERSION mog2" ] || fail "old2.mog not made"
mogs old2.mog p3.mog -p || fail "unconvert VERSION mog2"
cmp -s p3.pdb p2.pdb || fail "PDB from VERSION mog2 != from VERSION 2.0"
# MoGLi: reads both, writes version 2 (as it read it), and PDB and CSSR
# through UnConvert
cat > mog.txt <<'EOF'
file sf6.mog
menu Project/Open/MoG File
file out2.mog
menu Project/Save As/MoG File
answer ok
file out.cssr
menu Project/Save As/CSSR File
answer ok
file sf6o.mog
menu Project/Open/MoG File
file out1.mog
menu Project/Save As/MoG File
answer ok
file old2.mog
menu Project/Open/MoG File
file out3.mog
menu Project/Save As/MoG File
answer ok
close
EOF
run mog "$BIN/mogli"
cmp -s out2.mog sf6.mog || fail "MoGLi: version 2 saved differently"
cmp -s out3.mog sf6.mog || fail "MoGLi: VERSION mog2 not read as 2.0"
[ "$(head -1 out1.mog)" = "VERSION 2.0" ] || fail "MoGLi: saved version 1"
python3 -I "$(dirname "$0")/mog1.py" out1.mog | cmp -s sf6o.mog - ||
   fail "MoGLi: version 1 saved differently"
[ "$(bonds out.cssr)" = "$(bonds sf6.mog)" ] || fail "MoG 2 -> CSSR in MoGLi"
# A version not known
printf 'VERSION 9.0\n    1\n   0.000   0.000   0.000   0.000   0.000   0.000\n   0.000   0.000   0.000    0    0    0    0    0    0    0    0 C    MOL     1 A\n' > bad.mog
printf 'answer ok\nclose\n' > quit.txt
run quit "$BIN/mogli" bad.mog
grep -qx 'MESSAGE: Unknown MoG file version -> OK' quit.out || fail "mogli bad.mog"
"$BIN/unconvert" -q -p bad.mog 2> bad.err
grep -q 'Unknown MoG file version' bad.err && [ ! -e bad.pdb ] ||
   fail "unconvert bad.mog"
# CPK: the same picture from either version
for v in sf6 sf6o; do
   printf 'MOG %s.mog\nSIZE 4\nPREVIEW\n' $v > $v.cpk
   printf 'image %s.png\nimageclick\n' $v > cpk$v.txt
   run cpk$v "$BIN/cpk" $v.cpk
done
read -r w h c < <(pnginfo sf6.png)
[ "$c" -gt 2 ] || fail "CPK: SF6 not drawn ($c colours)"
cmp -s sf6.png sf6o.png || fail "CPK: version 2 drawn differently"
cd ..

# ---- convert's count line (a MoG file's first after VERSION): the
# atoms written, for every selection (it was all the file's atoms for
# -h, -b and -m: a bug fix in the original code)
mkdir count && cp "$PDB" count/test.pdb && cd count || exit 1
for o in a h c b m; do
   cp test.pdb t.pdb && "$BIN/convert" -q -$o -r -p t.pdb || fail "convert -$o"
   [ "$(sed -n 2p t.mog | tr -d ' ')" = "$(bonds t.mog | grep -c '^ATOM')" ] ||
      fail "convert -$o: count line $(sed -n 2p t.mog)"
done
cd ..

# ---- convert bonds atoms up to 1.9A apart (a bug fix in the original
# code: it was 1.818A): 1.85A bonded, 1.95A not
mkdir cutoff && cd cutoff || exit 1
printf 'HETATM%5d  %-3s MOL A   1    %8.3f%8.3f%8.3f  1.00  0.00\n' \
   1 C1 0 0 0  2 C2 1.85 0 0  3 C3 3.80 0 0 > d.pdb
"$BIN/convert" -q -p d.pdb || fail "convert -q d.pdb"
[ "$(bonds d.mog | grep '^BOND' | tr -s ' ')" = \
  "BOND C1 0.00 0.00 0.00 | C2 1.85 0.00 0.00" ] || fail "1.9A bond cutoff"
# C-alphas (-c) are bonded along a chain only up to 5A apart (a bug fix
# in the original code: there was no limit): 3.8A bonded, 6A not
printf 'ATOM  %5d  CA  ALA A%4d    %8.3f%8.3f%8.3f  1.00  0.00\n' \
   1 1 0 0 0  2 2 3.8 0 0  3 3 9.8 0 0 > ca.pdb
"$BIN/convert" -q -c -r -p ca.pdb || fail "convert -q -c ca.pdb"
[ "$(bonds ca.mog | grep '^BOND' | tr -s ' ')" = \
  "BOND CA 0.00 0.00 0.00 | CA 3.80 0.00 0.00" ] || fail "5A CA-CA cutoff"
cd ..

# ---- Display > Atom Selection: the molecule as Convert's -c, -b and
# -m would make it (atoms and bonds), as a tick; files still written
# whole; the view carried from one to another
mkdir atomsel && cp "$PDB" atomsel/test.pdb && cd atomsel || exit 1
for o in c:CA b:N,\ CA,\ C m:N,\ CA,\ C,\ O; do
   cp test.pdb t.pdb && "$BIN/convert" -q -${o%%:*} -r -p t.pdb ||
      fail "convert -${o%%:*}"
   echo "SELECTION: ${o#*:} atoms, $(bonds t.mog | grep -c '^ATOM') atoms, $(bonds t.mog | grep -c '^BOND') bonds"
done > want.txt
"$BIN/convert" -q -p test.pdb && mv test.mog conv.mog || fail "convert -p"
cp conv.mog mog.mog
"$BIN/convert" -q -s test.pdb 2>/dev/null; "$BIN/unconvert" -q -s conv.mog ||
   fail "unconvert -s"
cat > sel.txt <<'EOF'
file test.pdb
menu Project/Open/PDB File
png all.png
menu Display/Atom Selection/CA atoms
png ca.png
menus
file sel.mog
menu Project/Save As/MoG File
answer ok
menu Display/Atom Selection/N, CA, C atoms
menu Display/Atom Selection/N, CA, C, O atoms
menu Display/Atom Selection/CA atoms
button 1 10
button 4 6
menu Display/Atom Selection/N, CA, C atoms
button 9 3
menu Display/Atom Selection/All atoms
png back.png
menus
menu Display/Atom Selection/CA atoms
file mog.mog
menu Project/Open/MoG File
file conv.cssr
menu Project/Open/CSSR File
menus
close
EOF
run sel "$BIN/mogli"
grep '^SELECTION: [CN]' sel.out | head -3 > got.txt
command diff want.txt got.txt || fail "Atom Selection: not Convert's"
grep -A2 'SELECTION: All atoms, 119 atoms' sel.out | head -1 | grep -q . ||
   fail "Atom Selection: All atoms"
# its four ticks, one at a time; Modify greyed while fewer are shown
menus=$(grep '^MENU: \(Display/Atom Selection\|Modify\)/' sel.out |
   grep -v '/Hydrogens')                  # (a tick of its own: mog_gtk)
[ "$(echo "$menus" | sed -n 2p)" = "MENU: Display/Atom Selection/CA atoms [x]" ] &&
   [ "$(echo "$menus" | grep -c '\[x\]')" = 3 ] || fail "Atom Selection ticks"
[ "$(echo "$menus" | sed -n 1,11p | grep -c '(off)')" = 6 ] &&
   [ "$(echo "$menus" | sed -n 12,22p | grep -c '(off)')" = 0 ] ||
   fail "Modify greyed only with fewer atoms"
# a MoG file has them too, and keeps the choice; a CSSR file none
grep -q '^SELECTION: CA atoms, 17 atoms' <(sed -n '/Read MOG File -> mog.mog/,$p' sel.out) ||
   fail "Atom Selection: MoG file"
echo "$menus" | sed -n 23,33p | grep -q 'CA atoms \[ \] (off)' &&
   echo "$menus" | sed -n 23,33p | grep -q 'All atoms \[x\]$' || fail "CSSR file"
cmp -s sel.mog conv.mog || fail "Save As with CA atoms shown: not all"
! cmp -s all.png ca.png || fail "CA atoms drawn as all"
# the same turns and moves made with all atoms shown: the same picture
cat > direct.txt <<'EOF'
file test.pdb
menu Project/Open/PDB File
button 1 10
button 4 6
button 9 3
png direct.png
close
EOF
run direct "$BIN/mogli"
cmp -s back.png direct.png || fail "the view, carried back to all atoms"
cd ..

# ---- Display > Waters: on at first; off, waters (residues HOH, OH2,
# OHH, DOD, OD2, ODD, WAT) are not drawn or plotted. One of each, inside
# the protein's extent (so the scaling is the same) and away from its
# atoms: with Waters off, the picture is the protein's alone
mkdir waters && cp "$PDB" waters/prot.pdb && cd waters || exit 1
python3 -I - <<'EOF'
import itertools
atoms = [l for l in open('prot.pdb') if l.startswith(('ATOM', 'HETATM'))]
xyz = [tuple(float(l[k:k+8]) for k in (30, 38, 46)) for l in atoms]
lo = [min(c[i] for c in xyz) for i in range(3)]
hi = [max(c[i] for c in xyz) for i in range(3)]
free = []
for f in itertools.product(*[[0.1 * k for k in range(1, 10)]] * 3):
    p = [lo[i] + f[i] * (hi[i] - lo[i]) for i in range(3)]
    if all(sum((p[i] - c[i]) ** 2 for i in range(3)) > 9 for c in xyz) and \
       all(sum((p[i] - q[i]) ** 2 for i in range(3)) > 9 for q in free):
        free.append(p)
names = ['HOH', 'OH2', 'OHH', 'DOD', 'OD2', 'ODD', 'WAT']
assert len(free) >= len(names), len(free)
with open('wat.pdb', 'w') as f:
    f.writelines(atoms)
    for i, n in enumerate(names):
        f.write('HETATM%5d  O   %3s W %3d    %8.3f%8.3f%8.3f  1.00  0.00\n'
                % (900 + i, n, 500 + i, *free[i]))
EOF
cat > wat.txt <<'EOF'
file wat.pdb
menu Project/Open/PDB File
menus
png on.png
file on.ps
menu Project/Plot/PostScript
menu Display/Waters
menus
png off.png
file off.ps
menu Project/Plot/PostScript
menu Display/Waters
png back.png
close
EOF
run wat "$BIN/mogli"
printf 'file prot.pdb\nmenu Project/Open/PDB File\npng prot.png\nclose\n' > prot.txt
run prot "$BIN/mogli"
[ "$(grep '^MENU: Display/Waters' wat.out | tr '\n' ' ')" = \
  "MENU: Display/Waters [x] MENU: Display/Waters [ ] " ] ||
   fail "Waters: on at first, then off"
! cmp -s on.png off.png  || fail "Waters off: still drawn"
cmp -s off.png prot.png  || fail "Waters off: not the protein alone"
cmp -s on.png back.png   || fail "Waters back on: not as before"
[ "$(wc -l < off.ps)" -lt "$(wc -l < on.ps)" ] ||
   fail "Waters off: still in the PostScript plot"
cd ..

# ---- CPK with a command file: it previews, the picture is clicked away
mkdir cpk && cp "$PDB" cpk/test.pdb && cd cpk || exit 1
printf 'PDB test.pdb\nSIZE 4\nPREVIEW\n' > test.cpk
cat > batch.txt <<'EOF'
image batch.png
imageclick
EOF
run batch "$BIN/cpk" test.cpk
read -r w h c < <(pnginfo batch.png)
[ "$w $h" = "160 128" ] && [ "$c" -gt 4 ] || fail "batch preview: $w $h $c"

# CPK, as MoGLi: Ctrl-Q quits at once; the window's close button asks.
# (Before the run below: after it, broadwayd fails when the next
# program connects, "client_free: assertion failed", a broadwayd bug)
printf 'menus\nkey <Control>q\nquit 3\n' > cpkq.txt
run cpkq "$BIN/cpk"
grep -q 'Are you sure' cpkq.out && fail "cpk: Ctrl-Q asked"
printf 'answer cancel\nclose\nanswer ok\nclose\nquit 3\n' > cpkc.txt
run cpkc "$BIN/cpk"
grep -qx 'MESSAGE: Quit-Are you sure? -> Cancel' cpkc.out &&
   grep -qx 'MESSAGE: Quit-Are you sure? -> OK' cpkc.out ||
   fail "cpk: the close button did not ask"

# ---- CPK from its menus: load, settings, preview, ray trace, save
cat > cpk.txt <<'EOF'
shots .
file test.pdb
menu Structure/Load/PDB
menu Display/Size/Quarter
entry 0 0.2
entry 1 0.4
entry 2 0.6
menu Attributes/Background
dialog 11
menu Attributes/Lights
menu Attributes/Ambient Light
menu Project/About
menu Project/Preview
image preview.png
menu Display/Mode/RT
menu Project/Render
image render.png
imageshot window.png
menus
file out.png
menu Project/Export/PNG Picture
file out.jpg
menu Project/Export/JPEG Picture
file out.iff
menu Project/Export/IFF Picture
menu Project/Remove Image
menu Project/Quit
EOF
run cpk "$BIN/cpk"
grep -q '^INFO: Structure: test.pdb' cpk.out          || fail "structure"
grep -qx 'INFO: Size: Quarter' cpk.out                || fail "size"
grep -qx 'INFO: Background: R: 0.200 G: 0.400 B: 0.600' cpk.out ||
   fail "background"
grep -qx 'DIALOG: Define Lights -> Next' cpk.out      || fail "lights"
grep -qx 'INFO: Number of lights: 2' cpk.out          || fail "new light"
grep -qx 'MENU: Project/Export/PNG Picture' cpk.out   || fail "Export menu"
for f in png:png jpeg:jpg iff:iff; do
   grep -qx "EXPORT: ${f%:*} out.${f#*:} -> OK" cpk.out || fail "export $f"
done
[ "$(head -c 3 out.jpg | od -An -tx1 | tr -d ' ')" = ffd8ff ] || fail "JPEG"
# IFF: FORM....ILBMBMHD, 160 x 128, 24 planes; BODY 20 bytes a plane row
python3 -I - out.iff <<'EOF' || fail "IFF"
import sys, struct
d = open(sys.argv[1], 'rb').read()
assert d[:4] == b'FORM' and d[8:16] == b'ILBMBMHD', d[:16]
assert struct.unpack('>I', d[4:8])[0] == len(d) - 8
w, h = struct.unpack('>HH', d[20:24]); planes = d[28]
assert (w, h, planes) == (160, 128, 24), (w, h, planes)
i = d.index(b'BODY')
assert struct.unpack('>I', d[i+4:i+8])[0] == 20 * 24 * 128
EOF
read -r w h c < <(pnginfo render.png)
[ "$w $h" = "160 128" ] && [ "$c" -gt 64 ] || fail "render: $w $h $c"
cmp -s render.png out.png                             || fail "saved picture"
read -r w h c < <(pnginfo preview.png)
[ "$c" -gt 4 ] || fail "preview: $w $h $c"
grep -q 'Are you sure' cpk.out && fail "cpk: Project > Quit asked"
echo "PASS"
