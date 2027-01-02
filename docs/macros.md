# MoGLi commands, macros and Lua

MoGLi reads commands, one to a line, from:

- the preferences file (`~/.config/mogli/preferences`, written by
  File > Preferences) and `./mog.def`, when it starts;
- macros (the Macros menu), colour files (`.col`) among them: Macros >
  Run reads one (Render > Read Colour File did, before 31.12.26).

A line is a keyword and its parameters, separated by spaces. A line
starting with `!` is a comment. A keyword may be shortened, as long as
what is left matches only one keyword (`DEPTH` for `DEPTHCUE`, but
not `ROT`, which could be `ROTSTEP` or `ROTATE`). A keyword given in
full is that keyword, though it begins another (`LABEL`, not
`LABELS`; `AMBIENT`, not `AMBIENTLIGHT`). Case does not matter. A
parameter with spaces in it is put in quotes (`"File name.pdb"`).

Colours are `#RRGGBB` (`#FF0000` is red). An axis is `X`, `Y` or `Z`
(in either case). `+` on an axis is the way the panel's `+` button for
it goes.

A residue is its chain, number and insertion code: `24`, `L24`,
`L24A`, `1.24A` (a chain that is a digit is followed by a point). A
chain's case matters (`L` and `l` are two chains), and a residue
given with no chain is one with no chain. An atom is its residue and
its name: `L24:CA`, `24:N`, `1.24A:CB` (the name in either case);
or its number, `#n`: the nth atom shown, in the file's order (`#1` is
the first), as session files name them.

## Macros

A macro is a file of these commands, or a Lua program (below). Its
name ends `.def`, `.mog`, `.mogli` or `.col` (commands) or `.lua`
(Lua). Macros are kept in `~/.config/mogli/macros/`.

- **Macros > Setup** lists the macros, each with a check box.
  Double-click one to run it. **Add Macro** copies a file into the
  macros' directory. **Delete Macro** deletes those ticked. **Add to
  Menu** puts those ticked (one to five) at the end of the Macros
  menu, labelled with their names without the extension, in place of
  those there before. **Assign** makes the one ticked the default
  macro, shown in bold, which **Ctrl+M** runs.
- **Macros > Run** runs a macro file from anywhere.

In the directory, the symbolic links `m1` to `m5` are the menu's
macros and `default` is Ctrl+M's.

The display is drawn again when a macro ends.

## The commands

The **Lua** column is the same command in a Lua macro.

### Moving the molecule

These move the molecule (the group, in Move Group mode). With no
molecule they do nothing.

| Command | Lua | |
|---|---|---|
| `ROTATE axis degrees` | `mog.rotate("y", 30)` | Turn at once by so many degrees |
| `TRANSLATE axis step` | `mog.translate("x", 1.5)` | Move at once by so many Angstroms |
| `ZOOM percent` | `mog.zoom(10)` | Zoom at once: so many percent bigger (`-10`: smaller) |
| `ANIMROTATE axis degrees` | `mog.animrotate("y", 90)` | Turn by so many degrees, frame by frame |
| `ANIMTRANSLATE axis step` | `mog.animtranslate("x", 5)` | Move by so many Angstroms, frame by frame |
| `ANIMZOOM IN\|OUT scale` | `mog.animzoom("in", 2)` | Zoom, frame by frame, until so many times bigger (`IN`) or smaller (`OUT`) |
| `SLAB depth` | `mog.slab(5)` | Clip at once to a slab so many Angstroms either side of the display's centre (`0`: none) |
| `ANIMSLAB depth` | `mog.animslab(5)` | The same, frame by frame |
| `CLIP width height` | `mog.clip(8, 6)` | The panel's Clip: clip at once to so many Angstroms either side of the display's centre across (`width`) and up (`height`) (`0`: none that way) |
| `ANIMCLIP width height` | `mog.animclip(8, 6)` | The same, frame by frame, both together |
| `RESETVIEW` | `mog.resetview()` | Display > Reset View: the orientation, zoom and position as when the molecule was read (styles, colours and slab unchanged; an error in Move Group or Torsion mode) |
| `SLEEP seconds` | `mog.sleep(0.5)` | Wait so many seconds (0.1 or more; an error below that); Escape stops the wait, and the macro |

