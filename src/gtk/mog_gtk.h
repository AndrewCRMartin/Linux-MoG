/************************************************************************/
/**

   Program:    MoGLi
   \file       mog_gtk.h

   \version    V1.11.0
   \date       01.01.27
   \brief      The GTK3 user interface of the Linux MoGLi, Convert

   \copyright  (c) Prof. Andrew C. R. Martin, 2026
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
   The GTK3 user interface of the Linux MoGLi, Convert, UnConvert and CPK
   (src/gtk/mog_gtk.c).

   Their sources include this from includes.h (CPK defining LX_CPK
   first: its drawing calls go to the picture window). The functions
   below are what their Linux code calls; the macros at the end send the
   Amiga user-interface calls MoGLi makes all over (requesters, pointers,
   menu on/off, pens, lines and text) to them.

   The window: a GTK menu bar built from MoGLi's own Intuition menus
   (interface.c), the molecule in a drawing area, the rotation /
   translation / zoom buttons beside it, and a status bar. Requesters are
   GTK dialogs, file requesters GtkFileChooser, messages
   GtkMessageDialog.

   Drawing keeps the Amiga model: two buffers of 16-colour pens (the
   double buffer), shown through a palette, so changing a colour
   (depth cueing, Set Palette) recolours what is on screen at once. Lines
   and text are drawn at the window's device resolution.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    13.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 LxRenderPixels()   By: CLAUDE
-  V1.2.0    31.12.26 LxCommandFile(), LxCommandYes(),
                      LxMenuPathEnabled()   By: CLAUDE
-  V1.3.0    31.12.26 LxMacroAbort()   By: CLAUDE
-  V1.4.0    31.12.26 LxShotDialog()   By: CLAUDE
-  V1.5.0    31.12.26 LxDialogRow() and its fields   By: CLAUDE
-  V1.6.0    31.12.26 lx_image_png()   By: CLAUDE
-  V1.7.0    01.01.27 LxMenuPathMove()   By: CLAUDE
-  V1.8.0    01.01.27 LxMenuPathLine()   By: CLAUDE
-  V1.9.0    01.01.27 lx_set_script_command()   By: CLAUDE
-  V1.10.0   01.01.27 lx_panel_section_show()   By: CLAUDE
-  V1.11.0   01.01.27 lx_gl_clip()   By: CLAUDE

*************************************************************************/

#ifndef MOG_GTK_H
#define MOG_GTK_H

struct RastPort;
struct Menu;
struct MenuItem;
struct Gadget;
struct Window;
struct Screen;

/* ----------------------------------------------------------------    */
/* Start-up, main loop                                                 */
/* ----------------------------------------------------------------    */
/* Open the display (exits if there is none); before it, the program's
 * name for messages
*/
void             lx_init(void);
void             lx_set_program(const char *name);
/* What MoGLi does on: a menu item (HandleEvent), a control button being
 * pressed (HandleGadget), a click in the display (PickAtom), the display
 * changing size (after ScrWidth/ScrHeight... are set), the window's
 * close button (QuitProgram)
*/
/* Dragging in the display (see mog_gtk.c): fn gets the mode, the
 * movement in pixels since its last call, and end TRUE (no movement)
 * when the button is let go
*/
#define LX_DRAG_ROTXY \
   0   /* left: dx about Y, dy about X                                 */
#define LX_DRAG_ROTZ     1   /* left + \
   Shift: dx about Z
                             */
#define LX_DRAG_TRANSXY \
   2   /* right: dx along X, dy along Y                                */
#define LX_DRAG_TRANSZ   3   /* right + \
   Shift: dy along Z
                             */
#define LX_DRAG_ZOOM     4   /* middle, right + \
   Ctrl, the wheel: dy
                             */
void             lx_set_drag(void (*fn)(int mode, double dx, double dy,
                                        int end));
void             lx_set_handlers(void (*menu)(void *item),
                                 void (*gadget)(void *gadget),
                                 void (*pick)(int x, int y),
                                 void (*resized)(int width, int height),
                                 void (*quit)(void));
/* The main window: the display width x height (logical pixels)        */
void             lx_open_display(const char *title, int width,
                                 int height, struct Menu *menu);
/* A button in the control panel, in a section ("Rotate", ...)         */
void             lx_panel_button(const char *section,
                                 struct Gadget *gadget,
                                 const char *icon, const char *label,
                                 const char *tooltip);
/* A panel button active (on) or greyed out (off)                      */
void             lx_panel_sensitive(struct Gadget *gadget, int on);
/* A panel section shown (on) or hidden (01.01.27)                     */
void             lx_panel_section_show(const char *section, int on);
/* The next section of the panel columns buttons a row (2 as usual;
   Slab's 3: 29.12.26 By: CLAUDE)
*/
void             LxPanelColumns(int columns);
/* The logo under the panel: MoGLi's icon in black and white (its
 * molecule in colour); the Amiga's
 * MoGLi logo (planar UWORD data, as ILBM2C wrote it) if there is no icon
*/
void             lx_panel_logo(const unsigned short *data, int width,
                               int height, int depth);
