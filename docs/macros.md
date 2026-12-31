# MoGLi commands, macros and Lua

MoGLi reads commands, one to a line, from:

- the preferences file (`~/.config/mogli/preferences`, written by
  File > Preferences) and `./mog.def`, when it starts;
- macros (the Macros menu), colour files (`.col`) among them: Macros >
  Run reads one (Render > Read Colour File did, before 31.12.26).

A line is a keyword and its parameters, separated by spaces. A line
starting with `!` is a comment. A keyword may be shortened, as long as
what is left matches only one keyword (`DEPTH` for `DEPTHCUE`, but
not `ROT`, which could be `ROTSTEP` or `ROTATE`). Case does not matter.

Colours are `#RRGGBB` (`#FF0000` is red). An axis is `X`, `Y` or `Z`
(in either case). `+` on an axis is the way the panel's `+` button for
it goes.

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
| `RESETVIEW` | `mog.resetview()` | Display > Reset View: the orientation, zoom and position as when the molecule was read (styles, colours and slab unchanged; an error in Move Group or Torsion mode) |
| `SLEEP seconds` | `mog.sleep(0.5)` | Wait so many seconds (0.1 or more; an error below that); Escape stops the wait, and the macro |

`ROTATE`, `TRANSLATE`, `ZOOM` and `SLAB` change the view in one step.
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
to none.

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

| Command | Lua | |
|---|---|---|
| `ATOM name colour` | `mog.atom("CA", "#FF0000")` | Colour atoms by name |
| `TYPE residue colour` | `mog.type("ALA", "#00FF00")` | Colour residues by name |
| `ZONE first last colour` | `mog.zone("L24", "L34", "#0000FF")` | Colour a range of residues (`24`, `L24`, `1.24A`: residue, chain and insertion code) |
| `CHAIN chain colour` | `mog.chain("H", "#FFFF00")` | Colour a chain |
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

| Command | Lua | |
|---|---|---|
| `SIZE width height` | `mog.size(6, 4)` | The plot's size in inches, as given (not fitted to the paper) |
| `OFFSET x y` | `mog.offset(1, 1)` | The plot's offset (inches) |
| `EPSF` | `mog.epsf(true)` | Encapsulated PostScript on (or off) |
| `OUTLINE` / `NOOUTLINE` | `mog.outline(true)` / `(false)` | An outline round the plot, or none |
| `CONVERT command` | `mog.convert("convert")` | The command that converts files to MoG format |

### Space Fill (CPK)

CPK is to be replaced, and these commands with it.

| Command | Lua | |
|---|---|---|
| `PREVIEW`, `SHADE`, `RAYTRACE` | `mog.preview(true)` ... | CPK's mode (`false` is an error: there is no "off") |
| `SHINY` / `MATT` | `mog.shiny(true)` / `mog.shiny(false)` | CPK's surface |
| `CPKSIZE FULL\|HALF\|QUARTER\|EIGHTH` | `mog.cpksize("half")` | CPK's picture's size |
| `BACKGROUND r g b` | `mog.background(0, 0, 0.2)` | CPK's background (0 to 1 each) |
| `AMBIENT r g b` | `mog.ambient(0.2, 0.2, 0.2)` | CPK's ambient light (0 to 1 each) |
| `YOFFSET n` | `mog.yoffset(0)` | CPK's picture's offset |
| `DISPOSE` / `NODISPOSE` | `mog.dispose(true)` / `(false)` | Delete CPK's data file when it is done, or keep it |

The Amiga's `PEN`, `LINK`, `3DLOOK`, `HAM`, `EHB` and `NOLACE` are no
more: they are errors.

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
`UserSource.c` did, and `sActions[]` says what each does. To add one:

1. Give it a `KW_` number (in the `enum`), and a `MAKEKEY()` line in
   `makeKeywords()`: its name (one Lua can use: letters, and not
   starting with a digit), whether it takes strings (`STRING`) or
   numbers (`NUMBER`), and how many.
2. Give it a line in `sActions[]`: how it is done off (for a command
   with no parameters: the command done in its place, `KW_ON_OFF` if
   its function takes on or off itself, or `KW_ON_ONLY`), and the
   `do...()` function that does it; and do it in that function (or a
   new one).
3. Change `NCOMM` in `src/mogli/mog.h` (MoGLi stops at start-up if
   `NCOMM` is not the table's size).
4. Add it to this file.

Its Lua function is made from the table: nothing more is needed for
Lua. Lua functions that are not a command's go in `addFunctions()` in
`src/mogli/luamacro.c`. The ctest `mog_gtk` checks that every command
made by `MAKEKEY()` has its Lua function.