`ROTATE`, `TRANSLATE`, `ZOOM`, `SLAB` and `CLIP` change the view in one step.
The `ANIM` commands make the same change, drawn as it goes, a step each
frame at the animation's speed (`ANIMSPEED`): equal steps, each no
larger than the panel's buttons make (`ROTSTEP`, `TRANSSTEP`,
`MAGSTEP`; for `ANIMSLAB`, as the Slab buttons' `-` and `+`, 0.9 times
as deep a frame). So `ANIMROTATE Y 90` with a `ROTSTEP` of 15 turns in
6 frames, at 10 frames a second taking 0.6 seconds, and ends where
`ROTATE Y 90` would. A negative angle or step goes the other way.
`ANIMZOOM IN 2` ends twice as big, `ANIMZOOM OUT 2` half the size. A
slab is no thinner than 0.5 Angstroms; `ANIMSLAB` from no slab starts
from the molecule's own depth, and `ANIMSLAB 0` goes out to it, then
to none. `CLIP` and `ANIMCLIP` are the same across and up, from the
molecule's own width and height, but take whole residues away: as soon
as any atom of a residue (an amino acid, a water, a ligand) is outside,
none of it is shown. A surface is cut straight.

### The view

| Command | Lua | |
|---|---|---|
| `DEPTHCUE` / `NODEPTHCUE` | `mog.depthcue(true)` / `mog.depthcue(false)` | Depth cueing on or off |
| `DIMMING percent` | `mog.dimming(50)` | How much depth cueing dims the farthest atoms |
| `DIMSTYLE GRADUAL\|STEP` | `mog.dimstyle("gradual")` | Dimming gradually, or in steps |
| `SHOWCOORDS` | `mog.showcoords(true)` | Calculate > Coordinates on (or off) |
| `BALLRADIUS radius` | `mog.ballradius(0.4)` | Ball and Stick's balls' radius (Angstroms, 0.1 to 1) |
| `STICKRADIUS radius` | `mog.stickradius(0.15)` | Ball and Stick's sticks' radius (Angstroms, 0 to 0.75; 0 is a pixel across) |
| `WIRERADIUS radius` | `mog.wireradius(0.1)` | Wireframe's sticks' radius (Angstroms, 0 to 0.75) |
| `BACKBONERADIUS radius` | `mog.backboneradius(0.3)` | A CA backbone's sticks' radius (Angstroms, 0 to 0.75): CA traces, and atoms shown as CA, N CA C or N CA C O alone |
| `HELIXRADIUS radius` | `mog.helixradius(2)` | The cartoon's helices' cylinders' radius (Angstroms, 0.5 to 3; 1.5 at first) |
| `STRANDWIDTH width` | `mog.strandwidth(4)` | The cartoon's strands' arrows' width (Angstroms, 1 to 6; 3 at first) |
| `STRANDTHICK thickness` | `mog.strandthick(0.8)` | Their thickness (Angstroms, 0.1 to 1.5; 0.5 at first) |
| `COILRADIUS radius` | `mog.coilradius(0.3)` | The cartoon's coil's tube's radius (Angstroms, 0.1 to 1; 0.4 at first) |
| `LOWERCOIL` / `NOLOWERCOIL` | `mog.lowercoil(true)` / `mog.lowercoil(false)` | The cartoon's less certain secondary structure assignments (lower case e, h, g and b) drawn as coil, or as strand, helix, helix and strand (as at first); Render > Settings' "Lower case e, h, g and b as coil" |
| `SHININESS percent` | `mog.shininess(70)` | Render > Settings' shininess: 0 (matt) to 100 (a bright, small highlight); 50 at first |
| `AMBIENTLIGHT percent` | `mog.ambientlight(40)` | Its ambient light: how bright the side away from the light is, 0 to 100; 25 at first |
| `LIGHTPOSITION right up` | `mog.lightposition(-22, 25)` | Its direct light's position: degrees to the right (negative: left) and up (negative: down), each -90 to 90; -22 and 25 at first |
| `MAXBOND length` | `mog.maxbond(4.0)` | The longest distance at which atoms are bonded (Angstroms) |
| `RENUMBER` / `NORENUMBER` | `mog.renumber(true)` / `(false)` | Number an added fragment's residues after the molecule's, or not |
| `ROTSTEP degrees` | `mog.rotstep(5)` | The Rotate buttons' step |
| `TRANSSTEP step` | `mog.transstep(1)` | The Translate buttons' step (Angstroms) |
| `MAGSTEP factor` | `mog.magstep(1.1)` | The Zoom buttons' step |
| `ANIMSPEED fps` | `mog.animspeed(30)` | Frames a second while a button is held |
| `ASPECT ratio` | `mog.aspect(1)` | The display's aspect ratio (at start-up only) |
| `DISPLAY width height` | `mog.display(800, 600)` | The display's size (at start-up only) |