/* The display at most *w x *h, smaller if the window would not fit on
 * the screen (call before lx_show)
*/
void             lx_fit_display(int *w, int *h);
/* The display the size that makes the whole window (menus, display,
 * panel, status bar) win_w x win_h, or as big as fits on the screen
*/
void             lx_window_size(int win_w, int win_h, int *w, int *h);
void             lx_show(void);
/* Or a window of menus (from Intuition's) and a table of settings     */
void             lx_open_control(const char *title, struct Menu *menu);
void             lx_info(int row, const char *label, const char *value);

/* ----------------------------------------------------------------    */
/* A picture window (CPK): 24-bit colour, fitted to the window         */
/* ----------------------------------------------------------------    */
struct RastPort *lx_image_open(const char *title, int width, int height);
void             lx_image_close(void);
/* The picture window showing a PNG file (Ray Trace's; 31.12.26)       */
int              lx_image_png(const char *title, const char *file);
/* 0-1                                                                 */
void             lx_image_rgb(int x, int y, const double *brite);
void             lx_image_rgb4(int n, int r, int g, int b); /* palette */
void             lx_image_pen(int pen);
void             lx_image_circle(int x, int y, int r);
int              lx_image_poll(void); /* show; TRUE: user asks to stop */
void             lx_image_show(void);
void             lx_image_wait(void);  /* until clicked or closed      */
int              lx_image_save(const char *file);
/* format: "iff" (24-bit ILBM), "png" or "jpeg"                        */
int              lx_image_export(const char *file, const char *format);
void             lx_main(void);                  /* never returns      */

/* Stand-ins for MoGLi's Screen and Windows, which nothing should use  */
struct Screen   *lx_screen(void);
struct Window   *lx_window(void);

/* ----------------------------------------------------------------    */
/* Drawing: two rastports (1 = shown at start, 2 = the other buffer)   */
/* ----------------------------------------------------------------    */
struct RastPort *lx_rastport(int n);
void             lx_set_pen(struct RastPort *rp, int pen);
void             lx_move(struct RastPort *rp, int x, int y);
void             lx_clip_draw(struct RastPort *rp, int x0, int y0,
                              int x1,
                              int y1, int left, int top, int right,
                              int bottom);
void             lx_rect_fill(struct RastPort *rp, int x0, int y0,
                              int x1, int y1);
void             lx_text(struct RastPort *rp, const char *s, int n);
/* lx_text()'s font from now on: family "Sans", "Serif" or "Monospace",
   bold, italic, the size in points (Display > Labels > Style)
*/
void             LxTextFont(const char *family, int bold, int italic,
                            double points);
/* lx_text() from now on draws the label of the atom at pixel x, y and
   depth (OpenGL's): hidden whole if anything is nearer there; none if
   depth < 0 (30.12.26)
*/
void             LxTextAnchor(int x, int y, double depth);
/* Another atom for it: the label shown if any is seen (30.12.26)      */
void             LxTextAnchorAdd(int x, int y, double depth);
void             lx_view(int n);  /* SetView1/2: show it next          */
void             lx_swap(void);  /* SwapView: show it now              */
void             lx_set_rgb4(int n, int r, int g, int b);
unsigned short   lx_get_rgb4(int n);
void             lx_load_rgb4(const unsigned short *colours, int n);
int              lx_save_png(const char *file);

