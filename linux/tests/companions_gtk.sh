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
# MoG's preferences here, not the user's
export MOG_GTK_PREFS=$WORK/config/mog/preferences
mkdir -m 700 run

# A free broadway display (each also takes HTTP port 8080 + n)
bw=
for n in $(seq 41 79); do
   broadwayd ":$n" >/dev/null 2>&1 &
   bw=$!
   sleep 0.5
   if kill -0 "$bw" 2>/dev/null; then break; fi
   bw=
done
[ -n "$bw" ] || { echo "cannot start broadwayd"; exit 1; }
trap 'kill $bw 2>/dev/null' EXIT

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
[ "$(head -1 test.mog | tr -d ' ')" = 119 ] || fail "test.mog not written"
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

# ---- MoG's Project > Open, Save and Save As > PDB/CSSR File (the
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
run mog "$BIN/mog"
grep -qx 'FILE: Read PDB File -> test.pdb' mog.out    || fail "MoG open PDB"
grep -qx 'FILE: Read CSSR File -> out.cssr' mog.out   || fail "MoG open CSSR"
grep -q '^MESSAGE: File does not have' mog.out && fail "extension asked"
# Save > PDB File: no file chooser, the name Save As last gave
[ "$(grep -c '^FILE: Write PDB File' mog.out)" = 2 ] || fail "Save asked"
cmp -s again.pdb out.pdb        || fail "MoG's .ent file (Save)"
grep -qx 'FILE: Write MOG File -> ent.mog' mog.out    || fail "Save As MoG"
[ "$(head -1 ent.mog | tr -d ' ')" = 119 ] || fail "ent.mog"
cmp -s out.pdb tools/test.pdb   || fail "MoG's PDB is not unconvert's"
cmp -s out.cssr tools/s.cssr    || fail "MoG's CSSR is not unconvert's"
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
# A MoG file with its 4th atom's x 9999.000 (as MoG writes it)
python3 -I - <<'EOF'
l = open('cut.mog').read().splitlines(True)
l[5] = '9999.000' + l[5][8:]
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
# MoG's Open and Save As do the same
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
run farmog "$BIN/mog"
cmp -s fromfar.pdb fromcut.pdb || fail "MoG: Open PDB with far atoms"
cmp -s mog.cssr farms.cssr || fail "MoG: Save As CSSR with a far atom"
cd ..

# ---- mog FILE: read at the start, as its extension says; the same
# molecule as Project > Open gives
mkdir cmdline && cd cmdline || exit 1
cp ../far/cut.pdb p.pdb && cp ../far/cut.pdb E.ENT &&
   cp ../far/cuts.cssr c.cssr && cp ../far/cut.mog m.mog &&
   cp ../far/cut.pdb x.xyz || fail "cmdline files"
"$BIN/mog" --help | grep -q '^Usage: mog \[FILE\]' || fail "mog --help"
"$BIN/mog" -x 2>/dev/null && fail "mog -x accepted"
"$BIN/mog" a.mog b.mog 2>/dev/null && fail "mog with two files"
printf 'file %s\nmenu Project/Save As/MoG File\nanswer ok\nclose\n' \
   arg.mog > save.txt
for f in m.mog:MoG p.pdb:PDB E.ENT:PDB c.cssr:CSSR; do
   file=${f%%:*} type=${f#*:}
   rm -f arg.mog
   run save "$BIN/mog" "$file"
   mv arg.mog "$file.arg.mog" 2>/dev/null || fail "mog $file read nothing"
   printf 'file %s\nmenu Project/Open/%s File\nfile arg.mog\nmenu Project/Save As/MoG File\nanswer ok\nclose\n' \
      "$file" "$type" > open.txt
   run open "$BIN/mog"
   cmp -s arg.mog "$file.arg.mog" || fail "mog $file differs from Open"
done
printf 'answer ok\nclose\n' > quit.txt
run quit "$BIN/mog" x.xyz
grep -q '^MESSAGE: Unknown file type' quit.out || fail "mog x.xyz"
run quit "$BIN/mog" missing.mog
grep -q '^MESSAGE: Unable to open file' quit.out || fail "mog missing.mog"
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
answer ok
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
echo "PASS"