### Colours

The colour of `ATOM`, `TYPE`, `ZONE` and `CHAIN` (and of `STYLE`,
below) may be `CPK`: each atom its element's colour, as Render >
Colour By > Atom Type gives it (the requesters' CPK colouring).

| Command | Lua | |
|---|---|---|
| `ATOM name colour` | `mog.atom("CA", "#FF0000")` | Colour atoms by name |
| `TYPE residue colour` | `mog.type("ALA", "#00FF00")` | Colour residues by name |
| `ZONE first last colour` | `mog.zone("L24", "L34", "#0000FF")` | Colour a range of residues (`24`, `L24`, `1.24A`: residue, chain and insertion code), both in one chain |
| `CHAIN chain colour` | `mog.chain("H", "CPK")` | Colour a chain |
| `COLOUR colour` | `mog.colour("#00FF00")` | The drawing colour (new atoms and bonds) |
| `BACKCOLOUR colour` | `mog.backcolour("#000000")` | The background |
| `LABELPEN colour` | `mog.labelpen("#FFFFFF")` | The labels' colour |

### Labels

| Command | Lua | |
|---|---|---|
| `LABELFONT font` | `mog.labelfont("Sans")` | The labels' font |
| `LABELSIZE size` | `mog.labelsize(12)` | The labels' size (points) |
| `HIDELABELS` / `NOHIDELABELS` | `mog.hidelabels(true)` / `mog.hidelabels(false)` | Each atom's label hidden while the atom is hidden behind another's sphere or a bond (as at first), or every label drawn over everything (Display > Labels > Style's "Hide labels of hidden atoms") |

### Plots (File > Plot)

The requester's settings hold for the next plot, the requester's or
`PLOT`'s; they may be given at start-up too.

| Command | Lua | |
|---|---|---|
| `PLOT format file` | `mog.plot("pdf", "view.pdf")` | Plot the display, as File > Plot's Plot: `PNG`, `PDF`, `PSCOLOUR` (PostScript), `PSBW` (black and white PostScript) or `HPGL` |
| `PAPER name orientation` | `mog.paper("A4", "landscape")` | The paper: `A3`, `A4`, `A5`, `B4`, `B5`, `Letter`, `Legal` or `Tabloid`, `PORTRAIT` or `LANDSCAPE` |
| `PAPERSIZE width height` | `mog.papersize(200, 150)` | A paper of this size (mm) |
| `MARGIN mm` | `mog.margin(10)` | The paper's margins |
| `PLOTFIT` / `NOPLOTFIT` | `mog.plotfit(true)` / `(false)` | The plot fitted to the paper, or the display's size |
| `ATOMOUTLINES` / `NOATOMOUTLINES` | `mog.atomoutlines(true)` / `(false)` | Black outlines round the atoms |
| `PLOTBACKGROUND` / `NOPLOTBACKGROUND` | `mog.plotbackground(true)` / `(false)` | The background colour in the plot, or none (white) |
| `PNGSIZE width height` | `mog.pngsize(1600, 1200)` | A PNG's pixels (1 to 10000 each way; `0 0`: the display's) |
| `SIZE width height` | `mog.size(6, 4)` | The plot's size in inches, as given (not fitted to the paper) |
| `OFFSET x y` | `mog.offset(1, 1)` | The plot's offset (inches) |
| `EPSF` | `mog.epsf(true)` | Encapsulated PostScript on (or off) |
| `OUTLINE` / `NOOUTLINE` | `mog.outline(true)` / `(false)` | An outline round the plot, or none |
| `CONVERT command` | `mog.convert("convert")` | The command that converts files to MoG format |

### CPK's settings (the Amiga's Space Fill > Run CPK)

CPK is to be replaced, and these commands with it. They set what the
Amiga's Space Fill > Run CPK used (its CPK Setup's settings); Ray Trace
> Run CPK is gone, so nothing uses them now. Ray Trace > QTree's
requester (whose Run and Save make the picture with qtree) is a new
one, and has no commands.