/* ----------------------------------------------------------------    */
/* Interaction                                                         */
/* ----------------------------------------------------------------    */
/* Has the control button that started this operation been let go?     */
void            *lx_control_poll(void);
/* The frames a second of a held button (each lx_control_poll() waits
 * for its frame) from now: fps, or 0 for the preference's
*/
void             lx_frame_rate(int fps);
/* Seconds from some fixed time (monotonic): how long things take      */
double           lx_seconds(void);
/* Wait for a click in the display; FALSE (and -1, -1) if the Escape
   key cancelled it
*/
int              lx_wait_click(int *x, int *y);
/* What the Escape key does when no click is waited for (NULL: nothing)
*/
void             LxOnEscape(void (*fn)(void));
/* A right click in the display (31.12.26)                             */
void             LxOnRightClick(void (*fn)(int x, int y));
int              LxScripted(void);          /* under a test's script   */
/* A macro command's file, for the next file chooser (NULL: none), and
   its questions answered OK (31.12.26)
*/
void             LxCommandFile(const char *file);
void             LxCommandYes(int on);
/* A macro running (macros.c): from LxMacroStart() to LxMacroEnd()
   (TRUE if stopped), Escape stops it: LxMacroStopped() TRUE, once it
   has been pressed (29.12.26 By: CLAUDE)
*/
void             LxMacroStart(void);
int              LxMacroEnd(void);
int              LxMacroStopped(void);
/* The macros running stopped by an error (File > Load's; 31.12.26)    */
void             LxMacroAbort(void);
/* SLEEP: a wait of seconds, which Escape stops in a macro (TRUE if it
   did; 31.12.26 By: CLAUDE)
*/
int              LxSleep(double seconds);
/* The status bar's text (NULL: none)                                  */
void             lx_status(const char *text);
/* A status bar message until a mouse button is next pressed
   (29.12.26 By: CLAUDE)
*/
void             LxStatusUntilPress(const char *text);
/* Results (Calculate > Distance and the like; 29.12.26 By: CLAUDE):
   to Display > Window > Results' window while it is open (TRUE), else
   a line to the status bar (FALSE); the window opened, or brought to
   the front; closed; its size when it opens (30.12.26)
*/
int              LxResult(const char *text);
void             LxPopoutResults(void);
void             LxResultsClose(void);
void             LxResultsInitialSize(int *width, int *height);
/* Display > Window > Sequence's window (mog_seq.c; 30.12.26 By:
   CLAUDE): each protein chain shown a row of 1-letter codes, with its
   name at the left and ticks over residue numbers ending 0; a motif
   search, whose matches are highlighted, Label and Colour (and a
   match's own, by a right click: 31.12.26). MoGLi gives the rows
   (LxSeqSet(), copied) and says what a residue's tooltip is and how
   residues are labelled and coloured (LXSEQCALLS: by row and residue
   index)
*/
typedef struct
{
   const char *name;              /* the chain's label at the left     */
   int         nres;              /* its residues, N- to C-terminus    */
   const char *code;              /* their 1-letter codes              */
   const int  *resnum;            /* their residue numbers             */
   const char *insert;            /* insertion codes (' ': none)       */
   const char *ss;                /* secondary structure: H, E or -,
                                     for the scripts (31.12.26)
                                  */
}  LXSEQROW;
typedef struct
{
   void (*tip)(int row, int res, char *text, int size);
   void (*label)(const int *rows, const int *residues, int n);
   void (*colour)(const int *rows, const int *residues, int n,
                  int colour);    /* LX_RGB | 0xRRGGBB (31.12.26)      */
   void (*closed)(void);          /* the window closed (not by close)  */
}  LXSEQCALLS;
int              LxBusy(void);     /* inside an operation (30.12.26)   */
void             LxSeqOpen(const LXSEQCALLS *calls);
void             LxSeqClose(void);
int              LxSeqIsOpen(void);
void             LxSeqSet(const LXSEQROW *rows, int nrow);
int              LxSeqScript(const char *cmd, const char *arg);
/* The OpenGL display (mog_gl.c), which draws the molecule; the
 * rastport calls draw only what goes over it (labels, text). The
 * scene: GL_LINES, each vertex the atom a (its h, MoGLi's ENTRY h), or,
 * with mid 1, the middle of a and b's pixels, moved off pixels (a
 * cross), coloured col, or dim if a is behind the centre (rgb, 0-1).
 * With ball 1, off is in Angstroms instead, scaled as a is (at least
 * a pixel): a sphere's triangle (Display As > Ball and Stick). With
 * ball 2, a corner of the cylinder of radius (A) from a to the middle
 * of a and b's pixels: off[0] 0 at a, 1 at the middle; off[1] -1 or 1
 * its side (at least a pixel across). The first lines vertices are
 * GL_LINES, the rest GL_TRIANGLES
*/
typedef struct
{
   float a[3], ha, b[3], hb, mid, off[2], col[3], dim[3], ball, radius;
} LxGLVertex;
void             lx_gl_scene(const LxGLVertex *v, int n, int lines,
                             unsigned long background);
/* The view: MoGLi's coordinates turned and moved by m (3 x 4: rotation,
 * then translation in column 3), zoom times larger; the pixel as
 * MakeDispArray() makes it, with half the display's size and Aspect
*/
void             lx_gl_view(const double m[3][4], double zoom,
                            double halfw, double halfh, double aspect);
/* Depth cueing graded by depth (gradual TRUE: col at zNear to dim at
   zFar, the view's depths of the nearest and farthest atoms) or a
   step at the centre
*/
void             lx_gl_depth_cue(int gradual, double zNear,
                                 double zFar);
