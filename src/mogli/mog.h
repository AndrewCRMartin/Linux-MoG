/************************************************************************/
/**

   Program:    MoGLi
   \file       mog.h

   \version    V1.8.0
   \date       01.01.27
   \brief      Main include file

   \copyright  (c) Prof. Andrew C. R. Martin, 1991
   \author     Prof. Andrew C. R. Martin
   \par
               abYinformatics, Ltd.
   \par
               andrew@bioinf.org.uk
               andrew@abyinformatics.com

**************************************************************************

   This program is not in the public domain. It may only be copied
   according to the conditions laid out in the accompanying COPYING.DOC
   or LICENCE files.

   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified.

   The code may not be sold commercially or included as part of a
   commercial product except as described in the COPYING.DOC or LICENCE
   files.

**************************************************************************

   Description:
   ============
   Main include file.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 gPlotAtomOutlines   By: CLAUDE
-  V1.2.0    31.12.26 gPlotBackground   By: CLAUDE
-  V1.3.0    31.12.26 LxPlotPixels(), LxCartoonShown(), LxSurfaceShown()
                      By: CLAUDE
-  V1.4.0    31.12.26 Commands for the menus' items: NCOMM 125,
                      MAXSTRPARAM 8; LXSURFSET, LXSTYLECMD and their
                      functions   By: CLAUDE
-  V1.5.0    31.12.26 File > Load, Save and Save As (session.c): NCOMM
                      132, MAXFLOATPARAM 13   By: CLAUDE
-  V1.6.0    31.12.26 LxRayTraceSetup()   By: CLAUDE
-  V1.7.0    01.01.27 LxClipPanel()   By: CLAUDE
-  V1.8.0    01.01.27 LX_CLIP_X/Y/Z, LxClipWidth(), LxKeyClip(),
                      LxGLAxis(), LxGLClipped()   By: CLAUDE
-  V1.9.0    02.01.27 LxClipped()   By: CLAUDE

*************************************************************************/

/* ************ Defines ****************                               */
#define SMALLBUFF 101
#define LARGEBUFF 255
#define MAXGROUPS 40
/* Linux: 8 bonds an atom, as a version 2 MoG file holds (FileIO.c)    */
#define MAXLINK   8

#define GRAPHICS_REV 29
#define INTUITION_REV 29
#define ASL_REV 36

/* ************ Command parser defines ****************                */
#define NCOMM 134       /* Linux: keywords.c's (sKeywords[]): no
                           PEN, LINK, 3DLOOK, HAM, EHB or NOLACE;
                           with BACKCOLOUR, CHAIN, DIMMING,
                           BALLRADIUS, STICKRADIUS, DIMSTYLE,
                           ANIMSPEED, COLOUR, ROTATE, TRANSLATE,
                           ZOOM, ANIMROTATE, ANIMTRANSLATE,
                           ANIMZOOM, SLAB, ANIMSLAB,
                           RESETVIEW, SHININESS, AMBIENTLIGHT,
                           LIGHTPOSITION, WIRERADIUS,
                           BACKBONERADIUS, HIDELABELS,
                           NOHIDELABELS, HELIXRADIUS,
                           STRANDWIDTH, STRANDTHICK,
                           COILRADIUS, LOWERCOIL,
                           NOLOWERCOIL, SLEEP, CLIP and
                           ANIMCLIP (01.01.27); and the
                           menus' and requesters' commands
                           (commands.c; 31.12.26), with 7
                           strings at most (STYLE); and File >
                           Save's (session.c; 31.12.26), VIEW's
                           13 numbers the most
                        */
#define MAXSTRPARAM 8
#define MAXFLOATPARAM 13

/* *************** Type definitions ***************                    */
/* Linux: REAL is BiopLib's (double), from its MathType.h, so that a
   file including its pdb.h too defines it once (31.12.26 By: CLAUDE);
   its COOR renamed as moglib_pdb.h renames it
*/
#define COOR blCOOR
#include "../bioplib/MathType.h"
#undef COOR