| Command | Lua | |
|---|---|---|
| `PREVIEW`, `SHADE`, `RAYTRACE` | `mog.preview(true)` ... | CPK's mode (`false` is an error: there is no "off") |
| `SHINY` / `MATT` | `mog.shiny(true)` / `mog.shiny(false)` | CPK's surface |
| `CPKSIZE FULL\|HALF\|QUARTER\|EIGHTH` | `mog.cpksize("half")` | CPK's picture's size |
| `BACKGROUND r g b` | `mog.background(0, 0, 0.2)` | CPK's background (0 to 1 each) |
| `AMBIENT r g b` | `mog.ambient(0.2, 0.2, 0.2)` | CPK's ambient light (0 to 1 each) |
| `YOFFSET n` | `mog.yoffset(0)` | CPK's picture's offset |
| `DISPOSE` / `NODISPOSE` | `mog.dispose(true)` / `(false)` | Delete CPK's data file when it is done, or keep it |

### The menus' items

These do what a menu item, or its requester, does, and are refused
where the item is greyed out (the File and Render menus in Move
Group or Torsion mode, for example) and at start-up. Where the item
asks for a file, the command's file is taken; where it asks "Are you
sure?", the answer is yes; where it waits for atoms to be clicked,
the command's atoms are taken. A wrong word, atom or number is an
error, and the item is not done.