/* Render > Surface (src/mogli/surface.c; 29.12.26 By: CLAUDE): its n
   vertices, each at pos (MoGLi's coordinates, drawn in the view as
   the atoms are, h theirs), with its normal and colours (col, or dim
   behind, as the scene's), and its triangles, nTri vertex numbers (3
   a triangle): not copied, so kept until the next call; changed
   FALSE: as last time. Drawn over the scene, opacity 0 (none) to 1,
   only its nearest layer seen
*/
typedef struct
{
   float pos[3], normal[3], col[3], dim[3];
} LxGLSurfaceVertex;
void             lx_gl_surface(const LxGLSurfaceVertex *v, int n,
                               const unsigned int *tri, int nTri,
                               int changed, double opacity, double h);
/* Render > Display As > Cartoon (src/mogli/cartoon.c; 31.12.26 By:
   CLAUDE): its vertices and triangles, as the surface's, drawn opaque
   with the scene, cut at both faces of the slab
*/
void             lx_gl_cartoon(const LxGLSurfaceVertex *v, int n,
                               const unsigned int *tri, int nTri,
                               int changed, double h);
/* The panel's Slab (src/mogli/slab.c; 29.12.26 By: CLAUDE): only the
   atoms and bonds within depth A of the display's centre (view z from
   -depth to depth) drawn, those cut there showing flat faces, and the
   surface behind its front (cut away); 0: no slab, all drawn
*/
void             lx_gl_slab(double depth);
/* Clip: only the part of the surface within width across and height
   up of the display's centre drawn (A; 0, all of it; 01.01.27).
   Unused (02.01.27): Clip takes residues away whole, the surface's
   too (slab.c, surface.c); to be purged
*/
void             lx_gl_clip(double width, double height);
/* Render > Spacefill Style (src/mogli/lighting.c; 29.12.26 By: CLAUDE):
   the light of the spheres, bonds and surface: the ambient light's
   share of a colour (0 to 1), the highlight's strength and its
   exponent, and the direct light's direction (towards it: x right, y
   up, z towards the viewer)
*/
void             lx_gl_lighting(double ambient, double shine,
                                double exponent, const double light[3]);
/* The script command "view" (MOG_GTK_SCRIPT) calls fn: MoGLi prints its
 * view coordinates
*/
void             lx_set_view_report(void (*fn)(void));
/* The script command "command LINE" calls fn: MoGLi runs the line as
 * a macro's (01.01.27)
*/
void             lx_set_script_command(int (*fn)(const char *line));
/* Work outside a menu, button or click (a file read at the start):
 * while on, as during those, a resize does not redraw until it ends
*/
void             lx_busy(int on);
/* Pointer: -1 busy, 0 normal, 1-4 pick that many more atoms           */
void             lx_pointer(int n);
/* OnMenu/OffMenu                                                      */
void             lx_menu_enable(unsigned num, int on);
/* Check/Uncheck                                                       */
void             lx_check(struct MenuItem *item, int on);
void             lx_iconify(void);

/* ----------------------------------------------------------------    */
/* Requesters                                                          */
/* ----------------------------------------------------------------    */
/* A message: up to 4 lines; question: OK/Cancel (returns 1 for OK)    */
int              lx_message(int question, const char *s1, const char *s2,
                            const char *s3, const char *s4);
int              lx_check_ext(const char *file, const char *ext);
/* A file chooser: TRUE with file (full path), fdir and fname set; each
 * buffer's size given
*/
int              lx_get_file(const char *title, char *fname, int nfname,
                             char *fdir, int nfdir, char *file,
                             int nfile);
void             lx_palette_dialog(void);
void             lx_about(const char *name, const char *version,
                          const char *comments);

/* Colours: LX_RGB | 0xRRGGBB, a colour itself (any of 16.7M); without
 * LX_RGB, 0-15, one of the 16 standard colours (the Amiga palette's,
 * which SetRGB4() and LoadRGB4() still set)
*/
#define LX_RGB    0x01000000
/* 0xRRGGBB of a colour, either kind                                   */
unsigned long    lx_rgb(int colour);
/* The colour chooser, titled title, starting at *colour: TRUE, and
 * *colour (LX_RGB | 0xRRGGBB) the colour chosen, unless cancelled. The
 * script answers it as a dialog with one colour field, entry 0
*/
int              lx_choose_colour(const char *title, int *colour);

/* Dialogs built field by field: the fields are copied back into the
 * buffers / ints given to them when the dialog ends with OK or Apply.
*/
typedef struct LxDialog LxDialog;
#define LX_CANCEL 0
#define LX_OK     1
#define LX_APPLY  2
#define LX_ACTIVATE 3      /* a check list's row double-clicked        */
#define LX_MAXACTION 8     /* LxDialogAction() buttons in a dialog     */
#define LX_USER   10       /* lx_dialog_button ids: LX_USER and up     */
LxDialog        *lx_dialog_new(const char *title, const char *text);
/* The rows after it in a new tab (29.12.26)                           */
void             LxDialogTab(LxDialog *d, const char *label);
/* A horizontal line across, and check boxes in one row (30.12.26)     */
void             LxDialogSeparator(LxDialog *d);
void             LxDialogToggles(LxDialog *d, int n,
                                 const char *const *labels,
                                 int *const *values);