/* ************ Structure definitions *************                    */
typedef struct
{
   REAL truex,            /* x,y,z from file                           */
         truey,
         truez,
         x,                /* x,y,z,h after transformations            */
         y,
         z,
         h,
         PSx,              /* PostScript stuff                         */
         PSy;
   int   dispx,            /* x,y for display                          */
         dispy,
         link[MAXLINK],    /* Bond links                               */
         colour[MAXLINK],  /* Bond colours                             */
         resnum,           /* Residue number                           */
         group,            /* Flag for independent group               */
         label,            /* Flag to indicate atom label              */
         atcol,            /* Colour for CPK on this atom              */
         unlinked;         /* Flag to show unbonded atom               */
   char  atnam[5],         /* Atom name                                */
         resnam[5],        /* Residue name                             */
         chain[2];         /* Chain name                               */
   char  insert[2];        /* Linux: insertion code ("" for none), from
                              a version 2 MoG file's last column
                           */
   int   style,            /* Linux: Render > Set Style: 0 as Display
                              As, else LX_WIREFRAME + 1, LX_BALLSTICK
                              + 1, LX_CPK + 1 or LX_CARTOON + 1
                              (setstyle.c)
                           */
         sel,              /* Set Style's Atoms: LX_SEL_ALL ...        */
         hidden,           /* Not shown, by sel                        */
         ss;               /* Linux: its residue's secondary structure,
                              LX_SS_COIL ... (dssp.c; 31.12.26)
                           */
} ENTRY;
/* Linux: Render > Atom Selection > Hydrogens and Render > Waters
   (src/mogli/atomsel.c). When off, hydrogens (an atom name starting H,
   as Convert's -h tells them), or waters (residue HOH, OH2, OHH, DOD,
   OD2, ODD or WAT), are not drawn, labelled or picked, nor their bonds
   drawn
*/
extern int LxShowH,
           LxShowWater;
int LxIsWater(char *resnam);
#define LX_HIDE(j) (mol[(j)].hidden ||                              \
                    (!LxShowH && mol[(j)].atnam[0] == 'H') ||        \
                    (!LxShowWater && LxIsWater(mol[(j)].resnam)))
/* Linux: Render > Set Style (src/mogli/setstyle.c): a style
   (LX_WIREFRAME, LX_BALLSTICK, LX_CPK) and atom selection for atom
   types, residue types, zones and chains. Its Atoms: all, no waters,
   no hydrogens, a CA trace (CA atoms, each joined to the next
   residue's), N, CA, C or N, CA, C, O. An atom's style (its own, else
   Display As's); the next CA of a CA trace from atom j (-1 if none);
   TRUE if any atom shown is not Wireframe or is in a trace (so that
   the plots draw it as the display does); every atom back to Display
   As's style (Display As does this); the menu item
*/
#define LX_SEL_ALL     0
#define LX_SEL_NOWATER 1
#define LX_SEL_NOH     2
#define LX_SEL_CA      3
#define LX_SEL_NCAC    4
#define LX_SEL_NCACO   5
int  LxAtomStyle(int j);
int  LxTraceNext(int j);
int  LxAnyStyled(void);
/* Linux: Move Group and Torsion only with every atom shown Wireframe
   or Ball and Stick (setstyle.c; 31.12.26 By: CLAUDE): TRUE if they
   may be used; those menu items greyed or not to suit
*/
int  LxModifyAllowed(void);
void LxModifyMenus(void);
void LxClearStyles(void);
void LxSetStyle(void);
/* Linux: an atom's label with its chain and insertion code, if it has
   either: "HIS L215A-CA" (src/mogli/atomlabel.c)
*/
int  LxHasChainOrInsert(int j);
void LxResidueSpec(int j, char *buf, int size);
void LxAtomLabel(int j, char *buf, int size);
void LxResultLabel(int j, char *buf, int size);   /* "PRO L15-C"       */
/* Linux: ENTRY's label: an atom's own (as a click or All Atoms puts
   it), or its residue's alone, on its CA (Display > Labels > All
   residues: LxLabelResidues(); 28.12.26 By: CLAUDE)
*/
#define LX_LABEL_ATOM    1
#define LX_LABEL_RESIDUE 2
void LxLabelResidues(void);
int  LxIsAminoAcid(const char *resnam);   /* colour.c                  */
/* Linux: Render > Set Colours' Zone: from residue specification spec1
   to spec2 ("24", "L24", "1.24A"; src/mogli/colzone.c), in colour, or
   with LX_ATOMTYPE each atom by its element
*/
int  LxSetZoneColour(char *spec1, char *spec2, int colour);
/* The same without a message: 0, or 1 if either is not a residue
   specification, 2 if they give different chains
*/
int  LxZoneColour(char *spec1, char *spec2, int colour);
/* Each atom j of the zone spec1 to spec2, fn(j, data): its result as
   LxZoneColour()'s; a chain's name as typed, without spaces around
*/
int  LxZoneForEach(char *spec1, char *spec2,
                   void (*fn)(int j, void *data), void *data);