| Command | Lua | |
|---|---|---|
| `OPENMOG file` | `mog.openmog("x.mog")` | File > Open Coordinates > MoG File |
| `OPENPDB file` / `OPENCSSR file` | `mog.openpdb("1yqv.pdb")` | File > Open Coordinates > PDB File, CSSR File |
| `ADDFRAGMENT file` | `mog.addfragment("x.mog")` | Modify > Add Fragment |
| `EXPORTPDB file` / `EXPORTCSSR file` | `mog.exportpdb("out.pdb")` | File > Export Coordinates > Save As > PDB File, CSSR File (an old file written over) |
| `RUN file` | `mog.run("colours.col")` | Macros > Run: a macro (commands or Lua) run, then this one goes on; 8 deep at most |
| `QUIT` | `mog.quit()` | File > Quit, at once |
| `LABELS ALL\|RESIDUES\|OFF` | `mog.labels("all")` | Display > Labels > All Atoms, All residues, Off |
| `LABEL atom` / `UNLABEL atom` | `mog.label("L24:CA")` | An atom's label on or off, as clicking it in Labels mode |
| `CENTRE atom` | `mog.centre("L24:CA")` | Display > Centre on atom |
| `RECENTRE` / `ORIENTATE` | `mog.recentre()` | Display > Recentre, Orientate |
| `SETVIEW nine numbers` | `mog.setview(1,0,0, 0,1,0, 0,0,1)` | Display > Set View: the rotation matrix, row by row |
| `RESULTSWINDOW` / `NORESULTSWINDOW` | `mog.resultswindow(true)` | Display > Window > Results open, or closed |
| `SEQUENCEWINDOW` / `NOSEQUENCEWINDOW` | `mog.sequencewindow(true)` | Display > Window > Sequence open, or closed |
| `DISTANCE atom atom` | `d = mog.distance("L24:CA", "L25:CA")` | Calculate > Distance (shown in the results; Lua's function returns it) |
| `ANGLE atom atom atom` | `a = mog.angle("1:CA", "2:CA", "3:CA")` | Calculate > Angle (degrees) |
| `TORSION atom atom atom atom` | `t = mog.torsion("1:N", "1:CA", "1:C", "2:N")` | Calculate > Torsion (degrees) |
| `SHOWVIEW` | `mog.showview()` | Calculate > View: the rotation matrix |
| `SETTORSION a b c d degrees` | `mog.settorsion("1:N", "1:CA", "1:C", "2:N", -60)` | Modify > Torsion: the atoms beyond `c` turned about `b`-`c` until the torsion `a`-`b`-`c`-`d` is so many degrees (Lua's function returns it) |
| `MOVEGROUP atom` | `mog.movegroup("1:CA")` | Modify > Move Group: the atom's group moved by `ROTATE`, `TRANSLATE` and the like until `ENDGROUP` |
| `ENDGROUP` | `mog.endgroup()` | Move Group (or Torsion) mode ended |
| `BOND atom atom` / `UNBOND atom atom` | `mog.bond("1:CA", "3:CA")` | Modify > Make Bond, Break Bond |
| `KILLUNLINKED` | `mog.killunlinked()` | Modify > Kill Unlinked |
| `CHANGELABEL atom name residue number chain` | `mog.changelabel("1:CA", "CX", "GLY", 99, "a")` | Modify > Change Label: the atom's name, residue name, number and chain (`-`: none) |
| `DISPLAYAS style` | `mog.displayas("cartoon")` | Render > Display As: `WIREFRAME`, `BALLSTICK`, `CPK` (Spacefill), `CARTOON` or `WORMS` |
| `COLOURBY what` | `mog.colourby("atomtype")` | Render > Colour By: `CHAIN`, `RESIDUE`, `ATOMTYPE` or `SEQUENCE` |
| `SELECT atoms` | `mog.select("ca")` | Render > Atom Selection: `ALL`, `CA`, `NCAC` or `NCACO` |
| `HYDROGENS` / `NOHYDROGENS` | `mog.hydrogens(false)` | Render > Atom Selection > Hydrogens shown, or hidden |
| `WATERS` / `NOWATERS` | `mog.waters(false)` | Render > Waters shown, or hidden |

### Style and Colours (Render)

A style is `UNCHANGED`, `WIREFRAME`, `BALLSTICK`, `CPK`, `CARTOON` or
`WORMS` (`CARTOON` and `WORMS` for chains and zones alone). The atoms
shown are `UNCHANGED`, `ALL`, `NOWATERS`, `NOHYDROGENS`, `CABACKBONE`,
`NCAC` or `NCACO`. Each row is as the requester's, its text a list
too (`L24-L30,L40`); each command is Apply.

| Command | Lua | |
|---|---|---|
| `CHAINSTYLE chains style atoms` | `mog.chainstyle("H", "cartoon", "all")` | The Chain row |
| `ZONESTYLE zones style atoms` | `mog.zonestyle("L24-L30", "ballstick", "all")` | The Zone row |
| `TYPESTYLE types style atoms` | `mog.typestyle("CYS", "cpk", "unchanged")` | The Type row |
| `ATOMSTYLE atoms style` | `mog.atomstyle("CA", "ballstick")` | The Atom row |
| `STYLE chain zone type atom style atoms colour` | `mog.style("H", "H30-H40", "-", "-", "cpk", "unchanged", "CPK")` | Every row given (`-` for an empty one) with And: the atoms in all of them given the style, atoms and colour (`#RRGGBB`, `CPK` or `-`, unchanged) |
| `RESETSTYLES` | `mog.resetstyles()` | Reset |

### Surface (Render)

Each changes one of Render > Surface's settings, then applies them.

| Command | Lua | |
|---|---|---|
| `SURFACE type` | `mog.surface("connolly")` | `NONE`, `VDW`, `ACCESSIBLE` or `CONNOLLY` |
| `PROBE radius` | `mog.probe(1.4)` | The probe's radius (Angstroms, 0.1 to 10) |
| `TRANSPARENCY percent` | `mog.transparency(30)` | 0 to 100 |
| `SURFACECOLOUR colour` | `mog.surfacecolour("ATOMS")` | `#RRGGBB`, or `ATOMS`: coloured by the atoms |
| `SURFACEALL` / `NOSURFACEALL` | `mog.surfaceall(true)` | All atoms, or the atoms shown |

Not done by a command: File > Print (`PLOT PDF` gives the same page),
File > Preferences' and Macros > Setup's requesters (their settings
are commands, or files), File > About, and
Ray Trace > QTree (its settings are kept for qtree's picture, Run
and Save).

The Amiga's `PEN`, `LINK`, `3DLOOK`, `HAM`, `EHB` and `NOLACE` are no
more: they are errors.

## Sessions (File > View > Load, Save and Save As)

**File > View > Save As** writes a session file: a macro that makes the
molecule as it is shown now. Its name ends `.mogli` (commands; given
if the name has neither ending) or `.lua` (Lua). **File > View > Save**
(Ctrl+S) writes it again, to the file Save As or Load last named
(asking, as Save As, the first time). **File > View > Load** runs one,
stopping at its first error (a structure file that is not there, say),
and Save then saves to it. A session is Macros > Run's macro too, and
`SAVE` and `LOAD` do the same in a macro.

The session file:

1. sets the display's settings (`BACKCOLOUR`, `COLOUR`, the labels'
   style, depth cueing, the sizes, the lighting and the cartoon's);
2. reads the structure from the file it was read from, named in full
   (`OPENPDB`, `OPENCSSR` or `OPENMOG`), and each fragment added to it
   (`ADDFRAGMENT`, with `RENUMBER` as it was);
3. does again, atom by atom, what Modify has changed since: atoms
   moved by Torsion or Move Group (`ATOMXYZ`), bonds broken and made
   (`UNBOND`, `BOND`) and labels changed (`CHANGELABEL`). If atoms have
   been removed (Kill Unlinked), the molecule itself is saved instead,
   a MoG file of the session's name (`x.mogli`'s `x.mog`), and read;
4. gives Display As, each atom's style and colour and the colours of
   bonds that differ (`ATOMDISPLAY`, `ATOMCOLOUR`, `BONDCOLOUR`, a run
   of atoms at a time: `CPK` only for a run of atoms of several
   elements, each in its element's colour), the labels (`LABEL #n`), the hydrogens and
   waters, Atom Selection, the view (`VIEW`), the slab and the
   surface.

The view is saved as it is from the view as read (Display > Reset
View's), so a session loaded in a window of another size shows the
molecule as large in it. A surface is made again as the session is
loaded, in the view it had, so its triangles may differ a little from
those made before. File > Plot's and Preferences' other settings are
not saved.

These commands are mostly for session files, and number the atoms
from 1 in the file's order (with all the atoms shown: Atom Selection's
All atoms). For now an atom's number is its place in the molecule as
held (`#n` too), not the atom number in the PDB file; that is to
change.

| Command | Lua | |
|---|---|---|
| `SAVE file` | `mog.save("view.mogli")` | File > View > Save As, to the file given (`.mogli` or `.lua`; one there is written over) |
| `LOAD file` | `mog.load("view.mogli")` | File > View > Load; an error in it stops it, and the macro that loaded it |
| `VIEW r11 r12 r13 r21 r22 r23 r31 r32 r33 x y z zoom` | `mog.view(1,0,0, 0,1,0, 0,0,1, 0,0,0, 1)` | The view: from the view as read, the molecule turned by the rotation matrix (row by row), moved by x, y and z (Angstroms) and zoom times the size |
| `ATOMXYZ n x y z` | `mog.atomxyz(12, 1.5, 2.0, -3.1)` | Atom n's coordinates (Angstroms), as Torsion or Move Group would leave them |
| `ATOMCOLOUR first last colour` | `mog.atomcolour(1, 70, "CPK")` | Atoms first to last the colour (`#RRGGBB` or `CPK`), with the bonds each holds (a bond is held by one of its atoms) |
| `BONDCOLOUR a b colour` | `mog.bondcolour(2, 28, "#FFFFFF")` | The bond between atoms a and b the colour (`#RRGGBB`) |
| `ATOMDISPLAY first last style atoms` | `mog.atomdisplay(11, 20, "ballstick", "all")` | Atoms first to last given a style (`DEFAULT`: Display As's, `WIREFRAME`, `BALLSTICK`, `CPK`, `CARTOON` or `WORMS`) and Atoms (`ALL`, `NOWATERS`, `NOHYDROGENS`, `CABACKBONE`, `NCAC` or `NCACO`), as Style and Colours gives them |

A file's name in a command is 100 characters at most: a session
names its files in full, or from the current directory if that is
shorter, and Save refuses one that is still too long.

## Lua macros

A `.lua` macro is a Lua 5.4 program. Every command above is a function
in the table `mog`, named in lower case, taking the command's
parameters as its arguments:

```lua
-- Colour the heavy chain, then show it from three sides
mog.chain("H", "#FF8000")
mog.depthcue(true)
for i = 1, 3 do
   mog.animrotate("y", 120)
end
mog.rotate("x", 90)
mog.zoom(20)
```

- A command with no parameters takes `true` or `false`: on or off.
  `mog.depthcue(false)` is `NODEPTHCUE`. (`mog.nodepthcue(true)` is
  `NODEPTHCUE` too.) Given nothing, it is on: `mog.resetview()` is
  `RESETVIEW`, `mog.depthcue()` is `DEPTHCUE`.
- A command of numbers takes numbers. A command of words takes words
  (Lua strings) or numbers (as their text): `mog.rotate("y", 30)`.
- `mog.command(line)` runs a line as it would be in a command file:
  `mog.command("ZONE A10 A20 #00FF00")`.
- `mog.distance()`, `mog.angle()`, `mog.torsion()` and
  `mog.settorsion()` return the measurement (a number); the others
  return nothing.
- Lua's standard libraries are there too: `print()` writes to the
  terminal MoGLi was started from.

An error stops the macro and is shown with the macro's file and line:
a wrong number or kind of arguments (`mog.atom: 2 arguments expected,
1 given`), a bad parameter (`mog.rotate: the axis must be X, Y or Z`),
or one of Lua's own.

Each macro runs in a Lua of its own: nothing is kept from one to the
next.

## Stopping a macro

Press Escape in MoGLi's window to stop the macro that is running (a
command file or a Lua macro, one that loops for ever too). It stops at
once, part way through an `ANIM` command if it is in one, leaving the
view where it has got to; nothing after that is done. The status bar
says "Macro stopped (Escape)" until you next press a mouse button; it
is not an error.

## Adding a command (for developers)

The commands are in `src/mogli/keywords.c`: `makeKeywords()` makes
them for the parser, `parse()`, with `MAKEKEY()`, as the Amiga's
`UserSource.c` did, and `sActions[]` says what each does. The menus'
items' commands are done in `src/mogli/commands.c`. To add one:

1. Give it a `KW_` number (in the `enum` in `src/mogli/keywords.h`),
   and a `MAKEKEY()` line in
   `makeKeywords()`: its name (one Lua can use: letters, and not
   starting with a digit), whether it takes strings (`STRING`) or
   numbers (`NUMBER`), and how many.
2. Give it a line in `sActions[]`: how it is done off (for a command
   with no parameters: the command done in its place, `KW_ON_OFF` if
   its function takes on or off itself, or `KW_ON_ONLY`), and the
   `do...()` function that does it; and do it in that function (or a
   new one).
3. Change `NCOMM` in `src/mogli/mog.h` (MoGLi stops at start-up if
   `NCOMM` is not the table's size), and `MAXSTRPARAM` or
   `MAXFLOATPARAM` if it takes more strings or numbers than any other
   (8 and 13 now).
4. Add it to this file.

Its Lua function is made from the table: nothing more is needed for
Lua. Lua functions that are not a command's go in `addFunctions()` in
`src/mogli/luamacro.c`. The ctest `mog_gtk` checks that every command
made by `MAKEKEY()` has its Lua function.