/* A button at the bottom left, as LxDialogAction()'s (29.12.26)       */
int              LxDialogFootAction(LxDialog *d, const char *label,
                                    void (*fn)(LxDialog *d, void *data),
                                    void *data);
/* Ticks or clears a check box, as the user would (29.12.26)           */
void             LxDialogSetToggle(LxDialog *d, int toggle, int on);
/* A requester or popup opens where the last of its title was closed   */
void             LxRememberPlace(void *window);   /* a GtkWidget       */
/* A script's "shots": one of GTK's own requesters (a GtkWidget, not
 * run) pictured, as it would be shown; 1 if it was (with NULL, 1 if it
 * would be) (31.12.26)
*/
int              LxShotDialog(void *dialog, const char *name);
void             lx_dialog_heading(LxDialog *d, const char *text);
/* A labelled text field (row), followed by `after` (units), if given  */
int              lx_dialog_entry(LxDialog *d, const char *label,
                                 void *buf, int size, const char *after);
/* Several text fields in one row: buffer i holds sizes[i] bytes       */
void             lx_dialog_entries(LxDialog *d, const char *label, int n,
                                   void *const *bufs, const int *sizes,
                                   const char *const *names);
/* The same (at most 2 fields), then cname and a colour button (the
 * colour chooser) for *colour, which ends as LX_RGB | 0xRRGGBB: each in
 * a column of its own, so the fields, cnames and buttons of such rows
 * line up (a later lx_dialog_scale() is as wide). The button is numbered
 * as an entry, after the text fields: the script sets it with #RRGGBB,
 * or 0-15 for a standard colour
*/
void             lx_dialog_entries_colour(LxDialog *d, const char *label,
                                          int n, void *const *bufs,
                                          const int *sizes,
                                          const char *const *names,
                                          const char *cname,
                                          int *colour);
/* A row as lx_dialog_entries_colour()'s, its fields lined up with
   theirs, then nChoice drop-down lists in place of the colour, each
   after its name, of items (NULL after the last), *values[c] the item
   chosen (from 0). Each list is numbered as an entry, after the text
   fields: the script sets it with the item's number
*/
void             LxDialogEntriesChoices(LxDialog *d, const char *label,
                                        int n, void *const *bufs,
                                        const int *sizes,
                                        const char *const *names,
                                        int nChoice,
                                        const char *const *choiceNames,
                                        const char *const *const *items,
                                        int *const *values);
/* Style and Colours' rows (31.12.26 By: CLAUDE): a row as
   LxDialogEntriesChoices()'s, its lists (at most 2) without names, in
   columns headed by LxDialogColumnHeads() (in the row before), then a
   check box (a toggle) and a colour button (an entry, after the
   lists); a slider in such a dialog with a check box beside it; and
   lx_dialog_button() at the bottom left
*/
void             LxDialogEntriesChoicesColour(LxDialog *d,
                                  const char *label, int n,
                                  void *const *bufs, const int *sizes,
                                  const char *const *names, int nChoice,
                                  const char *const *const *items,
                                  int *const *values, int *set,
                                  int *colour);
void             LxDialogColumnHeads(LxDialog *d, int n,
                                     const char *const *heads);
int              LxDialogScaleToggle(LxDialog *d, const char *label,
                                     int *value, int min, int max,
                                     const char *unit,
                                     const char *toggle, int *on);
void             LxDialogButtonLeft(LxDialog *d, const char *label,
                                    int id);
/* A row of n drop-down lists side by side, each after its name, of
   items (NULL after the last), *values[i] the item chosen (from 0);
   each numbered as an entry (28.12.26 By: CLAUDE)
*/
void             LxDialogLists(LxDialog *d, const char *label, int n,
                               const char *const *names,
                               const char *const *const *items,
                               int *const *values);
/* One of n choices (radio buttons)                                    */
void             lx_dialog_choice(LxDialog *d, const char *label,
                                  int *value, int n,
                                  const char *const *names,
                                  const int *values);
/* A check box; while it is on, fields from..to (lx_dialog_entry's
 * numbers; -1 for none) are greyed out
*/
void             lx_dialog_toggle(LxDialog *d, const char *label,
                                  int *value, int from, int to);
/* A text field with a Browse button (the file chooser, titled title)  */
int              lx_dialog_file(LxDialog *d, const char *label,
                                void *buf, int size, const char *title);
/* A value shown, not edited                                           */
void             lx_dialog_value(LxDialog *d, const char *label,
                                 void *buf);