void LxChainName(const char *chain, char *name, int size);
/* Set Colours' Chain: every atom of the chain and its bonds (FALSE, and
   a message, if there are none; src/mogli/colzone.c)
*/
int  LxSetChainColour(char *chain, int colour);
/* The same without a message: the number of atoms coloured (CHAIN)    */
int  LxChainColour(char *chain, int colour);
/* Linux: the atoms' colours or styles kept while a requester with
   Apply is open, given back by its Cancel (src/mogli/atomsave.c)
*/
#define LX_SAVE_COLOURS 1
#define LX_SAVE_STYLES  2
ENTRY *LxAtomsSave(void);
void   LxAtomsRestore(ENTRY *saved, int what);
void   LxAtomsFree(ENTRY *saved);
/* Linux: no pens (src/mogli/colour.c). A colour is LX_RGB | 0xRRGGBB
   (mog_gtk.h), any of 16.7M; numbers 0-15, where read (mog.def, colour
   files), are the 16 standard colours (PEN lines), taken as LxColour()
   gives them
*/
extern int LxBackground;       /* the display's background: Display >
                                  Background Colour, BACKCOLOUR; at first
                                  black (#000000; 28.12.26)
                               */
int  LxColour(int colour);  /* a number 0-15 as LX_RGB | 0xRRGGBB      */
int  LxGroupColour(int group);  /* Groups and Torsion: group's colour  */
int  LxCue(int colour, int behind);  /* darker, if depth cueing and
                                        behind: by LxDimming%
                                     */
extern int LxDimming;  /* Set Colours' Dimming: 0-100% (33)            */
/* Set Colours' Gradual dimming: depth cueing darker with depth, from
   none (nearest) to LxDimming% (farthest), not a step; the depths for
   it (before a plot), a depth's place between them (0-1), and a
   colour depth-cued at a depth (colour.c)
*/
extern int gGradualDim;
void   LxCueRange(void);
double LxCueFraction(double z, double zNear, double zFar);
int    LxCueDepth(int colour, double z);
/* The panel's Torsion buttons: active only in Torsion mode (main.c)   */
void LxTorsionButtons(void);
/* DisplayLabels() on a given rastport: Display()'s frames (atomlabel.c)
*/
struct RastPort;
void LxDisplayLabels(struct RastPort *r);
/* A bond's half's colour as the display draws it (the PDF plot): its
   nearer atom's colour (groups: its group's), darker if that atom is
   behind
*/
int  LxHalfColour(int atom, int groups);
int  LxParseColour(char *s, int *colour);  /* "#RRGGBB": TRUE          */
void LxBackgroundColour(void);  /* Display > Background Colour         */
/* Linux: File > Plot's requester and File > Print (src/mogli/plot.c);
   gPlotFit: the picture fitted to the page (mog.def's SIZE and OFFSET:
   not). 28.12.26 By: CLAUDE. gPlotAtomOutlines: the PDF's and
   PostScript's spheres outlined in black; gPlotBackground: the PDF and
   Colour PostScript on the background colour, not white paper
   (31.12.26 By: CLAUDE)
*/
extern int gPlotFit,
           gPlotAtomOutlines,
           gPlotBackground;
void LxPlot(void);
void LxPrintPlot(void);
unsigned char *LxPlotPixels(int width, int height, int white);
/* File > Plot for a macro's commands (plot.c; 31.12.26): the plot in
   a format (as the requester's numbers them), its paper (by name, or
   custom in mm), margin (mm) and PNG's pixels (0 0: the window's)
*/
#define LX_PLOT_PNG      0
#define LX_PLOT_PDF      1
#define LX_PLOT_PSCOLOUR 2
#define LX_PLOT_PSBW     3
#define LX_PLOT_HPGL     4
void LxPlotCommand(int format);
int  LxPlotPaper(const char *name, int landscape);
void LxPlotPaperSize(double width, double height);
void LxPlotMargin(double margin);
int  LxPlotPngSize(int width, int height);
void LxLabelStyle(void);  /* Display > Labels > Style (labelstyle.c)   */
void LxRayTraceSetup(void);  /* Ray Trace > Setup (raytrace.c)         */
void LxLabelFontApply(void);  /* the screen text: labelfont, labelsize */
/* Linux: an atom's label hidden while the atom is (Display > Labels >
   Style; TRUE at first: labelstyle.c; 30.12.26 By: CLAUDE)
*/
extern int gLabelHide;
/* Linux: Display > Window > Sequence (sequence.c; 30.12.26 By:
   CLAUDE): opened, closed, its rows as the atoms are now
*/
void LxSequenceWindow(void);
void LxSequenceClose(void);
void LxSequenceRefresh(void);
void LxLabelAnchor(int j);     /* atom j's label drawn next            */
/* The label fonts (labelstyle.c): a PostScript name's family and
   style; the name of one; the families' and styles' names (NULL after
   the last); and the sizes offered (points). 28.12.26 By: CLAUDE
*/
#define LX_LABEL_SIZE_MIN 4
#define LX_LABEL_SIZE_MAX 48
void LxLabelFontParse(const char *name, int *family, int *style);
const char *LxLabelFontName(int family, int style);
const char *const *LxLabelFamilies(void);
const char *const *LxLabelStyles(void);
/* File > Preferences (prefs.c): the preferences file, read before
   mog.def, and the requester. gDrawColour: the colour atoms and bonds
   are drawn in at first (COLOUR; green, #00FF00, at first;
   colour.c). The display's size by default, what makes the whole
   window 800 x 600 on this screen (main.c). 28.12.26 By: CLAUDE
*/
void LxReadPreferences(void);
void LxMacrosMenu(void);  /* the Macros menu (macros.c)                */
int  LxRunMacro(const char *file); /* a macro's RUN (31.12.26)         */
int  LxScriptCommand(const char *line); /* a script's line (01.01.27)  */
int  LxRunLua(const char *file);  /* a Lua macro (luamacro.c)          */
/* ROTATE, TRANSLATE, ZOOM and the ANIM ones (keywords.c; main.c)      */
void LxKeyRotate(int axis, double degrees);
void LxKeyTranslate(int axis, double step);
void LxKeyZoom(double factor);
void LxKeyAnimate(int kind, int axis, double amount);
void LxPreferences(void);
extern int gDrawColour;
extern int gDefaultDisplayWidth, gDefaultDisplayHeight;
void LxColourByChain(void);  /* Render > Colour By > Chain             */
void LxColourByResidue(void);  /* Render > Colour By > Residue         */
void LxColourByAtomType(void);  /* Render > Colour By > Atom Type      */
/* Linux: Render > Colour By > Sequence: each chain blue to red, N- to
   C-terminus (colourseq.c; 31.12.26 By: CLAUDE)
*/
void LxColourBySequence(void);
/* Wait for clicks on n atoms (1-4) into atoms[]: FALSE if the Escape
   key cancelled it, the labels then as they were (rou2a.c)
*/
int  LxPickAtoms(int n, int *atoms);
/* Linux: the next n atoms "clicked" (WaitAndFindAtom()), for a macro's
   command; Calculate's distance, angle or torsion of n atoms (main.c;
   31.12.26)
*/
void   LxQueuePicks(int n, const int *atoms);
double LxMeasureAtoms(int n, const int *atoms, int report);
/* Atom j's colour by its element: CPK colours (colour.c)              */
int  LxAtomTypeColour(int j);
/* A colour that is not one: colour each atom by its element
   (LxAtomTypeColour()), as Set Colours' Zone does when its CPK
   colours box is ticked (LxZoneColour())
*/
#define LX_ATOMTYPE (-1)
void LxRecentre(void);  /* Display > Recentre (recentre.c)             */
/* Render > Settings (lighting.c; 29.12.26 By: CLAUDE): the ball and
   stick sizes and the spheres', bonds' and surface's lighting:
   shininess and ambient light (%), the direct light's direction
   (degrees right and up, at most LX_LIGHT_MAX each way)
*/
#define LX_SHININESS_DEFAULT 50
#define LX_AMBIENT_DEFAULT   25
#define LX_LIGHT_LR_DEFAULT  (-22)
#define LX_LIGHT_UD_DEFAULT  25
#define LX_LIGHT_MAX         90
void LxRenderSettings(void);
void LxSetLighting(double shine, double ambient, double lr, double ud);
void LxGetLighting(int *shine, int *ambient, int *lr, int *ud);
void LxLightDirection(double light[3]);
void LxLightingApply(void);
void LxResetView(void);        /* Display > Reset View (recentre.c)    */
void LxOrientate(void);        /* Display > Orientate (orientate.c)    */
int  LxResetViewKey(void);     /* RESETVIEW (recentre.c)               */
void LxInitialView(void);      /* the view as read (rou2a.c)           */
void LxInitialViewGet(REAL off[3], REAL *scale);  /* its centre, scale */
/* Render > Display As (ballstick.c), gDisplayAs: Wireframe, Ball and
   Stick (a sphere of radius gBallRadius, A, on each atom: at first
   LX_BALL_RADIUS; Render > Settings', File > Preferences' Ball size
   and mog.def's BALLRADIUS, LX_BALL_RADIUS_MIN to _MAX: 1A from
   29.12.26) or CPK (a sphere of its van der Waals radius)
*/
#define LX_BALL_RADIUS     0.3
#define LX_BALL_RADIUS_MIN 0.1
#define LX_BALL_RADIUS_MAX 1.0
extern double gBallRadius;
#define LX_WIREFRAME   0
#define LX_BALLSTICK   1
#define LX_CPK         2
#define LX_CARTOON     3            /* Linux: 31.12.26 (cartoon.c)     */
#define LX_WORMS       4            /* Linux: the cartoon's coil alone */
extern int gDisplayAs;
void LxBallAndStick(void);
void LxCPK(void);
void LxWireframe(void);
void LxCartoon(void);
void LxWorms(void);
/* Linux: Render > Display As > Cartoon and Set Style's Cartoon
   (src/mogli/cartoon.c; 31.12.26 By: CLAUDE). Each residue's secondary
   structure, found by DSSP as a molecule is read (dssp.c): coil, helix
   (alpha and 3-10) or strand (a ladder or bridge). An atom's raw style
   (its own, else Display As's); TRUE if it is drawn as part of the
   cartoon (an amino acid's atom, Cartoon or Worms: all of it coil,
   not during Move Group or Torsion); the cartoon for OpenGL, as the
   display is drawn; the cartoon's sizes (A), each kept to its range
*/
#define LX_SS_COIL     0
#define LX_SS_HELIX    1
#define LX_SS_STRAND   2
void   LxAssignSecondary(void);
/* Render > Settings' Lower case e, h, g and b as coil (secstruc.c;
   31.12.26 By: CLAUDE): set (each residue's found again) and got; the
   cartoon made again when next drawn (cartoon.c)
*/
void   LxSetLowerCaseCoil(int on);
int    LxLowerCaseCoil(void);
void   LxCartoonRemake(void);
int    LxRawStyle(int j);
int    LxIsCartoon(int j);
int    LxCartoonHidden(int j);  /* in the cartoon, not its CA: not
                                   labelled or picked (LX_UNSEEN())
                                */