/* Another button, before the others: lx_dialog_run returns id (LX_APPLY:
 * an Apply placed before Close, which Enter presses)
*/
void             lx_dialog_button(LxDialog *d, const char *label,
                                  int id);
/* Run it: buttons are Cancel, apply_label if not NULL and ok_label;
 * with no ok_label, Cancel is called Close
*/
int              lx_dialog_run(LxDialog *d, const char *ok_label,
                               const char *apply_label);
void             lx_dialog_reload(LxDialog *d);  /* buffers -> fields  */
/* lx_dialog_toggle(), in a dialog of colour rows: the box under their
   colour buttons, its label to its left
*/
void             LxDialogToggleRight(LxDialog *d, const char *label,
                                     int *value, int from, int to);
/* A slider, min to max: the script sets it as entry (the number it
 * returns)
*/
int              lx_dialog_scale(LxDialog *d, const char *label,
                                 int *value,
                                 int min, int max, const char *unit);
/* The same, each step 10^-places, shown with those decimal places     */
/* A field set as the user might (a text field's text, a slider's
   value, a list's item number, a colour as #RRGGBB); a colour
   button's row; a Reset button at the right of the last row, its
   function setting the row's fields (a script's reset N); TRUE if any
   field shows other than it was filled from; OK's label changed
   (28.12.26 By: CLAUDE)
*/
void             LxDialogSet(LxDialog *d, int entry, const char *text);
int              LxDialogColour(LxDialog *d, const char *label,
                                int *colour);
/* A row of fields side by side after its label (31.12.26): text, a
   (short) slider, radio buttons, a check box, a colour button and a
   text field, left to right as added, each in a column of the grid
   the rows share, so that they line up (text a column of its own: ""
   for an empty one); LxDialogRowGroup(): the row's next fields in one
   cell. Sliders, colours and text fields are numbered as entries;
   radio buttons as choices, check boxes as toggles. A check box can
   make entries from..to live only while it is ticked
   (LxDialogToggleEnables())
*/
void             LxDialogRow(LxDialog *d, const char *label);
void             LxDialogRowGroup(LxDialog *d);
void             LxDialogRowText(LxDialog *d, const char *text);
int              LxDialogRowScale(LxDialog *d, int *value, int min,
                                  int max, const char *unit);
void             LxDialogRowChoice(LxDialog *d, int *value, int n,
                                   const char *const *names,
                                   const int *values);
int              LxDialogRowToggle(LxDialog *d, const char *label,
                                   int *value);
void             LxDialogToggleEnables(LxDialog *d, int toggle,
                                       int from, int to);
int              LxDialogRowColour(LxDialog *d, const char *title,
                                   int *colour);
int              LxDialogRowEntry(LxDialog *d, void *buf, int size,
                                  int width);
/* A check box with a colour button to its right, greyed out while the
   box is ticked; the button's entry number (29.12.26 By: CLAUDE)
*/
int              LxDialogToggleColour(LxDialog *d, const char *label,
                                      int *value, int *colour);
int              LxDialogResetButton(LxDialog *d,
                                     void (*fn)(LxDialog *d,
                                                void *data),
                                     void *data);
int              LxDialogChanged(LxDialog *d);
int              LxDialogEntryCount(LxDialog *d);
/* A scrolling list of names with check boxes (one a dialog; a
   double-click on a row ends the dialog, lx_dialog_run() returning
   LX_ACTIVATE, after LxDialogOnActivate()'s function); and buttons in
   a row that do not end it (LxDialogAction()). Scripts: "check ROW
   0|1", "activate ROW", "action LABEL" (28.12.26 By: CLAUDE)
*/
void             LxDialogCheckList(LxDialog *d, int height);
void             LxDialogCheckListFill(LxDialog *d, int n,
                                       const char *const *names,
                                       const int *bold);
int              LxDialogCheckListRows(LxDialog *d);
int              LxDialogCheckListChecked(LxDialog *d, int row);
void             LxDialogOnActivate(LxDialog *d,
                                    void (*fn)(LxDialog *d, int row,
                                               void *data),
                                    void *data);
int              LxDialogAction(LxDialog *d, const char *label,
                                void (*fn)(LxDialog *d, void *data),
                                void *data);
void             LxDialogActionSensitive(LxDialog *d, int action,
                                         int on);
/* A Ctrl shortcut (key "m") for fn, with no menu item                 */
void             LxShortcut(const char *key, void (*fn)(void));
/* After each frame of ANIMROTATE and the like: until the next is due,
   at the animation's speed (28.12.26 By: CLAUDE; 29.12.26 in place of
   LxControlHold())
*/
void             LxFrameWait(void);
void             LxDialogSetOkLabel(LxDialog *d, const char *label);
int              LxDialogScalePlaces(LxDialog *d, const char *label,
                                     int *value, int min, int max,
                                     int places, const char *unit);