double LxCartoonExtent(int j);  /* how far the cartoon is in front of
                                   its CA (its label in front)
                                */
void   LxCartoonScene(void);
int    LxCartoonShown(void);    /* any of it shown (31.12.26)          */
/* A right click on the cartoon: a dot at each CA of the helix, strand
   or coil clicked (where a click labels it); a right click again, or
   any turn, move or zoom, takes them away (cartoon.c; 31.12.26)
*/
void   LxCartoonRightClick(int x, int y);
void   LxCartoonDots(struct RastPort *rport);
void   LxCartoonDotsOff(void);
#define LX_HELIX_RADIUS      1.5
#define LX_HELIX_RADIUS_MIN  0.5
#define LX_HELIX_RADIUS_MAX  3.0
#define LX_STRAND_WIDTH      3.0
#define LX_STRAND_WIDTH_MIN  1.0
#define LX_STRAND_WIDTH_MAX  6.0
#define LX_STRAND_THICK      0.5
#define LX_STRAND_THICK_MIN  0.1
#define LX_STRAND_THICK_MAX  1.5
#define LX_COIL_RADIUS       0.4
#define LX_COIL_RADIUS_MIN   0.1
#define LX_COIL_RADIUS_MAX   1.0
extern double gHelixRadius,
              gStrandWidth,
              gStrandThick,
              gCoilRadius;
void   LxSetCartoonSizes(double helix, double width, double thick,
                         double coil);
/* The PostScript and PDF plots' styles: the screen's colours on its
   background (PDF), on white paper (PostScript > Colour), or black
   and white (PostScript > Black & White)
*/
#define LX_PLOT_SCREEN 0
#define LX_PLOT_PAPER  1
#define LX_PLOT_MONO   2
/* Display As's spheres (and Ball and Stick's bonds) in a plot, in a
   style, TRUE if drawn; a colour too light for white paper
   (psballs.c)
*/
int  LxPSSpheres(int style);
int  LxNearWhite(const double c[3]);
/* A sphere's colour (glview.c)                                        */
int  LxBallColour(int j);
double LxBallRadius(int j);    /* a sphere's radius (A)                */
double LxVdwRadius(int j);     /* its van der Waals radius (A)         */
double LxNameRadius(const char *atnam);  /* the same, by its name      */
/* Linux: the panel's Slab (src/mogli/slab.c; 29.12.26 By: CLAUDE):
   its buttons, added (below Torsion) and greyed as they should be; a
   button pressed (TRUE if Slab's); the slab (A each way from the
   display's centre, 0 for none); TRUE if atom j is outside it as it
   is shown now; and an atom's depth as it is shown now (glview.c).
   LX_UNSEEN(): hidden (LX_HIDE()), outside the slab (or in a residue
   Clip takes away: LxClipped()), or in the cartoon
   but not its CA (31.12.26): not labelled or picked. LX_MINUS: a
   minus sign, for the panel's buttons
*/
#define LX_MINUS "\xe2\x88\x92"
#define LX_UNSEEN(j) (LX_HIDE(j) || LxSlabbed(j) || LxCartoonHidden(j))
/* Linux: a result's text (Calculate > Distance and the like: LxResult(),
   mog_gtk.c; 29.12.26 By: CLAUDE)
*/
#define LX_RESULT_LEN 512
void   LxSlabPanel(void);
void   LxClipPanel(void);                         /* 01.01.27 (slab.c) */
void   LxSlabButtons(void);
int    LxSlabGadget(void *gadget);
double LxSlabDepth(void);
void   LxKeySlab(double depth, int animate);  /* SLAB, ANIMSLAB        */
int    LxSlabbed(int j);
double LxGLDepth(int j);
/* Clip's limits (slab.c; 01.01.27): across, up; LxGLAxis()'s axes,
   LX_CLIP_Z its depth (LxGLDepth()'s)
*/
#define LX_CLIP_X 0
#define LX_CLIP_Y 1
#define LX_CLIP_Z 2
double LxClipWidth(int axis);
int    LxClipped(int j);             /* its residue clipped (02.01.27) */
void   LxKeyClip(double width, double height, int animate);
double LxGLAxis(int j, int axis);
int    LxGLClipped(double x, double y);
/* Linux: Render > Surface (src/mogli/surface.c; 29.12.26 By: CLAUDE):
   a van der Waals, solvent accessible or Connolly surface around the
   atoms shown, its probe radius and transparency (the requester); its
   triangles to OpenGL as the display is drawn (LxGLDraw())
*/
void   LxSurface(void);
void   LxSurfaceScene(void);
int    LxSurfaceShown(void);    /* one is shown (31.12.26)             */
/* Render > Atom Selection's version shown (0 All atoms ... 3 N, CA,
   C, O atoms), and Hydrogens and Waters shown or not, for a macro's
   commands (atomsel.c; 31.12.26)
*/
void   LxSelectAtoms(int s);
void   LxShowAtoms(int waters, int on);
/* Render > Style and Colours, for a macro's commands (setstyle.c;
   31.12.26): the rows' text (Chain, Zone, Type, Atom), Or (FALSE) or
   And, and the Style (0 unchanged, else LX_WIREFRAME + 1 ...), Atoms
   (0 unchanged, else LX_SEL_ALL + 1 ...), colour, Set and CPK colours
   given; Reset
*/
typedef struct
{
   int style, sel, colour, set, cpk;
}  LXSTYLECMD;
const char *LxStyleCommand(const char *const text[4], int combine,
                           const LXSTYLECMD *cmd);
void        LxStyleReset(void);
void        LxSetAtomStyle(int j, int style, int sel);
/* Its settings, for a macro's commands (commands.c; 31.12.26): the
   surface (LX_SURFACE_NONE ... LX_SURFACE_SES, as the requester's
   list has them), probe radius (A), transparency (%), All atoms,
   Colour by the atoms and Colour
*/
#define LX_SURFACE_NONE 0
#define LX_SURFACE_VDW  1
#define LX_SURFACE_SAS  2
#define LX_SURFACE_SES  3
typedef struct
{
   int    type;
   double probe;
   int    clear, all, byAtom, colour;
}  LXSURFSET;
void        LxSurfaceGet(LXSURFSET *set);
const char *LxSurfaceSet(const LXSURFSET *set);
/* The bonds' cylinders: their radius (A), gStickRadius[], one for each
   of Ball and Stick's bonds (LX_STICK_BALL: mog.def's STICKRADIUS),
   Wireframe's (LX_STICK_WIRE: WIRERADIUS) and a CA backbone's
   (LX_STICK_TRACE: BACKBONERADIUS; Set Style's CA traces and the
   atoms of Atom Selection's or Set Style's CA, N CA C or N CA C O),
   set by Render > Settings and File > Preferences too, up to
   LX_BOND_RADIUS_MAX; LX_BOND_RADIUS, 0, is a pixel across, as thin as
   can be seen (ballstick.c; 29.12.26: one radius for all before).
   The radius for an atom's half of its bonds; a radius set, within
   its range; the display redrawn. An Angstrom size in hundredths (the
   requesters' sliders') and back
*/
#define LX_BOND_RADIUS     0.0
#define LX_BOND_RADIUS_MAX 0.75
#define LX_STICK_BALL      0
#define LX_STICK_WIRE      1
#define LX_STICK_TRACE     2
#define LX_NSTICK          3
#define LX_CENTI(a)        ((int)floor((a) * 100.0 + 0.5))
/* The same for a constant, not negative (an initialiser's; 31.12.26)  */
#define LX_CENTI_CONST(a)  ((int)((a) * 100.0 + 0.5))
#define LX_UNCENTI(c)      ((c) / 100.0)
extern double gStickRadius[LX_NSTICK];
double LxStickRadius(int j);
void   LxSetBallRadius(double r);
void   LxSetStickRadius(int kind, double r);
void   LxSizesChanged(void);
int    LxAtomSelReduced(void);   /* Atom Selection not All atoms       */
int    LxAtomSelection(void);    /* its item: 0 All atoms ... 3        */
/* Linux: the OpenGL display's view (src/mogli/glview.c). With LxGL,
   xrotate1() ... zrotate2(), translate(), magnify() and reduce() change
   only the view, which OpenGL applies as it draws (DrawIt():
   LxGLDraw()); LxGLBake() gives it to the atoms when a turn, move or
   zoom ends (EndDisplay(), RefreshDisplay())
*/
void LxGLStart(void);
int  LxGLRotate(int axis, REAL s, REAL c);
int  LxGLTranslate(REAL x, REAL y, REAL z);
int  LxGLZoom(REAL f);
REAL LxGLScale(void);
void LxGLBake(void);
void LxGLCrossScale(double scale);
void LxGLProject(int j, int *x, int *y);
void LxGLProjectPoint(const double pos[3], double h, double *x,
                      double *y, double *z);   /* 31.12.26: a point    */