/* The preferences (File > Preferences, src/mogli/prefs.c;
   28.12.26 By: CLAUDE): the file (~/.config/mogli/preferences, or
   MOG_DATA's, or MOG_GTK_PREFS's) to read (saving FALSE) or write,
   to g_free(); TRUE if a file is in the .ini form of before; and the
   animation speed, frames a second while a panel button is held
   (ANIMSPEED)
*/
#define LX_FPS_MIN     2
#define LX_FPS_MAX     50
#define LX_FPS_DEFAULT 10
char            *LxPrefsFile(int saving);
int              LxPrefsOld(const char *file);
int              LxAnimSpeed(void);
void             LxSetAnimSpeed(int fps);
/* The display made width x height now, the window resized around it   */
void             LxSetDisplaySize(int width, int height);
/* The display's size as it is shown now (29.12.26)                    */
void             LxDisplaySize(int *width, int *height);
/* A GTK-only item in menu number menu, before the item labelled before
 * (NULL: at the end); the Amiga menus' item numbers stay as they were.
 * With fn NULL, the item has a sub-menu, which lx_submenu_add() fills
*/
void             lx_menu_add(int menu, const char *before,
                             const char *label, void (*fn)(void));
/* The same in the sub-menu of menu number menu's item whose text is item
*/
void             lx_submenu_add(int menu, const char *item,
                                const char *before, const char *label,
                                void (*fn)(void));
/* A ticked item there for a window: open() when ticked, close() when
   unticked; LxMenuTickFor() ticks it as the window is (30.12.26)
*/
void             LxSubmenuAddTick(int menu, const char *item,
                                  const char *before, const char *label,
                                  void (*open)(void),
                                  void (*close)(void));
void             LxMenuTickFor(void (*open)(void), int on);
/* Hide menu number menu's item labelled label (the Amiga's item
 * numbers stay as they were)
*/
void             lx_menu_remove(int menu, const char *label);
/* The same at any depth, by the item's path ("File/Plot/PostScript"):
   an item added to the sub-menu of the item at path, before the item
   labelled before (NULL: at the end), with fn NULL a sub-menu, key a
   Ctrl shortcut ("p") or NULL; and the item at path hidden
*/
void            *LxMenuPathAdd(const char *path, const char *before,
                               const char *label, void (*fn)(void),
                               const char *key);
void             LxMenuPathRemove(const char *path);
/* The item at path (with its sub-menu) moved into the sub-menu of the
 * item at to, before the item labelled before (NULL: at the end)
 * (01.01.27)
*/
void             LxMenuPathMove(const char *path, const char *to,
                                const char *before);
/* The item at path greyed out (on FALSE) or not (29.12.26)            */
void             LxMenuPathSensitive(const char *path, int on);
/* TRUE if the item at path, and each menu above it, can be chosen
   (31.12.26)
*/
int              LxMenuPathEnabled(const char *path);
/* A GTK-only menu in the menu bar, before the menu labelled before
   (NULL: at the end), for LxMenuPathAdd() to fill (28.12.26)
*/
void             LxMenuBarAdd(const char *before, const char *label);
/* LxMenuPathAdd() returns the item it adds (NULL: no menu at path);
   LxMenuItemDelete() removes it (not hiding it: for items made as
   MoGLi runs, the Macros menu's); LxMenuPathSeparator() adds a line
   at the end of the menu at path (28.12.26 By: CLAUDE)
*/
void             LxMenuItemDelete(void *item);
void            *LxMenuPathSeparator(const char *path);
/* A line across the menu at path, below the item labelled after
 * (01.01.27)
*/
void            *LxMenuPathLine(const char *path, const char *after);
void             lx_dialog_free(LxDialog *d);
/* A picture bigger (or smaller) than the window, for File > Plot's
   PNG (src/mogli/plot.c): MoGLi draws it after LxRenderBegin(), at
   width x height pixels, its text and lines scale times the window's;
   LxRenderSave() writes it (or LxRenderPixels() gives its pixels: RGB,
   from the top row; 31.12.26); LxRenderEnd() goes back to the window
   (28.12.26 By: CLAUDE)
*/
/* File > Print (mog_print.c): the print dialog; make(pdf, width,
   height, data) writes the picture as a PDF of that page (points);
   1 printed, 0 cancelled, -1 not (28.12.26 By: CLAUDE)
*/
int              LxPrint(const char *title,
                         int (*make)(const char *pdf, double width,
                                     double height, void *data),
                         void *data);