/* Linux: the radius of atom j's sphere as drawn (0 if none), the depth
   its label is drawn at (OpenGL's: its sphere's front) and the atom
   whose sphere, or pixel, is nearest at a click (-1 if none; 30.12.26
   By: CLAUDE)
*/
double LxGLAtomRadius(int j);
double LxGLLabelDepth(int j);
int  LxGLPick(int mousex, int mousey);
struct RastPort;
int  LxGLDraw(struct RastPort *ras_p);
void LxGLReport(void);

/* ----------------------------------------------------------------------
*/
/* Externals from interface.c                                          */
extern struct Menu Menu1;

/* ----------------------------------------------------------------------
*/
#ifdef MAIN
/* System globals                                                      */
struct Window        *DWindow       = NULL,
                     *CWindow       = NULL;
struct Screen        *MyScreen      = NULL;
struct RastPort      *rp1           = NULL,
                     *rp2           = NULL,
                     *rp            = NULL;

/* The main structure array                                            */
ENTRY  *mol                         = NULL;
/* Other globals                                                       */
int    NAtom                        = 0,  /* Number of atoms           */
       ScrHeight                    = 400,  /* Display height          */
       ScrWidth                     = 600,  /* Display width           */
       HalfScrHeight                = 200,  /* Half Display height     */
       HalfScrWidth                 = 300,  /* Half Display width      */
       ScreenWidth                  = 700,  /* Screen width            */
       DepthCueFlag                 = FALSE,  /* Depth cueing          */
       /* Renumber on adding frags.                                    */
       RenumFlag                    = TRUE,
       /* Flag to show coordinates                                     */
       showcoords                   = FALSE,
       boxit                        = TRUE,  /* Flag to box PS picture */
       /* Override auto PS sizing                                      */
       PSOverride                   = FALSE,
       /* Override auto display size                                   */
       DispOverride                 = FALSE,
       /* Transformations of groups                                    */
       DoGroups                     = FALSE,
       group                        = 0,  /* Group to move             */
       DoTorsion                    = FALSE,  /* Spin torsion angle    */
       tor1,tor2,  /* Atoms in torsion spin                            */
       tor3,tor4,  /* End atoms in torsion                             */
       centreatom                   = 0,  /* Centre atom of group      */
       /* Linux: white, #FFFFFF, not pen 13 (28.12.26 By: CLAUDE)      */
       labelpen                     = LX_RGB | 0xFFFFFF,
       labelsize                    = 8,  /* Pt size for labels        */
       CPKMode                      = 1,  /* Preview/Shade/RayTrace    */
       CPKDisplay                   = 1,  /* HAM/EHB                   */
       CPKSurface                   = 1,  /* Shiny/Matt                */
       CPKYoff                      = 0,  /* Screen Y Offset           */
       CPKSize                      = 1,  /* Reduction factor          */
       /* Linux: TRUE, as S:mog.def's DISPOSE made it (28.12.26)       */
       CPKDispose                   = TRUE,  /* Dispose of CPK files   */
       Style3D                      = FALSE,  /* Use 3D style gadgets  */
       Lace                         = TRUE;  /* Interlaced screen      */
REAL  xmin,xmax,ymin,ymax,zmin,zmax;  /* Coordinate ranges             */
char   ConvertCommand[SMALLBUFF],  /* Command to convert format        */
       labelfont[40];  /* Labels' font (Linux: 40)                     */
REAL  Aspect                       = 1.0,  /* Aspect ratio             */
       sinxrot,cosxrot,  /* sin's & cos's of rotations                 */
       sinyrot,cosyrot,
       sinzrot,coszrot,
       rotstep,  /* Transformation step sizes                          */
       transstep,
       magstep,
       CofG[3],  /* Group CofG                                         */
       TCofG[3],  /* CofG in true coords                               */
       CPKBack[3] = {0.05,0.05,0.05},  /* Background colour            */
       CPKAmb[3]  = {0.3, 0.3, 0.3},  /* Ambient light level           */
       MaxLen     = 4.0;  /* Max bond length for warning               */
UWORD  Pen[16];  /* The Packed RGB's for pens                          */
COOR   *fit_true=NULL,  /* Arrays for fitting                          */
       *fit_disp=NULL;
/* Command parser                                                      */
KeyWd keywords[NCOMM];  /* Keywords array                              */
char  *strparam[MAXSTRPARAM];  /* String parameters                    */
REAL  floatparam[MAXFLOATPARAM];  /* Numeric parameters                */

/* ----------------------------------------------------------------------
*/
#else
/* System globals                                                      */
extern struct Window        *DWindow,
                            *CWindow;
extern struct Screen        *MyScreen;
extern struct RastPort      *rp1,
                            *rp2,
                            *rp;

/* The main structure array                                            */
extern ENTRY  *mol;
/* Other globals                                                       */
extern int    NAtom,  /* Number of atoms                               */
              ScrHeight,  /* Display height                            */
              ScrWidth,  /* Display width                              */
              HalfScrHeight,  /* Half Display height                   */
              HalfScrWidth,  /* Half Display width                     */
              ScreenWidth,  /* Screen width                            */
              DepthCueFlag,  /* Depth cueing                           */
              RenumFlag,  /* Renumber on adding frags.                 */
              showcoords,  /* Flag to show coordinates                 */
              boxit,  /* Flag to box PS picture                        */
              PSOverride,  /* Override auto PS sizing                  */
              DispOverride,  /* Override auto display size             */
              DoGroups,  /* Transformations of groups                  */
              group,  /* Group to move                                 */
              DoTorsion,  /* Spin torsion angle                        */
              tor1,tor2,  /* Atoms in torsion spin                     */
              tor3,tor4,  /* End atoms in torsion                      */
              centreatom,  /* Centre atom of group                     */
              labelpen,  /* Pen for screen labels                      */
              labelsize,  /* Pt size for labels                        */
              CPKMode,  /* Preview/Shade/RayTrace                      */
              CPKDisplay,  /* HAM/EHB                                  */
              CPKSurface,  /* Shiny/Matt                               */
              CPKYoff,  /* Screen Y Offset                             */
              CPKSize,  /* Reduction factor                            */
              CPKDispose,  /* Dispose of CPK files                     */
              Style3D,  /* Use 3D style gadgets                        */
              Lace;  /* Interlaced screen                              */
extern REAL  xmin,xmax,ymin,ymax,zmin,zmax;  /* Coordinate ranges      */
extern char   ConvertCommand[SMALLBUFF],  /* Command to convert format */
              labelfont[40];  /* Labels' font (Linux: 40)              */
extern REAL  Aspect,  /* Aspect ratio                                  */
              sinxrot,cosxrot,  /* sin's & cos's of rotations          */
              sinyrot,cosyrot,
              sinzrot,coszrot,
              rotstep,  /* Transformation step sizes                   */
              transstep,
              magstep,
              CofG[3],  /* Group CofG                                  */
              TCofG[3],  /* CofG in true coords                        */
              CPKBack[3],  /* Background colour                        */
              CPKAmb[3],  /* Ambient light level                       */
              MaxLen;  /* Max bond length for warning                  */
extern UWORD  Pen[16];  /* The Packed RGB's for pens                   */
extern COOR   *fit_true,  /* Arrays for fitting                        */
              *fit_disp;
/* Command parser                                                      */
extern KeyWd keywords[NCOMM];  /* Keywords array                       */
extern char  *strparam[MAXSTRPARAM];  /* String parameters             */
extern REAL  floatparam[MAXFLOATPARAM];  /* Numeric parameters         */


#endif

/* Linux: File > Load, Save and Save As (src/mogli/session.c; 31.12.26
   By: CLAUDE): a session file, of commands (.mogli) or Lua (.lua),
   that reads the structure again and gives it the view, colours and
   styles it has. A structure read (its file and type; added: a
   fragment, Modify > Add Fragment), as it was read; its atoms no
   longer those read; the menu items
*/
#define LX_SESS_MOG  0
#define LX_SESS_PDB  1
#define LX_SESS_CSSR 2
void LxSessionRead(const char *file, int type, int added);
void LxSessionChanged(void);         /* atoms removed: Kill Unlinked   */
void LxSessionLoad(void);
void LxSessionSave(void);
void LxSessionSaveAs(void);

/* ----------------------------------------------------------------------
*/
/* Include the prototypes
*/
#include "protos.h"