int              LxRenderBegin(int width, int height, double scale);
int              LxRenderSave(const char *file);
unsigned char   *LxRenderPixels(int *width, int *height);
void             LxRenderEnd(void);
/* Dialogs that change as they are filled in (28.12.26 By: CLAUDE):
   fn(d, data) when a field changes (and as the dialog opens); the
   fields as they are now; and greying fields out. Entries are
   numbered as a script's entry numbers them, choices and toggles as
   its choice and toggle do (from 0)
*/
void             LxDialogOnChange(LxDialog *d,
                                  void (*fn)(LxDialog *d, void *data),
                                  void *data);
int              LxDialogFilling(LxDialog *d);
const char      *LxDialogEntryText(LxDialog *d, int entry);
void             LxDialogSetEntryText(LxDialog *d, int entry,
                                      const char *text);
int              LxDialogComboActive(LxDialog *d, int entry);
int              LxDialogChoiceValue(LxDialog *d, int choice);
int              LxDialogToggleActive(LxDialog *d, int toggle);
void             LxDialogEntriesSensitive(LxDialog *d, int from, int to,
                                          int on);
void             LxDialogToggleSensitive(LxDialog *d, int toggle,
                                         int on);

/* ----------------------------------------------------------------    */
/* The Amiga calls MoGLi makes, sent to the above                      */
/* ----------------------------------------------------------------    */
#ifndef MOG_GTK_NO_REMAP
#ifdef LX_CPK
/* CPK draws in its picture window                                     */
#define SetAPen(rp, pen)          lx_image_pen((int)(pen))
#undef  AreaCircle
#define AreaCircle(rp, x, y, r)   lx_image_circle((int)(x), (int)(y), \
                                                  (int)(r))
#define AreaEnd(rp)               ((void)0)
#define SetRGB4(vp, n, r, g, b)   lx_image_rgb4((int)(n), (int)(r), \
                                                (int)(g), \
                                                (int)(b))
#define WriteIFF(w, s, file, f)   lx_image_save(file)
#else
#define SetAPen(rp, pen)          lx_set_pen((rp), (int)(pen))
#define SetDrMd(rp, mode)         ((void)0)
#define Move(rp, x, y)            lx_move((rp), (int)(x), (int)(y))
#define RectFill(rp, a, b, c, d)  lx_rect_fill((rp), (int)(a), \
                                               (int)(b), \
                                               (int)(c), (int)(d))
#define Text(rp, s, n)            lx_text((rp), (const char *)(s), \
                                          (int)(n))
#define ClipDraw(rp, a, b, c, d, l, u, r, w) \
   lx_clip_draw((rp), (a), (b), (c), (d), (l), (u), (r), (w))
#define SetView1()                lx_view(1)
#define SetView2()                lx_view(2)
#define SwapView(screen)          lx_swap()
#define SetRGB4(vp, n, r, g, b)   lx_set_rgb4((int)(n), (int)(r), \
                                              (int)(g), \
                                              (int)(b))
#define GetRGB4(cm, n)            lx_get_rgb4((int)(n))
#define LoadRGB4(vp, tab, n)      lx_load_rgb4((tab), (int)(n))
#define WriteIFF(w, s, file, f)   lx_save_png(file)
#endif
#define ReqMessage(w, s, f)       lx_message((f), (s), NULL, NULL, NULL)
#define ReqMessage2(w, a, b, f)   lx_message((f), (a), (b), NULL, NULL)
#define ReqMessage3(w, a, b, c, f) lx_message((f), (a), (b), (c), NULL)
#define ReqMessage4(w, a, b, c, d, f) lx_message((f), (a), (b), (c), (d))
#define CheckExt(w, file, ext)    lx_check_ext((file), (ext))
#define GetAFile(asl, w, s, title, fname, fdir, file) \
   lx_get_file((title), (fname), (int)sizeof(fname), (fdir), \
               (int)sizeof(fdir), (file), (int)sizeof(file))
#define WaitPointer(w)            lx_pointer(-1)
#define ClearPointerV2(w)         lx_pointer(0)
#define ClearPointer(w)           lx_pointer(0)
#define OnePointer(w)             lx_pointer(1)
#define TwoPointer(w)             lx_pointer(2)
#define ThreePointer(w)           lx_pointer(3)
#define FourPointer(w)            lx_pointer(4)
#define OnMenu(w, num)            lx_menu_enable((unsigned)(num), 1)
#define OffMenu(w, num)           lx_menu_enable((unsigned)(num), 0)
#define Check(item)               lx_check((item), 1)
#define Uncheck(item)             lx_check((item), 0)
#define Make3D(req, a, b, c, d)   ((void)0)
#define RefreshGList(g, w, r, n)  ((void)0)
#define RefreshGadgets(g, w, r)   ((void)0)
#define DoColorWindow(s, x, y, a, b) lx_palette_dialog()
#define ScreenToBack(s)           lx_iconify()
#define WBenchToFront()           ((void)0)
#define WBenchToBack()            ((void)0)
#endif
#endif
