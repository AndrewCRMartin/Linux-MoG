/************************************************************************/
/**

   Program:    MoGLi
   \file       mog_gtk.c

   \version    V1.12.0
   \date       02.01.27
   \brief      The GTK3 user interface of the Linux MoGLi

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
   The GTK3 user interface of the Linux MoGLi: see mog_gtk.h.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    13.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 LxRenderPixels(): the picture drawn, for File >
                      Plot's PDF and PostScript   By: CLAUDE
-  V1.2.0    31.12.26 Macro commands: LxCommandFile(), LxCommandYes(),
                      LxMenuPathEnabled()   By: CLAUDE
-  V1.3.0    31.12.26 LxMacroAbort(): a macro stopped by an error; the
                      file chooser's Session filter   By: CLAUDE
-  V1.4.0    31.12.26 Scripts: menushot, and "shots" pictures GTK's own
                      requesters too (LxShotDialog()), from the screen
                      By: CLAUDE
-  V1.5.0    31.12.26 LxDialogRow() and its fields: several in a row
                      By: CLAUDE
-  V1.6.0    31.12.26 lx_image_png(): a PNG file in the picture window
                      (Ray Trace)   By: CLAUDE
-  V1.7.0    01.01.27 LxMenuPathMove()   By: CLAUDE
-  V1.8.0    01.01.27 LxMenuPathLine()   By: CLAUDE
-  V1.9.0    01.01.27 About: 2026-2027 Andrew C.R. Martin,
                      abYinformatics and UCL   By: CLAUDE
-  V1.10.0   01.01.27 lx_set_script_command(); the script's command
                      By: CLAUDE
-  V1.11.0   01.01.27 lx_panel_section_show(); the script's panel; the
                      panel's buttons less tall   By: CLAUDE
-  V1.12.0   02.01.27 Requesters: Apply before Cancel; About's Credits
                      and Licence at the right   By: CLAUDE

*************************************************************************/

#define MOG_GTK_NO_REMAP
/* Includes
*/
#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <ctype.h>
#include <math.h>
#include <string.h>
#include <intuition/intuition.h>
#include <graphics/rastport.h>
#include "mog_gtk.h"
#include "mog_gl.h"

/* The Amiga headers define NULL as 0L: GTK's variadic calls need a
 * pointer
*/
#undef  NULL
/************************************************************************/
/* Defines and macros
*/
#define NULL ((void *)0)
#define LX_ROW_REST 16       /* LxDialogRow(): a cell to the row's end */

/* ================================================================    */
/* State                                                               */
/* ================================================================    */
static void (*on_menu)(void *item);
static void (*on_gadget)(void *gadget);
static void (*on_pick)(int x, int y);
static void (*on_drag)(int mode, double dx, double dy, int end);
static void (*on_resized)(int width, int height);
static void (*on_quit)(void);

/* A function as a signal's or closure's data (fnBox())                */
typedef struct
{
   void (*fn)(void);
}  LXFNBOX;

/* A dialog's field (lx_dialog_entry() and the others): its kind       */
enum
{
   F_ENTRY, F_CHOICE, F_TOGGLE, F_VALUE, F_SCALE, F_COLOUR, F_COMBO
};
typedef struct
{
   int         kind;
   GtkWidget  *w;              /* entry, check button                  */
   char       *buf;
   int         size;
   int        *value;
   int         n;
   const int  *values;
   GtkWidget **radio;
   int         from, to;
   int         enables;        /* a toggle: from..to live while ticked
                                  (LxDialogToggleEnables(); 31.12.26)
                               */
} Field;

static GtkWidget     *win, *area, *statusbar, *panel, *panel_grid;
static GtkAccelGroup *accel;
static guint          status_ctx;
static const char    *panel_section = NULL;
static int            panel_row = 0, panel_col = 0;
/* The panel's sections, each its heading and grid of buttons, so that
   one may be hidden (lx_panel_section_show(); 01.01.27)
*/
#define LX_MAX_SECTIONS 16
static const char    *sSectionName[LX_MAX_SECTIONS];
static GtkWidget     *sSectionHead[LX_MAX_SECTIONS],
                     *sSectionGrid[LX_MAX_SECTIONS];
static int            sNSections = 0;

static GtkWidget     *menubar;
static void           clipTestMenuBar(void);  /* MOG_GTK_DISPLAY       */
static int busy = 0;  /* MoGLi is inside an operation                  */
static int held = 0;  /* a control button is held down                 */
static int waiting = 0;  /* lx_wait_click() is waiting                 */
/* Escape ended lx_wait_click()'s wait (escapePressed())               */
static int sClickCancelled = 0;
/* What Escape does when no click is waited for (LxOnEscape())         */
static void (*sOnEscape)(void) = NULL;
static void (*sOnRightClick)(int x, int y) = NULL;  /* 31.12.26        */
static int click_x, click_y;

/* The double buffer at device resolution: each pixel a colour, as
 * SetAPen() gives it: LX_RGB | 0xRRGGBB, or a standard colour 0-15 (the
 * Amiga palette's, still SetRGB4()'s), looked up when painted
*/
/* An atom of a label's anchor (LxTextAnchor()): its device pixel and
   depth (OpenGL's)
*/
typedef struct
{
   int x, y;
   float depth;
} AnchorPoint;
/* A label's anchor: n atoms, from point[first]: the label is shown if
   any of them is seen
*/
typedef struct
{
   int first, n;
} Anchor;
/* The most labels one text (lx_text()) is drawn over                  */
#define LX_MAXMERGED 16
/* sMacroStopped for an error (LxMacroAbort()), not Escape             */
#define LX_MACRO_ABORTED 2
/* Each pixel's label too: 0 none, else 1 + its anchor's index in
   anchor[] (nanchor of them; their atoms in point[]; 30.12.26 By:
   CLAUDE)
*/
typedef struct
{
   int          w, h;
   guint32     *pix;
   guint32     *label;
   Anchor      *anchor;
   AnchorPoint *point;
   int          nanchor, maxanchor, npoint, maxpoint;
}  Buf;
static Buf              buf[2];
static guint32          fg[2];              /* each buffer's SetAPen() */
static struct RastPort  rport[2];
static int              lw, lh, sc = 1;  /* logical size, device scale */
static int              shown = 0, next_view = 0;
static guint16          pal[16];
static gint64           last_swap = 0;
/* Has anything been drawn on each buffer since it was last filled all
   over (Erase()), and with what? (OpenGL: an overlay with nothing on it
   is left out)
*/
static int              inked[2] = {1, 1};
static guint32          ground[2];
static void           (*on_view_report)(void) = NULL;
static int            (*on_command)(const char *line) = NULL;

static struct Screen    dummy_screen;
static struct Window    dummy_window[2];
static int              dummy_windows = 0;

/************************************************************************/
/* Prototypes
*/
static void pump(void);
static void set_icons(const char *exe);
static void alloc_buffers(int w, int h, int s);
static int bix(struct RastPort *rp);
static void mark(int b);
static int dev(int v);
static void line(int b, int x0, int y0, int x1, int y1, guint32 pen,
                 int cx0, int cy0, int cx1, int cy1);
static void textFont(cairo_t *cr);
static void textCutOff(const unsigned char *data, int stride, int width,
                       int height, const char *str);
static guint32 argb(int pen);
static void rgba_of(int colour, GdkRGBA *c);
static int colour_of(const GdkRGBA *c);
static int script_colour(const char *t);
static cairo_surface_t *picture(int b, cairo_surface_t *s);
static const guint32 *overlay(int *w, int *h, lx_gl_seen_fn seen);
static gboolean resized_idle(gpointer data);
static void on_size(GtkWidget *w, GdkRectangle *a, gpointer data);
static char *item_text(struct MenuItem *it);
static void on_item(GtkMenuItem *mi, gpointer data);
static GtkWidget *make_item(struct MenuItem *it);
static GtkWidget *build_menus(struct Menu *menus);
static void on_extra_item(GtkMenuItem *mi, gpointer data);
static GtkWidget *menu_insert(GtkWidget *shell, const char *before,
                              const char *label, void (*fn)(void));
static GtkWidget *pathItem(const char *path);
static gboolean shortcutPressed(GtkAccelGroup *group, GObject *object,
                                guint key, GdkModifierType mods,
                                gpointer fn);
static gboolean on_delete(GtkWidget *w, GdkEvent *e, gpointer data);
static gboolean escapePressed(GtkAccelGroup *group, GObject *object,
                              guint key, GdkModifierType mods,
                              gpointer data);
static void do_click(int x, int y);
static GdkModifierType keys_held(GdkModifierType state,
                                 int scripted_drag);
static int drag_mode(int button, GdkModifierType state);
static void drag_flush(int end);
static gboolean drag_idle(gpointer data);
static int drag_allowed(void);
static void drag_motion(double x, double y, GdkModifierType state);
static void drag_release(void);
static gboolean on_area_press(GtkWidget *w, GdkEventButton *e,
                              gpointer data);
static gboolean on_area_motion(GtkWidget *w, GdkEventMotion *e,
                               gpointer data);
static gboolean on_area_release(GtkWidget *w, GdkEventButton *e,
                                gpointer data);
static void wheel_zoom(double notches);
static gboolean on_area_scroll(GtkWidget *w, GdkEventScroll *e,
                               gpointer data);
static void panelStyle(GtkWidget *box);
static void needOpenGL(void);
static void tooltip_off(GtkWidget *w);
static void tooltip_on(GtkWidget *w);
static gboolean on_button_leave(GtkWidget *w, GdkEventCrossing *e,
                                gpointer data);
static gboolean on_button_press(GtkWidget *w, GdkEventButton *e,
                                gpointer gadget);
static gboolean on_button_release(GtkWidget *w, GdkEventButton *e,
                                  gpointer gadget);
static void on_button_clicked(GtkButton *b, gpointer gadget);
static guint32 logo_ink(void);
static void logoAtom(cairo_t *cr, double x, double y, double r,
                     guint32 light, guint32 dark, guint32 edge);
static void logoBonds(cairo_t *cr);
static GdkPixbuf *colourMolecule(GdkPixbuf *grey);
static GdkPixbuf *icon_logo(void);
static void window_extras(int *extra_w, int *extra_h);
static gboolean work_area(GdkRectangle *wa);
static int setTestDisplaySize(void);
static GdkDevice *pointer_device(void);
static char *prefs_file(int saving);
static void prefs_load(void);
static void frame_wait(void);
static void status(const char *text);
static void mousePressed(void);
static void eventFilter(GdkEvent *event, gpointer data);
static gboolean resultsClosed(GtkWidget *widget, GdkEvent *event,
                              gpointer data);
static void resultsAdd(const char *text);
static void scriptResults(void);
static void on_colour(GtkColorButton *b, gpointer data);
static gboolean placeMoved(GtkWidget *window, GdkEvent *event,
                           gpointer data);
static GtkWidget *row_label(LxDialog *d, const char *label);
static GtkWidget *new_entry(LxDialog *d, void *buf, int size, int width);
static void rowEntries(LxDialog *d, const char *label, int n,
                       void *const *bufs, const int *sizes,
                       const char *const *names, int wide);
static void scale_value(GtkRange *r, gpointer l);
static gboolean labelClicked(GtkWidget *w, GdkEventButton *e,
                             gpointer box);
static void buttons_margin(LxDialog *d);
static void on_browse(GtkButton *b, gpointer data);
static void free_filefield(gpointer data);
static void colourNotified(GObject *button, GParamSpec *spec,
                           gpointer data);
static void checkToggled(GtkCellRendererToggle *cell, gchar *path,
                         gpointer data);
static void activateRow(LxDialog *d, int row);
static void rowActivated(GtkTreeView *tree, GtkTreePath *path,
                         GtkTreeViewColumn *column, gpointer data);
static void checkRow(LxDialog *d, int row, int on);
static void actionClicked(GtkButton *button, gpointer data);
static void resetClicked(GtkButton *button, gpointer data);
static int fieldDiffers(Field *field);
static Field *nthField(LxDialog *d, int kind, int n);
static void image_clicked(void);
static gboolean on_image_draw(GtkWidget *w, cairo_t *cr, gpointer data);
static gboolean on_image_press(GtkWidget *w, GdkEvent *e, gpointer data);
static gboolean on_image_delete(GtkWidget *w, GdkEvent *e,
                                gpointer data);
static void put(int x, int y, guint32 rgb);
static void be32(FILE *fp, guint32 v);
static void be16(FILE *fp, guint v);
static int save_ilbm(const char *file);
static void print_menus(GtkWidget *shell, const char *prefix, int on);
static int script_menu(const char *path);
static int menuShot(char *arg);
static void waitShown(int ms);
static void screenShot(GtkWidget *window, const char *file);
static GtkWidget *newMessage(int question, const char *text);
static GtkWidget *newChooser(const char *title, int save, int *only);
static GtkWidget *newAbout(const char *name, const char *version,
                           const char *comments);
static void       aboutButtonsRight(GtkWidget *about);
static gboolean script_step(gpointer data);

/************************************************************************/
/*>static void pump(void)
   ----------------------
*//**

   Handles the GTK events waiting (without waiting for more).

-  31.12.26 Original   By: CLAUDE
*/
static void pump(void)
{
   while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
}

/* The test script (MOG_GTK_SCRIPT; see "Test script" at the end)      */
static int    scripted = 0;  /* a script is running                    */
static int    hold_count = 0;  /* frames a scripted button holds       */
static int    sMacroRunning = 0,  /* LxMacroStart() to LxMacroEnd()    */
              sMacroStopped = 0;  /* Escape pressed meanwhile (or an
                                     error: LX_MACRO_ABORTED)
                                  */
static char  *pend_file = NULL;  /* the next file chooser's answer     */
/* A macro command's file (LxCommandFile()), and its questions answered
   OK (LxCommandYes()), in place of the file chooser and requester
*/
static char  *sCommandFile = NULL;
static int    sCommandYes  = FALSE;
static GQueue pend_answers = G_QUEUE_INIT;  /* next messages' answers  */
static GQueue pend_dialogs = G_QUEUE_INIT;  /* next dialogs' answers   */
static GQueue pend_entries = G_QUEUE_INIT; /* "n text" for next dialog */
static GQueue pend_choices = G_QUEUE_INIT;  /* "n k" for next dialog   */
/* "n v" for the next dialog's check boxes (script toggle)             */
static GQueue sPendToggles = G_QUEUE_INIT;
static GQueue sPendResets  = G_QUEUE_INIT;  /* "reset N": N's button   */
static int    sPendTab     = -1;   /* "tab N": the next dialog's tab N in
                                      front, for its shot (29.12.26)
                                   */
static GQueue sPendActions = G_QUEUE_INIT;  /* check, activate, press  */
static char  *shot_dir = NULL;        /* "shots": save dialogs here    */
static void script_start(const char *file);
static void script_go(void);
static void script_until_answer(void);
static int  script_live = 0;
static void script_command(char *line);
static void shot(GtkWidget *w, const char *file);
static int  menuPosition(GtkWidget *shell, const char *before);
static gpointer fnBox(void (*fn)(void));
static void fnBoxFree(gpointer data, GClosure *closure);
static void tickToggled(GtkCheckMenuItem *item, gpointer data);

/* ================================================================    */
/* Start-up                                                            */
/* ================================================================    */
static int inited = 0;
static const char *app_name = "MoGLi";

/* MoGLi's icon (the cat, src/icons) for every window: from the icon
   theme if it is installed (src/icons/install.sh), else the PNGs next
   to the build (bin/../src/icons/hicolor, or src/build/../icons/
   hicolor for the build's own mog-gtk), else a stock one. The largest
   found (up to 128) is kept for the About box and the panel's logo.
*/
static GdkPixbuf *mog_logo = NULL;

/************************************************************************/
/*>static void set_icons(const char *exe)
   --------------------------------------
*//**

   \param[in]     exe      The program's path (/proc/self/exe; NULL if
                           not known)

   The windows' icon: mogli from the icon theme if installed, else
   src/icons' PNGs found from the program's directory, else applications-
   science. The largest up to 128 pixels is also the About box's logo.

-  31.12.26 Original   By: CLAUDE
*/
static void set_icons(const char *exe)
{
   static const int sizes[] = { 16, 22, 24, 32, 48, 64, 128, 256 };
   GList *list = NULL;
   int    i;
   if(gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), "mogli"))
   {
      gtk_window_set_default_icon_name("mogli");
      mog_logo = gtk_icon_theme_load_icon(gtk_icon_theme_get_default(),
                                          "mogli", 128, 0, NULL);
      if(g_getenv("MOG_GTK_DEBUG"))
         fprintf(stderr, "MoGLi icon: mogli, from the icon theme\n");
      return;
   }
   if(exe)
   {
      static const char *const dirs[] = { "../src/icons", "../icons" };
      char *bin = g_path_get_dirname(exe);
      for(i = 0; i < (int)G_N_ELEMENTS(sizes); i++)
      {
         GdkPixbuf *p = NULL;
         int        d;
         for(d = 0; !p && d < (int)G_N_ELEMENTS(dirs); d++)
         {
            char *f =
               g_strdup_printf("%s/%s/hicolor/%dx%d/apps/mogli.png",
                               bin, dirs[d], sizes[i], sizes[i]);
            p = gdk_pixbuf_new_from_file(f, NULL);
            g_free(f);
         }
         if(!p) continue;
         list = g_list_append(list, p);
         if(sizes[i] <= 128)
         {
            if(mog_logo) g_object_unref(mog_logo);
            mog_logo = g_object_ref(p);
         }
      }
      g_free(bin);
   }
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi icon: %u sizes from src/icons/hicolor%s\n",
              g_list_length(list), list ? "" : ": applications-science");
   if(list)
   {
      gtk_window_set_default_icon_list(list);
      g_list_free_full(list, g_object_unref);
   }
   else
      gtk_window_set_default_icon_name("applications-science");
}

/************************************************************************/
/*>void lx_init(void)
   ------------------
*//**

   Opens the display (exits if there is none), with the program's name
   for messages and its windows' class; the icons; mog: as the program's
   directory unless AMIGA_ASSIGN_MOG says otherwise; and the script
   (MOG_GTK_SCRIPT), if given.

-  31.12.26 Original   By: CLAUDE
*/
void lx_init(void)
{
   char *exe;
   /* the program's name (mogli, cpk, ...): its windows' class, which the
      desktop file's StartupWMClass matches
   */
   if(!g_get_prgname() &&
      (exe = g_file_read_link("/proc/self/exe", NULL)) != NULL)
   {
      char *base = g_path_get_basename(exe);
      g_set_prgname(base);
      g_free(base);
      g_free(exe);
   }
   app_name = g_get_prgname() ? g_get_prgname() : "MoGLi";
   g_set_application_name("MoGLi");
   if(!gtk_init_check(NULL, NULL))
   {
      fprintf(stderr, "%s: cannot open the display\n", app_name);
      exit(1);
   }
   inited = 1;
   exe = g_file_read_link("/proc/self/exe", NULL);
   set_icons(exe);
   g_free(exe);
   /* MoGLi runs its companions as mog:cpk and mog:convert: unless
      AMIGA_ASSIGN_MOG says otherwise, mog: is this program's directory
      (bin/), where they are built
   */
   if(!g_getenv("AMIGA_ASSIGN_MOG") &&
      (exe = g_file_read_link("/proc/self/exe", NULL)) != NULL)
   {
      char *dir = g_path_get_dirname(exe);
      g_setenv("AMIGA_ASSIGN_MOG", dir, TRUE);
      g_free(dir);
      g_free(exe);
   }
   if(g_getenv("MOG_GTK_SCRIPT"))
      script_start(g_getenv("MOG_GTK_SCRIPT"));
}

/************************************************************************/
/*>void lx_set_program(const char *name)
   -------------------------------------
*//**

   \param[in]     name     The program's name

   The program's name (its windows' class), before lx_init().

-  31.12.26 Original   By: CLAUDE
*/
void lx_set_program(const char *name)
{
   g_set_prgname(name);
}

/************************************************************************/
/*>void lx_set_handlers(void (*menu)(void *), void (*gadget)(void *),
                        void (*pick)(int, int), void (*resized)(int,
                        int), void (*quit)(void))
   ------------------------------------------------------------------
*//**

   \param[in]     menu     Called with the menu item chosen
   \param[in]     gadget   Called with the panel button pressed
   \param[in]     pick     Called with a click in the display (x, y in
                           pixels)
   \param[in]     resized  Called with the display's new width and height
   \param[in]     quit     Called when the window's close button is
                           pressed

   MoGLi's handlers for the window's events.

-  31.12.26 Original   By: CLAUDE
*/
void lx_set_handlers(void (*menu)(void *), void (*gadget)(void *),
                     void (*pick)(int, int), void (*resized)(int, int),
                     void (*quit)(void))
{
   on_menu = menu; on_gadget = gadget; on_pick = pick;
   on_resized = resized; on_quit = quit;
}

/************************************************************************/
/*>void lx_set_view_report(void (*fn)(void))
   -----------------------------------------
*//**

   \param[in]     fn       Called for the script command "view"

   The script command "view" (MOG_GTK_SCRIPT) calls fn: MoGLi prints its
   view coordinates.

-  31.12.26 Original   By: CLAUDE
*/
void lx_set_view_report(void (*fn)(void))
{
   on_view_report = fn;
}

/************************************************************************/
/*>void lx_set_script_command(int (*fn)(const char *line))
   -------------------------------------------------------
*//**

   \param[in]     fn       Called for the script command "command";
                           returns FALSE if the line could not be run

   The script command "command LINE" (MOG_GTK_SCRIPT) calls fn: MoGLi
   runs the line as a macro's (OPENMOG file, say: File > Open
   Coordinates has no MoG File now).

-  01.01.27 Original   By: CLAUDE
*/
void lx_set_script_command(int (*fn)(const char *line))
{
   on_command = fn;
}

/************************************************************************/
/*>struct Screen *lx_screen(void)
   ------------------------------
*//**

   \return                 The stand-in screen

   A stand-in for MoGLi's Screen, which nothing should use.

-  31.12.26 Original   By: CLAUDE
*/
struct Screen *lx_screen(void)
{
   return(&dummy_screen);
}

/************************************************************************/
/*>struct Window *lx_window(void)
   ------------------------------
*//**

   \return                 The stand-in window (the first, then the
                           second for any more)

   A stand-in for MoGLi's Windows, its RastPort the display's first
   buffer.

-  31.12.26 Original   By: CLAUDE
*/
struct Window *lx_window(void)
{
   struct Window *w =
      &dummy_window[dummy_windows < 1 ? dummy_windows++ : 1];
   w->RPort = &rport[0];
   w->WScreen = &dummy_screen;
   return(w);
}

/* ================================================================    */
/* Drawing                                                             */
/* ================================================================    */
/************************************************************************/
/*>static void alloc_buffers(int w, int h, int s)
   ----------------------------------------------
*//**

   \param[in]     w        The display's width (logical pixels)
   \param[in]     h        Its height
   \param[in]     s        The scale factor (device pixels a logical
                           pixel)

   Makes the display's two buffers (cleared), each w x h logical pixels.

-  31.12.26 Original   By: CLAUDE
*/
static void alloc_buffers(int w, int h, int s)
{
   int i;
   for(i = 0; i < 2; i++)
   {
      g_free(buf[i].pix);
      g_free(buf[i].label);
      buf[i].w = w * s;
      buf[i].h = h * s;
      buf[i].pix =
         g_malloc0((gsize)buf[i].w * buf[i].h * sizeof(guint32));
      buf[i].label = g_malloc0((gsize)buf[i].w * buf[i].h *
                               sizeof(guint32));
      buf[i].nanchor = buf[i].npoint = 0;
   }
   lw = w; lh = h; sc = s;
   inked[0] = inked[1] = 1;
}

/************************************************************************/
/*>static int bix(struct RastPort *rp)
   -----------------------------------
*//**

   \param[in]     rp       The RastPort
   \return                 Its buffer's number (0 or 1)

   The buffer a RastPort draws on.

-  31.12.26 Original   By: CLAUDE
*/
static int bix(struct RastPort *rp)
{
   return(rp == &rport[1] ? 1 : 0);
}

/************************************************************************/
/*>static void mark(int b)
   -----------------------
*//**

   \param[in]     b        The buffer's number

   The display is to be drawn again if buffer b is the one shown.

-  31.12.26 Original   By: CLAUDE
*/
static void mark(int b)
{
   if(b == shown && area) gtk_widget_queue_draw(area);
}

/************************************************************************/
/*>static int dev(int v)
   ---------------------
*//**

   \param[in]     v        A logical pixel's x or y
   \return                 The device pixel at its centre

   A logical pixel's position in device pixels.

-  31.12.26 Original   By: CLAUDE
*/
static int dev(int v)                   /* centre of a logical pixel   */
{
   return(v * sc + sc / 2);
}

/************************************************************************/
/*>struct RastPort *lx_rastport(int n)
   -----------------------------------
*//**

   \param[in]     n        1 or 2: the buffer
   \return                 Its RastPort

   The RastPort of MoGLi's first or second buffer.

-  31.12.26 Original   By: CLAUDE
*/
struct RastPort *lx_rastport(int n)
{
   return(&rport[n == 2 ? 1 : 0]);
}

/************************************************************************/
/*>void lx_set_pen(struct RastPort *rp, int pen)
   ---------------------------------------------
*//**

   \param[in,out] rp       The RastPort
   \param[in]     pen      The pen

   pen: LX_RGB | 0xRRGGBB, or a standard colour 0-15 (RastPort's FgPen, a
   byte, keeps only the latter)

-  31.12.26 Original   By: CLAUDE
*/
void lx_set_pen(struct RastPort *rp, int pen)
{
   rp->FgPen = (BYTE)(pen & 15);
   fg[bix(rp)] = (pen & LX_RGB) ? (guint32)pen & (LX_RGB | 0xFFFFFFu)
                                : (guint32)(pen & 15);
}

/************************************************************************/
/*>void lx_move(struct RastPort *rp, int x, int y)
   -----------------------------------------------
*//**

   \param[in,out] rp       The RastPort, its position set
   \param[in]     x        x (logical pixels)
   \param[in]     y        y

   As Move(): the RastPort's current position.

-  31.12.26 Original   By: CLAUDE
*/
void lx_move(struct RastPort *rp, int x, int y)
{
   rp->cp_x = (WORD)x;
   rp->cp_y = (WORD)y;
}

/************************************************************************/
/*>static void line(int b, int x0, int y0, int x1, int y1, guint32 pen,
                    int cx0, int cy0, int cx1, int cy1)
   --------------------------------------------------------------------
*//**

   \param[in]     b        The buffer's number
   \param[in]     x0       The line's first x (device pixels)
   \param[in]     y0       Its first y
   \param[in]     x1       Its second x
   \param[in]     y1       Its second y
   \param[in]     pen      The pen (LX_RGB | 0xRRGGBB, or a standard
                           colour)
   \param[in]     cx0      The clip box's left (device pixels)
   \param[in]     cy0      Its top
   \param[in]     cx1      Its right
   \param[in]     cy1      Its bottom

   A line between device pixels, clipped to [cx0,cx1] x [cy0,cy1]

-  31.12.26 Original   By: CLAUDE
*/
static void line(int b, int x0, int y0, int x1, int y1, guint32 pen,
                 int cx0, int cy0, int cx1, int cy1)
{
   Buf *B = &buf[b];
   int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
   int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
   int err = dx + dy, e2;
   if(cx0 < 0) cx0 = 0;
   if(cy0 < 0) cy0 = 0;
   if(cx1 >= B->w) cx1 = B->w - 1;
   if(cy1 >= B->h) cy1 = B->h - 1;
   if(!B->pix || cx0 > cx1 || cy0 > cy1) return;
   for(;;)
   {
      if(x0 >= cx0 && x0 <= cx1 && y0 >= cy0 && y0 <= cy1)
      {
         B->pix[(size_t)y0 * B->w + x0]   = pen;
         B->label[(size_t)y0 * B->w + x0] = 0;
      }
      if(x0 == x1 && y0 == y1) break;
      e2 = 2 * err;
      if(e2 >= dy)
      {
         err += dy;
         x0 += sx;
      }
      if(e2 <= dx)
      {
         err += dx;
         y0 += sy;
      }
   }
   inked[b] = 1;
   mark(b);
}


/************************************************************************/
/*>void lx_clip_draw(struct RastPort *rp, int x0, int y0, int x1, int y1,
                     int left, int top, int right, int bottom)
   ----------------------------------------------------------------------
*//**

   \param[in,out] rp       The RastPort, its position set to x1, y1
   \param[in]     x0       The line's first x (logical pixels)
   \param[in]     y0       Its first y
   \param[in]     x1       Its second x
   \param[in]     y1       Its second y
   \param[in]     left     The clip box's left (logical pixels)
   \param[in]     top      Its top
   \param[in]     right    Its right
   \param[in]     bottom   Its bottom

   As Draw(), the line from x0, y0 to x1, y1 clipped to the box.

-  31.12.26 Original   By: CLAUDE
*/
void lx_clip_draw(struct RastPort *rp, int x0, int y0, int x1, int y1,
                  int left, int top, int right, int bottom)
{
   line(bix(rp), dev(x0), dev(y0), dev(x1), dev(y1), fg[bix(rp)],
        left * sc, top * sc, (right + 1) * sc - 1,
        (bottom + 1) * sc - 1);
   lx_move(rp, x1, y1);
}

/************************************************************************/
/*>void lx_rect_fill(struct RastPort *rp, int x0, int y0, int x1, int y1)
   ----------------------------------------------------------------------
*//**

   \param[in]     rp       The RastPort
   \param[in]     x0       A corner's x (logical pixels)
   \param[in]     y0       Its y
   \param[in]     x1       The opposite corner's x
   \param[in]     y1       Its y

   As RectFill(): a filled box in the pen.

-  31.12.26 Original   By: CLAUDE
*/
void lx_rect_fill(struct RastPort *rp, int x0, int y0, int x1, int y1)
{
   int  b = bix(rp), x, y;
   Buf *B = &buf[b];
   if(x0 > x1)
   {
      int t = x0;
      x0 = x1;
      x1 = t;
   }
   if(y0 > y1)
   {
      int t = y0;
      y0 = y1;
      y1 = t;
   }
   x0 *= sc; y0 *= sc; x1 = (x1 + 1) * sc - 1; y1 = (y1 + 1) * sc - 1;
   if(x0 < 0) x0 = 0;
   if(y0 < 0) y0 = 0;
   if(x1 >= B->w) x1 = B->w - 1;
   if(y1 >= B->h) y1 = B->h - 1;
   if(!B->pix || x0 > x1) return;
   for(y = y0; y <= y1; y++)
      for(x = x0; x <= x1; x++)
      {
         B->pix[(size_t)y * B->w + x]   = fg[b];
         B->label[(size_t)y * B->w + x] = 0;
      }
   if(x0 == 0 && y0 == 0 && x1 == B->w - 1 && y1 == B->h - 1)
   {
      B->nanchor = B->npoint = 0;          /* no labels left           */
      inked[b]  = 0;
      ground[b] = fg[b];
   }
   else inked[b] = 1;
   mark(b);
}

/* The labels' font (LxTextFont()): Monospace, regular, 8 points at
   first, as mog.def's LABELFONT Courier and LABELSIZE 8
*/
static char  *sTextFamily = NULL;
static int    sTextBold   = FALSE,
              sTextItalic = FALSE;
static double sTextPoints = 8.0;
/* LxTextAnchor(), LxTextAnchorAdd(): the atoms (device pixels and
   depths) the labels drawn now are anchored to; none: no anchor
*/
static AnchorPoint *sTextPoint = NULL;
static int          sTextN     = 0,
                    sTextMax   = 0;

/************************************************************************/
/* Prototypes (30.12.26)
*/
static guint32 makeAnchor(Buf *B, guint32 merge);
static guint32 pixelLabel(Buf *B, guint32 old, guint32 label,
                          guint32 merged[][2], int *nmerged);

/* A picture drawn bigger than the window (LxRenderBegin()): the
   window's buffers, kept, and how many times bigger (text, lines)
*/
static int    sRendering = FALSE;
static Buf    sKeptBuf[2];
static int    sKeptWidth, sKeptHeight, sKeptScale;
static double sTextScale = 1.0;

/************************************************************************/
/*>void LxTextFont(const char *family, int bold, int italic,
                   double points)
   ---------------------------------------------------------
*//**

   \param[in]     family   A font family ("Sans", "Serif", "Monospace")
   \param[in]     bold     Bold
   \param[in]     italic   Italic
   \param[in]     points   The size in points, drawn at 96 dots an inch
                           (times the display's scale)

   Sets the font that lx_text() draws in from now on.

-  28.12.26 Original   By: CLAUDE
*/
void LxTextFont(const char *family, int bold, int italic, double points)
{
   g_free(sTextFamily);
   sTextFamily = g_strdup(family);
   sTextBold   = bold;
   sTextItalic = italic;
   sTextPoints = points;
}

/************************************************************************/
/*>static void textFont(cairo_t *cr)
   ---------------------------------
*//**

   \param[in]     cr       A Cairo context

   Gives cr the font set by LxTextFont(), at the display's scale, with
   no anti-aliasing and full hinting: lx_text() measures and draws the
   text with the same options, or the hinted letters, wider at a size
   that is not a whole number of pixels (8 points: 10.67), would be
   cut off at the right.

-  28.12.26 Original   By: CLAUDE
*/
static void textFont(cairo_t *cr)
{
   cairo_font_options_t *fo = cairo_font_options_create();

   cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_NONE);
   cairo_font_options_set_hint_style(fo, CAIRO_HINT_STYLE_FULL);
   cairo_font_options_set_hint_metrics(fo, CAIRO_HINT_METRICS_ON);
   cairo_set_font_options(cr, fo);
   cairo_font_options_destroy(fo);
   cairo_select_font_face(cr, sTextFamily ? sTextFamily : "Monospace",
                          sTextItalic ? CAIRO_FONT_SLANT_ITALIC
                                      : CAIRO_FONT_SLANT_NORMAL,
                          sTextBold ? CAIRO_FONT_WEIGHT_BOLD
                                    : CAIRO_FONT_WEIGHT_NORMAL);
   cairo_set_font_size(cr, sTextPoints * 96.0 / 72.0 * sc * sTextScale);
}

/************************************************************************/
/*>static void textCutOff(const unsigned char *data, int stride,
                          int width, int height, const char *str)
   ------------------------------------------------------------------
*//**

   \param[in]     data     lx_text()'s mask, the text drawn in it
   \param[in]     stride   Its bytes a row
   \param[in]     width    Its width
   \param[in]     height   Its height
   \param[in]     str      The text

   With MOG_GTK_DEBUG set, says so (on stderr) if the text reaches the
   mask's last column: it is wider than lx_text() measured it, and is
   cut off at the right (as a label's last letter was at 8 points).

-  28.12.26 Original   By: CLAUDE
*/
static void textCutOff(const unsigned char *data, int stride,
                       int width, int height, const char *str)
{
   int j;

   if(!g_getenv("MOG_GTK_DEBUG")) return;
   for(j = 0; j < height; j++)
   {
      if(data[j * stride + width - 1] >= 128)
      {
         fprintf(stderr, "MoGLi text cut off: %s\n", str);
         return;
      }
   }
}

/************************************************************************/
/*>void LxTextAnchor(int x, int y, double depth)
   ---------------------------------------------
*//**

   \param[in]     x        The pixel of the atom whose label lx_text()
                           draws from now on
   \param[in]     y
   \param[in]     depth    The atom's depth, OpenGL's (0 the nearest,
                           1 the farthest: LxGLLabelDepth()); less
                           than 0 for text that is no atom's label

   Each text lx_text() then draws is an atom label: shown whole if
   nothing in the scene is nearer than the atom at its pixel (the
   atom is seen), else not at all (overlay()). LxTextAnchorAdd() adds
   atoms: then it is shown if any of them is seen.

-  30.12.26 Original   By: CLAUDE
-  30.12.26 Atoms added by LxTextAnchorAdd()
*/
void LxTextAnchor(int x, int y, double depth)
{
   sTextN = 0;
   LxTextAnchorAdd(x, y, depth);
}

/************************************************************************/
/*>void LxTextAnchorAdd(int x, int y, double depth)
   ------------------------------------------------
*//**

   \param[in]     x        Another atom's pixel, for LxTextAnchor()'s
                           label
   \param[in]     y
   \param[in]     depth    Its depth, OpenGL's; less than 0: none

   The label is shown if this atom, or any other of its anchor, is
   seen: a residue's label, by any of its atoms.

-  30.12.26 Original   By: CLAUDE
*/
void LxTextAnchorAdd(int x, int y, double depth)
{
   AnchorPoint *point;

   if(depth < 0.0) return;
   if(sTextN == sTextMax)
   {
      sTextMax   = sTextMax ? 2 * sTextMax : 16;
      sTextPoint = g_realloc(sTextPoint, (gsize)sTextMax *
                             sizeof(AnchorPoint));
   }
   point        = &sTextPoint[sTextN++];
   point->x     = x * sc + sc / 2;
   point->y     = y * sc + sc / 2;
   point->depth = (float)MIN(depth, 1.0);
}

/************************************************************************/
/*>static guint32 makeAnchor(Buf *B, guint32 merge)
   ------------------------------------------------
*//**

   \param[in,out] B        A buffer
   \param[in]     merge    A label number already in B (0: none)
   \return                 A new anchor's label number (1 + its index)
                           for LxTextAnchor()'s atoms, and merge's

   For a label drawn over another (merge): their shared pixels are
   shown if either label is.

-  30.12.26 Original (newAnchor())   By: CLAUDE
-  30.12.26 Several atoms; merged with another label
*/
static guint32 makeAnchor(Buf *B, guint32 merge)
{
   int need = sTextN + (merge ? B->anchor[merge - 1].n : 0),
       first, k;

   if(B->npoint + need > B->maxpoint)
   {
      B->maxpoint = MAX(2 * B->maxpoint, B->npoint + need + 64);
      B->point    = g_realloc(B->point, (gsize)B->maxpoint *
                              sizeof(AnchorPoint));
   }
   if(B->nanchor == B->maxanchor)
   {
      B->maxanchor = B->maxanchor ? 2 * B->maxanchor : 64;
      B->anchor    = g_realloc(B->anchor, (gsize)B->maxanchor *
                               sizeof(Anchor));
   }
   first = B->npoint;
   for(k = 0; merge && k < B->anchor[merge - 1].n; k++)
      B->point[B->npoint++] = B->point[B->anchor[merge - 1].first + k];
   for(k = 0; k < sTextN; k++)
      B->point[B->npoint++] = sTextPoint[k];
   B->anchor[B->nanchor].first = first;
   B->anchor[B->nanchor].n     = B->npoint - first;
   return((guint32)++B->nanchor);
}

/************************************************************************/
/*>static guint32 pixelLabel(Buf *B, guint32 old, guint32 label,
                             guint32 merged[][2], int *nmerged)
   ---------------------------------------------------------------
*//**

   \param[in,out] B        A buffer
   \param[in]     old      The label number of a pixel lx_text() draws
                           (0: none)
   \param[in]     label    The text's (0: none: no atom's label)
   \param[in,out] merged   The labels merged with this text so far:
                           old's and the merged one's numbers
   \param[in,out] nmerged  How many (at most LX_MAXMERGED)
   \return                 The pixel's label number now: one that is
                           shown if old's or label's is

-  30.12.26 Original   By: CLAUDE
*/
static guint32 pixelLabel(Buf *B, guint32 old, guint32 label,
                          guint32 merged[][2], int *nmerged)
{
   int k;

   if(!label || !old || old == label) return(label);
   for(k = 0; k < *nmerged; k++)
   {
      if(merged[k][0] == old || merged[k][1] == old)
         return(merged[k][1]);
   }
   if(*nmerged == LX_MAXMERGED) return(label);
   merged[*nmerged][0] = old;
   merged[*nmerged][1] = makeAnchor(B, old);
   return(merged[(*nmerged)++][1]);
}

/************************************************************************/
/*>void lx_text(struct RastPort *rp, const char *s, int n)
   -------------------------------------------------------
*//**

   \param[in,out] rp       The RastPort, its position moved past the text
   \param[in]     s        The text
   \param[in]     n        The number of characters of it

   Text: drawn without anti-aliasing into a mask, then in the pen, with
   its baseline at the current position (as Text() on the Amiga), in the
   labels' font (LxTextFont()); an atom label if LxTextAnchor() says so

-  28.12.26 Original   By: CLAUDE
*/
void lx_text(struct RastPort *rp, const char *s, int n)
{
   int   b = bix(rp), i, j, W, H, X0, Y0, stride, nmerged = 0;
   guint32 label, merged[LX_MAXMERGED][2];
   Buf  *B = &buf[b];
   char *str = g_strndup(s, (gsize)(n < 0 ? 0 : n));
   cairo_surface_t     *mask;
   cairo_t             *cr;
   cairo_font_extents_t  fe;
   cairo_text_extents_t  te;
   unsigned char        *data;

   mask = cairo_image_surface_create(CAIRO_FORMAT_A8, 1, 1);
   cr = cairo_create(mask);
   textFont(cr);
   cairo_font_extents(cr, &fe);
   cairo_text_extents(cr, str, &te);
   cairo_destroy(cr);
   cairo_surface_destroy(mask);

   W = (int)ceil(MAX(te.x_advance, te.x_bearing + te.width)) + 2;
   H = (int)ceil(fe.ascent + fe.descent) + 2;
   mask = cairo_image_surface_create(CAIRO_FORMAT_A8, W, H);
   cr = cairo_create(mask);
   textFont(cr);
   cairo_move_to(cr, 1, 1 + fe.ascent);
   cairo_show_text(cr, str);
   cairo_destroy(cr);
   cairo_surface_flush(mask);
   data   = cairo_image_surface_get_data(mask);
   stride = cairo_image_surface_get_stride(mask);
   textCutOff(data, stride, W, H, str);
   label = (B->pix && sTextN) ? makeAnchor(B, 0) : 0;
   X0 = rp->cp_x * sc - 1;
   Y0 = rp->cp_y * sc - 1 - (int)ceil(fe.ascent);
   if(B->pix)
      for(j = 0; j < H; j++)
         for(i = 0; i < W; i++)
         {
            int X = X0 + i, Y = Y0 + j;
            if(data[j * stride + i] >= 128 && X >= 0 && Y >= 0 &&
               X < B->w && Y < B->h)
            {
               size_t at = (size_t)Y * B->w + X;
               B->pix[at]   = fg[b];
               B->label[at] = pixelLabel(B, B->label[at], label, merged,
                                         &nmerged);
            }
         }
   cairo_surface_destroy(mask);
   rp->cp_x = (WORD)(rp->cp_x + (int)ceil(te.x_advance / sc));
   g_free(str);
   inked[b] = 1;
   mark(b);
}

/************************************************************************/
/*>void lx_view(int n)
   -------------------
*//**

   \param[in]     n        1 or 2: the buffer

   The buffer that lx_swap() shows next.

-  31.12.26 Original   By: CLAUDE
*/
void lx_view(int n)
{
   next_view = n == 2 ? 1 : 0;
}

/* Show the chosen buffer, at most 50 times a second, and let GTK paint
 * it and handle input (e.g. the release of a control button)
*/
static char *frame_png = NULL;  /* script's pngframe: the next frame   */
/************************************************************************/
/*>void lx_swap(void)
   ------------------
*//**

   Shows the buffer lx_view() gave, at most every 20 ms (50 frames a
   second), and handles the GTK events waiting. A frame asked for by the
   script ("png") is saved first.

-  31.12.26 Original   By: CLAUDE
*/
void lx_swap(void)
{
   gint64 now;
   shown = next_view;
   if(sRendering) return;          /* not shown (LxRenderBegin())      */
   if(frame_png)
   {
      lx_save_png(frame_png);
      g_free(frame_png);
      frame_png = NULL;
   }
   if(area) gtk_widget_queue_draw(area);
   while((now = g_get_monotonic_time()) < last_swap + 20000)
   {
      pump();
      if((now = g_get_monotonic_time()) < last_swap + 20000)
         g_usleep((gulong)MIN(2000, last_swap + 20000 - now));
   }
   last_swap = now;
   pump();
}

/************************************************************************/
/*>static guint32 argb(int pen)
   ----------------------------
*//**

   \param[in]     pen      A standard colour (0 to 15)
   \return                 Its colour in the palette, 0xFFRRGGBB

   A standard colour as 0xFFRRGGBB.

-  31.12.26 Original   By: CLAUDE
*/
static guint32 argb(int pen)
{
   guint16 c = pal[pen & 15];
   return(0xFF000000u | ((guint32)((c >> 8) & 15) * 0x11u) << 16 |
          ((guint32)((c >> 4) & 15) * 0x11u) << 8 |
          (guint32)(c & 15) * 0x11u);
}

/************************************************************************/
/*>unsigned long lx_rgb(int colour)
   --------------------------------
*//**

   \param[in]     colour   A colour: LX_RGB | 0xRRGGBB, or a standard
                           colour
   \return                 Its 0xRRGGBB

   A colour as 0xRRGGBB, either kind.

-  31.12.26 Original   By: CLAUDE
*/
unsigned long lx_rgb(int colour)
{
   return((colour & LX_RGB) ? (unsigned long)colour & 0xFFFFFFul
                            : (unsigned long)(argb(colour) & 0xFFFFFFu));
}

/************************************************************************/
/*>static void rgba_of(int colour, GdkRGBA *c)
   -------------------------------------------
*//**

   \param[in]     colour   A colour: LX_RGB | 0xRRGGBB, or a standard
                           colour
   \param[out]    c        The colour

   A colour as GDK's.

-  31.12.26 Original   By: CLAUDE
*/
static void rgba_of(int colour, GdkRGBA *c)
{
   unsigned long v = lx_rgb(colour);
   c->red   = ((v >> 16) & 0xFF) / 255.0;
   c->green = ((v >> 8) & 0xFF) / 255.0;
   c->blue  = (v & 0xFF) / 255.0;
   c->alpha = 1.0;
}

/************************************************************************/
/*>static int colour_of(const GdkRGBA *c)
   --------------------------------------
*//**

   \param[in]     c        GDK's colour
   \return                 It as LX_RGB | 0xRRGGBB

   A colour from GDK's.

-  31.12.26 Original   By: CLAUDE
*/
static int colour_of(const GdkRGBA *c)
{
   return(LX_RGB | (int)((guint32)(c->red   * 255 + 0.5) << 16 |
                         (guint32)(c->green * 255 + 0.5) << 8  |
                         (guint32)(c->blue  * 255 + 0.5)));
}

/************************************************************************/
/*>static int script_colour(const char *t)
   ---------------------------------------
*//**

   \param[in]     t        The text
   \return                 The colour, LX_RGB | 0xRRGGBB

   A script's colour: #RRGGBB (not a standard colour's number 0-15,
   since); -1 if it is not one

-  28.12.26 Original   By: CLAUDE
*/
static int script_colour(const char *t)
{
   char *end;
   long  v;
   if(*t != '#' || !isxdigit((unsigned char)t[1])) return(-1);
   v = strtol(t + 1, &end, 16);
   return(end == t + 7 && !*end ? LX_RGB | (int)v : -1);
}

/************************************************************************/
/*>static cairo_surface_t *picture(int b, cairo_surface_t *s)
   ----------------------------------------------------------
*//**

   \param[in]     b        The buffer's number
   \param[in]     s        The image to draw into (NULL: a new one)
   \return                 The image

   buf[b] into a device-size image (standard colours through the palette)

-  31.12.26 Original   By: CLAUDE
*/
static cairo_surface_t *picture(int b, cairo_surface_t *s)
{
   Buf     *B = &buf[b];
   guint32  lut[16];
   guint8  *data;
   int      x, y, stride, i;
   if(!s) s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, B->w, B->h);
   for(i = 0; i < 16; i++) lut[i] = argb(i);
   cairo_surface_flush(s);
   data   = cairo_image_surface_get_data(s);
   stride = cairo_image_surface_get_stride(s);
   /* The display drawn again by OpenGL and read back (the buffer is
      only what MoGLi draws over it)
   */
   if(b == shown)
   {
      guint32 *px = g_malloc((gsize)B->w * B->h * sizeof(guint32));
      if(lx_gl_read(area, px, B->w, B->h, lw, lh))
      {
         for(y = 0; y < B->h; y++)
            memcpy(data + (size_t)y * stride, px + (size_t)y * B->w,
                   (size_t)B->w * sizeof(guint32));
         g_free(px);
         cairo_surface_mark_dirty(s);
         return(s);
      }
      g_free(px);
   }
   for(y = 0; y < B->h; y++)
   {
      guint32       *row = (guint32 *)(data + (size_t)y * stride);
      const guint32 *p   = B->pix + (size_t)y * B->w;
      for(x = 0; x < B->w; x++)
         row[x] = (p[x] & LX_RGB) ? 0xFF000000u | (p[x] & 0xFFFFFFu)
                                  : lut[p[x] & 15];
   }
   cairo_surface_mark_dirty(s);
   return(s);
}

/************************************************************************/
/*>static const guint32 *overlay(int *w, int *h, lx_gl_seen_fn seen)
   -----------------------------------------------------------------
*//**

   \param[out]    w        The width (device pixels)
   \param[out]    h        The height
   \param[in]     seen     The scene's test of whether an atom is seen
                           there
   \return                 The pixels (NULL for none)

   OpenGL: MoGLi's own drawing (the shown buffer) to go over the scene,
   0xAARRGGBB, clear where it is the background colour, and where it is
   the label of an atom not seen (seen(): something nearer at its pixel)

-  30.12.26 Original   By: CLAUDE
*/
static const guint32 *overlay(int *w, int *h, lx_gl_seen_fn seen)
{
   static guint32 *ov = NULL;
   static gsize    n = 0;
   static guint8  *shownLabel = NULL;
   static int      nShown     = 0;
   int             k;
   Buf            *B = &buf[shown];
   guint32         lut[16], key = (guint32)lx_gl_background(), c;
   gsize           i, need;
   if(!B->pix) return(NULL);
   for(i = 0; i < 16; i++) lut[i] = argb((int)i) & 0xFFFFFFu;
   /* nothing on it but the background                                 */
   if(!inked[shown] &&
      ((ground[shown] & LX_RGB) ? (ground[shown] & 0xFFFFFFu)
                                : lut[ground[shown] & 15]) == key)
      return(NULL);
   need = (gsize)B->w * B->h;
   if(need > n)
   {
      g_free(ov);
      ov = g_malloc(need * sizeof(guint32));
      n = need;
   }
   if(B->nanchor > nShown)
   {
      nShown     = B->nanchor;
      shownLabel = g_realloc(shownLabel, (gsize)nShown);
   }
   for(k = 0; k < B->nanchor; k++)       /* each label: an atom seen?  */
   {
      const Anchor *anchor = &B->anchor[k];
      int           p;

      shownLabel[k] = FALSE;
      for(p = anchor->first; p < anchor->first + anchor->n &&
                             !shownLabel[k]; p++)
      {
         shownLabel[k] = (guint8)seen(B->point[p].x, B->point[p].y,
                                      B->point[p].depth);
      }
   }
   for(i = 0; i < need; i++)
   {
      guint32 p = B->pix[i];
      c = (p & LX_RGB) ? (p & 0xFFFFFFu) : lut[p & 15];
      ov[i] = (c == key || (B->label[i] && !shownLabel[B->label[i] - 1]))
              ? 0u : 0xFF000000u | c;
   }
   *w = B->w;
   *h = B->h;
   return(ov);
}

/************************************************************************/
/*>void lx_set_rgb4(int n, int r, int g, int b)
   --------------------------------------------
*//**

   \param[in]     n        The standard colour (0 to 15)
   \param[in]     r        Its red (0 to 15)
   \param[in]     g        Its green
   \param[in]     b        Its blue

   As SetRGB4(): a standard colour in the palette.

-  31.12.26 Original   By: CLAUDE
*/
void lx_set_rgb4(int n, int r, int g, int b)
{
   pal[n & 15] = (guint16)(((r & 15) << 8) | ((g & 15) << 4) | (b & 15));
   if(area) gtk_widget_queue_draw(area);
}

/************************************************************************/
/*>unsigned short lx_get_rgb4(int n)
   ---------------------------------
*//**

   \param[in]     n        The standard colour (0 to 15)
   \return                 It as 0xRGB (4 bits each)

   As GetRGB4(): a standard colour in the palette.

-  31.12.26 Original   By: CLAUDE
*/
unsigned short lx_get_rgb4(int n)
{
   return(pal[n & 15]);
}

/************************************************************************/
/*>void lx_load_rgb4(const unsigned short *colours, int n)
   -------------------------------------------------------
*//**

   \param[in]     colours  The colours, 0xRGB (4 bits each)
   \param[in]     n        The number of them (the first 16 are used)

   As LoadRGB4(): the palette's standard colours.

-  31.12.26 Original   By: CLAUDE
*/
void lx_load_rgb4(const unsigned short *colours, int n)
{
   int i;
   for(i = 0; i < n && i < 16; i++) pal[i] = colours[i] & 0xFFF;
   if(area) gtk_widget_queue_draw(area);
}

/************************************************************************/
/*>int lx_save_png(const char *file)
   ---------------------------------
*//**

   \param[in]     file     The file's name
   \return                 TRUE if written (else a message)

   Saves the display, as it is shown, as a PNG file.

-  31.12.26 Original   By: CLAUDE
*/
int lx_save_png(const char *file)
{
   cairo_surface_t *s;
   int ok;
   if(!buf[shown].pix) return(0);
   s  = picture(shown, NULL);
   ok = cairo_surface_write_to_png(s, file) == CAIRO_STATUS_SUCCESS;
   cairo_surface_destroy(s);
   if(!ok)
      lx_message(0, "Unable to write the picture", file, NULL, NULL);
   return(ok);
}

/************************************************************************/
/*>int LxRenderBegin(int width, int height, double scale)
   -----------------------------------------------------
*//**

   \param[in]     width    The picture's width (pixels)
   \param[in]     height   Its height
   \param[in]     scale    How many times bigger than on the screen its
                           text and lines are
   \return                 TRUE if MoGLi can now draw it; FALSE if not
                           (no OpenGL, or already drawing one)

   MoGLi then draws into buffers of width x height pixels (one device
   pixel each), not the window's, which are kept; the labels' font is
   scale times as big, OpenGL's lines as wide; and nothing is shown
   (lx_swap() only changes buffers). MoGLi sets its display's size,
   and its zoom, to match (src/mogli/plot.c), draws, saves it
   (LxRenderSave()), and ends it (LxRenderEnd()).

-  28.12.26 Original   By: CLAUDE
*/
int LxRenderBegin(int width, int height, double scale)
{
   int i;

   if(sRendering || !area || !gtk_widget_get_realized(area) ||
      width < 1 || height < 1)
   {
      return(FALSE);
   }
   for(i = 0; i < 2; i++)
   {
      sKeptBuf[i]       = buf[i];
      buf[i].pix        = NULL;
      buf[i].label      = NULL;
      buf[i].anchor     = NULL;
      buf[i].point      = NULL;
      buf[i].nanchor    = buf[i].maxanchor = 0;
      buf[i].npoint     = buf[i].maxpoint  = 0;
   }
   sKeptWidth  = lw;
   sKeptHeight = lh;
   sKeptScale  = sc;
   alloc_buffers(width, height, 1);
   sTextScale = scale;
   LxGLLineWidth(scale);
   sRendering = TRUE;
   return(TRUE);
}

/************************************************************************/
/*>int LxRenderSave(const char *file)
   ----------------------------------
*//**

   \param[in]     file     A PNG file
   \return                 TRUE if written

   The picture MoGLi has drawn since LxRenderBegin(), OpenGL's scene
   and MoGLi's own drawing over it, as lx_save_png() saves the window.

-  28.12.26 Original   By: CLAUDE
*/
int LxRenderSave(const char *file)
{
   return(sRendering && lx_save_png(file));
}

/************************************************************************/
/*>unsigned char *LxRenderPixels(int *width, int *height)
   ------------------------------------------------------
*//**

   \param[out]    width    The picture's width (pixels)
   \param[out]    height   Its height
   \return                 Its pixels, from the top row down, each
                           red, green and blue (a byte each; freed by
                           the caller with free()); NULL if there is
                           none (not drawing one, or no memory)

   The picture MoGLi has drawn since LxRenderBegin(), as LxRenderSave()
   would save it, for File > Plot's PDF and PostScript (pdfplot.c).

-  31.12.26 Original   By: CLAUDE
*/
unsigned char *LxRenderPixels(int *width, int *height)
{
   cairo_surface_t *s;
   unsigned char   *rgb, *data;
   int              w, h, stride, x, y;

   if(!sRendering || !buf[shown].pix) return(NULL);
   s = picture(shown, NULL);
   cairo_surface_flush(s);
   w      = cairo_image_surface_get_width(s);
   h      = cairo_image_surface_get_height(s);
   stride = cairo_image_surface_get_stride(s);
   data   = cairo_image_surface_get_data(s);
   if((rgb = malloc((size_t)w * h * 3)) != NULL)
   {
      for(y = 0; y < h; y++)
      {
         for(x = 0; x < w; x++)
         {
            guint32        p = *(guint32 *)(data + (size_t)y * stride +
                                            4 * x);
            unsigned char *o = rgb + ((size_t)y * w + x) * 3;

            o[0] = (p >> 16) & 0xFF;
            o[1] = (p >> 8)  & 0xFF;
            o[2] =  p        & 0xFF;
         }
      }
      *width  = w;
      *height = h;
   }
   cairo_surface_destroy(s);
   return(rgb);
}

/************************************************************************/
/*>void LxRenderEnd(void)
   ----------------------
*//**

   Back to the window's buffers, text and lines (LxRenderBegin()).
   MoGLi then draws the window again.

-  28.12.26 Original   By: CLAUDE
*/
void LxRenderEnd(void)
{
   int i;

   if(!sRendering) return;
   for(i = 0; i < 2; i++)
   {
      g_free(buf[i].pix);
      g_free(buf[i].label);
      g_free(buf[i].anchor);
      g_free(buf[i].point);
      buf[i]   = sKeptBuf[i];
      inked[i] = 1;
   }
   lw         = sKeptWidth;
   lh         = sKeptHeight;
   sc         = sKeptScale;
   sTextScale = 1.0;
   LxGLLineWidth(1.0);
   sRendering = FALSE;
}

/* The display's size has changed: new buffers, and MoGLi redraws, once
 * it is not in the middle of something (it may be drawing)
*/
static guint resize_source = 0;
/************************************************************************/
/*>void lx_busy(int on)
   --------------------
*//**

   \param[in]     on       TRUE at the start of the work, FALSE at its
                           end

   Work outside a menu, button or click (a file read at the start): while
   on, as during those, a resize does not redraw until it ends.

-  31.12.26 Original   By: CLAUDE
*/
void lx_busy(int on)
{
   if(on) busy++;
   else if(busy > 0) busy--;
}

/************************************************************************/
/*>int LxBusy(void)
   ----------------
*//**

   \return                 TRUE while MoGLi is inside an operation (a
                           menu item's, say): a window of its own
                           (mog_seq.c) then does nothing to the display

-  30.12.26 Original   By: CLAUDE
*/
int LxBusy(void)
{
   return(busy > 0);
}

/************************************************************************/
/*>static gboolean resized_idle(gpointer data)
   -------------------------------------------
*//**

   \param[in]     data     Unused
   \return                 G_SOURCE_CONTINUE while busy, else
                           G_SOURCE_REMOVE

   After a resize: MoGLi is told (on_resized), once it is not busy.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean resized_idle(gpointer data)
{
   (void)data;
   if(busy && !waiting) return(G_SOURCE_CONTINUE);
   resize_source = 0;
   if(on_resized) on_resized(lw, lh);
   return(G_SOURCE_REMOVE);
}

/************************************************************************/
/*>static void on_size(GtkWidget *w, GdkRectangle *a, gpointer data)
   -----------------------------------------------------------------
*//**

   \param[in]     w        The display
   \param[in,out] a        Its new size
   \param[in]     data     Unused

   The display's size-allocate signal: its buffers made the new size, and
   MoGLi told soon after (resized_idle()).

-  31.12.26 Original   By: CLAUDE
*/
static void on_size(GtkWidget *w, GdkRectangle *a, gpointer data)
{
   int s = gtk_widget_get_scale_factor(w);
   (void)data;
   if(a->width == lw && a->height == lh && s == sc) return;
   alloc_buffers(MAX(a->width, 1), MAX(a->height, 1), MAX(s, 1));
   if(!resize_source)
      resize_source = g_timeout_add(20, resized_idle, NULL);
}

/* ================================================================    */
/* Menus, from MoGLi's Intuition menus                                 */
/* ================================================================    */
#define MAXMENU 8
#define MAXITEM 32
#define MAXSUB  16
static GtkWidget *menu_w[MAXMENU];
static GtkWidget *item_w[MAXMENU][MAXITEM];
static GtkWidget *sub_w[MAXMENU][MAXITEM][MAXSUB];
static struct
{
   struct MenuItem *item;
   GtkWidget *w;
   gulong id;
} recs[256];
static int nrecs = 0;

/* Amiga labels that mean something else here                          */
static const char *const relabel[][2] = {
   { "Screen To Back", "Minimise Window" },
   { "IFF",            "PNG Picture" },
};

/************************************************************************/
/*>static char *item_text(struct MenuItem *it)
   -------------------------------------------
*//**

   \param[in]     it       The menu item
   \return                 Its label (g_free() it), less spaces; some
                           Amiga labels changed (relabel[])

   A menu item's label.

-  31.12.26 Original   By: CLAUDE
*/
static char *item_text(struct MenuItem *it)
{
   struct IntuiText *t = (it->Flags & ITEMTEXT) ? it->ItemFill : NULL;
   char *s =
      g_strstrip(g_strdup(t && t->IText ? (char *)t->IText : "?"));
   size_t i;
   for(i = 0; i < G_N_ELEMENTS(relabel); i++)
      if(!strcmp(s, relabel[i][0]))
      {
         g_free(s);
         return(g_strdup(relabel[i][1]));
      }
   return(s);
}

/************************************************************************/
/*>static void on_item(GtkMenuItem *mi, gpointer data)
   ---------------------------------------------------
*//**

   \param[in]     mi       The GTK menu item
   \param[in]     data     Its MenuItem

   A menu item chosen: its tick kept in the MenuItem's flags, and MoGLi
   told (on_menu); not while it is busy (a tick is put back).

-  31.12.26 Original   By: CLAUDE
*/
static void on_item(GtkMenuItem *mi, gpointer data)
{
   struct MenuItem *it = data;
   if(GTK_IS_CHECK_MENU_ITEM(mi))
   {
      int on = gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(mi));
      if(busy)                      /* not now: put the tick back      */
      {
         int i;
         for(i = 0; i < nrecs; i++)
            if(recs[i].item == it)
            {
               g_signal_handler_block(mi, recs[i].id);
               gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mi),
                                              !on);
               g_signal_handler_unblock(mi, recs[i].id);
            }
         return;
      }
      if(on) it->Flags |= CHECKED;
      else   it->Flags &= (UWORD)~CHECKED;
   }
   if(busy || !on_menu) return;
   busy++;
   on_menu(it);
   busy--;
}

/************************************************************************/
/*>static GtkWidget *make_item(struct MenuItem *it)
   ------------------------------------------------
*//**

   \param[in,out] it       The MenuItem
   \return                 The GTK menu item

   Makes a GTK menu item from an Amiga MenuItem: its tick, whether it is
   enabled, its Ctrl shortcut, and on_item() when chosen.

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *make_item(struct MenuItem *it)
{
   char      *text = item_text(it);
   GtkWidget *mi;
   if(it->Flags & CHECKIT)
   {
      mi = gtk_check_menu_item_new_with_label(text);
      gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mi),
                                     (it->Flags & CHECKED) != 0);
   }
   else
      mi = gtk_menu_item_new_with_label(text);
   g_free(text);
   if(!(it->Flags & ITEMENABLED)) gtk_widget_set_sensitive(mi, FALSE);
   if((it->Flags & COMMSEQ) && it->Command)
      gtk_widget_add_accelerator(mi, "activate", accel,
                                 gdk_unicode_to_keyval(
                                    (guint32)tolower(
                                       (unsigned char)it->Command)),
                                 GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
   if(!it->SubItem && nrecs < (int)G_N_ELEMENTS(recs))
   {
      recs[nrecs].item = it;
      recs[nrecs].w    = mi;
      recs[nrecs].id   = g_signal_connect(mi, "activate",
                                          G_CALLBACK(on_item), it);
      nrecs++;
   }
   return(mi);
}

/************************************************************************/
/*>static GtkWidget *build_menus(struct Menu *menus)
   -------------------------------------------------
*//**

   \param[in]     menus    The Amiga menus
   \return                 The menu bar

   Makes the menu bar from MoGLi's Amiga menus, their items and sub-
   items, noting each widget by its Amiga number (for lx_menu_enable()).

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *build_menus(struct Menu *menus)
{
   GtkWidget       *bar = gtk_menu_bar_new();
   struct Menu     *m;
   int              mn, in, sn;
   for(m = menus, mn = 0; m && mn < MAXMENU; m = m->NextMenu, mn++)
   {
      char            *name = g_strstrip(g_strdup((char *)m->MenuName));
      GtkWidget       *top = gtk_menu_item_new_with_label(name);
      GtkWidget       *menu = gtk_menu_new();
      struct MenuItem *it;
      g_free(name);
      gtk_menu_set_accel_group(GTK_MENU(menu), accel);
      for(it = m->FirstItem, in = 0; it && in < MAXITEM;
          it = it->NextItem, in++)
      {
         GtkWidget *mi = make_item(it);
         item_w[mn][in] = mi;
         if(it->SubItem)
         {
            GtkWidget       *sub = gtk_menu_new();
            struct MenuItem *si;
            gtk_menu_set_accel_group(GTK_MENU(sub), accel);
            for(si = it->SubItem, sn = 0; si && sn < MAXSUB;
                si = si->NextItem, sn++)
            {
               sub_w[mn][in][sn] = make_item(si);
               gtk_menu_shell_append(GTK_MENU_SHELL(sub),
                                     sub_w[mn][in][sn]);
            }
            gtk_menu_item_set_submenu(GTK_MENU_ITEM(mi), sub);
         }
         gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
      }
      gtk_menu_item_set_submenu(GTK_MENU_ITEM(top), menu);
      if(!(m->Flags & MENUENABLED)) gtk_widget_set_sensitive(top, FALSE);
      menu_w[mn] = top;
      gtk_menu_shell_append(GTK_MENU_SHELL(bar), top);
   }
   return(bar);
}

/* An Amiga menu number: menu (5 bits), item (6), sub-item (5)         */
/************************************************************************/
/*>static void on_extra_item(GtkMenuItem *mi, gpointer data)
   ---------------------------------------------------------
*//**

   \param[in]     mi       The GTK menu item
   \param[in]     data     Its function (an LXFNBOX)

   A GTK-only item, label, in menu number menu before the item whose text
   is before (or at the end): fn when chosen. Not in the Amiga menus, so
   it leaves their item numbers as they were.

-  31.12.26 Original   By: CLAUDE
*/
static void on_extra_item(GtkMenuItem *mi, gpointer data)
{
   (void)mi;
   if(busy) return;
   busy++;
   ((LXFNBOX *)data)->fn();
   busy--;
}

/************************************************************************/
/*>static gpointer fnBox(void (*fn)(void))
   ---------------------------------------
*//**

   \param[in]     fn       A function
   \return                 fn in a box allocated for it, a signal's
                           or a closure's data (ISO C has no
                           conversion of a function pointer to
                           gpointer); freed with fnBoxFree()

-  31.12.26 Original   By: CLAUDE
*/
static gpointer fnBox(void (*fn)(void))
{
   LXFNBOX *box = g_new(LXFNBOX, 1);

   box->fn = fn;
   return(box);
}

/************************************************************************/
/*>static void fnBoxFree(gpointer data, GClosure *closure)
   -------------------------------------------------------
*//**

   \param[in]     data     A box from fnBox()
   \param[in]     closure  Unused

   Frees the box, when its signal or closure goes.

-  31.12.26 Original   By: CLAUDE
*/
static void fnBoxFree(gpointer data, GClosure *closure)
{
   (void)closure;
   g_free(data);
}

/************************************************************************/
/*>static int menuPosition(GtkWidget *shell, const char *before)
   -------------------------------------------------------------
*//**

   \param[in]     shell    The menu
   \param[in]     before   The label of the item it goes before (NULL: at
                           the end)
   \return                 The position (-1: at the end)

   Where in shell an item goes before the item labelled before (-1: at
   the end; from menu_insert())

-  30.12.26 Original   By: CLAUDE
*/
static int menuPosition(GtkWidget *shell, const char *before)
{
   GList *kids, *l;
   int    pos = -1, i;
   kids  = gtk_container_get_children(GTK_CONTAINER(shell));
   for(l = kids, i = 0; l; l = l->next, i++)
      if(before && !strcmp(gtk_menu_item_get_label(l->data) ?
                           gtk_menu_item_get_label(l->data) : "",
                           before))
         pos = i;
   g_list_free(kids);
   return(pos);
}

/************************************************************************/
/*>static GtkWidget *menu_insert(GtkWidget *shell, const char *before,
                                 const char *label, void (*fn)(void))
   -------------------------------------------------------------------
*//**

   \param[in]     shell    The menu
   \param[in]     before   The label of the item it goes before (NULL: at
                           the end)
   \param[in]     label    The new item's label
   \param[in]     fn       The function it calls (NULL: it has a sub-
                           menu)
   \return                 The new item

   Inserts a GTK-only item in a menu.

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *menu_insert(GtkWidget *shell, const char *before,
                              const char *label, void (*fn)(void))
{
   GtkWidget *mi;
   int        pos = menuPosition(shell, before);
   mi = gtk_menu_item_new_with_label(label);
   if(fn)
      g_signal_connect_data(mi, "activate", G_CALLBACK(on_extra_item),
                            fnBox(fn), fnBoxFree, 0);
   else                                   /* a sub-menu, to be filled  */
      gtk_menu_item_set_submenu(GTK_MENU_ITEM(mi), gtk_menu_new());
   gtk_menu_shell_insert(GTK_MENU_SHELL(shell), mi, pos);
   gtk_widget_show(mi);
   return(mi);
}

/************************************************************************/
/*>void lx_menu_add(int menu, const char *before, const char *label,
                    void (*fn)(void))
   -----------------------------------------------------------------
*//**

   \param[in]     menu     The menu's number
   \param[in]     before   The label of the item it goes before (NULL: at
                           the end)
   \param[in]     label    The new item's label
   \param[in]     fn       The function it calls (NULL: it has a sub-
                           menu)

   A GTK-only item in menu number menu, before the item labelled before
   (NULL: at the end); the Amiga menus' item numbers stay as they were.
   With fn NULL, the item has a sub-menu, which lx_submenu_add() fills

-  31.12.26 Original   By: CLAUDE
*/
void lx_menu_add(int menu, const char *before, const char *label,
                 void (*fn)(void))
{
   if(menu < 0 || menu >= MAXMENU || !menu_w[menu]) return;
   menu_insert(gtk_menu_item_get_submenu(GTK_MENU_ITEM(menu_w[menu])),
               before, label, fn);
}

static GtkWidget *find_item(GtkWidget *shell, const char *name);
/************************************************************************/
/*>void lx_submenu_add(int menu, const char *item, const char *before,
                       const char *label, void (*fn)(void))
   -------------------------------------------------------------------
*//**

   \param[in]     menu     The menu's number
   \param[in]     item     The label of the item whose sub-menu it goes
                           in
   \param[in]     before   The label of the item it goes before (NULL: at
                           the end)
   \param[in]     label    The new item's label
   \param[in]     fn       The function it calls

   A GTK-only item in the sub-menu of an item of menu number menu (one
   lx_menu_add() made with fn NULL).

-  31.12.26 Original   By: CLAUDE
*/
void lx_submenu_add(int menu, const char *item, const char *before,
                    const char *label, void (*fn)(void))
{
   GtkWidget *it, *sub;
   if(menu < 0 || menu >= MAXMENU || !menu_w[menu]) return;
   it  =
      find_item(gtk_menu_item_get_submenu(GTK_MENU_ITEM(menu_w[menu])),
                item);
   sub = it ? gtk_menu_item_get_submenu(GTK_MENU_ITEM(it)) : NULL;
   if(sub) menu_insert(sub, before, label, fn);
}

/* LxSubmenuAddTick()'s items: what each opens and closes, its widget
   and its "toggled" handler (30.12.26 By: CLAUDE)
*/
#define LX_MAXTICK 8
typedef struct
{
   void     (*open)(void),
            (*close)(void);
   GtkWidget *item;
   gulong     handler;
}  LXTICK;
static LXTICK sTick[LX_MAXTICK];
static int    sNTick = 0;

/************************************************************************/
/*>static void tickToggled(GtkCheckMenuItem *item, gpointer data)
   --------------------------------------------------------------
*//**

   \param[in]     item     A LxSubmenuAddTick() item, just ticked or
                           unticked
   \param[in]     data     Its index in sTick[]

   Ticked: its window opened (open()); unticked: closed (close()).

-  30.12.26 Original   By: CLAUDE
*/
static void tickToggled(GtkCheckMenuItem *item, gpointer data)
{
   LXTICK *tick = &sTick[GPOINTER_TO_INT(data)];

   if(busy)                                /* not now: as it was       */
   {
      LxMenuTickFor(tick->open, !gtk_check_menu_item_get_active(item));
      return;
   }
   busy++;
   if(gtk_check_menu_item_get_active(item)) tick->open();
   else                                     tick->close();
   busy--;
}

/************************************************************************/
/*>void LxSubmenuAddTick(int menu, const char *item, const char *before,
                         const char *label, void (*open)(void),
                         void (*close)(void))
   ---------------------------------------------------------------------
*//**

   \param[in]     menu     A menu's number
   \param[in]     item     Its item with a sub-menu (lx_menu_add()'s,
                           fn NULL)
   \param[in]     before   The sub-menu's item to go before (NULL: at
                           the end)
   \param[in]     label    The new item's label
   \param[in]     open     Opens its window (or brings it to the front)
   \param[in]     close    Closes it

   A ticked item for a window (Display > Window > Results): choosing
   it opens the window and ticks it, choosing it again closes the
   window. The window's code unticks it when the window is closed
   otherwise (LxMenuTickFor()).

-  30.12.26 Original   By: CLAUDE
*/
void LxSubmenuAddTick(int menu, const char *item, const char *before,
                      const char *label, void (*open)(void),
                      void (*close)(void))
{
   GtkWidget *it, *sub, *mi;

   if(menu < 0 || menu >= MAXMENU || !menu_w[menu] ||
      sNTick == LX_MAXTICK)
   {
      return;
   }
   sub = gtk_menu_item_get_submenu(GTK_MENU_ITEM(menu_w[menu]));
   it  = find_item(sub, item);
   sub = it ? gtk_menu_item_get_submenu(GTK_MENU_ITEM(it)) : NULL;
   if(!sub) return;
   mi = gtk_check_menu_item_new_with_label(label);
   sTick[sNTick].open    = open;
   sTick[sNTick].close   = close;
   sTick[sNTick].item    = mi;
   sTick[sNTick].handler = g_signal_connect(mi, "toggled",
                                            G_CALLBACK(tickToggled),
                                            GINT_TO_POINTER(sNTick));
   sNTick++;
   gtk_menu_shell_insert(GTK_MENU_SHELL(sub), mi,
                         menuPosition(sub, before));
   gtk_widget_show(mi);
}

/************************************************************************/
/*>void LxMenuTickFor(void (*open)(void), int on)
   ----------------------------------------------
*//**

   \param[in]     open     A LxSubmenuAddTick() item's open function
   \param[in]     on       Ticked (its window open) or not

   The item ticked or unticked, as its window is, opening or closing
   nothing.

-  30.12.26 Original   By: CLAUDE
*/
void LxMenuTickFor(void (*open)(void), int on)
{
   int i;

   for(i = 0; i < sNTick; i++)
   {
      if(sTick[i].open != open) continue;
      g_signal_handler_block(sTick[i].item, sTick[i].handler);
      gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(sTick[i].item),
                                     on);
      g_signal_handler_unblock(sTick[i].item, sTick[i].handler);
   }
}

/************************************************************************/
/*>void lx_menu_remove(int menu, const char *label)
   ------------------------------------------------
*//**

   \param[in]     menu     The menu's number
   \param[in]     label    The item's label

   Hide menu number menu's item labelled label (the Amiga's item numbers
   stay as they were)

-  31.12.26 Original   By: CLAUDE
*/
void lx_menu_remove(int menu, const char *label)
{
   GtkWidget *it;
   if(menu < 0 || menu >= MAXMENU || !menu_w[menu]) return;
   it = find_item(gtk_menu_item_get_submenu(GTK_MENU_ITEM(menu_w[menu])),
                  label);
   if(it)
   {
      gtk_widget_set_no_show_all(it, TRUE);
      gtk_widget_hide(it);
   }
}

/************************************************************************/
/*>static GtkWidget *pathItem(const char *path)
   --------------------------------------------
*//**

   \param[in]     path     A menu item's path, its labels from the menu
                           bar down, split by '/' ("File/Plot/PDF"; any
                           case)
   \return                 The item shown at that path, or NULL

   Hidden items (lx_menu_remove(), LxMenuPathRemove()) are passed over,
   as the script's "menu" command passes them.

-  27.12.26 Original   By: CLAUDE
*/
static GtkWidget *pathItem(const char *path)
{
   char      **parts = g_strsplit(path, "/", -1);
   GtkWidget *shell  = menubar,
             *item   = NULL;
   int       i;

   for(i = 0; parts[i]; i++)
   {
      if(!shell || (item = find_item(shell, parts[i])) == NULL)
      {
         item = NULL;                     /* not there                 */
         break;
      }
      shell = gtk_menu_item_get_submenu(GTK_MENU_ITEM(item));
   }
   g_strfreev(parts);
   return(item);
}

/************************************************************************/
/*>void *LxMenuPathAdd(const char *path, const char *before,
                       const char *label, void (*fn)(void),
                       const char *key)
   ---------------------------------------------------------
*//**

   \param[in]     path     The path of the item whose sub-menu gets the
                           new item ("File/Plot/PostScript")
   \param[in]     before   The label of the item it goes before (NULL:
                           at the end)
   \param[in]     label    Its label
   \param[in]     fn       What it does; NULL: it has a sub-menu, which
                           later calls fill
   \param[in]     key      Its shortcut, with Ctrl ("p"), or NULL

   A GTK-only item, at any depth of the menus (lx_menu_add() and
   lx_submenu_add() reach two levels). Nothing if path is not there.

-  27.12.26 Original   By: CLAUDE
*/
void *LxMenuPathAdd(const char *path, const char *before,
                    const char *label, void (*fn)(void),
                    const char *key)
{
   GtkWidget *item = pathItem(path),
             *sub  = NULL,
             *mi;
   guint     keyval;

   if(item) sub = gtk_menu_item_get_submenu(GTK_MENU_ITEM(item));
   if(!sub) return(NULL);
   mi = menu_insert(sub, before, label, fn);
   if(key && key[0] && accel)
   {
      keyval = gdk_unicode_to_keyval(
                  (guint32)tolower((unsigned char)key[0]));
      gtk_widget_add_accelerator(mi, "activate", accel, keyval,
                                 GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
   }
   return(mi);
}

/************************************************************************/
/*>void LxMenuPathMove(const char *path, const char *to,
                       const char *before)
   ----------------------------------------------------
*//**

   \param[in]     path     An item's path ("File/Save")
   \param[in]     to       The path of the item whose sub-menu it is
                           moved to ("File/Export Coordinates")
   \param[in]     before   The label of the item it goes before there
                           (NULL: at the end)

   Moves an item, with its sub-menu, into another's sub-menu. An Amiga
   item keeps its number (lx_menu_enable() finds it as before).
   Nothing if either is not there.

-  01.01.27 Original   By: CLAUDE
*/
void LxMenuPathMove(const char *path, const char *to, const char *before)
{
   GtkWidget *item = pathItem(path),
             *dest = pathItem(to),
             *shell, *sub;

   if(!item || !dest ||
      (sub = gtk_menu_item_get_submenu(GTK_MENU_ITEM(dest))) == NULL ||
      (shell = gtk_widget_get_parent(item)) == NULL)
      return;
   g_object_ref(item);
   gtk_container_remove(GTK_CONTAINER(shell), item);
   gtk_menu_shell_insert(GTK_MENU_SHELL(sub), item,
                         menuPosition(sub, before));
   g_object_unref(item);
}

/************************************************************************/
/*>void LxMenuBarAdd(const char *before, const char *label)
   --------------------------------------------------------
*//**

   \param[in]     before   The label of the menu it goes before (NULL:
                           at the end)
   \param[in]     label    Its label

   A GTK-only menu in the menu bar, empty: LxMenuPathAdd(label, ...)
   fills it. Not in the Amiga menus, so their numbers are unchanged.

-  28.12.26 Original   By: CLAUDE
*/
void LxMenuBarAdd(const char *before, const char *label)
{
   GtkWidget *item;

   if(!menubar) return;
   item = menu_insert(menubar, before, label, NULL);
   gtk_menu_set_accel_group(
      GTK_MENU(gtk_menu_item_get_submenu(GTK_MENU_ITEM(item))), accel);
}

/************************************************************************/
/*>void LxMenuItemDelete(void *item)
   ----------------------------------
*//**

   \param[in]     item     An item LxMenuPathAdd() or
                           LxMenuPathSeparator() returned (or NULL)

   Removes the item (not hiding it, as LxMenuPathRemove() does: for
   items made as the program runs, found by the item, not by a label
   another item may share).

-  28.12.26 Original   By: CLAUDE
*/
void LxMenuItemDelete(void *item)
{
   if(item) gtk_widget_destroy(GTK_WIDGET(item));
}

/************************************************************************/
/*>void *LxMenuPathSeparator(const char *path)
   -------------------------------------------
*//**

   \param[in]     path     A menu's path ("Macros")
   \return                 The line added, at the end (NULL: no menu)

   A line across the menu, between its items. A script's "menus" does
   not list it.

-  28.12.26 Original   By: CLAUDE
*/
void *LxMenuPathSeparator(const char *path)
{
   GtkWidget *item = pathItem(path),
             *sub  = NULL,
             *line;

   if(item) sub = gtk_menu_item_get_submenu(GTK_MENU_ITEM(item));
   if(!sub) return(NULL);
   line = gtk_separator_menu_item_new();
   gtk_menu_shell_append(GTK_MENU_SHELL(sub), line);
   gtk_widget_show(line);
   return(line);
}

/************************************************************************/
/*>void *LxMenuPathLine(const char *path, const char *after)
   ---------------------------------------------------------
*//**

   \param[in]     path     A menu's path ("Display")
   \param[in]     after    The label of the item the line goes below
   \return                 The line added (NULL: no menu, or no such
                           item)

   A line across the menu below an item (LxMenuPathSeparator()'s at
   the end). A script's "menus" does not list it.

-  01.01.27 Original   By: CLAUDE
*/
void *LxMenuPathLine(const char *path, const char *after)
{
   GtkWidget *item = pathItem(path),
             *sub  = NULL,
             *line;
   int        pos;

   if(item) sub = gtk_menu_item_get_submenu(GTK_MENU_ITEM(item));
   if(!sub || (pos = menuPosition(sub, after)) < 0) return(NULL);
   line = gtk_separator_menu_item_new();
   gtk_menu_shell_insert(GTK_MENU_SHELL(sub), line, pos + 1);
   gtk_widget_show(line);
   return(line);
}

/************************************************************************/
/*>static gboolean shortcutPressed(GtkAccelGroup *group, GObject *object,
                                   guint key, GdkModifierType mods,
                                   gpointer fn)
   ----------------------------------------------------------------------
*//**

   \param[in]     group    The window's shortcuts (unused)
   \param[in]     object   The window (unused)
   \param[in]     key      The key (unused)
   \param[in]     mods     Its modifiers (unused)
   \param[in]     fn       LxShortcut()'s function
   \return                 TRUE: handled

-  28.12.26 Original   By: CLAUDE
*/
static gboolean shortcutPressed(GtkAccelGroup *group, GObject *object,
                                guint key, GdkModifierType mods,
                                gpointer fn)
{
   (void)group; (void)object; (void)key; (void)mods;
   on_extra_item(NULL, fn);
   return(TRUE);
}

/************************************************************************/
/*>void LxShortcut(const char *key, void (*fn)(void))
   --------------------------------------------------
*//**

   \param[in]     key      A letter ("m"): with Ctrl, the shortcut
   \param[in]     fn       What it does

   A shortcut in the main window with no menu item of its own (a
   script presses it with "key <Control>m").

-  28.12.26 Original   By: CLAUDE
*/
void LxShortcut(const char *key, void (*fn)(void))
{
   GClosure *closure;

   if(!accel || !key || !key[0]) return;
   closure = g_cclosure_new(G_CALLBACK(shortcutPressed), fnBox(fn),
                            fnBoxFree);
   gtk_accel_group_connect(accel,
      gdk_unicode_to_keyval((guint32)tolower((unsigned char)key[0])),
      GDK_CONTROL_MASK, 0, closure);
}

/************************************************************************/
/*>void LxMenuPathRemove(const char *path)
   ---------------------------------------
*//**

   \param[in]     path     The item's path ("File/Plot/PostScript")

   Hides the menu item at path, at any depth, as lx_menu_remove() does
   (its shortcut goes with it; the Amiga's item numbers stay as they
   were). Nothing if it is not there.

-  27.12.26 Original   By: CLAUDE
*/
void LxMenuPathRemove(const char *path)
{
   GtkWidget *item = pathItem(path);
   GList     *l, *closures;

   if(item)
   {
      closures = gtk_widget_list_accel_closures(item);
      for(l = closures; l; l = l->next)          /* its shortcut       */
         gtk_accel_group_disconnect(accel, l->data);
      g_list_free(closures);
      gtk_widget_set_no_show_all(item, TRUE);
      gtk_widget_hide(item);
   }
}

/************************************************************************/
/*>void LxMenuPathSensitive(const char *path, int on)
   --------------------------------------------------
*//**

   \param[in]     path     The item's path ("Display/Reset View")
   \param[in]     on       FALSE: greyed out; TRUE: not

   For items MoGLi adds (lx_menu_add()), which have no Amiga item
   number for lx_menu_enable(). Nothing if it is not there.

-  29.12.26 Original   By: CLAUDE
*/
void LxMenuPathSensitive(const char *path, int on)
{
   GtkWidget *item = pathItem(path);

   if(item) gtk_widget_set_sensitive(item, on);
}

/************************************************************************/
/*>int LxMenuPathEnabled(const char *path)
   ---------------------------------------
*//**

   \param[in]     path     A menu item's path ("Modify/Make Bond")
   \return                 TRUE if it is shown and can be chosen: it,
                           and each menu above it, not greyed out

   For a macro's commands, done only as their menu items could be
   (keywords.c). The path's labels, any case, as pathItem() takes
   them.

-  31.12.26 Original   By: CLAUDE
*/
int LxMenuPathEnabled(const char *path)
{
   char      *part = g_strdup(path), *slash = part;
   GtkWidget *item;
   int        on = TRUE;

   do /* "Modify", then "Modify/..."                                   */
   {
      slash = strchr(slash + 1, '/');
      if(slash) *slash = '\0';
      item = pathItem(part);
      if(!item || !gtk_widget_get_sensitive(item)) on = FALSE;
      if(slash) *slash = '/';
   } while(on && slash);
   g_free(part);
   return(on);
}

/************************************************************************/
/*>void lx_menu_enable(unsigned num, int on)
   -----------------------------------------
*//**

   \param[in]     num      The Amiga's menu number (menu, item and sub-
                           item, as MENUNUM(), ITEMNUM() and SUBNUM()
                           take it)
   \param[in]     on       TRUE to enable it, FALSE to grey it out

   As OnMenu() and OffMenu(): a menu, item or sub-item enabled or greyed
   out.

-  31.12.26 Original   By: CLAUDE
*/
void lx_menu_enable(unsigned num, int on)
{
   unsigned m = num & 0x1F, i = (num >> 5) & 0x3F,
            s = (num >> 11) & 0x1F;
   GtkWidget *w = NULL;
   if(m >= MAXMENU) return;
   if(i == NOITEM)          w = menu_w[m];
   else if(i < MAXITEM)
   {
      if(s == NOSUB)        w = item_w[m][i];
      else if(s < MAXSUB)   w = sub_w[m][i][s];
      /* a sub-item number for an item with none (CPK gives 0): as
         Intuition, the item
      */
      if(!w && s != NOSUB)  w = item_w[m][i];
   }
   if(w) gtk_widget_set_sensitive(w, on);
}

/************************************************************************/
/*>void lx_check(struct MenuItem *item, int on)
   --------------------------------------------
*//**

   \param[in]     item     The menu item
   \param[in]     on       TRUE to tick it

   A menu item's tick, in its flags and in the menu.

-  31.12.26 Original   By: CLAUDE
*/
void lx_check(struct MenuItem *item, int on)
{
   int i;
   if(!item) return;
   if(on) item->Flags |= CHECKED;
   else   item->Flags &= (UWORD)~CHECKED;
   for(i = 0; i < nrecs; i++)
      if(recs[i].item == item && GTK_IS_CHECK_MENU_ITEM(recs[i].w))
      {
         g_signal_handler_block(recs[i].w, recs[i].id);
         gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(recs[i].w),
                                        on);
         g_signal_handler_unblock(recs[i].w, recs[i].id);
      }
}

/* ================================================================    */
/* The window                                                          */
/* ================================================================    */
/************************************************************************/
/*>static gboolean on_delete(GtkWidget *w, GdkEvent *e, gpointer data)
   -------------------------------------------------------------------
*//**

   \param[in]     w        The window
   \param[in]     e        The event
   \param[in]     data     Unused
   \return                 Always TRUE

   The window's close button: MoGLi asks (on_quit), and exits unless the
   answer is no.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_delete(GtkWidget *w, GdkEvent *e, gpointer data)
{
   (void)w; (void)e; (void)data;
   if(on_quit) on_quit();          /* exits, unless the user says no   */
   return(TRUE);
}

/************************************************************************/
/*>static gboolean escapePressed(GtkAccelGroup *group, GObject *object,
                                guint key, GdkModifierType mods,
                                gpointer data)
   -------------------------------------------------------------------
*//**

   \param[in]     group    The accelerator group (unused)
   \param[in]     object   The window (unused)
   \param[in]     key      The key, Escape (unused)
   \param[in]     mods     Its modifiers, none (unused)
   \param[in]     data     Unused
   \return                 TRUE: the key is handled

   The Escape key in MoGLi's window (or a script's "key Escape"): if
   lx_wait_click() is waiting for a click on an atom, it stops waiting,
   cancelled; else, while a macro runs, it is to stop
   (LxMacroStopped()); else, unless MoGLi is busy, the function
   LxOnEscape() gave is called.

-  27.12.26 Original   By: CLAUDE
-  29.12.26 Stops a macro
*/
static gboolean escapePressed(GtkAccelGroup *group, GObject *object,
                              guint key, GdkModifierType mods,
                              gpointer data)
{
   (void)group; (void)object; (void)key; (void)mods; (void)data;

   if(waiting)
   {
      sClickCancelled = TRUE;
      waiting         = 0;
   }
   else if(sMacroRunning)
   {
      sMacroStopped = TRUE;
   }
   else if(sOnEscape && !busy)
   {
      busy++;
      sOnEscape();
      busy--;
   }
   return(TRUE);
}

/************************************************************************/
/*>void LxMacroStart(void)
   -----------------------
*//**

   A macro starts (macros.c): Escape stops it, until LxMacroEnd(). A
   macro run from a macro (RUN) is a level more: Escape stops every
   level.

-  29.12.26 Original   By: CLAUDE
-  31.12.26 One within another (sMacroRunning the levels)   By: CLAUDE
*/
void LxMacroStart(void)
{
   if(!sMacroRunning++) sMacroStopped = FALSE;
}

/************************************************************************/
/*>void LxMacroAbort(void)
   -----------------------
*//**

   The macros running are to stop, as Escape stops them, after an error
   (File > Load's: LxKeywordStopOnError(), keywords.c); but not said to
   have been stopped by Escape (LxMacroEnd()).

-  31.12.26 Original   By: CLAUDE
*/
void LxMacroAbort(void)
{
   if(sMacroRunning) sMacroStopped = LX_MACRO_ABORTED;
}

/************************************************************************/
/*>int LxMacroEnd(void)
   --------------------
*//**

   \return                 TRUE if Escape stopped it

   The macro has ended (or stopped): Escape does as before again (or,
   ending one run by another, stops that one too).

-  29.12.26 Original   By: CLAUDE
-  31.12.26 One within another   By: CLAUDE
-  31.12.26 Not TRUE when stopped by an error (LxMacroAbort())
            By: CLAUDE
*/
int LxMacroEnd(void)
{
   int stopped = sMacroStopped;

   if(sMacroRunning > 0 && --sMacroRunning == 0) sMacroStopped = FALSE;
   return(stopped == TRUE);
}

/************************************************************************/
/*>int LxMacroStopped(void)
   ------------------------
*//**

   \return                 TRUE if a macro is running and Escape has
                           been pressed since it started (it is to
                           stop)

   The window's events are handled first (pump()), so that a key
   pressed meanwhile is seen. With no macro running, FALSE (and
   nothing handled).

-  29.12.26 Original   By: CLAUDE
*/
int LxMacroStopped(void)
{
   if(!sMacroRunning) return(FALSE);
   if(!sMacroStopped) pump();
   return(sMacroStopped);
}

/************************************************************************/
/*>void LxOnEscape(void (*fn)(void))
   ---------------------------------
*//**

   \param[in]     fn       What the Escape key does, when no click on
                           an atom is waited for (NULL: nothing)

   Sets what the Escape key does in MoGLi's window when lx_wait_click()
   is not waiting (it always cancels that wait).

-  27.12.26 Original   By: CLAUDE
*/
void LxOnEscape(void (*fn)(void))
{
   sOnEscape = fn;
}

/************************************************************************/
/*>void LxOnRightClick(void (*fn)(int x, int y))
   ---------------------------------------------
*//**

   \param[in]     fn       What a right click (pressed and let go
                           without moving) in the display does: given
                           its pixel (NULL: nothing)

   Also while a click on an atom is waited for (lx_wait_click()), as a
   drag is allowed then.

-  31.12.26 Original   By: CLAUDE
*/
void LxOnRightClick(void (*fn)(int x, int y))
{
   sOnRightClick = fn;
}

/************************************************************************/
/*>static void do_click(int x, int y)
   ----------------------------------
*//**

   \param[in]     x        The click's x in the display (pixels)
   \param[in]     y        Its y

   A click in the display: for lx_wait_click() if it is waiting, else
   MoGLi's (on_pick), unless busy.

-  31.12.26 Original   By: CLAUDE
*/
static void do_click(int x, int y)
{
   if(waiting)
   {
      click_x = x;
      click_y = y;
      waiting = 0;
      return;
   }
   if(busy || !on_pick) return;
   busy++;
   on_pick(x, y);
   busy--;
}

/* Mouse in the display: a click (pressed and let go without moving) on
   the left button picks an atom; dragging turns or moves the molecule:

     left            rotate about Y (left-right) and X (up-down)
     left + Shift    rotate about Z (left-right)
     right           translate along X (left-right) and Y (up-down)
     right + Shift   translate along Z (up-down)
     right + Ctrl    zoom (up-down)
     middle          zoom (up-down)

   and the wheel zooms, as WHEEL_PIXELS of a drag a notch.

   The movement is passed on (lx_set_drag) as it comes, gathered while
   the last is being drawn.
*/
#define DRAG_START   4             /* pixels before a press is a drag  */
#define WHEEL_PIXELS 10.0          /* a wheel notch zooms as this drag */
static struct
{
   int    button, dragging, mode, running;
   guint  idle;
   double x0, y0, x, y;            /* pressed at; last position        */
   double dx, dy;                  /* movement not yet passed on       */
   GdkCursor *cursor;              /* the display's, put back after    */
} drag;

/************************************************************************/
/*>static GdkModifierType keys_held(GdkModifierType state,
                                    int scripted_drag)
   -------------------------------------------------------
*//**

   \param[in]     state         The event's state
   \param[in]     scripted_drag Flag: a drag from the script (only its
                                state)
   \return                      The keys held

   The keys held: the event's state, and GDK's own record of them (some X
   servers, remote desktops and input methods leave Ctrl or Shift out of
   pointer events)

-  31.12.26 Original   By: CLAUDE
*/
static GdkModifierType keys_held(GdkModifierType state,
                                 int scripted_drag)
{
   if(!scripted_drag)
   {
      GdkKeymap *k =
         gdk_keymap_get_for_display(gdk_display_get_default());
      if(k) state |= (GdkModifierType)gdk_keymap_get_modifier_state(k);
   }
   return(state);
}

/************************************************************************/
/*>static int drag_mode(int button, GdkModifierType state)
   -------------------------------------------------------
*//**

   \param[in]     button   The mouse button
   \param[in]     state    The keys held
   \return                 LX_DRAG_ROTXY, LX_DRAG_ROTZ, LX_DRAG_TRANSXY,
                           LX_DRAG_TRANSZ or LX_DRAG_ZOOM

   What a drag does: left, rotate X/Y (with Shift, Z); middle, zoom;
   right, translate X/Y (with Shift, Z; with Ctrl, zoom).

-  31.12.26 Original   By: CLAUDE
*/
static int drag_mode(int button, GdkModifierType state)
{
   if(button == 1)
      return(state & GDK_SHIFT_MASK ? LX_DRAG_ROTZ : LX_DRAG_ROTXY);
   if(button == 2)
      return(LX_DRAG_ZOOM);
   return(state & GDK_SHIFT_MASK   ? LX_DRAG_TRANSZ :
          state & GDK_CONTROL_MASK ? LX_DRAG_ZOOM : LX_DRAG_TRANSXY);
}

/************************************************************************/
/*>static void drag_flush(int end)
   -------------------------------
*//**

   \param[in]     end      Flag: the drag has ended

   The pointer's movement so far passed on to MoGLi (on_drag), until
   there is none left; at the end, the drag's end too.

-  31.12.26 Original   By: CLAUDE
*/
static void drag_flush(int end)
{
   if(drag.running) return;          /* the loop below will see it     */
   drag.running = 1;
   while(drag.dx != 0.0 || drag.dy != 0.0)
   {
      double dx = drag.dx, dy = drag.dy;
      drag.dx = drag.dy = 0.0;
      if(on_drag) on_drag(drag.mode, dx, dy, 0);
   }
   if(end && on_drag) on_drag(drag.mode, 0.0, 0.0, 1);
   drag.running = 0;
}

/************************************************************************/
/*>static gboolean drag_idle(gpointer data)
   ----------------------------------------
*//**

   \param[in]     data     Unused
   \return                 G_SOURCE_REMOVE

   The drag's movement passed on when GTK is idle.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean drag_idle(gpointer data)
{
   (void)data;
   drag.idle = 0;
   drag_flush(0);
   return(G_SOURCE_REMOVE);
}

/************************************************************************/
/*>static int drag_allowed(void)
   -----------------------------
*//**

   \return                 TRUE if it can

   Can the molecule be dragged now? Not in the middle of something else,
   but while MoGLi waits for an atom to be clicked

-  31.12.26 Original   By: CLAUDE
*/
static int drag_allowed(void)
{
   return(on_drag && (!busy || waiting) && !drag.running);
}

/************************************************************************/
/*>static void drag_motion(double x, double y, GdkModifierType state)
   ------------------------------------------------------------------
*//**

   \param[in]     x        The pointer's x in the display (pixels)
   \param[in]     y        Its y
   \param[in]     state    The keys held

   The pointer moved with a button held: past DRAG_START pixels it is a
   drag (the cursor and status bar say which), and its movement is passed
   on when GTK is idle.

-  31.12.26 Original   By: CLAUDE
*/
static void drag_motion(double x, double y, GdkModifierType state)
{
   static const char *const names[] = {"rotate X/Y", "rotate Z",
                                       "translate X/Y", "translate Z",
                                       "zoom"};
   int mode;
   if(!drag.button) return;
   mode = drag_mode(drag.button, state);
   if(!drag.dragging)
   {
      if(fabs(x - drag.x0) < DRAG_START &&
         fabs(y - drag.y0) < DRAG_START)
         return;
      if(!drag_allowed()) return;
      drag.dragging = 1;
      drag.mode     = mode;
      if(g_getenv("MOG_GTK_DEBUG"))
         fprintf(stderr, "MoGLi drag: button %d, state 0x%x: %s\n",
                 drag.button, (unsigned)state, names[mode]);
      drag.x        = drag.x0;
      drag.y        = drag.y0;
      if(area && gtk_widget_get_window(area))
      {
         GdkWindow *gw = gtk_widget_get_window(area);
         GdkCursor *c  =
            gdk_cursor_new_from_name(gdk_display_get_default(),
                                     "grabbing");
         drag.cursor = gdk_window_get_cursor(gw);
         if(drag.cursor) g_object_ref(drag.cursor);
         gdk_window_set_cursor(gw, c);
         if(c) g_object_unref(c);
      }
   }
   else if(mode != drag.mode)
   {
      /* Ctrl or Shift pressed or let go during the drag: what has moved
         so far goes as before, the rest as the keys now say
      */
      if(drag.idle)
      {
         g_source_remove(drag.idle);
         drag.idle = 0;
      }
      drag_flush(0);
      if(drag.running) return;
      drag.mode = mode;
      if(g_getenv("MOG_GTK_DEBUG"))
         fprintf(stderr, "MoGLi drag: state 0x%x: now %s\n",
                 (unsigned)state, names[mode]);
   }
   drag.dx += x - drag.x;
   drag.dy += y - drag.y;
   drag.x   = x;
   drag.y   = y;
   if(!drag.idle && !drag.running)
      drag.idle = g_idle_add(drag_idle, NULL);
}

/************************************************************************/
/*>static void drag_release(void)
   ------------------------------
*//**

   The button let go: the end of a drag, or a click (left: an atom;
   right: LxOnRightClick()).

-  31.12.26 Original   By: CLAUDE
*/
static void drag_release(void)
{
   if(drag.dragging)
   {
      if(drag.idle)
      {
         g_source_remove(drag.idle);
         drag.idle = 0;
      }
      drag_flush(1);
      if(area && gtk_widget_get_window(area))
         gdk_window_set_cursor(gtk_widget_get_window(area), drag.cursor);
      if(drag.cursor) g_object_unref(drag.cursor);
      drag.cursor = NULL;
   }
   else if(drag.button == 1)
      do_click((int)drag.x0, (int)drag.y0);
   else if(drag.button == 3 && sOnRightClick && (!busy || waiting) &&
           !drag.running)
   {
      busy++;                            /* 31.12.26: LxOnRightClick() */
      sOnRightClick((int)drag.x0, (int)drag.y0);
      busy--;
   }
   drag.button = drag.dragging = 0;
}

/************************************************************************/
/*>static gboolean on_area_press(GtkWidget *w, GdkEventButton *e,
                                 gpointer data)
   --------------------------------------------------------------
*//**

   \param[in]     w        The display
   \param[in]     e        The event
   \param[in]     data     Unused
   \return                 TRUE if handled (the first of the left, middle
                           and right buttons)

   The display's button-press signal: a drag or click may start.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_area_press(GtkWidget *w, GdkEventButton *e,
                              gpointer data)
{
   (void)w; (void)data;
   if(e->button < 1 || e->button > 3 || e->type != GDK_BUTTON_PRESS ||
      drag.button)
      return(FALSE);
   drag.button   = (int)e->button;
   drag.dragging = 0;
   drag.x0       = e->x;
   drag.y0       = e->y;
   return(TRUE);
}

/************************************************************************/
/*>static gboolean on_area_motion(GtkWidget *w, GdkEventMotion *e,
                                  gpointer data)
   ---------------------------------------------------------------
*//**

   \param[in]     w        The display
   \param[in]     e        The event
   \param[in]     data     Unused
   \return                 Always TRUE

   The display's motion signal.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_area_motion(GtkWidget *w, GdkEventMotion *e,
                               gpointer data)
{
   (void)w; (void)data;
   drag_motion(e->x, e->y, keys_held(e->state, 0));
   return(TRUE);
}

/************************************************************************/
/*>static gboolean on_area_release(GtkWidget *w, GdkEventButton *e,
                                   gpointer data)
   ----------------------------------------------------------------
*//**

   \param[in]     w        The display
   \param[in]     e        The event
   \param[in]     data     Unused
   \return                 TRUE if handled (the button that started)

   The display's button-release signal.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_area_release(GtkWidget *w, GdkEventButton *e,
                                gpointer data)
{
   (void)w; (void)data;
   if((int)e->button != drag.button) return(FALSE);
   drag_release();
   return(TRUE);
}

/************************************************************************/
/*>static void wheel_zoom(double notches)
   --------------------------------------
*//**

   \param[in]     notches  The wheel's movement

   The wheel zooms: notches > 0 down (out), < 0 up (in)

-  31.12.26 Original   By: CLAUDE
*/
static void wheel_zoom(double notches)
{
   if(notches == 0.0 || drag.button || !drag_allowed()) return;
   drag.running = 1;
   on_drag(LX_DRAG_ZOOM, 0.0, notches * WHEEL_PIXELS, 0);
   on_drag(LX_DRAG_ZOOM, 0.0, 0.0, 1);
   drag.running = 0;
}

/************************************************************************/
/*>static gboolean on_area_scroll(GtkWidget *w, GdkEventScroll *e,
                                  gpointer data)
   ---------------------------------------------------------------
*//**

   \param[in]     w        The display
   \param[in]     e        The event
   \param[in]     data     Unused
   \return                 Always TRUE

   The display's scroll signal: the wheel zooms.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_area_scroll(GtkWidget *w, GdkEventScroll *e,
                               gpointer data)
{
   double dx, dy;
   (void)w; (void)data;
   switch(e->direction)
   {
   case GDK_SCROLL_UP:   wheel_zoom(-1.0); break;
   case GDK_SCROLL_DOWN: wheel_zoom(1.0);  break;
   case GDK_SCROLL_SMOOTH:
      if(gdk_event_get_scroll_deltas((GdkEvent *)e, &dx, &dy))
         wheel_zoom(dy);
      break;
   default: break;
   }
   return(TRUE);
}

/************************************************************************/
/*>void lx_set_drag(void (*drag_fn)(int mode, double dx, double dy,
                    int end))
   ----------------------------------------------------------------
*//**

   \param[in]     drag_fn  Called with a drag's movement (mode, dx, dy)
                           and its end

   MoGLi's handler for drags in the display.

-  31.12.26 Original   By: CLAUDE
*/
void lx_set_drag(void (*drag_fn)(int mode, double dx, double dy,
                                 int end))
{
   on_drag = drag_fn;
}

/************************************************************************/
/*>static void panelStyle(GtkWidget *box)
   --------------------------------------
*//**

   \param[in]     box      The control panel

   Its buttons less tall than the theme's (1 pixel of padding above,
   none below, no minimum height), so that Rotate, Translate, Zoom,
   Slab, Clip and Torsion (with the logo) fit beside the display with
   no scroll bar at the default size (800 x 600); a row of three
   (LxPanelColumns(), Slab's and Clip's) with less at the sides, so
   that the panel is no wider than it was.

-  29.12.26 Original   By: CLAUDE
-  01.01.27 Less padding (was 4 above, 3 below), for Clip and Torsion
            By: CLAUDE
*/
static void panelStyle(GtkWidget *box)
{
   static const char *css =
      "#mogli-panel button { min-height: 0; padding: 1px 9px 0px; }\n"
      "#mogli-panel .mogli-three button { padding: 1px 2px 0px; }\n";
   GtkCssProvider *provider = gtk_css_provider_new();

   gtk_widget_set_name(box, "mogli-panel");
   gtk_css_provider_load_from_data(provider, css, -1, NULL);
   gtk_style_context_add_provider_for_screen(
      gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
   g_object_unref(provider);
}

/************************************************************************/
/*>static void needOpenGL(void)
   ----------------------------
*//**

   MoGLi cannot draw the molecule without OpenGL (on GTK's broadway
   backend, say): says so, on stderr and, unless a script runs it
   (MOG_GTK_SCRIPT), in a message box, then stops, exit status 1.

-  27.12.26 Original   By: CLAUDE
*/
static void needOpenGL(void)
{
   const char *text = "MoGLi needs OpenGL to draw the molecule, and "
                      "cannot use it on this display.";
   GtkWidget  *box;

   fprintf(stderr, "MoGLi: %s\n", text);
   if(!g_getenv("MOG_GTK_SCRIPT"))
   {
      box = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL,
                                   GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE,
                                   "%s", text);
      gtk_window_set_title(GTK_WINDOW(box), "MoGLi");
      LxRememberPlace(box);                                /* 29.12.26 */
      gtk_dialog_run(GTK_DIALOG(box));
      gtk_widget_destroy(box);
   }
   exit(1);
}

/************************************************************************/
/*>void lx_open_display(const char *title, int width, int height,
                        struct Menu *menu)
   --------------------------------------------------------------
*//**

   \param[in]     title    The window's title
   \param[in]     width    The display's width (logical pixels)
   \param[in]     height   Its height
   \param[in]     menu     MoGLi's menus

   Makes the main window: the menus, the display (OpenGL: MoGLi will not
   run without it), the control panel beside it, and the status bar.

-  31.12.26 Original   By: CLAUDE
*/
void lx_open_display(const char *title, int width, int height,
                     struct Menu *menu)
{
   GtkWidget *vbox, *hbox, *bar, *scroll;

   win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
   gtk_window_set_title(GTK_WINDOW(win), title);
   g_signal_connect(win, "delete-event", G_CALLBACK(on_delete), NULL);
   accel = gtk_accel_group_new();
   gtk_window_add_accel_group(GTK_WINDOW(win), accel);
   /* Escape cancels picking atoms (escapePressed())                   */
   gtk_accel_group_connect(accel, GDK_KEY_Escape, 0, 0,
                           g_cclosure_new(G_CALLBACK(escapePressed),
                                          NULL, NULL));

   vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
   gtk_container_add(GTK_CONTAINER(win), vbox);
   bar = menubar = build_menus(menu);
   gtk_box_pack_start(GTK_BOX(vbox), bar, FALSE, FALSE, 0);

   hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
   gtk_box_pack_start(GTK_BOX(vbox), hbox, TRUE, TRUE, 0);

   /* The molecule is drawn by OpenGL (mog_gl.c), or not at all        */
   if(!lx_gl_available()) needOpenGL();
   area = lx_gl_area_new(overlay);
   gtk_widget_set_size_request(area, width, height);
   gtk_widget_add_events(area, GDK_BUTTON_PRESS_MASK |
                         GDK_BUTTON_RELEASE_MASK |
                               GDK_BUTTON1_MOTION_MASK |
                               GDK_BUTTON2_MOTION_MASK |
                               GDK_BUTTON3_MOTION_MASK |
                               GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
   g_signal_connect(area, "scroll-event", G_CALLBACK(on_area_scroll),
                    NULL);
   g_signal_connect(area, "size-allocate", G_CALLBACK(on_size), NULL);
   g_signal_connect(area, "button-press-event",
                    G_CALLBACK(on_area_press), NULL);
   g_signal_connect(area, "motion-notify-event",
                    G_CALLBACK(on_area_motion), NULL);
   g_signal_connect(area, "button-release-event",
                    G_CALLBACK(on_area_release), NULL);
   /* 10 pixels of the window's background (the panel's and status
      bar's) to the display's left
   */
   gtk_widget_set_margin_start(area, 10);
   gtk_box_pack_start(GTK_BOX(hbox), area, TRUE, TRUE, 0);

   panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
   panelStyle(panel);
   gtk_widget_set_margin_start(panel, 8);
   gtk_widget_set_margin_end(panel, 8);
   gtk_widget_set_margin_top(panel, 8);
   /* No margin below: the logo (the panel's last) ends level with the
      display, on the status bar
   */
   gtk_widget_set_margin_bottom(panel, 0);
   scroll = gtk_scrolled_window_new(NULL, NULL);
   gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                  GTK_POLICY_NEVER,
                                  GTK_POLICY_AUTOMATIC);
   gtk_scrolled_window_set_propagate_natural_width(
      GTK_SCROLLED_WINDOW(scroll), TRUE);
   /* and its height, so the window opens tall enough for every button
      (if the screen is)
   */
   gtk_scrolled_window_set_propagate_natural_height(
      GTK_SCROLLED_WINDOW(scroll), TRUE);
   gtk_container_add(GTK_CONTAINER(scroll), panel);
   gtk_box_pack_start(GTK_BOX(hbox), gtk_separator_new(
                         GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 0);
   gtk_box_pack_start(GTK_BOX(hbox), scroll, FALSE, FALSE, 0);

   statusbar = gtk_statusbar_new();
   status_ctx =
      gtk_statusbar_get_context_id(GTK_STATUSBAR(statusbar), "mog");
   gtk_box_pack_start(GTK_BOX(vbox), statusbar, FALSE, FALSE, 0);

   alloc_buffers(width, height, 1);
}

/* ----------------------------------------------------------------    */
/* Control panel                                                       */
/* ----------------------------------------------------------------    */
/************************************************************************/
/*>static void tooltip_off(GtkWidget *w)
   -------------------------------------
*//**

   \param[in]     w        The button

   A button's tooltip goes when it is pressed or clicked, and comes back
   only once the pointer has left the button (else it would show again
   while the pointer stays there)

-  31.12.26 Original   By: CLAUDE
*/
static void tooltip_off(GtkWidget *w)
{
   char *t = gtk_widget_get_tooltip_text(w);
   if(t == NULL) return;                                  /* none      */
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi tooltip off: %s\n", t);
   g_free(t);
   g_object_set_data(G_OBJECT(w), "mog-tooltip-off", GINT_TO_POINTER(1));
   gtk_widget_set_has_tooltip(w, FALSE);
   /* GTK takes a tooltip already showing (or about to show) down only
      when it next looks at what the pointer is over: have it look now
   */
   gtk_widget_trigger_tooltip_query(w);
}

/************************************************************************/
/*>static void tooltip_on(GtkWidget *w)
   ------------------------------------
*//**

   \param[in]     w        The button

   A button's tooltip back, if tooltip_off() took it away.

-  31.12.26 Original   By: CLAUDE
*/
static void tooltip_on(GtkWidget *w)
{
   if(!g_object_get_data(G_OBJECT(w), "mog-tooltip-off")) return;
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi tooltip back on\n");
   g_object_set_data(G_OBJECT(w), "mog-tooltip-off", NULL);
   gtk_widget_set_has_tooltip(w, TRUE);
}

/************************************************************************/
/*>static gboolean on_button_leave(GtkWidget *w, GdkEventCrossing *e,
                                   gpointer data)
   ------------------------------------------------------------------
*//**

   \param[in]     w        The button
   \param[in,out] e        The event
   \param[in]     data     Unused
   \return                 Always FALSE

   A panel button's leave signal: its tooltip back once the pointer has
   really gone.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_button_leave(GtkWidget *w, GdkEventCrossing *e,
                                gpointer data)
{
   GtkAllocation a;
   (void)data;
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr,
              "MoGLi leave: mode %d, detail %d, at %.0f,%.0f%s\n",
              (int)e->mode, (int)e->detail, e->x, e->y,
              held ? ", held" : "");
   /* Only when the pointer has really gone: not onto the button's own
      label (an inferior), nor a grab's leave as the press begins, nor
      while the button is held
   */
   gtk_widget_get_allocation(w, &a);
   if(e->mode == GDK_CROSSING_NORMAL &&
      e->detail != GDK_NOTIFY_INFERIOR &&
      !held &&
      (e->x < 0 || e->y < 0 || e->x >= a.width || e->y >= a.height))
      tooltip_on(w);
   return(FALSE);
}

/************************************************************************/
/*>static gboolean on_button_press(GtkWidget *w, GdkEventButton *e,
                                   gpointer gadget)
   ----------------------------------------------------------------
*//**

   \param[in]     w        The button
   \param[in]     e        The event
   \param[in]     gadget   The button's Gadget
   \return                 Always TRUE

   A panel button pressed: MoGLi told (on_gadget), which runs until the
   button is let go (lx_control_poll()).

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_button_press(GtkWidget *w, GdkEventButton *e,
                                gpointer gadget)
{
   tooltip_off(w);
   if(e->button != 1 || e->type != GDK_BUTTON_PRESS) return(TRUE);
   if(busy || !on_gadget) return(TRUE);
   held = 1;
   gtk_widget_set_state_flags(w, GTK_STATE_FLAG_ACTIVE, FALSE);
   busy++;
   on_gadget(gadget);              /* until the button is let go       */
   busy--;
   held = 0;
   gtk_widget_unset_state_flags(w, GTK_STATE_FLAG_ACTIVE);
   return(TRUE);
}

/************************************************************************/
/*>static gboolean on_button_release(GtkWidget *w, GdkEventButton *e,
                                     gpointer gadget)
   ------------------------------------------------------------------
*//**

   \param[in]     w        The button
   \param[in]     e        The event
   \param[in]     gadget   Unused
   \return                 Always TRUE

   A panel button let go.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_button_release(GtkWidget *w, GdkEventButton *e,
                                  gpointer gadget)
{
   GtkAllocation a;
   (void)gadget;
   if(e->button == 1) held = 0;
   /* let go off the button: no leave comes after, so the tooltip is
      back now
   */
   gtk_widget_get_allocation(w, &a);
   if(e->x < 0 || e->y < 0 || e->x >= a.width || e->y >= a.height)
      tooltip_on(w);
   return(TRUE);
}

/************************************************************************/
/*>static void on_button_clicked(GtkButton *b, gpointer gadget)
   ------------------------------------------------------------
*//**

   \param[in]     b        The button
   \param[in]     gadget   The button's Gadget

   A panel button clicked from the keyboard: one step.

-  31.12.26 Original   By: CLAUDE
*/
static void on_button_clicked(GtkButton *b, gpointer gadget)
{
   tooltip_off(GTK_WIDGET(b));      /* from the keyboard: one step     */
   if(busy || !on_gadget) return;
   held = 0;
   busy++;
   on_gadget(gadget);
   busy--;
}

static struct Gadget *panel_gadgets[32];
static GtkWidget     *panel_buttons[32];
static int            npanel = 0;
/* LxPanelColumns(): the next section's buttons a row (29.12.26)       */
static int            sPanelColumns = 2,
                      sNextColumns  = 2;

/************************************************************************/
/*>void LxPanelColumns(int columns)
   --------------------------------
*//**

   \param[in]     columns  How many buttons a row the next section of
                           the panel has (2 as usual)

-  29.12.26 Original   By: CLAUDE
*/
void LxPanelColumns(int columns)
{
   sNextColumns = (columns > 0) ? columns : 2;
}

/************************************************************************/
/*>void lx_panel_button(const char *section, struct Gadget *gadget,
                        const char *icon, const char *label,
                        const char *tooltip)
   ----------------------------------------------------------------
*//**

   \param[in]     section  The panel's section ("Rotate", ...): a new one
                           if it is not the last's
   \param[in]     gadget   MoGLi's Gadget for it
   \param[in]     icon     The icon's name (NULL for none)
   \param[in]     label    The label
   \param[in]     tooltip  The tooltip

   A button in the control panel.

-  31.12.26 Original   By: CLAUDE
-  01.01.27 Its section kept (lx_panel_section_show())   By: CLAUDE
*/
void lx_panel_button(const char *section, struct Gadget *gadget,
                     const char *icon, const char *label,
                     const char *tooltip)
{
   GtkWidget *b, *box;
   int        n = npanel;
   if(npanel < (int)G_N_ELEMENTS(panel_gadgets))
      panel_gadgets[npanel++] = gadget;
   if(!panel_section || strcmp(section, panel_section))
   {
      GtkWidget *h = gtk_label_new(NULL);
      char *m = g_markup_printf_escaped("<b>%s</b>", section);
      gtk_label_set_markup(GTK_LABEL(h), m);
      g_free(m);
      gtk_widget_set_halign(h, GTK_ALIGN_START);
      if(panel_section) gtk_widget_set_margin_top(h, 3);
      gtk_box_pack_start(GTK_BOX(panel), h, FALSE, FALSE, 0);
      panel_grid = gtk_grid_new();
      gtk_grid_set_column_spacing(GTK_GRID(panel_grid), 4);
      gtk_grid_set_row_spacing(GTK_GRID(panel_grid), 2);
      gtk_grid_set_column_homogeneous(GTK_GRID(panel_grid), TRUE);
      gtk_box_pack_start(GTK_BOX(panel), panel_grid, FALSE, FALSE, 0);
      if(sNSections < LX_MAX_SECTIONS)
      {
         sSectionName[sNSections] = section;
         sSectionHead[sNSections] = h;
         sSectionGrid[sNSections] = panel_grid;
         sNSections++;
      }
      panel_section = section;
      panel_row = panel_col = 0;
      sPanelColumns = sNextColumns;
      sNextColumns  = 2;
      if(sPanelColumns > 2)          /* narrower buttons: panelStyle() */
         gtk_style_context_add_class(
            gtk_widget_get_style_context(panel_grid), "mogli-three");
   }
   b = gtk_button_new();
   box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
   gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
   if(icon)
      gtk_box_pack_start(GTK_BOX(box),
                         gtk_image_new_from_icon_name(
                            icon, GTK_ICON_SIZE_BUTTON),
                         FALSE, FALSE, 0);
   gtk_box_pack_start(GTK_BOX(box), gtk_label_new(label), FALSE, FALSE,
                      0);
   gtk_container_add(GTK_CONTAINER(b), box);
   if(tooltip) gtk_widget_set_tooltip_text(b, tooltip);
   g_signal_connect(b, "button-press-event", G_CALLBACK(on_button_press),
                    gadget);
   g_signal_connect(b, "button-release-event",
                    G_CALLBACK(on_button_release), gadget);
   g_signal_connect(b, "clicked", G_CALLBACK(on_button_clicked), gadget);
   g_signal_connect(b, "leave-notify-event", G_CALLBACK(on_button_leave),
                    NULL);
   if(n < (int)G_N_ELEMENTS(panel_buttons)) panel_buttons[n] = b;
   gtk_grid_attach(GTK_GRID(panel_grid), b, panel_col, panel_row, 1, 1);
   if(++panel_col == sPanelColumns)
   {
      panel_col = 0;
      panel_row++;
   }
}

/************************************************************************/
/*>void lx_panel_section_show(const char *section, int on)
   -------------------------------------------------------
*//**

   \param[in]     section  The section's name ("Torsion", ...)
   \param[in]     on       TRUE to show it, FALSE to hide it

   A section of the panel (its heading and buttons) shown or hidden;
   kept hidden when the window is first shown (no_show_all).

-  01.01.27 Original   By: CLAUDE
*/
void lx_panel_section_show(const char *section, int on)
{
   int k;
   for(k = 0; k < sNSections; k++)
   {
      if(strcmp(sSectionName[k], section)) continue;
      gtk_widget_set_no_show_all(sSectionHead[k], !on);
      gtk_widget_set_no_show_all(sSectionGrid[k], !on);
      if(on)
      {
         gtk_widget_show(sSectionHead[k]);
         gtk_widget_show_all(sSectionGrid[k]);
      }
      else
      {
         gtk_widget_hide(sSectionHead[k]);
         gtk_widget_hide(sSectionGrid[k]);
      }
   }
}

/************************************************************************/
/*>void lx_panel_sensitive(struct Gadget *gadget, int on)
   ------------------------------------------------------
*//**

   \param[in]     gadget   The button's Gadget
   \param[in]     on       TRUE to make it active

   A panel button active (on) or greyed out (off)

-  31.12.26 Original   By: CLAUDE
*/
void lx_panel_sensitive(struct Gadget *gadget, int on)
{
   int k;
   for(k = 0; k < npanel && k < (int)G_N_ELEMENTS(panel_buttons); k++)
      if(panel_gadgets[k] == gadget && panel_buttons[k])
         gtk_widget_set_sensitive(panel_buttons[k], on != 0);
}

/* The logo's colours: black ground; its lettering the panel's own
   background (the theme's theme_bg_color; Adwaita's if it has none)
*/
#define LOGO_BACKGROUND 0xFF000000u
#define LOGO_INK        0xFFF6F5F4u
#define LOGO_SHADOW     0xFF646464u
/************************************************************************/
/*>static guint32 logo_ink(void)
   -----------------------------
*//**

   \return                 The colour, 0xFFRRGGBB

   The logo's ink: the theme's background colour (else LOGO_INK).

-  31.12.26 Original   By: CLAUDE
*/
static guint32 logo_ink(void)
{
   GdkRGBA rgba;
   if(panel && gtk_style_context_lookup_color(
                  gtk_widget_get_style_context(panel), "theme_bg_color",
                  &rgba))
      return(0xFF000000u |
             (guint32)(rgba.red   * 255 + 0.5) << 16 |
             (guint32)(rgba.green * 255 + 0.5) << 8  |
             (guint32)(rgba.blue  * 255 + 0.5));
   return(LOGO_INK);
}

/* The panel's logo: MoGLi's icon (the desktop's, as set_icons() found
   it), LOGO_SIZE pixels square, in black and white (greys) but for
   its molecule (colourMolecule())
*/
#define LOGO_SIZE 96

/************************************************************************/
/*>static void logoAtom(cairo_t *cr, double x, double y, double r,
                       guint32 light, guint32 dark, guint32 edge)
   ---------------------------------------------------------------
*//**

   \param[in]     cr       Cairo context, in the icon's 256-unit space
   \param[in]     x        Atom's centre across
   \param[in]     y        Atom's centre down
   \param[in]     r        Atom's radius
   \param[in]     light    Colour (0xRRGGBB) of its highlight
   \param[in]     dark     Colour (0xRRGGBB) of its edge's shading
   \param[in]     edge     Colour (0xRRGGBB) of its outline

   Draws one of the logo's atoms as a shaded sphere: lit from the upper
   left as in mogli.svg's gradients.

-  27.12.26 Original   By: CLAUDE
*/
static void logoAtom(cairo_t *cr, double x, double y, double r,
                     guint32 light, guint32 dark, guint32 edge)
{
   cairo_pattern_t *shade;

   shade = cairo_pattern_create_radial(x - 0.3 * r, y - 0.4 * r, 0.0,
                                       x - 0.3 * r, y - 0.4 * r,
                                       1.5 * r);
   cairo_pattern_add_color_stop_rgb(shade, 0.0,
                                    (light >> 16) / 255.0,
                                    ((light >> 8) & 0xFF) / 255.0,
                                    (light & 0xFF) / 255.0);
   cairo_pattern_add_color_stop_rgb(shade, 1.0,
                                    (dark >> 16) / 255.0,
                                    ((dark >> 8) & 0xFF) / 255.0,
                                    (dark & 0xFF) / 255.0);
   cairo_arc(cr, x, y, r, 0.0, 2.0 * G_PI);
   cairo_set_source(cr, shade);
   cairo_fill_preserve(cr);
   cairo_pattern_destroy(shade);
   cairo_set_source_rgb(cr, (edge >> 16) / 255.0,
                        ((edge >> 8) & 0xFF) / 255.0,
                        (edge & 0xFF) / 255.0);
   cairo_set_line_width(cr, 1.5);
   cairo_stroke(cr);
}

/************************************************************************/
/*>static void logoBonds(cairo_t *cr)
   ----------------------------------
*//**

   \param[in]     cr       Cairo context, in the icon's 256-unit space

   Draws the logo molecule's three bonds, from the central atom, in
   blue with a pale highlight along each.

-  27.12.26 Original   By: CLAUDE
*/
static void logoBonds(cairo_t *cr)
{
   static const double ends[3][2] = {{234, 36}, {232, 88}, {180, 34}};
   int i;

   cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
   cairo_set_source_rgb(cr, 0x1F / 255.0, 0x4F / 255.0, 0xD8 / 255.0);
   cairo_set_line_width(cr, 7.0);
   for(i = 0; i < 3; i++)
   {
      cairo_move_to(cr, 204, 62);
      cairo_line_to(cr, ends[i][0], ends[i][1]);
   }
   cairo_stroke(cr);
   cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.35);
   cairo_set_line_width(cr, 2.0);
   for(i = 0; i < 3; i++)
   {
      cairo_move_to(cr, 203, 59);
      cairo_line_to(cr, ends[i][0] - 2, ends[i][1] - 2);
   }
   cairo_stroke(cr);
}

/************************************************************************/
/*>static GdkPixbuf *colourMolecule(GdkPixbuf *grey)
   -------------------------------------------------
*//**

   \param[in]     grey     The icon, in black and white (consumed)
   \return                 The icon with its molecule (upper right)
                           drawn in colour

   Paints the molecule of mogli.svg over the black and white logo, at
   the icon's own coordinates (256 units square): its bonds blue, the
   central atom a shaded black sphere, the two to its right red and the
   small one to its left white.

-  27.12.26 Original   By: CLAUDE
*/
static GdkPixbuf *colourMolecule(GdkPixbuf *grey)
{
   int              width  = gdk_pixbuf_get_width(grey),
                    height = gdk_pixbuf_get_height(grey);
   cairo_surface_t *surface;
   cairo_t         *cr;
   GdkPixbuf       *pb;

   surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width,
                                        height);
   cr = cairo_create(surface);
   gdk_cairo_set_source_pixbuf(cr, grey, 0, 0);
   cairo_paint(cr);
   cairo_scale(cr, width / 256.0, height / 256.0);
   logoBonds(cr);
   logoAtom(cr, 180, 34,  9, 0xFFFFFF, 0xC8CCD0, 0x5A5A5A);   /* left  */
   logoAtom(cr, 234, 36, 13, 0xFF9A8A, 0xC0161B, 0x6E0D10);   /* right */
   logoAtom(cr, 232, 88, 13, 0xFF9A8A, 0xC0161B, 0x6E0D10);
   logoAtom(cr, 204, 62, 15, 0x8A8A8A, 0x000000, 0x000000);  /* centre */
   cairo_destroy(cr);
   cairo_surface_flush(surface);
   pb = gdk_pixbuf_get_from_surface(surface, 0, 0, width, height);
   cairo_surface_destroy(surface);
   if(pb)
   {
      g_object_unref(grey);
      return(pb);
   }
   return(grey);
}

/************************************************************************/
/*>static GdkPixbuf *icon_logo(void)
   ---------------------------------
*//**

   \return                 The logo (NULL if there is no icon)

   MoGLi's icon, LOGO_SIZE pixels, in black and white, its molecule in
   colour.

-  31.12.26 Original   By: CLAUDE
*/
static GdkPixbuf *icon_logo(void)
{
   GdkPixbuf *pb = NULL;
   if(gtk_icon_theme_has_icon(gtk_icon_theme_get_default(), "mogli"))
      pb =
         gtk_icon_theme_load_icon(gtk_icon_theme_get_default(), "mogli",
                                  LOGO_SIZE, GTK_ICON_LOOKUP_FORCE_SIZE,
                                  NULL);
   if(!pb && mog_logo)
      pb = gdk_pixbuf_scale_simple(mog_logo, LOGO_SIZE, LOGO_SIZE,
                                   GDK_INTERP_HYPER);
   if(pb)
   {
      gdk_pixbuf_saturate_and_pixelate(pb, pb, 0.0, FALSE);
      pb = colourMolecule(pb);
   }
   return(pb);
}

/************************************************************************/
/*>void lx_panel_logo(const unsigned short *data, int width, int height,
                      int depth)
   ---------------------------------------------------------------------
*//**

   \param[in]     data     The Amiga's logo (planar)
   \param[in]     width    Its width (pixels)
   \param[in]     height   Its height
   \param[in]     depth    Its number of planes

   Under the panel: MoGLi's icon in black and white, its molecule in
   colour; without one (no icon found), the Amiga's logo, data (planar
   UWORD data, as ILBM2C wrote it)

-  31.12.26 Original   By: CLAUDE
*/
void lx_panel_logo(const unsigned short *data, int width, int height,
                   int depth)
{
   int        wpr = (width + 15) / 16, x, y, p;
   guint32    ink = logo_ink();
   GdkPixbuf *pb = icon_logo();
   guchar    *px;
   int        rs;
   GtkWidget *im;
   if(pb)
   {
      if(g_getenv("MOG_GTK_DEBUG"))
         fprintf(stderr, "MoGLi logo: the icon, in black and white, its "
                 "molecule in colour\n");
      goto show;
   }
   pb = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, width, height);
   px = gdk_pixbuf_get_pixels(pb);
   rs = gdk_pixbuf_get_rowstride(pb);
   for(y = 0; y < height; y++)
      for(x = 0; x < width; x++)
      {
         int     pen = 0;
         guint32 c;
         for(p = 0; p < depth; p++)
            if(data[((size_t)p * height + y) * wpr + x / 16] &
               (0x8000 >> (x & 15)))
               pen |= 1 << p;
         /* Fixed colours, not the palette's (mog.def makes pen 15 pale
            blue): lettering (pen 15) the panel's background colour on
            black (pen 0), the edge's shadow (pen 14) dark grey
         */
         if(pen == 0)       c = LOGO_BACKGROUND;
         else if(pen == 15) c = ink;
         else if(pen == 14) c = LOGO_SHADOW;
         else               c = argb(pen);
         px[y * rs + x * 3]     = (guchar)(c >> 16);
         px[y * rs + x * 3 + 1] = (guchar)(c >> 8);
         px[y * rs + x * 3 + 2] = (guchar)c;
      }
show:
   im = gtk_image_new_from_pixbuf(pb);
   g_object_unref(pb);
   gtk_widget_set_valign(im, GTK_ALIGN_END);
   gtk_box_pack_end(GTK_BOX(panel), im, TRUE, TRUE, 0);
}

/* Show the window at its natural size (the display as asked for), then
 * let the display be resized freely
*/
/************************************************************************/
/*>static void window_extras(int *extra_w, int *extra_h)
   -----------------------------------------------------
*//**

   \param[out]    extra_w  Across: the panel's width (pixels)
   \param[out]    extra_h  Down: the menus' and status bar's height

   What the window needs besides the display: across, the panel; down,
   the menus and status bar (the panel is beside the display, so its
   height is not extra). Call when the panel is complete.

-  31.12.26 Original   By: CLAUDE
*/
static void window_extras(int *extra_w, int *extra_h)
{
   GtkRequisition nat, row;
   /* to be sized                                                      */
   gtk_widget_show_all(gtk_bin_get_child(GTK_BIN(win)));
   gtk_widget_set_size_request(area, 1, 1);
   gtk_widget_get_preferred_size(win, NULL, &nat);
   gtk_widget_get_preferred_size(gtk_widget_get_parent(area), NULL,
                                 &row);
   *extra_w = row.width - 1;          /* not nat.width: the menu bar's */
   *extra_h = nat.height - row.height;
}

/************************************************************************/
/*>static gboolean work_area(GdkRectangle *wa)
   -------------------------------------------
*//**

   \param[out]    wa       The work area
   \return                 TRUE if there is one

   The screen's work area (MOG_GTK_WORKAREA=WxH pretends one, for tests):
   FALSE if there is no real screen (broadway)

-  31.12.26 Original   By: CLAUDE
*/
static gboolean work_area(GdkRectangle *wa)
{
   GdkDisplay *dpy = gdk_display_get_default();
   GdkMonitor *mon = dpy ? gdk_display_get_primary_monitor(dpy) : NULL;
   if(!mon && dpy && gdk_display_get_n_monitors(dpy) > 0)
      mon = gdk_display_get_monitor(dpy, 0);
   wa->width = wa->height = 0;
   if(g_getenv("MOG_GTK_WORKAREA"))
      sscanf(g_getenv("MOG_GTK_WORKAREA"), "%dx%d", &wa->width,
             &wa->height);
   else if(mon)
      gdk_monitor_get_workarea(mon, wa);
   return(wa->width > 0 && wa->height > 0);
}

/* Room for the window manager's frame and title bar                   */
#define FRAME_W 16
#define FRAME_H 48

/************************************************************************/
/*>void lx_window_size(int win_w, int win_h, int *w, int *h)
   ---------------------------------------------------------
*//**

   \param[in]     win_w    The window's width (pixels)
   \param[in]     win_h    Its height
   \param[out]    w        The display's width
   \param[out]    h        Its height

   The display the size that makes the whole window (menus, display,
   panel, status bar; not the window manager's frame) win_w x win_h, but
   no bigger than the screen has room for. Without a real screen
   (broadway) *w x *h stay as they are. Call when the panel is complete,
   before lx_show().

-  31.12.26 Original   By: CLAUDE
*/
void lx_window_size(int win_w, int win_h, int *w, int *h)
{
   GdkRectangle wa;
   int          extra_w, extra_h;
   if(!area || !work_area(&wa)) return;
   window_extras(&extra_w, &extra_h);
   win_w = MIN(win_w, wa.width  - FRAME_W);
   win_h = MIN(win_h, wa.height - FRAME_H);
   *w = MAX(200, win_w - extra_w);
   *h = MAX(150, win_h - extra_h);
   gtk_widget_set_size_request(area, *w, *h);
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi window: work area %d x %d, panel and bars "
              "%d x %d: display %d x %d\n", wa.width, wa.height,
              extra_w, extra_h, *w, *h);
}

/************************************************************************/
/*>void LxSetDisplaySize(int width, int height)
   --------------------------------------------
*//**

   \param[in]     width    The display's new width (pixels)
   \param[in]     height   Its height

   Resizes the window so that the display (as the window is now: the
   panel and bars as they are) is width x height, and waits (up to a
   second) until it is, and has been drawn so. The display's resize
   redraws it (LxResized()). The window manager may make it smaller,
   to fit the screen.

-  28.12.26 Original   By: CLAUDE
*/
void LxSetDisplaySize(int width, int height)
{
   GtkAllocation now;
   int           winWidth, winHeight;
   gint64        until = g_get_monotonic_time() + G_USEC_PER_SEC;

   if(!area || !win) return;
   gtk_widget_get_allocation(area, &now);
   if(now.width == width && now.height == height) return;
   gtk_window_get_size(GTK_WINDOW(win), &winWidth, &winHeight);
   gtk_window_resize(GTK_WINDOW(win),
                     MAX(1, winWidth  + width  - now.width),
                     MAX(1, winHeight + height - now.height));
   do
   {
      pump();
      g_usleep(5000);
      gtk_widget_get_allocation(area, &now);
   }  while((now.width != width || now.height != height) &&
            g_get_monotonic_time() < until);
   pump();
}

/************************************************************************/
/*>void LxDisplaySize(int *width, int *height)
   -------------------------------------------
*//**

   \param[out]    width    The display's width now (pixels)
   \param[out]    height   Its height

   As it is shown (its allocation), even before its resize has reached
   MoGLi (LxResized()); 0 x 0 if there is no display.

-  29.12.26 Original   By: CLAUDE
*/
void LxDisplaySize(int *width, int *height)
{
   GtkAllocation now;

   *width = *height = 0;
   if(!area) return;
   gtk_widget_get_allocation(area, &now);
   *width  = now.width;
   *height = now.height;
}

/************************************************************************/
/*>void lx_fit_display(int *w, int *h)
   -----------------------------------
*//**

   \param[in,out] w        The display's width (pixels), made smaller if
                           need be
   \param[in,out] h        Its height, the same

   The display at most *w x *h, made smaller if the window (menus, the
   display, the panel, the status bar) would not fit on the screen's work
   area. Call when the panel is complete, before lx_show().

-  31.12.26 Original   By: CLAUDE
*/
void lx_fit_display(int *w, int *h)
{
   GdkRectangle wa;
   int          extra_w, extra_h;
   if(!area || !work_area(&wa)) return;
   window_extras(&extra_w, &extra_h);
   *w = MAX(200, MIN(*w, wa.width  - FRAME_W - extra_w));
   *h = MAX(150, MIN(*h, wa.height - FRAME_H - extra_h));
   gtk_widget_set_size_request(area, *w, *h);
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi window: work area %d x %d, panel and bars "
              "%d x %d: display %d x %d\n", wa.width, wa.height,
              extra_w, extra_h, *w, *h);
}

/************************************************************************/
/*>static int setTestDisplaySize(void)
   -----------------------------------
*//**

   \return                 TRUE if the display's size was set

   For tests, MOG_GTK_DISPLAY=WxH gives the display the size W x H to
   open at, whatever the screen's size (the window then opens at its
   natural size around it, the panel of buttons scrolling if it is
   taller), so that the positions a test clicks on do not move when a
   menu's name or the screen changes. Not with MOG_GTK_WORKAREA, which
   pretends a screen for a test of the window's own sizing. The caller
   lets the display be resized freely again once the window is up.

-  27.12.26 Original   By: CLAUDE
-  27.12.26 On any screen (X too: MoGLi needs OpenGL, which broadway
            has not)
*/
static int setTestDisplaySize(void)
{
   const char *size  = g_getenv("MOG_GTK_DISPLAY");
   GtkWidget  *scroll;
   int        width  = 0,
              height = 0;

   if(area && size && !g_getenv("MOG_GTK_WORKAREA") &&
      sscanf(size, "%dx%d", &width, &height) == 2 &&
      width > 0 && height > 0)
   {
      gtk_widget_set_size_request(area, width, height);
      scroll = panel ? gtk_widget_get_ancestor(panel,
                                               GTK_TYPE_SCROLLED_WINDOW)
                     : NULL;
      if(scroll)
         gtk_scrolled_window_set_propagate_natural_height(
            GTK_SCROLLED_WINDOW(scroll), FALSE);
      clipTestMenuBar();
      return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>static void clipTestMenuBar(void)
   ---------------------------------
*//**

   For tests (MOG_GTK_DISPLAY): the menu bar in a scrolled window that
   lets it be narrower than its menus (cut off at the right, with no
   scroll bar), so that the window is as wide as the display and panel
   need, however many menus there are (the Macros menu made it wider
   than a 270-pixel display's). Its menus still work by a script's
   menu command.

-  28.12.26 Original   By: CLAUDE
*/
static void clipTestMenuBar(void)
{
   GtkWidget *box = menubar ? gtk_widget_get_parent(menubar) : NULL,
             *scroll;

   if(!box || !GTK_IS_BOX(box)) return;
   scroll = gtk_scrolled_window_new(NULL, NULL);
   gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                  GTK_POLICY_EXTERNAL, GTK_POLICY_NEVER);
   gtk_scrolled_window_set_propagate_natural_height(
      GTK_SCROLLED_WINDOW(scroll), TRUE);
   g_object_ref(menubar);
   gtk_container_remove(GTK_CONTAINER(box), menubar);
   gtk_container_add(GTK_CONTAINER(scroll), menubar);
   g_object_unref(menubar);
   gtk_box_pack_start(GTK_BOX(box), scroll, FALSE, FALSE, 0);
   gtk_box_reorder_child(GTK_BOX(box), scroll, 0);
}

/************************************************************************/
/*>void lx_show(void)
   ------------------
*//**

   Shows the main window, at its natural size (the display 200 x 150 at
   least, smaller than MoGLi asked if the screen needs it), and starts
   the script, if any.

-  31.12.26 Original   By: CLAUDE
*/
void lx_show(void)
{
   GtkRequisition nat;
   int            testSize;
   testSize = setTestDisplaySize();
   gtk_widget_get_preferred_size(win, NULL, &nat);
   gtk_window_set_default_size(GTK_WINDOW(win), nat.width, nat.height);
   if(area && !testSize) gtk_widget_set_size_request(area, 200, 150);
   gtk_widget_show_all(win);
   pump();
   if(testSize) gtk_widget_set_size_request(area, 200, 150);
   if(g_getenv("MOG_GTK_DEBUG"))      /* the panel's buttons' room     */
   {
      int panelHeight;
      gtk_widget_get_preferred_height(panel, NULL, &panelHeight);
      fprintf(stderr, "MoGLi panel: %d pixels high\n", panelHeight);
   }
   script_go();
}

/************************************************************************/
/*>void lx_main(void)
   ------------------
*//**

   Runs GTK's main loop (the script's commands first, if any) until MoGLi
   quits.

-  31.12.26 Original   By: CLAUDE
*/
void lx_main(void)
{
   script_go();
   gtk_main();
   exit(0);
}

/************************************************************************/
/*>void lx_iconify(void)
   ---------------------
*//**

   Iconifies the main window.

-  31.12.26 Original   By: CLAUDE
*/
void lx_iconify(void)
{
   if(win) gtk_window_iconify(GTK_WINDOW(win));
}

/* ================================================================    */
/* Interaction                                                         */
/* ================================================================    */
/************************************************************************/
/*>static GdkDevice *pointer_device(void)
   --------------------------------------
*//**

   \return                 The pointer (NULL if there is none)

   The pointer, for its buttons' state.

-  31.12.26 Original   By: CLAUDE
*/
static GdkDevice *pointer_device(void)
{
   GdkDisplay *d = gdk_display_get_default();
   GdkSeat    *s = d ? gdk_display_get_default_seat(d) : NULL;
   return(s ? gdk_seat_get_pointer(s) : NULL);
}

/* ================================================================    */
/* Preferences (File > Preferences, src/mogli/prefs.c), kept in        */
/* $MOG_DATA/preferences if MOG_DATA is set, else in                   */
/* $XDG_CONFIG_HOME/mogli/preferences (~/.config/mogli/...), or        */
/* the file MOG_GTK_PREFS names. ~/.config/mog/preferences, from       */
/* when MoGLi was called MoG, is read until the first save. Written    */
/* as mog.def is (keyword and values a line); before 28.12.26 as an    */
/* .ini file ([Animation] fps=10), which is still read                 */
/* ================================================================    */
static int prefs_loaded = 0;
static int anim_fps     = LX_FPS_DEFAULT;   /* frames a second, held   */

/************************************************************************/
/*>static char *prefs_file(int saving)
   -----------------------------------
*//**

   \param[in]     saving   Flag: the file to write
   \return                 The file's name (g_free() it)

   The preferences file to read (saving = 0) or write (saving = 1).
   MOG_DATA, MoGLi's data directory, is read in preference to
   ~/.config/mogli, and written instead of it

-  31.12.26 Original   By: CLAUDE
*/
static char *prefs_file(int saving)
{
   const char *data = g_getenv("MOG_DATA");
   char       *f;
   if(g_getenv("MOG_GTK_PREFS"))                  /* for tests         */
      return(g_strdup(g_getenv("MOG_GTK_PREFS")));
   if(data && *data)
   {
      f = g_build_filename(data, "preferences", NULL);
      if(saving || g_file_test(f, G_FILE_TEST_EXISTS)) return(f);
      g_free(f);
   }
   f = g_build_filename(g_get_user_config_dir(), "mogli", "preferences",
                        NULL);
   if(!saving && !g_file_test(f, G_FILE_TEST_EXISTS))
   {
      char *old = g_build_filename(g_get_user_config_dir(), "mog",
                                   "preferences", NULL);
      if(g_file_test(old, G_FILE_TEST_EXISTS))
      {
         g_free(f);
         return(old);
      }
      g_free(old);
   }
   return(f);
}

/************************************************************************/
/*>char *LxPrefsFile(int saving)
   -----------------------------
*//**

   \param[in]     saving   TRUE: the file to write; FALSE: to read
   \return                 The preferences file's name (to g_free())

-  28.12.26 Original (prefs_file(), made public)   By: CLAUDE
*/
char *LxPrefsFile(int saving)
{
   return(prefs_file(saving));
}

/************************************************************************/
/*>int LxPrefsOld(const char *file)
   --------------------------------
*//**

   \param[in]     file     A preferences file
   \return                 TRUE if it is in the .ini form of before
                           28.12.26 (its first line not blank or a
                           comment is a [section]); FALSE if not (or
                           it cannot be read)

-  28.12.26 Original   By: CLAUDE
*/
int LxPrefsOld(const char *file)
{
   FILE *fp = fopen(file, "r");
   char  line[256], *text;
   int   old = FALSE;

   if(fp == NULL) return(FALSE);
   while(fgets(line, sizeof(line), fp))
   {
      text = g_strstrip(line);
      if(text[0] == '\0' || text[0] == '!' || text[0] == '#') continue;
      old = (text[0] == '[');
      break;
   }
   fclose(fp);
   return(old);
}

/************************************************************************/
/*>static void prefs_load(void)
   ----------------------------
*//**

   The animation speed from the preferences file: its ANIMSPEED line,
   or an old .ini file's [Animation] fps. For CPK, and in case MoGLi
   has not read the file (LxSetAnimSpeed(): it has).

-  28.12.26 Original (from the .ini reader)   By: CLAUDE
*/
static void prefs_load(void)
{
   char  *file = prefs_file(0), line[256], *text;
   FILE  *fp;
   int    old, fps;

   prefs_loaded = 1;
   old = LxPrefsOld(file);
   if((fp = fopen(file, "r")) != NULL)
   {
      while(fgets(line, sizeof(line), fp))
      {
         text = g_strstrip(line);
         if((old  && sscanf(text, "fps=%d", &fps) == 1) ||
            (!old && !g_ascii_strncasecmp(text, "ANIMSPEED", 9) &&
             sscanf(text + 9, "%d", &fps) == 1))
         {
            anim_fps = CLAMP(fps, LX_FPS_MIN, LX_FPS_MAX);
         }
      }
      fclose(fp);
   }
   g_free(file);
}

/************************************************************************/
/*>int LxAnimSpeed(void)
   ---------------------
*//**

   \return                 The animation speed: frames a second while a
                           panel button is held

-  28.12.26 Original   By: CLAUDE
*/
int LxAnimSpeed(void)
{
   if(!prefs_loaded) prefs_load();
   return(anim_fps);
}

/************************************************************************/
/*>void LxSetAnimSpeed(int fps)
   ----------------------------
*//**

   \param[in]     fps      The animation speed (frames a second), kept
                           to LX_FPS_MIN ... LX_FPS_MAX

   The preferences file's (ANIMSPEED) as MoGLi reads it, or File >
   Preferences'. The file is then not read for it again.

-  28.12.26 Original   By: CLAUDE
*/
void LxSetAnimSpeed(int fps)
{
   prefs_loaded = 1;
   anim_fps     = CLAMP(fps, LX_FPS_MIN, LX_FPS_MAX);
}

/************************************************************************/
/*>double lx_seconds(void)
   -----------------------
*//**

   \return                 The seconds

   Seconds (from some fixed time): how long things take

-  31.12.26 Original   By: CLAUDE
*/
double lx_seconds(void)
{
   return(g_get_monotonic_time() / (double)G_USEC_PER_SEC);
}

/* A held button's frames a second, in place of the preference's (0: the
   preference's again); from fps > 0, the next frame a whole 1/fps
   second from now
*/
static int    frame_fps  = 0;
static gint64 frame_next = 0;
/************************************************************************/
/*>void lx_frame_rate(int fps)
   ---------------------------
*//**

   \param[in]     fps      The frames a second (0: the preference, File >
                           Preferences' animation speed)

   The speed of the animation that follows (Torsion's, for one).

-  31.12.26 Original   By: CLAUDE
*/
void lx_frame_rate(int fps)
{
   frame_fps = fps;
   if(fps > 0)
      frame_next = g_get_monotonic_time() + G_USEC_PER_SEC / fps;
}

/* Holding a panel button: each frame waits until 1/anim_fps second
   after the last (the first goes at once), the window kept alive
*/
#define next frame_next
/************************************************************************/
/*>static void frame_wait(void)
   ----------------------------
*//**

   Waits for the animation's next frame (lx_frame_rate()'s or the
   preference's speed), handling GTK's events meanwhile.

-  31.12.26 Original   By: CLAUDE
*/
static void frame_wait(void)
{
   static int    told = FALSE;    /* the speed, for MOG_GTK_DEBUG      */
   gint64        period, now = g_get_monotonic_time();
   if(!prefs_loaded) prefs_load();
   if(!told && g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi animation: %d fps\n", anim_fps);
   told = TRUE;
   period = G_USEC_PER_SEC / (frame_fps > 0 ? frame_fps : anim_fps);
   if(next > now && next - now <= period)
   {
      while((now = g_get_monotonic_time()) < next)
      {
         while(gtk_events_pending()) gtk_main_iteration();
         g_usleep((gulong)MIN(next - now, 2000));
      }
      next += period;
   }
   else
      next = now + period;
}
#undef next

/************************************************************************/
/*>void LxFrameWait(void)
   ----------------------
*//**

   For ANIMROTATE and the like (main.c's LxKeyAnimate(), slab.c's
   LxKeySlab()), after each frame drawn: until the next frame is due
   (the animation's speed, as a held panel button's), the window kept
   alive meanwhile.

-  28.12.26 Original (LxControlHold())   By: CLAUDE
-  29.12.26 LxFrameWait(), in place of LxControlHold(): the ANIM
            keywords say how far, not how long
*/
void LxFrameWait(void)
{
   frame_wait();
   pump();
}

/************************************************************************/
/*>int LxSleep(double seconds)
   ---------------------------
*//**

   \param[in]     seconds  How long to wait
   \return                 TRUE if Escape stopped the macro meanwhile
                           (LxMacroStopped())

   SLEEP: waits, the window kept alive (drawn, and Escape seen every
   20 ms) while a macro runs; else a plain wait.

-  31.12.26 Original   By: CLAUDE
*/
int LxSleep(double seconds)
{
   double end = lx_seconds() + seconds,
          left;

   if(!sMacroRunning)
   {
      if(seconds > 0.0) g_usleep((gulong)(seconds * 1.0e6));
      return(FALSE);
   }
   while((left = end - lx_seconds()) > 0.0)
   {
      if(LxMacroStopped()) return(TRUE);   /* events seen, Escape too  */
      g_usleep(left > 0.02 ? 20000 : (gulong)(left * 1.0e6));
   }
   return(LxMacroStopped());
}

/************************************************************************/
/*>void *lx_control_poll(void)
   ---------------------------
*//**

   \return                 NULL while the control button is held, else
                           not NULL

   Has the control button that started this operation been let go? A
   frame of the animation waited for first (frame_wait()).

-  31.12.26 Original   By: CLAUDE
*/
void *lx_control_poll(void)
{
   GdkDevice *dev;
   frame_wait();
   pump();
   if(hold_count > 0)                         /* a scripted press      */
   {
      if(--hold_count == 0) held = 0;
   }
   else if(held && win && gtk_widget_get_window(win) &&
           (dev = pointer_device()))
   {
      GdkModifierType mask = 0;
      gdk_window_get_device_position(gtk_widget_get_window(win), dev,
                                     NULL, NULL, &mask);
      if(!(mask & GDK_BUTTON1_MASK)) held = 0;
   }
   return(held ? NULL : (void *)1);
}

/************************************************************************/
/*>int lx_wait_click(int *x, int *y)
   ---------------------------------
*//**

   \param[out]    x        The click's x in the display (pixels; -1 if
                           cancelled)
   \param[out]    y        Its y
   \return                 TRUE if clicked; FALSE if the Escape key
                           cancelled it

   Waits for a click in the display (the panel greyed out meanwhile).

-  31.12.26 Original   By: CLAUDE
*/
int lx_wait_click(int *x, int *y)
{
   waiting = 1;
   sClickCancelled = FALSE;
   if(panel) gtk_widget_set_sensitive(panel, FALSE);
   while(waiting) gtk_main_iteration();
   if(panel) gtk_widget_set_sensitive(panel, TRUE);
   if(sClickCancelled)                /* Escape: no click              */
   {
      *x = *y = -1;
      return(FALSE);
   }
   *x = click_x;
   *y = click_y;
   return(TRUE);
}

static char *status_text = NULL;      /* what the status bar says      */
static int   sStatusToPress = FALSE;  /* LxStatusUntilPress()'s on     */
/************************************************************************/
/*>static void status(const char *text)
   ------------------------------------
*//**

   \param[in]     text     The text (NULL: none)

   The status bar's text, kept for the script's "status" command.

-  31.12.26 Original   By: CLAUDE
*/
static void status(const char *text)
{
   g_free(status_text);
   status_text = g_strdup(text);
   if(!statusbar) return;
   gtk_statusbar_remove_all(GTK_STATUSBAR(statusbar), status_ctx);
   if(text)
      gtk_statusbar_push(GTK_STATUSBAR(statusbar), status_ctx, text);
}

/************************************************************************/
/*>void lx_status(const char *text)
   --------------------------------
*//**

   \param[in]     text     The text (NULL: none)

   The status bar's text (NULL: none)

-  31.12.26 Original   By: CLAUDE
*/
void lx_status(const char *text)
{
   sStatusToPress = FALSE;
   status(text);
}

/************************************************************************/
/*>static void mousePressed(void)
   ------------------------------
*//**

   A mouse button pressed anywhere in MoGLi (eventFilter(), or a test
   script's click or press): LxStatusUntilPress()'s message goes.

-  29.12.26 Original   By: CLAUDE
*/
static void mousePressed(void)
{
   if(sStatusToPress)
   {
      sStatusToPress = FALSE;
      status(NULL);
   }
}

/************************************************************************/
/*>static void eventFilter(GdkEvent *event, gpointer data)
   -------------------------------------------------------
*//**

   \param[in]     event    An event, from GDK
   \param[in]     data     Unused

   Every event goes through here (gdk_event_handler_set(),
   LxStatusUntilPress()) to GTK, so that a mouse button pressed
   anywhere (the display, the panel, the menus, a dialog) is seen
   (mousePressed()) whichever widget takes it.

-  29.12.26 Original   By: CLAUDE
*/
static void eventFilter(GdkEvent *event, gpointer data)
{
   (void)data;
   if(event->type == GDK_BUTTON_PRESS) mousePressed();
   gtk_main_do_event(event);
}

/************************************************************************/
/*>void LxStatusUntilPress(const char *text)
   -----------------------------------------
*//**

   \param[in]     text     A message for the status bar

   Shows it until a mouse button is next pressed (or the status bar is
   set again): "Macro stopped (Escape)" (macros.c).

-  29.12.26 Original   By: CLAUDE
*/
void LxStatusUntilPress(const char *text)
{
   static int filtering = FALSE;

   if(!filtering)
   {
      gdk_event_handler_set(eventFilter, NULL, NULL);
      filtering = TRUE;
   }
   status(text);
   sStatusToPress = TRUE;
}

/************************************************************************/
/* Display > Window > Results (Display > Popout Results before
   30.12.26; 29.12.26 By: CLAUDE): a window of results, each a line,
   at most LX_RESULT_LINES of them
*/
#define LX_RESULT_LINES  1000
#define LX_RESULT_HEIGHT 100         /* the window's height at first   */
static GtkWidget *sResultWin  = NULL,
                 *sResultView = NULL;
static int        sResultCount = 0;  /* lines in it                    */

/************************************************************************/
/*>static gboolean resultsClosed(GtkWidget *widget, GdkEvent *event,
                                 gpointer data)
   -----------------------------------------------------------------
*//**

   \param[in]     widget   The results window (unused)
   \param[in]     event    Unused
   \param[in]     data     Unused
   \return                 FALSE: the window goes

   Its close button: results go to the status bar again; Display >
   Window > Results is unticked.

-  29.12.26 Original   By: CLAUDE
-  30.12.26 Display > Window > Results unticked
*/
static gboolean resultsClosed(GtkWidget *widget, GdkEvent *event,
                              gpointer data)
{
   (void)widget; (void)event; (void)data;
   sResultWin   = NULL;
   sResultView  = NULL;
   sResultCount = 0;
   LxMenuTickFor(LxPopoutResults, FALSE);
   return(FALSE);
}

/************************************************************************/
/*>void LxResultsClose(void)
   -------------------------
*//**

   The results window closed (Display > Window > Results unticked),
   as its close button closes it.

-  30.12.26 Original   By: CLAUDE
*/
void LxResultsClose(void)
{
   GtkWidget *gone = sResultWin;

   if(!gone) return;
   resultsClosed(gone, NULL, NULL);
   gtk_widget_destroy(gone);
}

/************************************************************************/
/*>void LxResultsInitialSize(int *width, int *height)
   --------------------------------------------------
*//**

   \param[out]    width    The results window's width when it opens:
                           MoGLi's window's
   \param[out]    height   Its height (LX_RESULT_HEIGHT)

   For the sequence window too (mog_seq.c), which opens as big.

-  30.12.26 Original   By: CLAUDE
*/
void LxResultsInitialSize(int *width, int *height)
{
   int mainHeight;

   *width  = 800;
   *height = LX_RESULT_HEIGHT;
   if(win) gtk_window_get_size(GTK_WINDOW(win), width, &mainHeight);
}

/************************************************************************/
/*>void LxPopoutResults(void)
   --------------------------
*//**

   Display > Window > Results: a window (resizable; as wide as
   MoGLi's, LX_RESULT_HEIGHT high at first) in which results
   (LxResult()) are listed from now on, the last at the bottom, with a
   scroll bar; it is brought to the front if it is open already, and
   the menu item ticked. Closing it sends them to the status bar again.

-  29.12.26 Original   By: CLAUDE
-  30.12.26 Display > Window > Results, ticked
*/
void LxPopoutResults(void)
{
   GtkWidget *scroll;
   int        width, height;

   LxMenuTickFor(LxPopoutResults, TRUE);
   if(sResultWin)
   {
      gtk_window_present(GTK_WINDOW(sResultWin));
      return;
   }
   LxResultsInitialSize(&width, &height);
   sResultWin = gtk_window_new(GTK_WINDOW_TOPLEVEL);
   gtk_window_set_title(GTK_WINDOW(sResultWin), "MoGLi Results");
   gtk_window_set_default_size(GTK_WINDOW(sResultWin), width, height);
   if(win) gtk_window_set_transient_for(GTK_WINDOW(sResultWin),
                                        GTK_WINDOW(win));
   LxRememberPlace(sResultWin);                            /* 29.12.26 */
   g_signal_connect(sResultWin, "delete-event",
                    G_CALLBACK(resultsClosed), NULL);
   scroll = gtk_scrolled_window_new(NULL, NULL);
   gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                  GTK_POLICY_AUTOMATIC,
                                  GTK_POLICY_ALWAYS);
   sResultView = gtk_text_view_new();
   gtk_text_view_set_editable(GTK_TEXT_VIEW(sResultView), FALSE);
   gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(sResultView), FALSE);
   gtk_text_view_set_monospace(GTK_TEXT_VIEW(sResultView), TRUE);
   gtk_text_view_set_left_margin(GTK_TEXT_VIEW(sResultView), 4);
   gtk_container_add(GTK_CONTAINER(scroll), sResultView);
   gtk_container_add(GTK_CONTAINER(sResultWin), scroll);
   sResultCount = 0;
   gtk_widget_show_all(sResultWin);
}

/************************************************************************/
/*>static void resultsAdd(const char *text)
   ----------------------------------------
*//**

   \param[in]     text     A result: one line or more

   Its lines at the end of the results window, scrolled to; the first
   lines dropped while there are more than LX_RESULT_LINES.

-  29.12.26 Original   By: CLAUDE
*/
static void resultsAdd(const char *text)
{
   GtkTextBuffer *buffer =
      gtk_text_view_get_buffer(GTK_TEXT_VIEW(sResultView));
   GtkTextIter    start, end;
   GtkTextMark   *mark;
   const char    *at;

   gtk_text_buffer_get_end_iter(buffer, &end);
   if(sResultCount > 0) gtk_text_buffer_insert(buffer, &end, "\n", 1);
   gtk_text_buffer_insert(buffer, &end, text, -1);
   for(sResultCount++, at = text; (at = strchr(at, '\n')) != NULL;
       at++)
      sResultCount++;
   while(sResultCount > LX_RESULT_LINES)          /* the oldest go     */
   {
      gtk_text_buffer_get_start_iter(buffer, &start);
      end = start;
      gtk_text_iter_forward_line(&end);
      gtk_text_buffer_delete(buffer, &start, &end);
      sResultCount--;
   }
   gtk_text_buffer_get_end_iter(buffer, &end);
   mark = gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
   gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(sResultView), mark);
   gtk_text_buffer_delete_mark(buffer, mark);
}

/************************************************************************/
/*>int LxResult(const char *text)
   ------------------------------
*//**

   \param[in]     text     A result (Calculate > Distance's, say): one
                           line, or more for the results window only
   \return                 TRUE if it went to the results window;
                           FALSE if to the status bar (or nowhere, for
                           more than one line: the caller shows it)

   To the results window (Display > Window > Results) if it is open; else
   a line to the status bar, until a mouse button is pressed
   (LxStatusUntilPress()). For test scripts, "RESULT: window|status:
   text", a line each.

-  29.12.26 Original   By: CLAUDE
*/
int LxResult(const char *text)
{
   int   inWindow = (sResultWin != NULL);
   char **lines;
   int   i;

   if(scripted)
   {
      lines = g_strsplit(text, "\n", -1);
      for(i = 0; lines[i]; i++)
         printf("RESULT: %s: %s\n", inWindow ? "window" : "status",
                lines[i]);
      g_strfreev(lines);
      fflush(stdout);
   }
   if(inWindow)
   {
      resultsAdd(text);
      return(TRUE);
   }
   if(!strchr(text, '\n')) LxStatusUntilPress(text);
   return(FALSE);
}

/************************************************************************/
/*>static void scriptResults(void)
   -------------------------------
*//**

   A test script's "results": RESULTS: closed; or RESULTS: open, the
   window's width and height, its lines and "main" and MoGLi's
   window's width, then RESULTS: and each line.

-  29.12.26 Original   By: CLAUDE
*/
static void scriptResults(void)
{
   GtkTextBuffer *buffer;
   GtkTextIter    start, end;
   char          *text, **lines;
   int            width, height, mainWidth = 0, i;

   if(!sResultWin)
   {
      printf("RESULTS: closed\n");
      fflush(stdout);
      return;
   }
   gtk_window_get_size(GTK_WINDOW(sResultWin), &width, &height);
   if(win) gtk_window_get_size(GTK_WINDOW(win), &mainWidth, &i);
   printf("RESULTS: open %d %d %d main %d\n", width, height,
          sResultCount, mainWidth);
   buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(sResultView));
   gtk_text_buffer_get_bounds(buffer, &start, &end);
   text  = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
   lines = g_strsplit(text, "\n", -1);
   for(i = 0; lines[i] && sResultCount > 0; i++)
      printf("RESULTS: %s\n", lines[i]);
   g_strfreev(lines);
   g_free(text);
   fflush(stdout);
}

/************************************************************************/
/*>void lx_pointer(int n)
   ----------------------
*//**

   \param[in]     n        -1 busy, 0 normal, 1 to 4 pick that many more
                           atoms

   The pointer and the status bar: busy (Working...), as usual, or
   picking atoms (how many to click).

-  31.12.26 Original   By: CLAUDE
*/
void lx_pointer(int n)
{
   GdkWindow *gw = area ? gtk_widget_get_window(area) : NULL;
   GdkWindow *ww = win ? gtk_widget_get_window(win) : NULL;
   GdkCursor *c = NULL;
   char       text[64];
   if(n < 0)
   {
      c = gdk_cursor_new_from_name(gdk_display_get_default(), "wait");
      if(ww) gdk_window_set_cursor(ww, c);
      status("Working...");
   }
   else if(n == 0)
   {
      if(ww) gdk_window_set_cursor(ww, NULL);
      if(gw) gdk_window_set_cursor(gw, NULL);
      status(NULL);
   }
   else
   {
      c = gdk_cursor_new_from_name(gdk_display_get_default(),
                                   "crosshair");
      if(ww) gdk_window_set_cursor(ww, NULL);
      if(gw) gdk_window_set_cursor(gw, c);
      if(n == 1) g_snprintf(text, sizeof(text),
                            "Click on an atom (Escape cancels)");
      else       g_snprintf(text, sizeof(text),
                            "Click on an atom (%d atoms to pick; "
                            "Escape cancels)", n);
      status(text);
   }
   if(c) g_object_unref(c);
   pump();
}

/* ================================================================    */
/* Requesters                                                          */
/* ================================================================    */
/************************************************************************/
/*>static GtkWidget *newMessage(int question, const char *text)
   ------------------------------------------------------------
*//**

   \param[in]     question Flag: a question, OK or Cancel (else only OK)
   \param[in]     text     The message
   \return                 lx_message()'s requester, not yet run

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *newMessage(int question, const char *text)
{
   GtkWidget *d =
      gtk_message_dialog_new(win ? GTK_WINDOW(win) : NULL,
                             GTK_DIALOG_MODAL |
                             GTK_DIALOG_DESTROY_WITH_PARENT,
                             question ? GTK_MESSAGE_QUESTION
                                      : GTK_MESSAGE_INFO,
                             question ? GTK_BUTTONS_OK_CANCEL
                                      : GTK_BUTTONS_OK,
                             "%s", text);

   gtk_window_set_title(GTK_WINDOW(d), "MoGLi");
   LxRememberPlace(d);                                     /* 29.12.26 */
   return(d);
}

/************************************************************************/
/*>int lx_message(int question, const char *s1, const char *s2,
                  const char *s3, const char *s4)
   ------------------------------------------------------------
*//**

   \param[in]     question Flag: a question, OK or Cancel (else only OK)
   \param[in]     s1       The first line
   \param[in]     s2       The second (NULL for none)
   \param[in]     s3       The third (NULL for none)
   \param[in]     s4       The fourth (NULL for none)
   \return                 1 for OK, 0 for Cancel

   A message: up to 4 lines; question: OK/Cancel (returns 1 for OK)

-  31.12.26 Original   By: CLAUDE
-  31.12.26 A script's "shots": pictured (newMessage())   By: CLAUDE
*/
int lx_message(int question, const char *s1, const char *s2,
               const char *s3, const char *s4)
{
   const char *lines[4];
   GString    *text = g_string_new(NULL);
   GtkWidget  *d;
   int         i, r;

   lines[0] = s1; lines[1] = s2; lines[2] = s3; lines[3] = s4;
   for(i = 0; i < 4; i++)
      if(lines[i])
      {
         char *l = g_strstrip(g_strdup(lines[i]));
         if(text->len) g_string_append_c(text, '\n');
         g_string_append(text, l);
         g_free(l);
      }
   if(!inited)                 /* no window (-q): just say it          */
   {
      fprintf(stderr, "%s: %s\n", app_name, text->str);
      g_string_free(text, TRUE);
      return(question ? 0 : 1);
   }
   if(question && sCommandYes)        /* a macro's command: OK         */
   {
      if(scripted) printf("MESSAGE: %s -> OK\n", text->str);
      fflush(stdout);
      g_string_free(text, TRUE);
      return(1);
   }
   if(scripted)
   {
      if(shot_dir)                          /* pictured (31.12.26)     */
      {
         char *name = g_strdup_printf("%s - %.40s",
                                      question ? "Question" : "Message",
                                      text->str);
         d = newMessage(question, text->str);
         LxShotDialog(d, name);
         gtk_widget_destroy(d);
         g_free(name);
      }
      r = g_queue_is_empty(&pend_answers) ? 1
          : GPOINTER_TO_INT(g_queue_pop_head(&pend_answers));
      printf("MESSAGE: %s -> %s\n", text->str,
             question ? (r ? "OK" : "Cancel") : "OK");
      fflush(stdout);
      g_string_free(text, TRUE);
      return(question ? r : 1);
   }
   d = newMessage(question, text->str);
   g_string_free(text, TRUE);
   r = gtk_dialog_run(GTK_DIALOG(d));
   gtk_widget_destroy(d);
   pump();
   return(question ? r == GTK_RESPONSE_OK : 1);
}

/************************************************************************/
/*>int lx_check_ext(const char *file, const char *ext)
   ---------------------------------------------------
*//**

   \param[in]     file     The file's name
   \param[in]     ext      The extension (with its '.')
   \return                 1 if it has it, or the user selects it anyway;
                           else 0

   As CheckExt(): does the file have the extension? If not, the user is
   asked whether to select it anyway.

-  31.12.26 Original   By: CLAUDE
*/
int lx_check_ext(const char *file, const char *ext)
{
   size_t fl = strlen(file), el = strlen(ext);
   char   text[80];
   if(fl >= el && !g_ascii_strcasecmp(file + fl - el, ext)) return(1);
   g_snprintf(text, sizeof(text), "File does not have %s extension",
              ext);
   return(lx_message(1, text, "", "Select it anyway?", NULL));
}

/* File types for the file chooser, from the requester's title; only:
   no "All files" (28.12.26 By: CLAUDE)
*/
static const struct
{
   const char *word, *name, *pattern;
   int only;
}
   filetypes[] = {
   { "Macro",      "Macros",
     "*.def *.mog *.mogli *.col *.lua", 1 },
   { "Session",    "MoGLi sessions",      "*.mogli *.lua", 1 },
   { "MOG",        "MoG files",           "*.mog", 0 },
   { "PostScript", "PostScript files",    "*.ps", 0 },
   { "HPGL",       "HP-GL files",         "*.hpgl *.plt", 0 },
   { "Palette",    "Palette files",       "*.pal", 0 },
   { "Defaults",   "Defaults files",      "*.def", 0 },
   { "Colouring",  "Colouring files",     "*.col", 0 },
   { "PNG",        "PNG pictures",        "*.png", 0 },
   { "IFF",        "IFF pictures",        "*.iff", 0 },
   { "JPEG",       "JPEG pictures",       "*.jpg", 0 },
   { "PDB",        "PDB files",           "*.pdb *.ent", 0 },
   { "CSSR",       "CSSR files",          "*.cssr", 0 },
   { "Convert",    "PDB and CSSR files",  "*.pdb *.ent *.cssr", 0 },
};

/************************************************************************/
/*>GtkWindow *LxMainWindow(void)
   -----------------------------
*//**

   \return                 MoGLi's window, for a dialog (mog_print.c)
                           to be over; NULL if there is none yet

-  28.12.26 Original   By: CLAUDE
*/
GtkWindow *LxMainWindow(void)
{
   return(win ? GTK_WINDOW(win) : NULL);
}

/************************************************************************/
/*>int LxScripted(void)
   --------------------
*//**

   \return                 TRUE if a test script (MOG_GTK_SCRIPT) is
                           running

-  28.12.26 Original   By: CLAUDE
*/
int LxScripted(void)
{
   return(scripted);
}

/************************************************************************/
/*>char *LxScriptFile(void)
   ------------------------
*//**

   \return                 The script's next "file" (to g_free()),
                           taken, as a file chooser would take it;
                           NULL if it gives none

-  28.12.26 Original   By: CLAUDE
*/
char *LxScriptFile(void)
{
   char *file = pend_file;

   pend_file = NULL;
   return(file);
}

/************************************************************************/
/*>void LxCommandFile(const char *file)
   ------------------------------------
*//**

   \param[in]     file     The file the next file chooser takes, without
                           showing it (a macro command's: keywords.c);
                           NULL: none (a chooser is shown again)

-  31.12.26 Original   By: CLAUDE
*/
void LxCommandFile(const char *file)
{
   g_free(sCommandFile);
   sCommandFile = file ? g_strdup(file) : NULL;
}

/************************************************************************/
/*>void LxCommandYes(int on)
   -------------------------
*//**

   \param[in]     on       TRUE: a question (lx_message()) is answered
                           OK without being asked (a macro command's,
                           "Are you sure?"); FALSE: asked again

-  31.12.26 Original   By: CLAUDE
*/
void LxCommandYes(int on)
{
   sCommandYes = on;
}

/************************************************************************/
/*>static GtkWidget *newChooser(const char *title, int save, int *only)
   --------------------------------------------------------------------
*//**

   \param[in]     title    Its title (its filter's word in it)
   \param[in]     save     Flag: to save (else to open)
   \param[out]    only     Flag: its filter only (no "All files")
   \return                 lx_get_file()'s file chooser, with its
                           filters, not yet run

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *newChooser(const char *title, int save, int *only)
{
   GtkWidget *d =
      gtk_file_chooser_dialog_new(title, win ? GTK_WINDOW(win) : NULL,
                                  save ? GTK_FILE_CHOOSER_ACTION_SAVE
                                       : GTK_FILE_CHOOSER_ACTION_OPEN,
                                  "_Cancel", GTK_RESPONSE_CANCEL,
                                  save ? "_Save" : "_Open",
                                  GTK_RESPONSE_ACCEPT, NULL);
   size_t     i;

   *only = 0;
   gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_ACCEPT);
   LxRememberPlace(d);                                     /* 29.12.26 */
   gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(d),
                                                  TRUE);
   for(i = 0; i < G_N_ELEMENTS(filetypes); i++)
      if(strstr(title, filetypes[i].word))
      {
         /* The patterns, space-separated, each in either case         */
         GtkFileFilter *f = gtk_file_filter_new();
         char         **pat = g_strsplit(filetypes[i].pattern, " ", -1),
                       *name =
                          g_strdup_printf("%s (%s)", filetypes[i].name,
                                          filetypes[i].pattern);
         int            k;

         *only = filetypes[i].only;
         gtk_file_filter_set_name(f, name);
         for(k = 0; pat[k]; k++)
         {
            char *up = g_ascii_strup(pat[k], -1);
            gtk_file_filter_add_pattern(f, pat[k]);
            gtk_file_filter_add_pattern(f, up);
            g_free(up);
         }
         g_strfreev(pat);
         g_free(name);
         gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
         break;
      }
   if(!*only)
   {
      GtkFileFilter *f = gtk_file_filter_new();
      gtk_file_filter_set_name(f, "All files");
      gtk_file_filter_add_pattern(f, "*");
      gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
   }
   return(d);
}

/************************************************************************/
/*>int lx_get_file(const char *title, char *fname, int nfname,
                   char *fdir, int nfdir, char *file, int nfile)
   -------------------------------------------------------------
*//**

   \param[in]     title    The chooser's title (one starting Write or
                           Save saves)
   \param[out]    fname    The file's name, less its directory
   \param[in]     nfname   The size of fname
   \param[in,out] fdir     The directory to start in, set to the file's
   \param[in]     nfdir    The size of fdir
   \param[out]    file     The file's full path
   \param[in]     nfile    The size of file
   \return                 TRUE if a file was chosen

   As GetAFile(): a file chooser. The script answers it with its "file"
   command; a macro's command, with its own file (LxCommandFile()).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 A macro command's file   By: CLAUDE
-  31.12.26 A script's "shots": pictured (newChooser())   By: CLAUDE
*/
int lx_get_file(const char *title, char *fname, int nfname, char *fdir,
                int nfdir, char *file, int nfile)
{
   int        size = MIN(nfile, MIN(nfname, nfdir));
   int        save = !strncmp(title, "Write", 5) ||
                     !strncmp(title, "Save", 4);
   GtkWidget *d;
   int        ok = 0;
   char      *path = NULL, *cwd;
   int        only = 0;

   if(scripted || sCommandFile)
   {
      char *dir, *base, **next = sCommandFile ? &sCommandFile
                                              : &pend_file;
      if(scripted && shot_dir && !sCommandFile)            /* pictured */
      {
         cwd = g_get_current_dir();
         d   = newChooser(title, save, &only);
         gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(d),
            fdir[0] && g_file_test(fdir, G_FILE_TEST_IS_DIR) ? fdir
                                                             : cwd);
         if(save && fname[0])
            gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(d),
                                              fname);
         LxShotDialog(d, title);
         gtk_widget_destroy(d);
         g_free(cwd);
      }
      if(!*next || (int)strlen(*next) >= size)
      {
         if(scripted) printf("FILE: %s -> Cancel\n", title);
         fflush(stdout);
         return(0);
      }
      dir  = g_path_get_dirname(*next);
      base = g_path_get_basename(*next);
      g_strlcpy(file, *next, (gsize)size);
      g_strlcpy(fdir, dir, (gsize)size);
      g_strlcpy(fname, base, (gsize)size);
      if(scripted) printf("FILE: %s -> %s\n", title, *next);
      fflush(stdout);
      g_free(dir);
      g_free(base);
      g_free(*next);
      *next = NULL;
      return(1);
   }
   cwd = g_get_current_dir();

   d = newChooser(title, save, &only);
   gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(d),
      fdir[0] && g_file_test(fdir, G_FILE_TEST_IS_DIR) ? fdir : cwd);
   if(save && fname[0])
      gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(d), fname);

   while(gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT)
   {
      char *rel;
      g_free(path);
      path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
      if(!path) continue;
      /* MoGLi keeps names in 100-character buffers: a long path is given
       * relative to the current directory if that makes it fit
      */
      rel = path;
      if((int)strlen(path) >= size && g_str_has_prefix(path, cwd) &&
         path[strlen(cwd)] == '/')
         rel = path + strlen(cwd) + 1;
      if((int)strlen(rel) >= size)
      {
         char most[48];
         g_snprintf(most, sizeof(most), "(at most %d characters).",
                    size - 1);
         lx_message(0, "That file's name is too long for MoGLi", most,
                    NULL, NULL);
         continue;
      }
      g_strlcpy(file, rel, (gsize)size);
      {
         char *dir = g_path_get_dirname(rel),
              *base = g_path_get_basename(rel);
         g_strlcpy(fdir, dir, (gsize)size);
         g_strlcpy(fname, base, (gsize)size);
         g_free(dir);
         g_free(base);
      }
      ok = 1;
      break;
   }
   g_free(path);
   g_free(cwd);
   gtk_widget_destroy(d);
   pump();
   return(ok);
}

/************************************************************************/
/*>static void on_colour(GtkColorButton *b, gpointer data)
   -------------------------------------------------------
*//**

   \param[in]     b        The colour button
   \param[in]     data     The standard colour's number (a pointer)

   Set Palette: the 16 colours, changed live; Cancel puts them back

-  31.12.26 Original   By: CLAUDE
*/
static void on_colour(GtkColorButton *b, gpointer data)
{
   GdkRGBA c;
   gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(b), &c);
   lx_set_rgb4(GPOINTER_TO_INT(data), (int)(c.red * 15 + 0.5),
               (int)(c.green * 15 + 0.5), (int)(c.blue * 15 + 0.5));
}

/************************************************************************/
/*>void lx_palette_dialog(void)
   ----------------------------
*//**

   Display > Set Palette: the 16 standard colours, each a colour button,
   changed live; Cancel puts them back.

-  31.12.26 Original   By: CLAUDE
*/
void lx_palette_dialog(void)
{
   GtkWidget *d, *grid;
   guint16    saved[16];
   int        i;
   if(scripted) return;
   memcpy(saved, pal, sizeof(saved));
   d = gtk_dialog_new_with_buttons("Set Palette",
                                   win ? GTK_WINDOW(win) : NULL,
                                   GTK_DIALOG_MODAL |
                                   GTK_DIALOG_DESTROY_WITH_PARENT,
                                   "_Cancel", GTK_RESPONSE_CANCEL,
                                   "_OK", GTK_RESPONSE_OK, NULL);
   LxRememberPlace(d);                                     /* 29.12.26 */
   grid = gtk_grid_new();
   gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
   gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
   g_object_set(grid, "margin", 12, NULL);
   for(i = 0; i < 16; i++)
   {
      GdkRGBA    c;
      guint32    v = argb(i);
      GtkWidget *b, *l;
      char       name[16];
      c.red   = ((v >> 16) & 0xFF) / 255.0;
      c.green = ((v >> 8) & 0xFF) / 255.0;
      c.blue  = (v & 0xFF) / 255.0;
      c.alpha = 1.0;
      b = gtk_color_button_new_with_rgba(&c);
      g_snprintf(name, sizeof(name), "Colour %d", i);
      gtk_color_button_set_title(GTK_COLOR_BUTTON(b), name);
      g_signal_connect(b, "color-set", G_CALLBACK(on_colour),
                       GINT_TO_POINTER(i));
      l = gtk_label_new(name + 7);
      gtk_widget_set_halign(l, GTK_ALIGN_END);
      gtk_grid_attach(GTK_GRID(grid), l, (i / 4) * 2, i % 4, 1, 1);
      gtk_grid_attach(GTK_GRID(grid), b, (i / 4) * 2 + 1, i % 4, 1, 1);
   }
   gtk_container_add(
      GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(d))), grid);
   gtk_widget_show_all(d);
   if(gtk_dialog_run(GTK_DIALOG(d)) != GTK_RESPONSE_OK)
   {
      memcpy(pal, saved, sizeof(saved));
      if(area) gtk_widget_queue_draw(area);
   }
   gtk_widget_destroy(d);
   pump();
}

/************************************************************************/
/*>void lx_about(const char *name, const char *version,
                 const char *comments)
   ----------------------------------------------------
*//**

   \param[in]     name     The program's name
   \param[in]     version  Its version
   \param[in]     comments What it is

   The About box.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 newAbout(); a script's "shots": pictured   By: CLAUDE
*/
void lx_about(const char *name, const char *version,
              const char *comments)
{
   GtkWidget *d;

   if(scripted)
   {
      if(shot_dir)                          /* pictured (31.12.26)     */
      {
         d = newAbout(name, version, comments);
         LxShotDialog(d, "About");
         gtk_widget_destroy(d);
      }
      return;
   }
   d = newAbout(name, version, comments);
   g_signal_connect(d, "response", G_CALLBACK(gtk_widget_destroy),
                    NULL);
   gtk_widget_show(d);
}

/************************************************************************/
/*>static GtkWidget *newAbout(const char *name, const char *version,
                              const char *comments)
   -----------------------------------------------------------------
*//**

   \param[in]     name     The program's name
   \param[in]     version  Its version
   \param[in]     comments What it is
   \return                 The About box, not yet shown

-  31.12.26 Original   By: CLAUDE
-  01.01.27 2026-2027 Andrew C.R. Martin, abYinformatics and UCL
            By: CLAUDE
-  02.01.27 Credits and Licence at the right, before Close
            (aboutButtonsRight())   By: CLAUDE
*/
static GtkWidget *newAbout(const char *name, const char *version,
                           const char *comments)
{
   GtkWidget *d =
      g_object_new(GTK_TYPE_ABOUT_DIALOG,
                   "program-name", name,
                   "version", version,
                   "comments", comments,
                   "copyright",
                   "\xc2\xa9 1991-1994 Andrew C. R. Martin, "
                                "SciTech Software\n"
                   "2026-2027 Andrew C.R. Martin, abYinformatics and "
                                "UCL",
                   "license-type", GTK_LICENSE_GPL_3_0,
                   mog_logo ? "logo" : "logo-icon-name",
                   mog_logo ? (gpointer)mog_logo
                            : (gpointer)"applications-science",
                   NULL);

   if(win) gtk_window_set_transient_for(GTK_WINDOW(d), GTK_WINDOW(win));
   gtk_window_set_destroy_with_parent(GTK_WINDOW(d), TRUE);
   aboutButtonsRight(d);
   return(d);
}

/************************************************************************/
/*>static void aboutButtonsRight(GtkWidget *about)
   -----------------------------------------------
*//**

   \param[in,out] about    The About box

   Its Credits and Licence buttons, which GTK puts at the bottom left
   (the button box's secondary children), at the right with Close,
   before it: [Credits] [Licence] [Close].

-  02.01.27 Original   By: CLAUDE
*/
static void aboutButtonsRight(GtkWidget *about)
{
   GtkWidget *close, *row;
   GList     *kids, *k;

   close = gtk_dialog_get_widget_for_response(GTK_DIALOG(about),
                                              GTK_RESPONSE_DELETE_EVENT);
   if(!close || !(row = gtk_widget_get_parent(close)) ||
      !GTK_IS_BUTTON_BOX(row))
      return;
   kids = gtk_container_get_children(GTK_CONTAINER(row));
   for(k = kids; k; k = k->next)
      gtk_button_box_set_child_secondary(GTK_BUTTON_BOX(row),
                                         GTK_WIDGET(k->data), FALSE);
   g_list_free(kids);
   gtk_box_reorder_child(GTK_BOX(row), close, -1);      /* Close last  */
}

/************************************************************************/
/* Where each requester and popup window was last put, by its title:
   two ints, x and y (29.12.26 By: CLAUDE)
*/
static GHashTable *sPlaces = NULL;

/************************************************************************/
/*>static gboolean placeMoved(GtkWidget *window, GdkEvent *event,
                               gpointer data)
   --------------------------------------------------------------
*//**

   \param[in]     window   A requester or popup window, shown, moved or
                           resized
   \param[in]     event    Not used
   \param[in]     data     Not used
   \return                 FALSE: the event goes on

   Keeps where it is, by its title, for LxRememberPlace(). (When it is
   closed, it is no longer where it was shown.)

-  29.12.26 Original   By: CLAUDE
*/
static gboolean placeMoved(GtkWidget *window, GdkEvent *event,
                           gpointer data)
{
   const char *title = gtk_window_get_title(GTK_WINDOW(window));
   int        *place;

   (void)event;
   (void)data;
   if(!gtk_widget_get_mapped(window)) return(FALSE);
   place = g_new(int, 2);
   gtk_window_get_position(GTK_WINDOW(window), &place[0], &place[1]);
   g_hash_table_replace(sPlaces, g_strdup(title ? title : ""), place);
   return(FALSE);
}

/************************************************************************/
/*>void LxRememberPlace(void *window)
   ----------------------------------
*//**

   \param[in,out] window   A requester or popup window, its title set,
                           not yet shown

   It opens where the last window of its title was last put (or
   shown), if one has been; otherwise where it would have (over the
   main window). It may be called again before the window is shown
   again (with a new title, say).

-  29.12.26 Original   By: CLAUDE
*/
void LxRememberPlace(void *window)
{
   const char *title = gtk_window_get_title(GTK_WINDOW(window));
   int        *place;

   if(!sPlaces)
      sPlaces = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                      g_free);
   place = g_hash_table_lookup(sPlaces, title ? title : "");
   if(place)
   {
      gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_NONE);
      gtk_window_move(GTK_WINDOW(window), place[0], place[1]);
   }
   if(!g_object_get_data(G_OBJECT(window), "lx-place"))
   {
      g_object_set_data(G_OBJECT(window), "lx-place", sPlaces);
      g_signal_connect(window, "configure-event",
                       G_CALLBACK(placeMoved), NULL);
   }
}

/* ================================================================    */
/* Dialogs built field by field (their Field: State, above)            */
/* ================================================================    */
struct LxDialog
{
   GtkWidget  *dlg, *grid, *text;
   GtkWidget  *box;                /* the fields' box (29.12.26)       */
   GtkWidget  *notebook;           /* LxDialogTab()'s tabs             */
   /* LxDialogRow()'s rows (31.12.26): their grid, the row and the
      next column in it, and LxDialogRowGroup()'s box
   */
   GtkWidget  *rowGrid, *rowBox;
   int         rowRow, rowCol;
   GtkWidget  *foot[LX_MAXACTION]; /* LxDialogFootAction()'s buttons   */
   int         nfoot;
   int         row;
   int         wide;               /* columns after the labels' (2; 6
                                      with lx_dialog_entries_colour())
                                   */
   Field       f[64];
   int         nf;
   GtkWidget  *entry[64];
   int         nentry;
   const char *button[4];          /* lx_dialog_button()s              */
   int         button_id[4];
   int         button_left[4]; /* LxDialogButtonLeft()'s, 31.12.26     */
   int         nbutton;
   /* LxDialogOnChange(): called when a field changes, but not while
      lx_dialog_reload() fills them (loading) (28.12.26 By: CLAUDE)
   */
   void      (*onChange)(LxDialog *d, void *data);
   void       *changeData;
   int         loading;
   int         filling;            /* LxDialogFilling()                */
   /* LxDialogResetButton()s: their functions and data (a script's
      reset N), and OK's label as LxDialogSetOkLabel() makes it
   */
   void      (*resetFn[16])(LxDialog *d, void *data);
   void       *resetData[16];
   int         nreset;
   char       *okText;
   /* LxDialogCheckList() (one a dialog): its rows (ticked, name,
      weight), LxDialogOnActivate()'s function, and TRUE once a row has
      been double-clicked; LxDialogAction()'s buttons (28.12.26)
   */
   GtkListStore *list;
   GtkWidget  *tree;
   void      (*activateFn)(LxDialog *d, int row, void *data);
   void       *activateData;
   int         activated;
   GtkWidget  *actionBox;
   GtkWidget  *action[LX_MAXACTION];
   void      (*actionFn[LX_MAXACTION])(LxDialog *d, void *data);
   void       *actionData[LX_MAXACTION];
   int         naction;
};
static void pressReset(LxDialog *d, int reset);
static void scriptAction(LxDialog *d, char *item);
static void fieldChanged(GtkWidget *widget, gpointer data);
static void placeFoot(LxDialog *d);
static void placeLeft(LxDialog *d, GtkWidget *row);
static int  scaleIn(LxDialog *d, const char *label, int *value, int min,
                    int max, int places, const char *unit, int last);
static void tabsStyle(GtkWidget *notebook);
static void toggle_greys(GtkToggleButton *b, gpointer data);
static void rowPlace(LxDialog *d, GtkWidget *widget, int span);

/************************************************************************/
/*>LxDialog *lx_dialog_new(const char *title, const char *text)
   ------------------------------------------------------------
*//**

   \param[in]     title    The dialog's title
   \param[in]     text     Text at its top (NULL for none)
   \return                 The dialog (lx_dialog_free() it)

   A requester: a dialog, its fields to be added (lx_dialog_entry() and
   the others) and run (lx_dialog_run()).

-  31.12.26 Original   By: CLAUDE
*/
LxDialog *lx_dialog_new(const char *title, const char *text)
{
   LxDialog  *d = g_new0(LxDialog, 1);
   GtkWidget *content, *box;
   d->dlg = gtk_dialog_new();
   gtk_window_set_title(GTK_WINDOW(d->dlg), title);
   gtk_window_set_modal(GTK_WINDOW(d->dlg), TRUE);
   gtk_window_set_resizable(GTK_WINDOW(d->dlg), FALSE);
   if(win)
      gtk_window_set_transient_for(GTK_WINDOW(d->dlg), GTK_WINDOW(win));
   LxRememberPlace(d->dlg);                                /* 29.12.26 */
   content = gtk_dialog_get_content_area(GTK_DIALOG(d->dlg));
   box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
   g_object_set(box, "margin", 12, NULL);
   gtk_container_add(GTK_CONTAINER(content), box);
   if(text)
   {
      GtkWidget *l = gtk_label_new(text);
      gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
      gtk_label_set_xalign(GTK_LABEL(l), 0.0f);
      gtk_box_pack_start(GTK_BOX(box), l, FALSE, FALSE, 0);
      d->text = l;
   }
   d->wide = 2;
   d->box  = box;                       /* LxDialogTab()'s (29.12.26)  */
   d->grid = gtk_grid_new();
   gtk_grid_set_row_spacing(GTK_GRID(d->grid), 6);
   gtk_grid_set_column_spacing(GTK_GRID(d->grid), 8);
   gtk_box_pack_start(GTK_BOX(box), d->grid, FALSE, FALSE, 0);
   return(d);
}

/************************************************************************/
/*>static void tabsStyle(GtkWidget *notebook)
   ------------------------------------------
*//**

   \param[in,out] notebook LxDialogTab()'s tabs

   The tab chosen stands out: its title on a paler (white) background,
   and bold.

-  30.12.26 Original   By: CLAUDE
*/
static void tabsStyle(GtkWidget *notebook)
{
   static const char *css =
      "notebook.mogli-tabs > header > tabs > tab:checked\n"
      "   { background-color: #FFFFFF; background-image: none; }\n"
      "notebook.mogli-tabs > header > tabs > tab:checked label\n"
      "   { font-weight: bold; }\n";
   static int      loaded = FALSE;
   GtkCssProvider *provider;

   gtk_style_context_add_class(gtk_widget_get_style_context(notebook),
                               "mogli-tabs");
   if(loaded) return;
   loaded   = TRUE;
   provider = gtk_css_provider_new();
   gtk_css_provider_load_from_data(provider, css, -1, NULL);
   gtk_style_context_add_provider_for_screen(
      gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
   g_object_unref(provider);
}

/************************************************************************/
/*>void LxDialogSeparator(LxDialog *d)
   -----------------------------------
*//**

   \param[in,out] d        A dialog

   A horizontal line across it, under the rows before.

-  30.12.26 Original   By: CLAUDE
*/
void LxDialogSeparator(LxDialog *d)
{
   GtkWidget *line = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);

   gtk_widget_set_margin_top(line, 6);
   gtk_widget_set_margin_bottom(line, 2);
   gtk_grid_attach(GTK_GRID(d->grid), line, 0, d->row++, d->wide + 2,
                   1);
}

/************************************************************************/
/*>void LxDialogToggles(LxDialog *d, int n, const char *const *labels,
                        int *const *values)
   -------------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     n        How many check boxes
   \param[in]     labels   Their labels
   \param[in,out] values   Each TRUE if ticked: set by OK (or Apply)

   n check boxes side by side in one row, as lx_dialog_toggle()'s (a
   script's toggles, in order; none greys anything out).

-  30.12.26 Original   By: CLAUDE
*/
void LxDialogToggles(LxDialog *d, int n, const char *const *labels,
                     int *const *values)
{
   GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24),
             *box;
   Field     *field;
   int        i;

   for(i = 0; i < n; i++)
   {
      box   = gtk_check_button_new_with_label(labels[i]);
      field = &d->f[d->nf++];
      field->kind  = F_TOGGLE;
      field->w     = box;
      field->value = values[i];
      field->from  = field->to = -1;
      g_signal_connect(box, "toggled", G_CALLBACK(toggle_greys), d);
      gtk_box_pack_start(GTK_BOX(row), box, FALSE, FALSE, 0);
   }
   gtk_grid_attach(GTK_GRID(d->grid), row, 1, d->row++, 2, 1);
}

/************************************************************************/
/*>void LxDialogTab(LxDialog *d, const char *label)
   ------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    A tab's label

   The rows added after this go in a new tab (a notebook's page, the
   first made with the notebook, under the fields before it), from the
   top. Fields keep being numbered on from those before.

-  29.12.26 Original (LxDialogColumn()'s place)   By: CLAUDE
-  30.12.26 The tab chosen paler, its title bold (tabsStyle())
*/
void LxDialogTab(LxDialog *d, const char *label)
{
   if(!d->notebook)
   {
      d->notebook = gtk_notebook_new();
      tabsStyle(d->notebook);
      gtk_box_pack_start(GTK_BOX(d->box), d->notebook, FALSE, FALSE, 0);
   }
   d->grid = gtk_grid_new();
   gtk_grid_set_row_spacing(GTK_GRID(d->grid), 6);
   gtk_grid_set_column_spacing(GTK_GRID(d->grid), 8);
   g_object_set(d->grid, "margin", 12, NULL);
   gtk_notebook_append_page(GTK_NOTEBOOK(d->notebook), d->grid,
                            gtk_label_new(label));
   d->row       = 0;
   d->wide      = 2;
   d->actionBox = NULL;
}

/************************************************************************/
/*>static GtkWidget *row_label(LxDialog *d, const char *label)
   -----------------------------------------------------------
*//**

   \param[in]     d        The dialog
   \param[in]     label    The label
   \return                 The label's widget

   A field's label, at the left of the dialog's row.

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *row_label(LxDialog *d, const char *label)
{
   GtkWidget *l = gtk_label_new(label);
   gtk_widget_set_halign(l, GTK_ALIGN_END);
   gtk_grid_attach(GTK_GRID(d->grid), l, 0, d->row, 1, 1);
   return(l);
}

/************************************************************************/
/*>void lx_dialog_heading(LxDialog *d, const char *text)
   -----------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     text     The heading

   A heading (bold) in a row of its own.

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_heading(LxDialog *d, const char *text)
{
   GtkWidget *l = gtk_label_new(NULL);
   char *m = g_markup_printf_escaped("<b>%s</b>", text);
   gtk_label_set_markup(GTK_LABEL(l), m);
   g_free(m);
   gtk_widget_set_halign(l, GTK_ALIGN_START);
   if(d->row) gtk_widget_set_margin_top(l, 6);
   gtk_grid_attach(GTK_GRID(d->grid), l, 0, d->row++, 3, 1);
}

/************************************************************************/
/*>static GtkWidget *new_entry(LxDialog *d, void *buf, int size,
                               int width)
   -------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     buf      The field's buffer (its text)
   \param[in]     size     Its size
   \param[in]     width    The field's width (characters)
   \return                 The field's widget

   A text field for a buffer, noted as the dialog's next entry.

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *new_entry(LxDialog *d, void *buf, int size, int width)
{
   GtkWidget *e = gtk_entry_new();
   Field     *f = &d->f[d->nf++];
   char      *t = g_strstrip(g_strdup(buf));
   gtk_entry_set_max_length(GTK_ENTRY(e), size - 1);
   gtk_entry_set_width_chars(GTK_ENTRY(e), width);
   gtk_entry_set_text(GTK_ENTRY(e), t);
   gtk_entry_set_activates_default(GTK_ENTRY(e), TRUE);
   g_free(t);
   f->kind = F_ENTRY; f->w = e; f->buf = buf; f->size = size;
   if(d->nentry < 64) d->entry[d->nentry++] = e;
   return(e);
}

/************************************************************************/
/*>int lx_dialog_entry(LxDialog *d, const char *label, void *buf,
                       int size, const char *after)
   --------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in]     buf      The field's buffer
   \param[in]     size     Its size
   \param[in]     after    The units (NULL for none)
   \return                 The field's entry number

   A labelled text field (row), followed by `after` (units), if given

-  31.12.26 Original   By: CLAUDE
*/
int lx_dialog_entry(LxDialog *d, const char *label, void *buf, int size,
                    const char *after)
{
   GtkWidget *e;
   if(label) row_label(d, label);
   e = new_entry(d, buf, size, size > 24 ? 40 : 10);
   gtk_widget_set_hexpand(e, size > 24);
   gtk_grid_attach(GTK_GRID(d->grid), e, 1, d->row, 1, 1);
   if(after)
   {
      GtkWidget *l = gtk_label_new(after);
      gtk_widget_set_halign(l, GTK_ALIGN_START);
      gtk_grid_attach(GTK_GRID(d->grid), l, 2, d->row, 1, 1);
   }
   d->row++;
   return(d->nentry - 1);
}

/************************************************************************/
/*>void lx_dialog_entries(LxDialog *d, const char *label, int n,
                          void *const *bufs, const int *sizes,
                          const char *const *names)
   -------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in]     n        The number of fields
   \param[in]     bufs     Their buffers
   \param[in]     sizes    Their sizes
   \param[in,out] names    Each field's label before it (NULL for none)

   Several text fields in one row: buffer i holds sizes[i] bytes.

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_entries(LxDialog *d, const char *label, int n,
                       void *const *bufs,
                       const int *sizes, const char *const *names)
{
   GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
   int i;
   if(label) row_label(d, label);
   for(i = 0; i < n; i++)
   {
      if(names && names[i])
         gtk_box_pack_start(GTK_BOX(box), gtk_label_new(names[i]),
                            FALSE, FALSE, 0);
      gtk_box_pack_start(GTK_BOX(box),
                         new_entry(d, bufs[i], sizes[i],
                                   sizes[i] > 2 ? 8 : 3),
                         FALSE, FALSE, 0);
   }
   gtk_grid_attach(GTK_GRID(d->grid), box, 1, d->row++, 2, 1);
}

/* In columns of the dialog's grid, so that these rows line up: after
   the row's label, (name, field) up to twice (columns 1-4), then cname
   and the colour button (5 and 6)
*/
#define LX_COLOUR_COL 5
/************************************************************************/
/*>static void rowEntries(LxDialog *d, const char *label, int n,
                          void *const *bufs, const int *sizes,
                          const char *const *names, int wide)
   ---------------------------------------------------------------
*//**

   \param[in]     d        The dialog
   \param[in]     label    The row's label (or NULL)
   \param[in]     n        Its text fields (at most 2)
   \param[in]     bufs     Their buffers
   \param[in]     sizes    Their sizes
   \param[in]     names    The name before each (or NULL)
   \param[in]     wide     The grid's columns these rows need

   The start of a row of lx_dialog_entries_colour() or
   LxDialogEntriesChoices(): its label, then (name, field) up to twice,
   in columns 1-4, so that such rows line up. A single field of more
   than 24 characters (a list: Set Style's) is wider, across columns
   2-4.

-  27.12.26 Original (lx_dialog_entries_colour()'s)   By: CLAUDE
-  31.12.26 A single long field across columns 2-4
*/
static void rowEntries(LxDialog *d, const char *label, int n,
                       void *const *bufs, const int *sizes,
                       const char *const *names, int wide)
{
   GtkWidget *w;
   int        i;

   if(label) row_label(d, label);
   if(d->wide < wide)
   {
      /* the grid at its own width, at the left: any spare width of the
         dialog's goes after it, not between the fields
      */
      gtk_widget_set_halign(d->grid, GTK_ALIGN_START);
      d->wide = wide;
      /* the rows, not the text above them, make the dialog's width (the
         text wraps to it), so the buttons below end where they do
      */
      if(d->text) gtk_label_set_max_width_chars(GTK_LABEL(d->text), 20);
   }
   for(i = 0; i < n && i < 2; i++)
   {
      if(names && names[i])
      {
         w = gtk_label_new(names[i]);
         gtk_widget_set_halign(w, GTK_ALIGN_END);
         gtk_widget_set_margin_start(w, i ? 4 : 0);
         gtk_grid_attach(GTK_GRID(d->grid), w, 1 + 2 * i, d->row, 1, 1);
      }
      if(n == 1 && sizes[i] > 24)           /* a list: wider, 31.12.26 */
      {
         w = new_entry(d, bufs[i], sizes[i], 22);
         gtk_widget_set_halign(w, GTK_ALIGN_FILL);
         gtk_grid_attach(GTK_GRID(d->grid), w, 2, d->row, 3, 1);
         continue;
      }
      w = new_entry(d, bufs[i], sizes[i], sizes[i] > 2 ? 8 : 3);
      gtk_widget_set_halign(w, GTK_ALIGN_START);
      gtk_grid_attach(GTK_GRID(d->grid), w, 2 + 2 * i, d->row, 1, 1);
   }
}

/************************************************************************/
/*>void lx_dialog_entries_colour(LxDialog *d, const char *label, int n,
                                 void *const *bufs, const int *sizes,
                                 const char *const *names,
                                 const char *cname, int *colour)
   --------------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in]     n        The number of fields (at most 2)
   \param[in]     bufs     Their buffers
   \param[in]     sizes    Their sizes
   \param[in]     names    Each field's label before it (NULL for none)
   \param[in]     cname    The colour button's label (NULL for none)
   \param[in,out] colour   The colour (LX_RGB | 0xRRGGBB, or a standard
                           colour), set to the colour chosen

   The same (at most 2 fields), then cname and a colour button (the
   colour chooser) for *colour, which ends as LX_RGB | 0xRRGGBB: each in
   a column of its own, so the fields, cnames and buttons of such rows
   line up (a later lx_dialog_scale() is as wide). The button is numbered
   as an entry, after the text fields: the script sets it with #RRGGBB,
   or 0-15 for a standard colour

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_entries_colour(LxDialog *d, const char *label, int n,
                              void *const *bufs, const int *sizes,
                              const char *const *names,
                              const char *cname, int *colour)
{
   GtkWidget *cb, *w;
   Field     *f;
   GdkRGBA    c;
   rowEntries(d, label, n, bufs, sizes, names, LX_COLOUR_COL + 1);
   if(cname)
   {
      w = gtk_label_new(cname);
      gtk_widget_set_halign(w, GTK_ALIGN_END);
      gtk_widget_set_margin_start(w, 4);
      gtk_grid_attach(GTK_GRID(d->grid), w, LX_COLOUR_COL, d->row, 1, 1);
   }
   rgba_of(*colour, &c);
   cb = gtk_color_button_new_with_rgba(&c);
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(cb), FALSE);
   gtk_color_button_set_title(GTK_COLOR_BUTTON(cb),
                              cname ? cname : "Colour");
   gtk_widget_set_halign(cb, GTK_ALIGN_START);
   gtk_grid_attach(GTK_GRID(d->grid), cb, LX_COLOUR_COL + 1, d->row, 1,
                   1);
   f = &d->f[d->nf++];
   f->kind = F_COLOUR; f->w = cb; f->value = colour;
   if(d->nentry < 64) d->entry[d->nentry++] = cb;
   d->row++;
}

/************************************************************************/
/*>void LxDialogEntriesChoices(LxDialog *d, const char *label, int n,
                               void *const *bufs, const int *sizes,
                               const char *const *names, int nChoice,
                               const char *const *choiceNames,
                               const char *const *const *items,
                               int *const *values)
   ----------------------------------------------------------------
*//**

   \param[in]     d           The dialog
   \param[in]     label       The row's label (or NULL)
   \param[in]     n           Its text fields (at most 2)
   \param[in]     bufs        Their buffers
   \param[in]     sizes       Their sizes
   \param[in]     names       The name before each (or NULL)
   \param[in]     nChoice     Its drop-down lists
   \param[in]     choiceNames The name before each
   \param[in]     items       Each list's items, NULL after the last
   \param[in,out] values      The item chosen in each (from 0): set when
                              the dialog's OK (or Apply) is pressed

   A row as lx_dialog_entries_colour()'s, its text fields lined up
   with theirs, then, in place of a colour, nChoice drop-down lists,
   each after its name. Each list is numbered as an entry, after the
   text fields: a script sets it with the item's number.

-  27.12.26 Original   By: CLAUDE
*/
void LxDialogEntriesChoices(LxDialog *d, const char *label, int n,
                            void *const *bufs, const int *sizes,
                            const char *const *names, int nChoice,
                            const char *const *choiceNames,
                            const char *const *const *items,
                            int *const *values)
{
   GtkWidget *w;
   Field     *f;
   int        c, k;

   rowEntries(d, label, n, bufs, sizes, names,
              LX_COLOUR_COL + 2 * nChoice);
   for(c = 0; c < nChoice; c++)
   {
      w = gtk_label_new(choiceNames[c]);
      gtk_widget_set_halign(w, GTK_ALIGN_END);
      gtk_widget_set_margin_start(w, 4);
      gtk_grid_attach(GTK_GRID(d->grid), w, LX_COLOUR_COL + 2 * c,
                      d->row, 1, 1);
      w = gtk_combo_box_text_new();
      for(k = 0; items[c][k]; k++)
         gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w),
                                        items[c][k]);
      gtk_combo_box_set_active(GTK_COMBO_BOX(w), *values[c]);
      gtk_widget_set_halign(w, GTK_ALIGN_FILL);
      gtk_grid_attach(GTK_GRID(d->grid), w, LX_COLOUR_COL + 2 * c + 1,
                      d->row, 1, 1);
      f = &d->f[d->nf++];
      f->kind = F_COMBO; f->w = w; f->value = values[c];
      if(d->nentry < 64) d->entry[d->nentry++] = w;
   }
   d->row++;
}

/************************************************************************/
/*>void LxDialogEntriesChoicesColour(LxDialog *d, const char *label,
                                     int n, void *const *bufs,
                                     const int *sizes,
                                     const char *const *names,
                                     int nChoice,
                                     const char *const *const *items,
                                     int *const *values, int *set,
                                     int *colour)
   -------------------------------------------------------------------
*//**

   \param[in]     d        The dialog
   \param[in]     label    The row's label (or NULL)
   \param[in]     n        Its text fields (at most 2)
   \param[in]     bufs     Their buffers
   \param[in]     sizes    Their sizes
   \param[in]     names    The name before each (or NULL)
   \param[in]     nChoice  Its drop-down lists (at most 2)
   \param[in]     items    Each list's items, NULL after the last
   \param[in,out] values   The item chosen in each (from 0)
   \param[in,out] set      TRUE if its check box is ticked
   \param[in,out] colour   Its colour button's colour (LX_RGB |
                           0xRRGGBB)

   A row as LxDialogEntriesChoices()'s, but its lists without names
   (LxDialogColumnHeads() heads their columns), each in a column of
   its own (LX_COLOUR_COL on; the second empty if there is one list),
   then a check box and a colour button, each in a column of its own,
   so such rows line up. Each set when the dialog's OK (or Apply) is
   pressed. Numbered as entries: the text fields, the lists, then the
   colour button; the check box as a toggle.

-  31.12.26 Original   By: CLAUDE
*/
void LxDialogEntriesChoicesColour(LxDialog *d, const char *label,
                                  int n, void *const *bufs,
                                  const int *sizes,
                                  const char *const *names,
                                  int nChoice,
                                  const char *const *const *items,
                                  int *const *values, int *set,
                                  int *colour)
{
   const int  last = LX_COLOUR_COL + 3; /* the colour's column         */
   GtkWidget *widget;
   Field     *field;
   GdkRGBA    rgba;
   int        c, k;

   rowEntries(d, label, n, bufs, sizes, names, last);
   for(c = 0; c < nChoice && c < 2; c++)
   {
      widget = gtk_combo_box_text_new();
      for(k = 0; items[c][k]; k++)
         gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(widget),
                                        items[c][k]);
      gtk_combo_box_set_active(GTK_COMBO_BOX(widget), *values[c]);
      gtk_widget_set_halign(widget, GTK_ALIGN_FILL);
      gtk_grid_attach(GTK_GRID(d->grid), widget, LX_COLOUR_COL + c,
                      d->row, 1, 1);
      field = &d->f[d->nf++];
      field->kind  = F_COMBO;
      field->w     = widget;
      field->value = values[c];
      if(d->nentry < 64) d->entry[d->nentry++] = widget;
   }
   widget = gtk_check_button_new();
   gtk_widget_set_halign(widget, GTK_ALIGN_CENTER);
   gtk_grid_attach(GTK_GRID(d->grid), widget, last - 1, d->row, 1, 1);
   field = &d->f[d->nf++];
   field->kind  = F_TOGGLE;
   field->w     = widget;
   field->value = set;
   field->from  = field->to = -1;
   g_signal_connect(widget, "toggled", G_CALLBACK(toggle_greys), d);
   rgba_of(*colour, &rgba);
   widget = gtk_color_button_new_with_rgba(&rgba);
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(widget), FALSE);
   gtk_color_button_set_title(GTK_COLOR_BUTTON(widget), "Colour");
   gtk_widget_set_halign(widget, GTK_ALIGN_START);
   gtk_grid_attach(GTK_GRID(d->grid), widget, last, d->row, 1, 1);
   field = &d->f[d->nf++];
   field->kind  = F_COLOUR;
   field->w     = widget;
   field->value = colour;
   if(d->nentry < 64) d->entry[d->nentry++] = widget;
   d->row++;
}

/************************************************************************/
/*>void LxDialogColumnHeads(LxDialog *d, int n,
                            const char *const *heads)
   ----------------------------------------------------------
*//**

   \param[in,out] d        A dialog with LxDialogEntriesChoicesColour()
                           rows to come
   \param[in]     n        How many headings
   \param[in]     heads    Each column's heading ("Style", ...; "" or
                           NULL: none)

   Headings over the columns after the rows' text fields (LX_COLOUR_COL
   on), in the row before (beside its own fields: Or and And).

-  31.12.26 Original   By: CLAUDE
*/
void LxDialogColumnHeads(LxDialog *d, int n, const char *const *heads)
{
   GtkWidget *head;
   int        i;

   for(i = 0; i < n; i++)
   {
      if(!heads[i] || !heads[i][0]) continue;
      head = gtk_label_new(heads[i]);
      gtk_widget_set_halign(head, GTK_ALIGN_CENTER);
      gtk_widget_set_valign(head, GTK_ALIGN_END);
      gtk_grid_attach(GTK_GRID(d->grid), head, LX_COLOUR_COL + i,
                      d->row > 0 ? d->row - 1 : 0, 1, 1);
   }
}

/************************************************************************/
/*>void LxDialogLists(LxDialog *d, const char *label, int n,
                      const char *const *names,
                      const char *const *const *items,
                      int *const *values)
   ---------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    The row's label
   \param[in]     n        How many drop-down lists in it
   \param[in]     names    Each list's name, before it ("" or NULL:
                           none)
   \param[in]     items    Each list's items, NULL after the last
   \param[in,out] values   Each list's item chosen (from 0)

   A row of drop-down lists, side by side after its label, as
   lx_dialog_entries() puts text fields. Each is numbered as an entry:
   a script sets it with the item's number.

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogLists(LxDialog *d, const char *label, int n,
                   const char *const *names,
                   const char *const *const *items, int *const *values)
{
   GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6),
             *widget;
   Field     *field;
   int        list, k;

   if(label) row_label(d, label);
   for(list = 0; list < n; list++)
   {
      if(names && names[list] && names[list][0])
      {
         widget = gtk_label_new(names[list]);
         gtk_widget_set_margin_start(widget, list ? 6 : 0);
         gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 0);
      }
      widget = gtk_combo_box_text_new();
      for(k = 0; items[list][k]; k++)
      {
         gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(widget),
                                        items[list][k]);
      }
      gtk_combo_box_set_active(GTK_COMBO_BOX(widget), *values[list]);
      gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 0);
      field = &d->f[d->nf++];
      field->kind  = F_COMBO;
      field->w     = widget;
      field->value = values[list];
      if(d->nentry < 64) d->entry[d->nentry++] = widget;
   }
   gtk_grid_attach(GTK_GRID(d->grid), box, 1, d->row++, 2, 1);
}

/************************************************************************/
/*>void lx_dialog_choice(LxDialog *d, const char *label, int *value,
                         int n, const char *const *names,
                         const int *values)
   -----------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in,out] value    The value, set to the choice's
   \param[in]     n        The number of choices
   \param[in]     names    Their names
   \param[in]     values   Their values

   One of n choices (radio buttons).

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_choice(LxDialog *d, const char *label, int *value, int n,
                      const char *const *names, const int *values)
{
   GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
   Field     *f = &d->f[d->nf++];
   GSList    *group = NULL;
   int        i;
   if(label) row_label(d, label);
   f->kind = F_CHOICE; f->value = value; f->n = n; f->values = values;
   f->radio = g_new0(GtkWidget *, n);
   for(i = 0; i < n; i++)
   {
      f->radio[i] = gtk_radio_button_new_with_label(group, names[i]);
      group = gtk_radio_button_get_group(GTK_RADIO_BUTTON(f->radio[i]));
      gtk_box_pack_start(GTK_BOX(box), f->radio[i], FALSE, FALSE, 0);
   }
   gtk_grid_attach(GTK_GRID(d->grid), box, 1, d->row++, 2, 1);
}

/************************************************************************/
/*>static void scale_value(GtkRange *r, gpointer l)
   ------------------------------------------------
*//**

   \param[in]     r        The slider
   \param[in]     l        Its value's label

   The value of a slider from lx_dialog_scale(), with its unit, in its
   own label (the scale's own value is grey, and apart from the unit)

-  31.12.26 Original   By: CLAUDE
*/
static void scale_value(GtkRange *r, gpointer l)
{
   const char *unit   = g_object_get_data(G_OBJECT(l), "unit");
   int         places = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(l),
                                                          "places"));
   char *t = g_strdup_printf("%.*f%s%s", places,
                             floor(gtk_range_get_value(r) + 0.5) /
                                pow(10.0, places),
                             unit && *unit != ' ' ? " " : "",
                             unit ? unit : "");
   gtk_label_set_text(GTK_LABEL(l), t);
   g_free(t);
}

/************************************************************************/
/*>int lx_dialog_scale(LxDialog *d, const char *label, int *value,
                       int min, int max, const char *unit)
   ---------------------------------------------------------------
*//**

   \param[in]     d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in,out] value    The value, set to the slider's
   \param[in]     min      The smallest value
   \param[in]     max      The largest
   \param[in]     unit     The unit (NULL for none)
   \return                 Its entry number

   A slider from min to max (whole numbers), with unit after its value;
   the script sets it as an entry: returns its entry number

-  31.12.26 Original   By: CLAUDE
*/
int lx_dialog_scale(LxDialog *d, const char *label, int *value, int min,
                    int max, const char *unit)
{
   return(LxDialogScalePlaces(d, label, value, min, max, 0, unit));
}

/************************************************************************/
/*>int LxDialogScalePlaces(LxDialog *d, const char *label, int *value,
                           int min, int max, int places,
                           const char *unit)
   ------------------------------------------------------------------
*//**

   \param[in]     d        The dialog
   \param[in]     label    The slider's label (or NULL)
   \param[in,out] value    Its value, in whole steps: set when the
                           dialog's OK (or Apply) is pressed
   \param[in]     min      The least value, in steps
   \param[in]     max      The greatest
   \param[in]     places   Decimal places: each step is 10^-places,
                           and the value shown so ("0.30" for 30 with
                           places 2)
   \param[in]     unit     Shown after the value
   \return                 Its entry number, by which a script sets it
                           (in steps)

   lx_dialog_scale() (places 0), shown with decimal places.

-  27.12.26 Original (lx_dialog_scale()'s body)   By: CLAUDE
-  31.12.26 scaleIn()
*/
int LxDialogScalePlaces(LxDialog *d, const char *label, int *value,
                        int min, int max, int places, const char *unit)
{
   return(scaleIn(d, label, value, min, max, places, unit,
                  d->wide - 1));
}

/************************************************************************/
/*>int LxDialogScaleToggle(LxDialog *d, const char *label, int *value,
                           int min, int max, const char *unit,
                           const char *toggle, int *on)
   -------------------------------------------------------------------
*//**

   \param[in,out] d        A dialog of LxDialogEntriesChoicesColour()
                           rows
   \param[in]     label    The slider's label
   \param[in,out] value    Its value: set by OK (or Apply)
   \param[in]     min      The least
   \param[in]     max      The greatest
   \param[in]     unit     Shown after the value
   \param[in]     toggle   A check box's label
   \param[in,out] on       TRUE if it is ticked: set by OK (or Apply)
   \return                 The slider's entry number

   A slider under the rows' text fields and first list, its value in
   the column after, and a check box in the columns after that, in
   the same row (a script's next toggle).

-  31.12.26 Original   By: CLAUDE
*/
int LxDialogScaleToggle(LxDialog *d, const char *label, int *value,
                        int min, int max, const char *unit,
                        const char *toggle, int *on)
{
   GtkWidget *box = gtk_check_button_new_with_label(toggle);
   Field     *field;
   int        entry;

   entry = scaleIn(d, label, value, min, max, 0, unit, LX_COLOUR_COL);
   field = &d->f[d->nf++];
   field->kind  = F_TOGGLE;
   field->w     = box;
   field->value = on;
   field->from  = field->to = -1;
   g_signal_connect(box, "toggled", G_CALLBACK(toggle_greys), d);
   gtk_widget_set_valign(box, GTK_ALIGN_START);
   gtk_widget_set_margin_top(box, 2); /* level with the value          */
   gtk_grid_attach(GTK_GRID(d->grid), box, LX_COLOUR_COL + 2,
                   d->row - 1, d->wide - LX_COLOUR_COL - 1, 1);
   return(entry);
}

/************************************************************************/
/*>static int scaleIn(LxDialog *d, const char *label, int *value,
                      int min, int max, int places, const char *unit,
                      int last)
   ---------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    As LxDialogScalePlaces()'s
   \param[in,out] value
   \param[in]     min
   \param[in]     max
   \param[in]     places
   \param[in]     unit
   \param[in]     last     The slider's last column (from 1); its value
                           in the one after
   \return                 Its entry number

   LxDialogScalePlaces()'s slider, across columns 1 to last.

-  27.12.26 Original (lx_dialog_scale()'s body)   By: CLAUDE
-  31.12.26 Its last column given
*/
static int scaleIn(LxDialog *d, const char *label, int *value, int min,
                   int max, int places, const char *unit, int last)
{
   GtkWidget *sc = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL,
                                            min, max, 1);
   GtkWidget *l;
   Field     *f = &d->f[d->nf++];
   char      *t;
   double     unitStep = pow(10.0, places);
   if(label) row_label(d, label);
   gtk_scale_set_digits(GTK_SCALE(sc), 0);
   gtk_scale_set_draw_value(GTK_SCALE(sc), FALSE);
   gtk_widget_set_size_request(sc, 260, -1);
   /* filling the dialog, unless lined up with colour rows (their empty
      column at the right takes the spare width)
   */
   gtk_widget_set_hexpand(sc, d->wide <= 2);
   t = g_strdup_printf("%.*f", places, min / unitStep);
   gtk_scale_add_mark(GTK_SCALE(sc), min, GTK_POS_BOTTOM, t);
   g_free(t);
   t = g_strdup_printf("%.*f", places, max / unitStep);
   gtk_scale_add_mark(GTK_SCALE(sc), max, GTK_POS_BOTTOM, t);
   g_free(t);
   f->kind = F_SCALE; f->w = sc; f->value = value;
   /* as wide as the rows above, less the value's column               */
   gtk_grid_attach(GTK_GRID(d->grid), sc, 1, d->row, last, 1);
   /* its value and unit ("33 %"), level with the slider's bar         */
   l = gtk_label_new(NULL);
   g_object_set_data_full(G_OBJECT(l), "unit",
                          g_strdup(unit ? unit : ""), g_free);
   g_object_set_data(G_OBJECT(l), "places", GINT_TO_POINTER(places));
   gtk_widget_set_halign(l, GTK_ALIGN_START);
   gtk_widget_set_valign(l, GTK_ALIGN_START);
   gtk_widget_set_margin_top(l, 5);
   gtk_grid_attach(GTK_GRID(d->grid), l, last + 1, d->row, 1, 1);
   g_signal_connect(sc, "value-changed", G_CALLBACK(scale_value), l);
   gtk_range_set_value(GTK_RANGE(sc), *value);
   scale_value(GTK_RANGE(sc), l);
   d->row++;
   if(d->nentry < 64) d->entry[d->nentry++] = sc;
   return(d->nentry - 1);
}

/************************************************************************/
/*>static void toggle_greys(GtkToggleButton *b, gpointer data)
   -----------------------------------------------------------
*//**

   \param[in]     b        The check box
   \param[in]     data     The dialog

   A check box toggled: the fields it greys out while on
   (lx_dialog_toggle()).

-  31.12.26 Original   By: CLAUDE
*/
static void toggle_greys(GtkToggleButton *b, gpointer data)
{
   LxDialog *d = data;
   int i;
   for(i = 0; i < d->nf; i++)
      if(d->f[i].kind == F_TOGGLE && d->f[i].w == GTK_WIDGET(b) &&
         d->f[i].from >= 0)
      {
         int k, on = gtk_toggle_button_get_active(b);
         for(k = d->f[i].from; k <= d->f[i].to && k < d->nentry; k++)
            gtk_widget_set_sensitive(d->entry[k],
                                     d->f[i].enables ? on : !on);
      }
}

/************************************************************************/
/*>void lx_dialog_toggle(LxDialog *d, const char *label, int *value,
                         int from, int to)
   -----------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label
   \param[in,out] value    The value, TRUE while ticked
   \param[in]     from     The first field greyed out while on (-1 for
                           none)
   \param[in]     to       The last

   A check box; while it is on, fields from..to (lx_dialog_entry's
   numbers; -1 for none) are greyed out

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_toggle(LxDialog *d, const char *label, int *value,
                      int from, int to)
{
   GtkWidget *c = gtk_check_button_new_with_label(label);
   Field     *f = &d->f[d->nf++];
   f->kind = F_TOGGLE; f->w = c; f->value = value; f->from = from;
   f->to = to;
   g_signal_connect(c, "toggled", G_CALLBACK(toggle_greys), d);
   gtk_grid_attach(GTK_GRID(d->grid), c, 1, d->row++, 2, 1);
}

/************************************************************************/
/*>static gboolean labelClicked(GtkWidget *w, GdkEventButton *e,
                                gpointer box)
   -------------------------------------------------------------
*//**

   \param[in]     w        The label's event box (unused)
   \param[in]     e        The click (unused)
   \param[in]     box      Its check button
   \return                 TRUE: handled

   A click on LxDialogToggleRight()'s label ticks or unticks its box.

-  27.12.26 Original   By: CLAUDE
*/
static gboolean labelClicked(GtkWidget *w, GdkEventButton *e,
                             gpointer box)
{
   (void)w; (void)e;
   if(gtk_widget_is_sensitive(GTK_WIDGET(box)))
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(box),
         !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(box)));
   return(TRUE);
}

/************************************************************************/
/*>void LxDialogToggleRight(LxDialog *d, const char *label, int *value,
                            int from, int to)
   ------------------------------------------------------------------
*//**

   \param[in]     d        The dialog, with colour rows
                           (lx_dialog_entries_colour())
   \param[in]     label    The box's label
   \param[in,out] value    TRUE if ticked: set by OK (or Apply)
   \param[in]     from     The first entry greyed out while it is
                           ticked (-1: none)
   \param[in]     to       The last

   lx_dialog_toggle(), but the box in the colour buttons' column (the
   rows' last), under the one above, and its label to its left, ending
   there; a click on the label ticks it too. A script's toggle, as
   lx_dialog_toggle()'s.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 In the rows' last column: LxDialogEntriesChoicesColour()'s
            too
*/
void LxDialogToggleRight(LxDialog *d, const char *label, int *value,
                         int from, int to)
{
   GtkWidget *box  = gtk_check_button_new(),
             *text = gtk_label_new(label),
             *ev   = gtk_event_box_new();
   Field     *f    = &d->f[d->nf++];

   f->kind = F_TOGGLE; f->w = box; f->value = value;
   f->from = from;     f->to = to;
   g_signal_connect(box, "toggled", G_CALLBACK(toggle_greys), d);
   gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
   gtk_grid_attach(GTK_GRID(d->grid), box, d->wide, d->row, 1, 1);
   gtk_container_add(GTK_CONTAINER(ev), text);
   gtk_widget_set_halign(ev, GTK_ALIGN_END);
   gtk_widget_set_margin_end(ev, 4);
   g_signal_connect(ev, "button-press-event", G_CALLBACK(labelClicked),
                    box);
   gtk_grid_attach(GTK_GRID(d->grid), ev, 1, d->row++, d->wide - 1, 1);
}

/************************************************************************/
/*>void lx_dialog_reload(LxDialog *d)
   ----------------------------------
*//**

   \param[in,out] d        The dialog

   The fields from their buffers and values again (buffers to fields).

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_reload(LxDialog *d)
{
   int i, k;
   d->loading++;
   for(i = 0; i < d->nf; i++)
   {
      Field *f = &d->f[i];
      switch(f->kind)
      {
      case F_ENTRY:
         {
            char *t = g_strstrip(g_strdup(f->buf));
            gtk_entry_set_text(GTK_ENTRY(f->w), t);
            g_free(t);
         }
         break;
      case F_CHOICE:
         for(k = 0; k < f->n; k++)
            if(f->values[k] == *f->value)
               gtk_toggle_button_set_active(
                  GTK_TOGGLE_BUTTON(f->radio[k]), TRUE);
         break;
      case F_TOGGLE:
         gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(f->w),
                                      *f->value != 0);
         toggle_greys(GTK_TOGGLE_BUTTON(f->w), d);
         break;
      case F_VALUE:
         {
            char *t = g_strstrip(g_strdup(f->buf));
            gtk_label_set_text(GTK_LABEL(f->w), t);
            g_free(t);
         }
         break;
      case F_SCALE:
         gtk_range_set_value(GTK_RANGE(f->w), *f->value);
         break;
      case F_COLOUR:
         {
            GdkRGBA c;
            rgba_of(*f->value, &c);
            gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(f->w), &c);
         }
         break;
      case F_COMBO:
         gtk_combo_box_set_active(GTK_COMBO_BOX(f->w), *f->value);
         break;
      }
   }
   if(d->onChange && d->loading == 1)          /* once, filled in      */
   {
      d->filling = TRUE;
      d->onChange(d, d->changeData);
      d->filling = FALSE;
   }
   d->loading--;
}

/************************************************************************/
/*>static void buttons_margin(LxDialog *d)
   ---------------------------------------
*//**

   \param[in]     d        The dialog

   With colour rows (lx_dialog_entries_colour()): the buttons end where
   the rows do, at the same margin from the dialog's edge (the content's
   12 pixels); and start so, at the left

-  31.12.26 Original   By: CLAUDE
*/
static void buttons_margin(LxDialog *d)
{
   GtkWidget *b = gtk_dialog_get_widget_for_response(GTK_DIALOG(d->dlg),
                                                     GTK_RESPONSE_OK),
             *bb;
   GtkStyleContext *sc;
   GtkBorder  m;
   if(d->wide <= 2) return;
   if(!b) b = gtk_dialog_get_widget_for_response(GTK_DIALOG(d->dlg), 0);
   if(!b || !(bb = gtk_widget_get_parent(b))) return;
   /* the theme's margin for the buttons' box is added to this one     */
   sc = gtk_widget_get_style_context(bb);
   gtk_style_context_get_margin(sc, gtk_style_context_get_state(sc), &m);
   gtk_widget_set_margin_end(bb, m.right < 12 ? 12 - m.right : 0);
   gtk_widget_set_margin_start(bb, m.left < 12 ? 12 - m.left : 0);
   gtk_widget_set_margin_bottom(bb, m.bottom < 12 ? 12 - m.bottom : 0);
}

/************************************************************************/
/*>int lx_dialog_run(LxDialog *d, const char *ok_label,
                     const char *apply_label)
   ----------------------------------------------------
*//**

   \param[in,out] d           The dialog
   \param[in]     ok_label    The OK button's label (NULL: none, Cancel
                              is Close)
   \param[in]     apply_label The Apply button's label (NULL: none)
   \return                    LX_OK, LX_APPLY, LX_CANCEL or a button's id
                              (lx_dialog_button()); for all but Cancel
                              the fields are copied back to their buffers
                              first

   Run it: buttons are Cancel, apply_label if not NULL and ok_label; with
   no ok_label, Cancel is called Close

-  31.12.26 Original   By: CLAUDE
-  31.12.26 "shots": from the screen; a tab's named   By: CLAUDE
-  02.01.27 Apply before Cancel   By: CLAUDE
*/
int lx_dialog_run(LxDialog *d, const char *ok_label,
                  const char *apply_label)
{
   int i, k, r, tab;
   if(scripted)
   {
      /* Fill the fields the script gives, answer as it says (or OK,
         Close if there is no OK)
      */
      char *e;
      script_until_answer();
      lx_dialog_reload(d);
      if(sPendTab >= 0 && d->notebook)   /* tab N: in front            */
      {
         gtk_widget_show_all(d->notebook);
         gtk_notebook_set_current_page(GTK_NOTEBOOK(d->notebook),
                                       sPendTab);
      }
      tab      = sPendTab;
      sPendTab = -1;
      if(shot_dir)
      {
         char *f = tab < 0 ?
            g_strdup_printf("%s/%s.png", shot_dir,
                            gtk_window_get_title(GTK_WINDOW(d->dlg))) :
            g_strdup_printf("%s/%s %d.png", shot_dir,  /* its tab's    */
                            gtk_window_get_title(GTK_WINDOW(d->dlg)),
                            tab);
         if(!gtk_widget_get_visible(d->dlg))
         {
            for(i = 0; i < d->nbutton; i++)
               gtk_dialog_add_button(GTK_DIALOG(d->dlg), d->button[i],
                                     d->button_id[i]); /* 31.12.26     */
            if(apply_label)                                /* 02.01.27 */
               gtk_dialog_add_button(GTK_DIALOG(d->dlg), apply_label, 0);
            gtk_dialog_add_button(GTK_DIALOG(d->dlg),
                                  ok_label ? "_Cancel" : "_Close", 0);
            if(ok_label)
               gtk_dialog_add_button(GTK_DIALOG(d->dlg), ok_label, 0);
            buttons_margin(d);
            placeFoot(d);                                  /* 29.12.26 */
            gtk_widget_show_all(d->dlg);
            lx_dialog_reload(d);
         }
         screenShot(d->dlg, f);                            /* 31.12.26 */
         g_free(f);
      }
      while((e = g_queue_pop_head(&pend_entries)) != NULL)
      {
         char *t;
         long  n = strtol(e, &t, 10);
         if(*t == ' ') t++;
         if(n >= 0 && n < d->nentry &&
            GTK_IS_COLOR_BUTTON(d->entry[n]) && script_colour(t) < 0)
            printf("DIALOG: not a colour: %s\n", t);
         else
            LxDialogSet(d, (int)n, t);
         g_free(e);
      }
      while((e = g_queue_pop_head(&pend_choices)) != NULL)
      {
         int n = -1, c = 0;
         k = -1;
         sscanf(e, "%d %d", &n, &k);
         for(i = 0; i < d->nf; i++)
            if(d->f[i].kind == F_CHOICE && c++ == n && k >= 0 &&
               k < d->f[i].n)
               gtk_toggle_button_set_active(
                  GTK_TOGGLE_BUTTON(d->f[i].radio[k]), TRUE);
         g_free(e);
      }
      while((e = g_queue_pop_head(&sPendToggles)) != NULL)
      {
         int n = -1, v = 0, c = 0;
         sscanf(e, "%d %d", &n, &v);
         for(i = 0; i < d->nf; i++)
            if(d->f[i].kind == F_TOGGLE && c++ == n)
               gtk_toggle_button_set_active(
                  GTK_TOGGLE_BUTTON(d->f[i].w), v != 0);
         g_free(e);
      }
      while(!g_queue_is_empty(&sPendResets))         /* reset N        */
         pressReset(d,
                    GPOINTER_TO_INT(g_queue_pop_head(&sPendResets)) - 1);
      while((e = g_queue_pop_head(&sPendActions)) != NULL)
      {
         scriptAction(d, e);
         g_free(e);
      }
      r = g_queue_is_empty(&pend_dialogs)
          ? (ok_label ? GTK_RESPONSE_OK : GTK_RESPONSE_CANCEL)
          : GPOINTER_TO_INT(g_queue_pop_head(&pend_dialogs));
      {
         const char *what = r == GTK_RESPONSE_OK ?
                               (d->okText ? d->okText : "OK") :
                            r == LX_APPLY    ? "Apply"    :
                            r == LX_ACTIVATE ? "Activate" : "Cancel";
         char *plain;
         for(i = 0; i < d->nbutton; i++)
            if(r == d->button_id[i]) what = d->button[i];
         plain = g_strdup(what);
         for(i = k = 0; plain[i]; i++)       /* without the mnemonic _ */
            if(plain[i] != '_') plain[k++] = plain[i];
         plain[k] = '\0';
         printf("DIALOG: %s -> %s\n",
                gtk_window_get_title(GTK_WINDOW(d->dlg)), plain);
         g_free(plain);
      }
      fflush(stdout);
   }
   else
   {
   if(!gtk_widget_get_visible(d->dlg))
   {
      for(i = 0; i < d->nbutton; i++)
         gtk_dialog_add_button(GTK_DIALOG(d->dlg), d->button[i],
                               d->button_id[i]);
      if(apply_label)                      /* before Cancel (02.01.27) */
         gtk_dialog_add_button(GTK_DIALOG(d->dlg), apply_label,
                               LX_APPLY);
      gtk_dialog_add_button(GTK_DIALOG(d->dlg),
                            ok_label ? "_Cancel" : "_Close",
                            GTK_RESPONSE_CANCEL);
      if(ok_label)
         gtk_dialog_add_button(GTK_DIALOG(d->dlg), ok_label,
                               GTK_RESPONSE_OK);
      /* Enter: Apply, whether lx_dialog_run's or a button of the
         dialog's own (lx_dialog_button(d, label, LX_APPLY)), else OK
      */
      k = GTK_RESPONSE_OK;
      for(i = 0; i < d->nbutton; i++)
         if(d->button_id[i] == LX_APPLY) k = LX_APPLY;
      gtk_dialog_set_default_response(GTK_DIALOG(d->dlg),
                                      apply_label ? LX_APPLY : k);
      buttons_margin(d);
      placeFoot(d);                                        /* 29.12.26 */
      lx_dialog_reload(d);
      gtk_widget_show_all(d->dlg);
      lx_dialog_reload(d);                   /* greys after show_all   */
   }
   r = gtk_dialog_run(GTK_DIALOG(d->dlg));
   }
   if(r != GTK_RESPONSE_OK && r != LX_APPLY && r != LX_ACTIVATE &&
      r < LX_USER)
      return(LX_CANCEL);
   for(i = 0; i < d->nf; i++)
   {
      Field *f = &d->f[i];
      switch(f->kind)
      {
      case F_ENTRY:
         g_strlcpy(f->buf, gtk_entry_get_text(GTK_ENTRY(f->w)),
                   (gsize)f->size);
         break;
      case F_CHOICE:
         for(k = 0; k < f->n; k++)
            if(gtk_toggle_button_get_active(
                  GTK_TOGGLE_BUTTON(f->radio[k])))
               *f->value = f->values[k];
         break;
      case F_TOGGLE:
         *f->value =
            gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(f->w));
         break;
      case F_SCALE:
         *f->value = (int)floor(gtk_range_get_value(GTK_RANGE(f->w))
                                + 0.5);          /* negative: 29.12.26 */
         break;
      case F_COLOUR:
         {
            GdkRGBA c;
            gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(f->w), &c);
            *f->value = colour_of(&c);
         }
         break;
      case F_COMBO:
         if(gtk_combo_box_get_active(GTK_COMBO_BOX(f->w)) >= 0)
            *f->value = gtk_combo_box_get_active(GTK_COMBO_BOX(f->w));
         break;
      }
   }
   return(r == LX_APPLY || r == LX_ACTIVATE || r >= LX_USER ? r
                                                             : LX_OK);
}

/************************************************************************/
/*>int lx_choose_colour(const char *title, int *colour)
   ----------------------------------------------------
*//**

   \param[in]     title    The chooser's title
   \param[in,out] colour   The colour (LX_RGB | 0xRRGGBB), set to the one
                           chosen
   \return                 TRUE unless cancelled

   The colour chooser, titled title, starting at *colour: TRUE, and
   *colour (LX_RGB | 0xRRGGBB) the colour chosen, unless cancelled. The
   script answers it as a dialog with one colour field, entry 0

-  31.12.26 Original   By: CLAUDE
-  31.12.26 A script's "shots": the chooser pictured   By: CLAUDE
*/
int lx_choose_colour(const char *title, int *colour)
{
   GtkWidget *dlg;
   GdkRGBA    c;
   int        ok;
   if(scripted)
   {
      /* as a dialog with one colour field, entry 0                    */
      LxDialog *d = lx_dialog_new(title, NULL);
      int       v = *colour;
      if(shot_dir)                          /* pictured (31.12.26)     */
      {
         char *name = g_strdup_printf("%s (chooser)", title);
         dlg = gtk_color_chooser_dialog_new(title,
                                            win ? GTK_WINDOW(win)
                                                : NULL);
         gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(dlg), FALSE);
         rgba_of(*colour, &c);
         gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(dlg), &c);
         LxShotDialog(dlg, name);
         gtk_widget_destroy(dlg);
         g_free(name);
      }
      lx_dialog_entries_colour(d, "Colour:", 0, NULL, NULL, NULL, NULL,
                               &v);
      ok = lx_dialog_run(d, "_Select", NULL) == LX_OK;
      lx_dialog_free(d);
      if(ok) *colour = v;
      return(ok);
   }
   dlg =
      gtk_color_chooser_dialog_new(title, win ? GTK_WINDOW(win) : NULL);
   LxRememberPlace(dlg);                                   /* 29.12.26 */
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(dlg), FALSE);
   rgba_of(*colour, &c);
   gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(dlg), &c);
   ok = gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK;
   if(ok)
   {
      gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(dlg), &c);
      *colour = colour_of(&c);
   }
   gtk_widget_destroy(dlg);
   return(ok);
}

/* A text field with a Browse button that opens the file chooser       */
typedef struct
{
   GtkWidget *entry;
   char *title;
   int size;
} FileField;

/************************************************************************/
/*>static void on_browse(GtkButton *b, gpointer data)
   --------------------------------------------------
*//**

   \param[in]     b        The Browse button
   \param[in]     data     Its field (FileField)

   A Browse button: the file chooser, the file chosen into its field.

-  31.12.26 Original   By: CLAUDE
*/
static void on_browse(GtkButton *b, gpointer data)
{
   FileField *ff = data;
   char      *fname = g_malloc0((gsize)ff->size),
             *fdir  = g_malloc0((gsize)ff->size),
             *file  = g_malloc0((gsize)ff->size),
             *cwd   = g_get_current_dir();
   (void)b;
   g_strlcpy(fdir, cwd, (gsize)ff->size);
   if(lx_get_file(ff->title, fname, ff->size, fdir, ff->size, file,
                  ff->size))
      gtk_entry_set_text(GTK_ENTRY(ff->entry), file);
   g_free(fname); g_free(fdir); g_free(file); g_free(cwd);
}

/************************************************************************/
/*>static void free_filefield(gpointer data)
   -----------------------------------------
*//**

   \param[in]     data     The FileField

   Frees a Browse button's FileField.

-  31.12.26 Original   By: CLAUDE
*/
static void free_filefield(gpointer data)
{
   FileField *ff = data;
   g_free(ff->title);
   g_free(ff);
}

/************************************************************************/
/*>int lx_dialog_file(LxDialog *d, const char *label, void *buf,
                      int size, const char *title)
   -------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in]     buf      The field's buffer
   \param[in]     size     Its size
   \param[in]     title    The file chooser's title
   \return                 The field's entry number

   A text field with a Browse button (the file chooser, titled title).

-  31.12.26 Original   By: CLAUDE
*/
int lx_dialog_file(LxDialog *d, const char *label, void *buf, int size,
                   const char *title)
{
   GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6),
             *e,
             *b = gtk_button_new_with_mnemonic("_Browse\xe2\x80\xa6");
   FileField *ff = g_new0(FileField, 1);
   if(label) row_label(d, label);
   e = new_entry(d, buf, size, 36);
   gtk_widget_set_hexpand(e, TRUE);
   ff->entry = e; ff->title = g_strdup(title); ff->size = size;
   g_object_set_data_full(G_OBJECT(b), "lx-file", ff, free_filefield);
   g_signal_connect(b, "clicked", G_CALLBACK(on_browse), ff);
   gtk_box_pack_start(GTK_BOX(box), e, TRUE, TRUE, 0);
   gtk_box_pack_start(GTK_BOX(box), b, FALSE, FALSE, 0);
   gtk_grid_attach(GTK_GRID(d->grid), box, 1, d->row++, 2, 1);
   return(d->nentry - 1);
}

/************************************************************************/
/*>void lx_dialog_value(LxDialog *d, const char *label, void *buf)
   ---------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The label (NULL for none)
   \param[in]     buf      The value's text

   A value shown, not edited (updated by lx_dialog_reload)

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_value(LxDialog *d, const char *label, void *buf)
{
   GtkWidget *l = gtk_label_new(NULL);
   Field     *f = &d->f[d->nf++];
   if(label) row_label(d, label);
   gtk_widget_set_halign(l, GTK_ALIGN_START);
   f->kind = F_VALUE; f->w = l; f->buf = buf;
   gtk_grid_attach(GTK_GRID(d->grid), l, 1, d->row++, 2, 1);
}

/************************************************************************/
/*>void lx_dialog_button(LxDialog *d, const char *label, int id)
   -------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The button's label
   \param[in]     id       Its id

   Another button: lx_dialog_run returns id (LX_USER or more) for it,
   having copied the fields back as for OK

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_button(LxDialog *d, const char *label, int id)
{
   if(d->nbutton < 4)
   {
      d->button[d->nbutton]      = label;
      d->button_id[d->nbutton]   = id;
      d->button_left[d->nbutton] = FALSE;
      d->nbutton++;
   }
}

/************************************************************************/
/*>void LxDialogButtonLeft(LxDialog *d, const char *label, int id)
   ---------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    The button's label
   \param[in]     id       What lx_dialog_run() returns when it is
                           pressed (LX_USER and up)

   lx_dialog_button(), but the button at the bottom left, apart from
   the others (placeLeft()); a script presses it as "dialog ID".

-  31.12.26 Original   By: CLAUDE
*/
void LxDialogButtonLeft(LxDialog *d, const char *label, int id)
{
   lx_dialog_button(d, label, id);
   if(d->nbutton > 0 && d->button_id[d->nbutton - 1] == id)
      d->button_left[d->nbutton - 1] = TRUE;
}

/************************************************************************/
/*>static void placeLeft(LxDialog *d, GtkWidget *row)
   --------------------------------------------------
*//**

   \param[in,out] d        A dialog, its buttons added
   \param[in,out] row      Their row (a button box)

   LxDialogButtonLeft()'s buttons at the left of the row (its
   secondary children).

-  31.12.26 Original   By: CLAUDE
*/
static void placeLeft(LxDialog *d, GtkWidget *row)
{
   GtkWidget *button;
   int        i;

   if(!GTK_IS_BUTTON_BOX(row)) return;
   for(i = 0; i < d->nbutton; i++)
   {
      if(!d->button_left[i]) continue;
      button = gtk_dialog_get_widget_for_response(GTK_DIALOG(d->dlg),
                                                  d->button_id[i]);
      if(button && gtk_widget_get_parent(button) == row)
         gtk_button_box_set_child_secondary(GTK_BUTTON_BOX(row), button,
                                            TRUE);
   }
}

/************************************************************************/
/*>static void fieldChanged(GtkWidget *widget, gpointer data)
   ---------------------------------------------------------
*//**

   \param[in]     widget   The field changed (unused)
   \param[in]     data     Its dialog

   A field of a dialog with LxDialogOnChange() has changed: its
   function is called, unless lx_dialog_reload() is filling the fields
   (it calls it once, after them), or a radio button has been turned
   off (the one turned on calls it).

-  28.12.26 Original   By: CLAUDE
*/
static void fieldChanged(GtkWidget *widget, gpointer data)
{
   LxDialog *dialog = data;

   if(GTK_IS_RADIO_BUTTON(widget) &&
      !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget)))
   {
      return;
   }
   if(dialog->onChange && !dialog->loading)
   {
      dialog->loading++;             /* not again for what it changes  */
      dialog->onChange(dialog, dialog->changeData);
      dialog->loading--;
   }
}

/************************************************************************/
/*>static void colourNotified(GObject *button, GParamSpec *spec,
                              gpointer data)
   -------------------------------------------------------------
*//**

   \param[in]     button   A colour button whose colour has changed
   \param[in]     spec     Its rgba property (unused)
   \param[in]     data     Its dialog

   fieldChanged(), for a colour button (chosen, or set by a script or
   LxDialogSet()).

-  28.12.26 Original   By: CLAUDE
*/
static void colourNotified(GObject *button, GParamSpec *spec,
                           gpointer data)
{
   (void)spec;
   fieldChanged(GTK_WIDGET(button), data);
}

/************************************************************************/
/*>void LxDialogOnChange(LxDialog *d, void (*fn)(LxDialog *d,
                         void *data), void *data)
   ----------------------------------------------------------
*//**

   \param[in]     d        A dialog, all its fields added
   \param[in]     fn       Called with d and data when one of its
                           fields changes (a text field, drop-down
                           list, radio button, check box or slider),
                           by the user or a script, and as it opens
   \param[in]     data     For fn

   What fn changes in the dialog does not call it again.

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogOnChange(LxDialog *d, void (*fn)(LxDialog *d, void *data),
                      void *data)
{
   int i, k;

   d->onChange   = fn;
   d->changeData = data;
   for(i = 0; i < d->nf; i++)
   {
      Field *field = &d->f[i];

      switch(field->kind)
      {
      case F_ENTRY:
      case F_COMBO:
         g_signal_connect(field->w, "changed", G_CALLBACK(fieldChanged),
                          d);
         break;
      case F_TOGGLE:
         g_signal_connect(field->w, "toggled", G_CALLBACK(fieldChanged),
                          d);
         break;
      case F_SCALE:
         g_signal_connect(field->w, "value-changed",
                          G_CALLBACK(fieldChanged), d);
         break;
      case F_COLOUR:
         g_signal_connect(field->w, "notify::rgba",
                          G_CALLBACK(colourNotified), d);
         break;
      case F_CHOICE:
         for(k = 0; k < field->n; k++)
         {
            g_signal_connect(field->radio[k], "toggled",
                             G_CALLBACK(fieldChanged), d);
         }
         break;
      }
   }
}

/************************************************************************/
/*>int LxDialogFilling(LxDialog *d)
   --------------------------------
*//**

   \param[in]     d        A dialog with LxDialogOnChange()
   \return                 TRUE if its function has been called as the
                           fields were filled from their buffers again
                           (as it opens): all they show is as given

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogFilling(LxDialog *d)
{
   return(d->filling);
}

/************************************************************************/
/*>int LxDialogEntryCount(LxDialog *d)
   -----------------------------------
*//**

   \param[in]     d        A dialog
   \return                 Its entries so far: the next one's number

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogEntryCount(LxDialog *d)
{
   return(d->nentry);
}

/************************************************************************/
/*>static void checkToggled(GtkCellRendererToggle *cell, gchar *path,
                            gpointer data)
   ------------------------------------------------------------------
*//**

   \param[in]     cell     The list's check box column (unused)
   \param[in]     path     The row clicked
   \param[in]     data     Its dialog

   A click on a row's check box ticks or unticks it, and calls the
   dialog's LxDialogOnChange() function.

-  28.12.26 Original   By: CLAUDE
*/
static void checkToggled(GtkCellRendererToggle *cell, gchar *path,
                         gpointer data)
{
   LxDialog   *d = data;
   GtkTreeIter iter;
   gboolean    on;

   (void)cell;
   if(!gtk_tree_model_get_iter_from_string(GTK_TREE_MODEL(d->list),
                                           &iter, path)) return;
   gtk_tree_model_get(GTK_TREE_MODEL(d->list), &iter, 0, &on, -1);
   gtk_list_store_set(d->list, &iter, 0, !on, -1);
   fieldChanged(d->tree, d);
}

/************************************************************************/
/*>static void activateRow(LxDialog *d, int row)
   ---------------------------------------------
*//**

   \param[in,out] d        A dialog with a check list
   \param[in]     row      The row double-clicked (from 0)

   Calls the dialog's LxDialogOnActivate() function for the row, then
   ends the dialog: lx_dialog_run() returns LX_ACTIVATE.

-  28.12.26 Original   By: CLAUDE
*/
static void activateRow(LxDialog *d, int row)
{
   if(row < 0 || row >= LxDialogCheckListRows(d)) return;
   if(d->activateFn) d->activateFn(d, row, d->activateData);
   d->activated = TRUE;
   if(!scripted) gtk_dialog_response(GTK_DIALOG(d->dlg), LX_ACTIVATE);
}

/************************************************************************/
/*>static void rowActivated(GtkTreeView *tree, GtkTreePath *path,
                            GtkTreeViewColumn *column, gpointer data)
   -------------------------------------------------------------------
*//**

   \param[in]     tree     The check list (unused)
   \param[in]     path     The row double-clicked
   \param[in]     column   Its column (unused)
   \param[in]     data     Its dialog

-  28.12.26 Original   By: CLAUDE
*/
static void rowActivated(GtkTreeView *tree, GtkTreePath *path,
                         GtkTreeViewColumn *column, gpointer data)
{
   (void)tree; (void)column;
   activateRow((LxDialog *)data, gtk_tree_path_get_indices(path)[0]);
}

/************************************************************************/
/*>void LxDialogCheckList(LxDialog *d, int height)
   -----------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     height   The list's height (pixels): it scrolls

   A list, the dialog's whole width, each row a check box and a name
   (LxDialogCheckListFill() fills it). A double-click on a row ends the
   dialog (LxDialogOnActivate()). One a dialog. A script ticks row N
   with "check N 1" and double-clicks it with "activate N".

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogCheckList(LxDialog *d, int height)
{
   GtkCellRenderer *cell;
   GtkWidget       *scroll;

   d->list = gtk_list_store_new(3, G_TYPE_BOOLEAN, G_TYPE_STRING,
                                G_TYPE_INT);
   d->tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(d->list));
   g_object_unref(d->list);
   gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(d->tree), FALSE);
   cell = gtk_cell_renderer_toggle_new();
   g_signal_connect(cell, "toggled", G_CALLBACK(checkToggled), d);
   gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(d->tree),
      -1, "", cell, "active", 0, NULL);
   cell = gtk_cell_renderer_text_new();
   gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(d->tree),
      -1, "", cell, "text", 1, "weight", 2, NULL);
   g_signal_connect(d->tree, "row-activated", G_CALLBACK(rowActivated),
                    d);
   scroll = gtk_scrolled_window_new(NULL, NULL);
   gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                  GTK_POLICY_NEVER,
                                  GTK_POLICY_AUTOMATIC);
   gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(scroll),
                                       GTK_SHADOW_IN);
   gtk_widget_set_size_request(scroll, 320, height);
   gtk_widget_set_hexpand(scroll, TRUE);
   gtk_widget_set_vexpand(scroll, TRUE);
   gtk_container_add(GTK_CONTAINER(scroll), d->tree);
   gtk_grid_attach(GTK_GRID(d->grid), scroll, 0, d->row++,
                   d->wide + 1, 1);
}

/************************************************************************/
/*>void LxDialogCheckListFill(LxDialog *d, int n,
                              const char *const *names, const int *bold)
   ----------------------------------------------------------------------
*//**

   \param[in,out] d        A dialog with a check list
   \param[in]     n        The rows
   \param[in]     names    Their names
   \param[in]     bold     TRUE for a row shown in bold (or NULL: none)

   Fills the list again, every box unticked, and calls the dialog's
   LxDialogOnChange() function.

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogCheckListFill(LxDialog *d, int n, const char *const *names,
                           const int *bold)
{
   GtkTreeIter iter;
   int         row;

   if(!d->list) return;
   gtk_list_store_clear(d->list);
   for(row = 0; row < n; row++)
   {
      gtk_list_store_append(d->list, &iter);
      gtk_list_store_set(d->list, &iter, 0, FALSE, 1, names[row], 2,
                         (bold && bold[row]) ? PANGO_WEIGHT_BOLD
                                             : PANGO_WEIGHT_NORMAL, -1);
   }
   fieldChanged(d->tree, d);
}

/************************************************************************/
/*>int LxDialogCheckListRows(LxDialog *d)
   --------------------------------------
*//**

   \param[in]     d        A dialog
   \return                 Its check list's rows (0 if it has none)

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogCheckListRows(LxDialog *d)
{
   return(d->list ? gtk_tree_model_iter_n_children(
                       GTK_TREE_MODEL(d->list), NULL) : 0);
}

/************************************************************************/
/*>int LxDialogCheckListChecked(LxDialog *d, int row)
   --------------------------------------------------
*//**

   \param[in]     d        A dialog with a check list
   \param[in]     row      A row (from 0)
   \return                 TRUE if its box is ticked

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogCheckListChecked(LxDialog *d, int row)
{
   GtkTreeIter iter;
   gboolean    on = FALSE;

   if(d->list && gtk_tree_model_iter_nth_child(GTK_TREE_MODEL(d->list),
                                               &iter, NULL, row))
      gtk_tree_model_get(GTK_TREE_MODEL(d->list), &iter, 0, &on, -1);
   return(on);
}

/************************************************************************/
/*>static void checkRow(LxDialog *d, int row, int on)
   --------------------------------------------------
*//**

   \param[in,out] d        A dialog with a check list
   \param[in]     row      A row (from 0)
   \param[in]     on       TRUE to tick its box, FALSE to untick it

   A script's "check ROW 0|1", as a click on the box.

-  28.12.26 Original   By: CLAUDE
*/
static void checkRow(LxDialog *d, int row, int on)
{
   GtkTreeIter iter;

   if(!d->list || !gtk_tree_model_iter_nth_child(GTK_TREE_MODEL(d->list),
                                                 &iter, NULL, row))
      return;
   gtk_list_store_set(d->list, &iter, 0, on != 0, -1);
   fieldChanged(d->tree, d);
}

/************************************************************************/
/*>void LxDialogOnActivate(LxDialog *d, void (*fn)(LxDialog *d, int row,
                           void *data), void *data)
   ---------------------------------------------------------------------
*//**

   \param[in,out] d        A dialog with a check list
   \param[in]     fn       Called with the row double-clicked, before the
                           dialog ends (lx_dialog_run() then returns
                           LX_ACTIVATE)
   \param[in]     data     For fn

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogOnActivate(LxDialog *d,
                        void (*fn)(LxDialog *d, int row, void *data),
                        void *data)
{
   d->activateFn   = fn;
   d->activateData = data;
}

/************************************************************************/
/*>static void actionClicked(GtkButton *button, gpointer data)
   -----------------------------------------------------------
*//**

   \param[in]     button   An LxDialogAction() button
   \param[in]     data     Its dialog

-  28.12.26 Original   By: CLAUDE
*/
static void actionClicked(GtkButton *button, gpointer data)
{
   LxDialog *d = data;
   int       action = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),
                                                        "lx-action"));

   if(d->actionFn[action]) d->actionFn[action](d, d->actionData[action]);
}

/************************************************************************/
/*>int LxDialogAction(LxDialog *d, const char *label,
                      void (*fn)(LxDialog *d, void *data), void *data)
   -------------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    The button's label
   \param[in]     fn       Called when it is pressed (the dialog stays)
   \param[in]     data     For fn
   \return                 Its number (from 0); -1 if there are too many

   A button in a row of them, under the fields added before the first
   (the row added then), side by side. A script presses it with
   "action LABEL" (a file given before it with "file" is kept for
   it).

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogAction(LxDialog *d, const char *label,
                   void (*fn)(LxDialog *d, void *data), void *data)
{
   GtkWidget *button;

   if(d->naction >= LX_MAXACTION) return(-1);
   if(!d->actionBox)
   {
      d->actionBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
      gtk_box_set_homogeneous(GTK_BOX(d->actionBox), TRUE);
      gtk_grid_attach(GTK_GRID(d->grid), d->actionBox, 0, d->row++,
                      d->wide + 1, 1);
   }
   button = gtk_button_new_with_label(label);
   g_object_set_data(G_OBJECT(button), "lx-action",
                     GINT_TO_POINTER(d->naction));
   g_signal_connect(button, "clicked", G_CALLBACK(actionClicked), d);
   gtk_box_pack_start(GTK_BOX(d->actionBox), button, TRUE, TRUE, 0);
   d->action[d->naction]     = button;
   d->actionFn[d->naction]   = fn;
   d->actionData[d->naction] = data;
   return(d->naction++);
}

/************************************************************************/
/*>int LxDialogFootAction(LxDialog *d, const char *label,
                          void (*fn)(LxDialog *d, void *data),
                          void *data)
   -----------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    The button's label
   \param[in]     fn       Called when it is pressed (the dialog stays)
   \param[in]     data     For fn
   \return                 Its number, as LxDialogAction()'s; -1 if
                           there are too many

   As LxDialogAction(), but a button at the bottom left, in the row of
   OK and Cancel (placeFoot()). A script presses it with "action
   LABEL".

-  29.12.26 Original   By: CLAUDE
*/
int LxDialogFootAction(LxDialog *d, const char *label,
                       void (*fn)(LxDialog *d, void *data), void *data)
{
   GtkWidget *button;

   if(d->naction >= LX_MAXACTION) return(-1);
   button = gtk_button_new_with_label(label);
   g_object_set_data(G_OBJECT(button), "lx-action",
                     GINT_TO_POINTER(d->naction));
   g_signal_connect(button, "clicked", G_CALLBACK(actionClicked), d);
   d->foot[d->nfoot++]       = button;
   d->action[d->naction]     = button;
   d->actionFn[d->naction]   = fn;
   d->actionData[d->naction] = data;
   return(d->naction++);
}

/************************************************************************/
/*>static void placeFoot(LxDialog *d)
   ----------------------------------
*//**

   \param[in,out] d        A dialog, its OK or Cancel button added

   Puts LxDialogFootAction()'s buttons in the row of the dialog's own,
   at its left (the button box's secondary children), and
   LxDialogButtonLeft()'s there too (placeLeft()).

-  29.12.26 Original   By: CLAUDE
-  31.12.26 LxDialogButtonLeft()'s
*/
static void placeFoot(LxDialog *d)
{
   GtkWidget *button, *row;
   int        i;

   button = gtk_dialog_get_widget_for_response(GTK_DIALOG(d->dlg),
                                               GTK_RESPONSE_CANCEL);
   if(!button)
      button = gtk_dialog_get_widget_for_response(GTK_DIALOG(d->dlg), 0);
   if(!button || !(row = gtk_widget_get_parent(button))) return;
   placeLeft(d, row);
   for(i = 0; i < d->nfoot; i++)
   {
      if(gtk_widget_get_parent(d->foot[i])) continue;
      gtk_container_add(GTK_CONTAINER(row), d->foot[i]);
      if(GTK_IS_BUTTON_BOX(row))
         gtk_button_box_set_child_secondary(GTK_BUTTON_BOX(row),
                                            d->foot[i], TRUE);
   }
}

/************************************************************************/
/*>void LxDialogActionSensitive(LxDialog *d, int action, int on)
   -------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     action   One of its LxDialogAction() buttons
   \param[in]     on       TRUE: it can be pressed; FALSE: greyed out

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogActionSensitive(LxDialog *d, int action, int on)
{
   if(action >= 0 && action < d->naction)
      gtk_widget_set_sensitive(d->action[action], on);
}

/************************************************************************/
/*>static void scriptAction(LxDialog *d, char *item)
   -------------------------------------------------
*//**

   \param[in,out] d        The dialog being run by a script
   \param[in]     item     A queued "check ROW 0|1" ("c ROW ON"),
                           "activate ROW" ("a ROW") or "action LABEL"
                           ("p LABEL", then a tab and the file given
                           before it, if one was)

   Does it, as the user would. A press of a button that is greyed out
   (or not there) does nothing, and says so: "ACTION: LABEL -> inactive".

-  28.12.26 Original   By: CLAUDE
*/
static void scriptAction(LxDialog *d, char *item)
{
   char *file;
   int   action, row = -1, on = 0;

   if(item[0] == 'c' && sscanf(item + 1, "%d %d", &row, &on) == 2)
      checkRow(d, row, on);
   else if(item[0] == 'a' && sscanf(item + 1, "%d", &row) == 1)
      activateRow(d, row);
   else if(item[0] == 'p')
   {
      if((file = strchr(item, '\t')) != NULL) *file++ = '\0';
      for(action = 0; action < d->naction; action++)
      {
         if(!strcmp(gtk_button_get_label(GTK_BUTTON(d->action[action])),
                    item + 2)) break;
      }
      if(action == d->naction ||
         !gtk_widget_get_sensitive(d->action[action]))
      {
         printf("ACTION: %s -> inactive\n", item + 2);
         return;
      }
      printf("ACTION: %s\n", item + 2);
      if(file)
      {
         g_free(pend_file);
         pend_file = g_strdup(file);
      }
      actionClicked(GTK_BUTTON(d->action[action]), d);
   }
}

/************************************************************************/
/*>void LxDialogSet(LxDialog *d, int entry, const char *text)
   ----------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     entry    One of its entries, numbered as a script's
                           entry numbers them
   \param[in]     text     Its new value: a text field's text, a
                           slider's value, a drop-down list's item
                           number (from 0), or a colour button's
                           colour (#RRGGBB)

   Sets the field as if the user had (LxDialogOnChange()'s function is
   called). A colour that is neither, or an entry that does not exist,
   changes nothing.

-  28.12.26 Original (a script's entry N, from lx_dialog_run())
                     By: CLAUDE
*/
void LxDialogSet(LxDialog *d, int entry, const char *text)
{
   GtkWidget *widget;
   GdkRGBA    rgba;
   int        colour;

   if(entry < 0 || entry >= d->nentry) return;
   widget = d->entry[entry];
   if(GTK_IS_RANGE(widget))
   {
      gtk_range_set_value(GTK_RANGE(widget), atof(text));
   }
   else if(GTK_IS_COLOR_BUTTON(widget))
   {
      if((colour = script_colour(text)) >= 0)
      {
         rgba_of(colour, &rgba);
         gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(widget), &rgba);
      }
   }
   else if(GTK_IS_COMBO_BOX(widget))                   /* item number  */
   {
      gtk_combo_box_set_active(GTK_COMBO_BOX(widget), atoi(text));
   }
   else
   {
      gtk_entry_set_text(GTK_ENTRY(widget), text);
   }
}

/************************************************************************/
/*>int LxDialogColour(LxDialog *d, const char *label, int *colour)
   ---------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    The row's label
   \param[in,out] colour   The colour shown: set by OK (or Apply)
   \return                 Its entry number (a script sets it with
                           #RRGGBB)

   A row with a colour button, under the other rows' fields (not lined
   up with lx_dialog_entries_colour()'s).

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogColour(LxDialog *d, const char *label, int *colour)
{
   GtkWidget *button;
   Field     *field;
   GdkRGBA    rgba;

   if(label) row_label(d, label);
   rgba_of(*colour, &rgba);
   button = gtk_color_button_new_with_rgba(&rgba);
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(button), FALSE);
   gtk_color_button_set_title(GTK_COLOR_BUTTON(button),
                              label ? label : "Colour");
   gtk_widget_set_halign(button, GTK_ALIGN_START);
   gtk_grid_attach(GTK_GRID(d->grid), button, 1, d->row++, 1, 1);
   field        = &d->f[d->nf++];
   field->kind  = F_COLOUR;
   field->w     = button;
   field->value = colour;
   if(d->nentry < 64) d->entry[d->nentry++] = button;
   return(d->nentry - 1);
}

/************************************************************************/
/*>void LxDialogRow(LxDialog *d, const char *label)
   ------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    The row's label (NULL for none)

   A row of several fields side by side, after its label: the
   LxDialogRow...() functions after it add them, left to right, each
   in a column of its own (a slider and its value, two). The rows of a
   dialog share one grid, so that their columns line up.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 The rows in one grid, their columns lined up   By: CLAUDE
*/
void LxDialogRow(LxDialog *d, const char *label)
{
   GtkWidget *text;

   if(!d->rowGrid)
   {
      d->rowGrid = gtk_grid_new();
      gtk_grid_set_row_spacing(GTK_GRID(d->rowGrid), 6);
      gtk_grid_set_column_spacing(GTK_GRID(d->rowGrid), 8);
      gtk_grid_attach(GTK_GRID(d->grid), d->rowGrid, 0, d->row++,
                      (d->wide > 2 ? d->wide : 2) + 1, 1);
      d->rowRow = -1;
   }
   d->rowRow++;
   d->rowCol = 1;
   d->rowBox = NULL;
   if(label)
   {
      text = gtk_label_new(label);
      gtk_widget_set_halign(text, GTK_ALIGN_END);
      gtk_grid_attach(GTK_GRID(d->rowGrid), text, 0, d->rowRow, 1, 1);
   }
}

/************************************************************************/
/*>void LxDialogRowGroup(LxDialog *d)
   ----------------------------------
*//**

   \param[in,out] d        The dialog

   The fields added to LxDialogRow()'s row after this go side by side
   in one cell, which spans the rest of the row (not lined up with
   the columns of the other rows).

-  31.12.26 Original   By: CLAUDE
*/
void LxDialogRowGroup(LxDialog *d)
{
   d->rowBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
   gtk_grid_attach(GTK_GRID(d->rowGrid), d->rowBox, d->rowCol,
                   d->rowRow, LX_ROW_REST, 1);
   d->rowCol += LX_ROW_REST;
}

/************************************************************************/
/*>static void rowPlace(LxDialog *d, GtkWidget *widget, int span)
   --------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     widget   A field (or its part)
   \param[in]     span     The columns it takes

   Puts it in LxDialogRow()'s row: in the next column (spanning span),
   or in LxDialogRowGroup()'s cell.

-  31.12.26 Original   By: CLAUDE
*/
static void rowPlace(LxDialog *d, GtkWidget *widget, int span)
{
   if(d->rowBox)
   {
      gtk_box_pack_start(GTK_BOX(d->rowBox), widget, FALSE, FALSE, 0);
      return;
   }
   gtk_grid_attach(GTK_GRID(d->rowGrid), widget, d->rowCol, d->rowRow,
                   span, 1);
   d->rowCol += span;
}

/************************************************************************/
/*>void LxDialogRowText(LxDialog *d, const char *text)
   ---------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     text     Text, in the row (a field's name; "" for an
                           empty column)

   Text in LxDialogRow()'s row: a column of its own, before the field
   it names, so that the fields after such text line up.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 A column of its own   By: CLAUDE
*/
void LxDialogRowText(LxDialog *d, const char *text)
{
   GtkWidget *label = gtk_label_new(text);

   gtk_widget_set_halign(label, GTK_ALIGN_START);
   if(d->rowCol > 1 && !d->rowBox)
      gtk_widget_set_margin_start(label, 8);
   rowPlace(d, label, 1);
}

/************************************************************************/
/*>int LxDialogRowScale(LxDialog *d, int *value, int min, int max,
                        const char *unit)
   ---------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in,out] value    The slider's value (OK or Apply sets it)
   \param[in]     min      Its least
   \param[in]     max      Its most
   \param[in]     unit     Its unit, after its value (NULL for none)
   \return                 Its entry number (a script sets it)

   A slider in LxDialogRow()'s row, its value after it (two columns):
   as lx_dialog_scale()'s, but shorter.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Two columns   By: CLAUDE
*/
int LxDialogRowScale(LxDialog *d, int *value, int min, int max,
                     const char *unit)
{
   GtkWidget *scale = gtk_scale_new_with_range(
                         GTK_ORIENTATION_HORIZONTAL, min, max, 1);
   GtkWidget *shown = gtk_label_new(NULL);
   Field     *field = &d->f[d->nf++];
   char      *text;

   gtk_scale_set_digits(GTK_SCALE(scale), 0);
   gtk_scale_set_draw_value(GTK_SCALE(scale), FALSE);
   gtk_widget_set_size_request(scale, 120, -1);
   text = g_strdup_printf("%d", min);
   gtk_scale_add_mark(GTK_SCALE(scale), min, GTK_POS_BOTTOM, text);
   g_free(text);
   text = g_strdup_printf("%d", max);
   gtk_scale_add_mark(GTK_SCALE(scale), max, GTK_POS_BOTTOM, text);
   g_free(text);
   field->kind  = F_SCALE;
   field->w     = scale;
   field->value = value;
   rowPlace(d, scale, 1);
   g_object_set_data_full(G_OBJECT(shown), "unit",
                          g_strdup(unit ? unit : ""), g_free);
   gtk_widget_set_halign(shown, GTK_ALIGN_START);
   gtk_widget_set_valign(shown, GTK_ALIGN_START);
   gtk_widget_set_margin_top(shown, 5);
   gtk_label_set_width_chars(GTK_LABEL(shown), 3);
   rowPlace(d, shown, 1);
   g_signal_connect(scale, "value-changed", G_CALLBACK(scale_value),
                    shown);
   gtk_range_set_value(GTK_RANGE(scale), *value);
   scale_value(GTK_RANGE(scale), shown);
   if(d->nentry < 64) d->entry[d->nentry++] = scale;
   return(d->nentry - 1);
}

/************************************************************************/
/*>void LxDialogRowChoice(LxDialog *d, int *value, int n,
                          const char *const *names, const int *values)
   -------------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in,out] value    The value of the button chosen
   \param[in]     n        The number of buttons
   \param[in]     names    Their labels
   \param[in]     values   Their values

   Radio buttons in LxDialogRow()'s row, side by side in one cell
   spanning the rest of the row: as lx_dialog_choice()'s (a script's
   choice).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 The rest of the row   By: CLAUDE
*/
void LxDialogRowChoice(LxDialog *d, int *value, int n,
                       const char *const *names, const int *values)
{
   GtkWidget *box   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
   Field     *field = &d->f[d->nf++];
   GSList    *group = NULL;
   int        i;

   field->kind   = F_CHOICE;
   field->value  = value;
   field->n      = n;
   field->values = values;
   field->radio  = g_new0(GtkWidget *, n);
   for(i = 0; i < n; i++)
   {
      field->radio[i] = gtk_radio_button_new_with_label(group,
                                                        names[i]);
      group = gtk_radio_button_get_group(
                 GTK_RADIO_BUTTON(field->radio[i]));
      gtk_box_pack_start(GTK_BOX(box), field->radio[i], FALSE, FALSE,
                         0);
   }
   rowPlace(d, box, LX_ROW_REST);
}

/************************************************************************/
/*>int LxDialogRowToggle(LxDialog *d, const char *label, int *value)
   -----------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     label    Its label (NULL for none)
   \param[in,out] value    TRUE if it is ticked
   \return                 Its number, as a toggle (a script's toggle;
                           LxDialogToggleEnables())

   A check box in LxDialogRow()'s row.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Its number returned   By: CLAUDE
*/
int LxDialogRowToggle(LxDialog *d, const char *label, int *value)
{
   GtkWidget *check = label ? gtk_check_button_new_with_label(label)
                            : gtk_check_button_new();
   Field     *field = &d->f[d->nf++];
   int        i, count = 0;

   for(i = 0; i < d->nf - 1; i++)
      if(d->f[i].kind == F_TOGGLE) count++;
   field->kind  = F_TOGGLE;
   field->w     = check;
   field->value = value;
   field->from  = -1;
   field->to    = -1;
   g_signal_connect(check, "toggled", G_CALLBACK(toggle_greys), d);
   gtk_widget_set_valign(check, GTK_ALIGN_CENTER);
   rowPlace(d, check, 1);
   return(count);
}

/************************************************************************/
/*>void LxDialogToggleEnables(LxDialog *d, int toggle, int from, int to)
   ---------------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     toggle   A check box (its number as a toggle)
   \param[in]     from     The first field (an entry number) it governs
   \param[in]     to       The last

   Fields from to to can be used only while the box is ticked (greyed
   out while it is not: lx_dialog_toggle()'s the other way round).

-  31.12.26 Original   By: CLAUDE
*/
void LxDialogToggleEnables(LxDialog *d, int toggle, int from, int to)
{
   Field *field = nthField(d, F_TOGGLE, toggle);

   if(!field) return;
   field->from    = from;
   field->to      = to;
   field->enables = TRUE;
   toggle_greys(GTK_TOGGLE_BUTTON(field->w), d);
}

/************************************************************************/
/*>int LxDialogRowColour(LxDialog *d, const char *title, int *colour)
   ------------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in]     title    The colour chooser's title
   \param[in,out] colour   The colour (LX_RGB | 0xRRGGBB)
   \return                 Its entry number (a script sets it, #RRGGBB)

   A colour button (the colour chooser) in LxDialogRow()'s row, of its
   own height (not the row's).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Its own height   By: CLAUDE
*/
int LxDialogRowColour(LxDialog *d, const char *title, int *colour)
{
   GtkWidget *button;
   Field     *field = &d->f[d->nf++];
   GdkRGBA    rgba;

   rgba_of(*colour, &rgba);
   button = gtk_color_button_new_with_rgba(&rgba);
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(button), FALSE);
   gtk_color_button_set_title(GTK_COLOR_BUTTON(button), title);
   gtk_widget_set_halign(button, GTK_ALIGN_START);
   gtk_widget_set_valign(button, GTK_ALIGN_CENTER);
   field->kind  = F_COLOUR;
   field->w     = button;
   field->value = colour;
   rowPlace(d, button, 1);
   if(d->nentry < 64) d->entry[d->nentry++] = button;
   return(d->nentry - 1);
}

/************************************************************************/
/*>int LxDialogRowEntry(LxDialog *d, void *buf, int size, int width)
   -----------------------------------------------------------------
*//**

   \param[in,out] d        The dialog
   \param[in,out] buf      The text (OK or Apply sets it)
   \param[in]     size     Its buffer's size
   \param[in]     width    The field's width (characters)
   \return                 Its entry number (a script sets it)

   A text field in LxDialogRow()'s row, a line of text high (not the
   row's height).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 A line high   By: CLAUDE
*/
int LxDialogRowEntry(LxDialog *d, void *buf, int size, int width)
{
   static GtkCssProvider *sLine = NULL;
   GtkWidget             *entry = new_entry(d, buf, size, width);

   if(!sLine)                  /* the theme's least height, and less
                                  padding: a line of text high
                               */
   {
      sLine = gtk_css_provider_new();
      gtk_css_provider_load_from_data(sLine,
         "entry { min-height: 0; padding-top: 2px; "
         "padding-bottom: 2px; }", -1, NULL);
   }
   gtk_style_context_add_provider(
      gtk_widget_get_style_context(entry), GTK_STYLE_PROVIDER(sLine),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
   gtk_widget_set_valign(entry, GTK_ALIGN_CENTER);
   rowPlace(d, entry, 1);
   return(d->nentry - 1);
}

/************************************************************************/
/*>int LxDialogToggleColour(LxDialog *d, const char *label, int *value,
                            int *colour)
   ------------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     label    The check box's label
   \param[in,out] value    The check box's state (TRUE: ticked): set by
                           OK (or Apply)
   \param[in,out] colour   The colour shown: set by OK (or Apply)
   \return                 The colour button's entry number (a script
                           sets it with #RRGGBB; the box is a toggle)

   A check box (lx_dialog_toggle()'s) with a colour button
   (LxDialogColour()'s) to its right on the same row, greyed out while
   the box is ticked (Render > Surface's Colour by the atoms).

-  29.12.26 Original   By: CLAUDE
*/
int LxDialogToggleColour(LxDialog *d, const char *label, int *value,
                         int *colour)
{
   GtkWidget *row    = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12),
             *check  = gtk_check_button_new_with_label(label),
             *button;
   Field     *field;
   GdkRGBA    rgba;

   rgba_of(*colour, &rgba);
   button = gtk_color_button_new_with_rgba(&rgba);
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(button), FALSE);
   gtk_color_button_set_title(GTK_COLOR_BUTTON(button), "Colour");
   gtk_box_pack_start(GTK_BOX(row), check, FALSE, FALSE, 0);
   gtk_box_pack_start(GTK_BOX(row), button, FALSE, FALSE, 0);
   gtk_grid_attach(GTK_GRID(d->grid), row, 1, d->row++, 2, 1);

   field        = &d->f[d->nf++];             /* the box: greys ...    */
   field->kind  = F_TOGGLE;
   field->w     = check;
   field->value = value;
   field->from  = field->to = d->nentry;       /* ... the button       */
   g_signal_connect(check, "toggled", G_CALLBACK(toggle_greys), d);

   field        = &d->f[d->nf++];
   field->kind  = F_COLOUR;
   field->w     = button;
   field->value = colour;
   if(d->nentry < 64) d->entry[d->nentry++] = button;
   return(d->nentry - 1);
}

/************************************************************************/
/*>static void pressReset(LxDialog *d, int reset)
   ----------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     reset    One of its LxDialogResetButton()s (from 0)

   Calls its function, if there is that button.

-  28.12.26 Original   By: CLAUDE
*/
static void pressReset(LxDialog *d, int reset)
{
   if(reset >= 0 && reset < d->nreset && d->resetFn[reset])
      d->resetFn[reset](d, d->resetData[reset]);
}

/************************************************************************/
/*>static void resetClicked(GtkButton *button, gpointer data)
   ----------------------------------------------------------
*//**

   \param[in]     button   A Reset button (LxDialogResetButton())
   \param[in]     data     Its dialog

-  28.12.26 Original   By: CLAUDE
*/
static void resetClicked(GtkButton *button, gpointer data)
{
   pressReset((LxDialog *)data,
              GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),
                                                "lx-reset")));
}

/************************************************************************/
/*>int LxDialogResetButton(LxDialog *d, void (*fn)(LxDialog *d,
                           void *data), void *data)
   ------------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     fn       Called with d and data when the button is
                           pressed: it sets the row's fields
                           (LxDialogSet())
   \param[in]     data     For fn
   \return                 The button's number (from 0): a script's
                           reset N presses it (after its entries,
                           choices and toggles are set); -1 if there
                           are too many

   A Reset button at the right of the row added last, the rows'
   buttons in a column of their own.

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogResetButton(LxDialog *d, void (*fn)(LxDialog *d, void *data),
                        void *data)
{
   GtkWidget *button;

   if(d->nreset >= 16) return(-1);
   button = gtk_button_new_with_label("Reset");
   gtk_widget_set_halign(button, GTK_ALIGN_START);
   gtk_widget_set_valign(button, GTK_ALIGN_CENTER);
   gtk_widget_set_margin_start(button, 6);
   g_object_set_data(G_OBJECT(button), "lx-reset",
                     GINT_TO_POINTER(d->nreset));
   g_signal_connect(button, "clicked", G_CALLBACK(resetClicked), d);
   gtk_grid_attach(GTK_GRID(d->grid), button, d->wide + 1, d->row - 1,
                   1, 1);
   d->resetFn[d->nreset]   = fn;
   d->resetData[d->nreset] = data;
   return(d->nreset++);
}

/************************************************************************/
/*>static int fieldDiffers(Field *field)
   -------------------------------------
*//**

   \param[in]     field    A dialog's field
   \return                 TRUE if what it shows is not what it was
                           filled from (its buffer or value)

-  28.12.26 Original   By: CLAUDE
*/
static int fieldDiffers(Field *field)
{
   GdkRGBA rgba;
   char   *text;
   int     differs = FALSE, k;

   switch(field->kind)
   {
   case F_ENTRY:
      text    = g_strstrip(g_strdup(field->buf));
      differs = strcmp(text, gtk_entry_get_text(GTK_ENTRY(field->w)));
      g_free(text);
      break;
   case F_TOGGLE:
      differs = !gtk_toggle_button_get_active(
                    GTK_TOGGLE_BUTTON(field->w)) != !*field->value;
      break;
   case F_SCALE:
      differs = (int)floor(gtk_range_get_value(GTK_RANGE(field->w))
                           + 0.5) != *field->value;
      break;
   case F_COLOUR:
      gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(field->w), &rgba);
      differs = (colour_of(&rgba) & 0xFFFFFF) !=
                (int)lx_rgb(*field->value);
      break;
   case F_COMBO:
      differs = gtk_combo_box_get_active(GTK_COMBO_BOX(field->w))
                != *field->value;
      break;
   case F_CHOICE:
      for(k = 0; k < field->n; k++)
      {
         if(gtk_toggle_button_get_active(
               GTK_TOGGLE_BUTTON(field->radio[k])))
            differs = field->values[k] != *field->value;
      }
      break;
   }
   return(differs);
}

/************************************************************************/
/*>int LxDialogChanged(LxDialog *d)
   --------------------------------
*//**

   \param[in]     d        A dialog
   \return                 TRUE if any field shows other than what it
                           was filled from: changed by the user, a
                           script or a Reset button

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogChanged(LxDialog *d)
{
   int i;

   for(i = 0; i < d->nf; i++)
   {
      if(fieldDiffers(&d->f[i])) return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>void LxDialogSetOkLabel(LxDialog *d, const char *label)
   -------------------------------------------------------
*//**

   \param[in,out] d        A dialog, run with an OK button
   \param[in]     label    Its new label (_ before its mnemonic)

   Relabels the OK button, as it is and if the dialog is run again; a
   script's DIALOG line names it so.

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogSetOkLabel(LxDialog *d, const char *label)
{
   GtkWidget *button;
   int        i, k;

   g_free(d->okText);
   d->okText = g_strdup(label);
   for(i = k = 0; d->okText[i]; i++)        /* without the mnemonic _  */
   {
      if(d->okText[i] != '_') d->okText[k++] = d->okText[i];
   }
   d->okText[k] = '\0';
   button = gtk_dialog_get_widget_for_response(GTK_DIALOG(d->dlg),
                                               GTK_RESPONSE_OK);
   if(button)
   {
      gtk_button_set_label(GTK_BUTTON(button), label);
      gtk_button_set_use_underline(GTK_BUTTON(button), TRUE);
   }
}

/************************************************************************/
/*>static Field *nthField(LxDialog *d, int kind, int n)
   ----------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     kind     F_CHOICE or F_TOGGLE
   \param[in]     n        Which of them (from 0, as a script numbers
                           them)
   \return                 That field; NULL if there is none

-  28.12.26 Original   By: CLAUDE
*/
static Field *nthField(LxDialog *d, int kind, int n)
{
   int i, count = 0;

   for(i = 0; i < d->nf; i++)
   {
      if(d->f[i].kind == kind && count++ == n) return(&d->f[i]);
   }
   return(NULL);
}

/************************************************************************/
/*>const char *LxDialogEntryText(LxDialog *d, int entry)
   -----------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     entry    A text field's entry number
   \return                 Its text as it is now (until it changes);
                           "" if it is not a text field

-  28.12.26 Original   By: CLAUDE
*/
const char *LxDialogEntryText(LxDialog *d, int entry)
{
   if(entry < 0 || entry >= d->nentry || !GTK_IS_ENTRY(d->entry[entry]))
   {
      return("");
   }
   return(gtk_entry_get_text(GTK_ENTRY(d->entry[entry])));
}

/************************************************************************/
/*>void LxDialogSetEntryText(LxDialog *d, int entry, const char *text)
   -------------------------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     entry    A text field's entry number
   \param[in]     text     What it is to show

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogSetEntryText(LxDialog *d, int entry, const char *text)
{
   if(entry >= 0 && entry < d->nentry && GTK_IS_ENTRY(d->entry[entry]))
   {
      gtk_entry_set_text(GTK_ENTRY(d->entry[entry]), text);
   }
}

/************************************************************************/
/*>int LxDialogComboActive(LxDialog *d, int entry)
   -----------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     entry    A drop-down list's entry number
   \return                 The item chosen in it now (from 0); -1 if
                           none, or it is not a list

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogComboActive(LxDialog *d, int entry)
{
   if(entry < 0 || entry >= d->nentry ||
      !GTK_IS_COMBO_BOX(d->entry[entry]))
   {
      return(-1);
   }
   return(gtk_combo_box_get_active(GTK_COMBO_BOX(d->entry[entry])));
}

/************************************************************************/
/*>int LxDialogChoiceValue(LxDialog *d, int choice)
   ------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     choice   Which lx_dialog_choice() (from 0)
   \return                 The value of its radio button that is on
                           now; -1 if there is no such choice

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogChoiceValue(LxDialog *d, int choice)
{
   Field *field = nthField(d, F_CHOICE, choice);
   int    k;

   if(!field) return(-1);
   for(k = 0; k < field->n; k++)
   {
      GtkToggleButton *radio = GTK_TOGGLE_BUTTON(field->radio[k]);

      if(gtk_toggle_button_get_active(radio))
      {
         return(field->values[k]);
      }
   }
   return(-1);
}

/************************************************************************/
/*>int LxDialogToggleActive(LxDialog *d, int toggle)
   -------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     toggle   Which check box (from 0, as a script's
                           toggle numbers them)
   \return                 TRUE if it is ticked now

-  28.12.26 Original   By: CLAUDE
*/
int LxDialogToggleActive(LxDialog *d, int toggle)
{
   Field *field = nthField(d, F_TOGGLE, toggle);

   return(field &&
          gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(field->w)));
}

/************************************************************************/
/*>void LxDialogSetToggle(LxDialog *d, int toggle, int on)
   -------------------------------------------------------
*//**

   \param[in,out] d        A dialog
   \param[in]     toggle   Which check box (from 0, as a script's
                           toggle numbers them)
   \param[in]     on       TRUE to tick it, FALSE to clear it

   As if the user had (LxDialogOnChange()'s function is called).

-  29.12.26 Original   By: CLAUDE
*/
void LxDialogSetToggle(LxDialog *d, int toggle, int on)
{
   Field *field = nthField(d, F_TOGGLE, toggle);

   if(field)
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(field->w), on);
}

/************************************************************************/
/*>void LxDialogEntriesSensitive(LxDialog *d, int from, int to, int on)
   --------------------------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     from     The first entry number
   \param[in]     to       The last
   \param[in]     on       FALSE: greyed out; TRUE: not

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogEntriesSensitive(LxDialog *d, int from, int to, int on)
{
   int k;

   for(k = (from < 0 ? 0 : from); k <= to && k < d->nentry; k++)
   {
      gtk_widget_set_sensitive(d->entry[k], on);
   }
}

/************************************************************************/
/*>void LxDialogToggleSensitive(LxDialog *d, int toggle, int on)
   -------------------------------------------------------------
*//**

   \param[in]     d        A dialog
   \param[in]     toggle   Which check box (from 0)
   \param[in]     on       FALSE: greyed out; TRUE: not

-  28.12.26 Original   By: CLAUDE
*/
void LxDialogToggleSensitive(LxDialog *d, int toggle, int on)
{
   Field *field = nthField(d, F_TOGGLE, toggle);

   if(field) gtk_widget_set_sensitive(field->w, on);
}

/************************************************************************/
/*>void lx_dialog_free(LxDialog *d)
   --------------------------------
*//**

   \param[in]     d        The dialog

   Closes and frees a dialog.

-  31.12.26 Original   By: CLAUDE
*/
void lx_dialog_free(LxDialog *d)
{
   int i;
   for(i = 0; i < d->nf; i++) g_free(d->f[i].radio);
   g_free(d->okText);
   gtk_widget_destroy(d->dlg);
   g_free(d);
   pump();
}

/* ================================================================    */
/* A control window: menus and a table of settings (CPK)               */
/* ================================================================    */
static GtkWidget *info_grid;
static GtkWidget *info_value[32];

/************************************************************************/
/*>void lx_open_control(const char *title, struct Menu *menu)
   ----------------------------------------------------------
*//**

   \param[in]     title    The window's title
   \param[in]     menu     The program's menus

   Or a window of menus (from Intuition's) and a table of settings
   (lx_info()), not the display: CPK's.

-  31.12.26 Original   By: CLAUDE
*/
void lx_open_control(const char *title, struct Menu *menu)
{
   GtkWidget *vbox;
   win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
   gtk_window_set_title(GTK_WINDOW(win), title);
   g_signal_connect(win, "delete-event", G_CALLBACK(on_delete), NULL);
   accel = gtk_accel_group_new();
   gtk_window_add_accel_group(GTK_WINDOW(win), accel);
   vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
   gtk_container_add(GTK_CONTAINER(win), vbox);
   menubar = build_menus(menu);
   gtk_box_pack_start(GTK_BOX(vbox), menubar, FALSE, FALSE, 0);
   info_grid = gtk_grid_new();
   gtk_grid_set_row_spacing(GTK_GRID(info_grid), 4);
   gtk_grid_set_column_spacing(GTK_GRID(info_grid), 16);
   g_object_set(info_grid, "margin", 16, NULL);
   gtk_box_pack_start(GTK_BOX(vbox), info_grid, TRUE, TRUE, 0);
   statusbar = gtk_statusbar_new();
   status_ctx =
      gtk_statusbar_get_context_id(GTK_STATUSBAR(statusbar), "mog");
   gtk_box_pack_start(GTK_BOX(vbox), statusbar, FALSE, FALSE, 0);
}

/************************************************************************/
/*>void lx_info(int row, const char *label, const char *value)
   -----------------------------------------------------------
*//**

   \param[in]     row      The table's row
   \param[in]     label    Its label
   \param[in]     value    Its value

   A row of lx_open_control()'s table of settings: its label (the first
   time) and value.

-  31.12.26 Original   By: CLAUDE
*/
void lx_info(int row, const char *label, const char *value)
{
   if(!info_grid || row < 0 || row >= (int)G_N_ELEMENTS(info_value))
      return;
   if(!info_value[row])
   {
      GtkWidget *l = gtk_label_new(label);
      gtk_widget_set_halign(l, GTK_ALIGN_END);
      gtk_style_context_add_class(gtk_widget_get_style_context(l),
                                  "dim-label");
      info_value[row] = gtk_label_new(NULL);
      gtk_widget_set_halign(info_value[row], GTK_ALIGN_START);
      gtk_label_set_selectable(GTK_LABEL(info_value[row]), TRUE);
      gtk_grid_attach(GTK_GRID(info_grid), l, 0, row, 1, 1);
      gtk_grid_attach(GTK_GRID(info_grid), info_value[row], 1, row, 1,
                      1);
      gtk_widget_show(l);
      gtk_widget_show(info_value[row]);
   }
   gtk_label_set_text(GTK_LABEL(info_value[row]), value);
   if(scripted)
   {
      printf("INFO: %s %s\n", label, value);
      fflush(stdout);
   }
}

/* ================================================================    */
/* A picture window (CPK's display): 24-bit colour                     */
/* ================================================================    */
static GtkWidget       *img_win, *img_area;
static cairo_surface_t *image;
static int              img_w, img_h, img_pen;
static guint32          img_pal[64];
static int              img_interrupt, img_waiting;
static struct RastPort  img_rp;

/************************************************************************/
/*>static void image_clicked(void)
   -------------------------------
*//**

   A click (or key) in the picture window: what lx_image_wait() waits
   for, else a request to stop (lx_image_poll()).

-  31.12.26 Original   By: CLAUDE
*/
static void image_clicked(void)
{
   if(img_waiting) img_waiting = 0;
   else            img_interrupt = 1;
}

/************************************************************************/
/*>static gboolean on_image_draw(GtkWidget *w, cairo_t *cr,
                                 gpointer data)
   --------------------------------------------------------
*//**

   \param[in]     w        The picture's drawing area
   \param[in]     cr       Its cairo context
   \param[in]     data     Unused
   \return                 Always TRUE

   The picture window's draw signal: the picture fitted to the window,
   its shape kept, on black.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_image_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
   int    W = gtk_widget_get_allocated_width(w),
          H = gtk_widget_get_allocated_height(w);
   double k;
   (void)data;
   cairo_set_source_rgb(cr, 0, 0, 0);
   cairo_paint(cr);
   if(!image) return(TRUE);
   /* the picture fitted to the window, same shape                     */
   k = MIN((double)W / img_w, (double)H / img_h);
   cairo_translate(cr, (W - img_w * k) / 2, (H - img_h * k) / 2);
   cairo_scale(cr, k, k);
   cairo_set_source_surface(cr, image, 0, 0);
   cairo_pattern_set_filter(cairo_get_source(cr),
                            k == floor(k) ? CAIRO_FILTER_NEAREST
                                          : CAIRO_FILTER_GOOD);
   cairo_paint(cr);
   return(TRUE);
}

/************************************************************************/
/*>static gboolean on_image_press(GtkWidget *w, GdkEvent *e,
                                  gpointer data)
   ---------------------------------------------------------
*//**

   \param[in]     w        The picture's drawing area
   \param[in,out] e        The event (a button or key press)
   \param[in]     data     Unused
   \return                 TRUE if handled (a click, or Escape, space or
                           Return)

   The picture window's button and key presses.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_image_press(GtkWidget *w, GdkEvent *e, gpointer data)
{
   (void)w; (void)data;
   if(e->type == GDK_KEY_PRESS && e->key.keyval != GDK_KEY_Escape &&
      e->key.keyval != GDK_KEY_space && e->key.keyval != GDK_KEY_Return)
      return(FALSE);
   image_clicked();
   return(TRUE);
}

/************************************************************************/
/*>static gboolean on_image_delete(GtkWidget *w, GdkEvent *e,
                                   gpointer data)
   ----------------------------------------------------------
*//**

   \param[in]     w        The picture window
   \param[in]     e        The event
   \param[in]     data     Unused
   \return                 Always TRUE

   The picture window's close button: it is hidden (the picture is kept,
   to save), and what is being drawn stops.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_image_delete(GtkWidget *w, GdkEvent *e, gpointer data)
{
   (void)e; (void)data;
   gtk_widget_hide(w);              /* the picture is kept, to save    */
   img_waiting   = 0;
   img_interrupt = 1;
   return(TRUE);
}

/************************************************************************/
/*>struct RastPort *lx_image_open(const char *title, int width,
                                  int height)
   ------------------------------------------------------------
*//**

   \param[in]     title    The window's title
   \param[in]     width    The picture's width (pixels)
   \param[in]     height   Its height
   \return                 A RastPort for it

   A picture window (CPK's): 24-bit colour, fitted to the window, cleared
   (its palette black, but for 1 white).

-  31.12.26 Original   By: CLAUDE
*/
struct RastPort *lx_image_open(const char *title, int width, int height)
{
   int i;
   if(image) cairo_surface_destroy(image);
   img_w = MAX(width, 1);
   img_h = MAX(height, 1);
   image = cairo_image_surface_create(CAIRO_FORMAT_RGB24, img_w, img_h);
   for(i = 0; i < 64; i++) img_pal[i] = 0;
   img_pal[1] = 0xFFFFFF;
   img_interrupt = 0;
   if(!img_win)
   {
      img_win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
      img_area = gtk_drawing_area_new();
      gtk_widget_set_can_focus(img_area, TRUE);
      gtk_widget_add_events(img_area, GDK_BUTTON_PRESS_MASK |
                                      GDK_KEY_PRESS_MASK);
      g_signal_connect(img_area, "draw", G_CALLBACK(on_image_draw),
                       NULL);
      g_signal_connect(img_area, "button-press-event",
                       G_CALLBACK(on_image_press), NULL);
      g_signal_connect(img_area, "key-press-event",
                       G_CALLBACK(on_image_press), NULL);
      g_signal_connect(img_win, "delete-event",
                       G_CALLBACK(on_image_delete), NULL);
      gtk_container_add(GTK_CONTAINER(img_win), img_area);
   }
   gtk_window_set_title(GTK_WINDOW(img_win), title);
   if(!gtk_widget_get_visible(img_win))
      LxRememberPlace(img_win);                            /* 29.12.26 */
   gtk_widget_set_size_request(img_area, MIN(img_w, 160),
                               MIN(img_h, 120));
   gtk_window_resize(GTK_WINDOW(img_win), img_w, img_h);
   gtk_widget_show_all(img_win);
   gtk_widget_grab_focus(img_area);
   pump();
   return(&img_rp);
}

/************************************************************************/
/*>int lx_image_png(const char *title, const char *file)
   -----------------------------------------------------
*//**

   \param[in]     title    The window's title
   \param[in]     file     A PNG file
   \return                 FALSE if it could not be read

   The picture window (as lx_image_open() opens it) showing the
   picture in the file: Ray Trace's, made by qtree. The picture is
   kept, for the script's "image".

-  31.12.26 Original   By: CLAUDE
*/
int lx_image_png(const char *title, const char *file)
{
   cairo_surface_t *png = cairo_image_surface_create_from_png(file);
   cairo_t         *cr;

   if(cairo_surface_status(png) != CAIRO_STATUS_SUCCESS)
   {
      cairo_surface_destroy(png);
      return(FALSE);
   }
   lx_image_open(title, cairo_image_surface_get_width(png),
                 cairo_image_surface_get_height(png));
   cr = cairo_create(image);
   cairo_set_source_surface(cr, png, 0, 0);
   cairo_paint(cr);
   cairo_destroy(cr);
   cairo_surface_destroy(png);
   lx_image_show();
   return(TRUE);
}

/************************************************************************/
/*>void lx_image_close(void)
   -------------------------
*//**

   Hides the picture window.

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_close(void)
{
   if(img_win) gtk_widget_hide(img_win);
   pump();
}

/************************************************************************/
/*>static void put(int x, int y, guint32 rgb)
   ------------------------------------------
*//**

   \param[in]     x        The pixel's x
   \param[in]     y        Its y
   \param[in]     rgb      Its colour, 0xRRGGBB

   A pixel of the picture.

-  31.12.26 Original   By: CLAUDE
*/
static void put(int x, int y, guint32 rgb)
{
   if(!image || x < 0 || y < 0 || x >= img_w || y >= img_h) return;
   cairo_surface_flush(image);
   *(guint32 *)(cairo_image_surface_get_data(image) +
                (size_t)y * cairo_image_surface_get_stride(image) +
                (size_t)x * 4) = rgb;
   cairo_surface_mark_dirty_rectangle(image, x, y, 1, 1);
}

/************************************************************************/
/*>void lx_image_rgb(int x, int y, const double *brite)
   ----------------------------------------------------
*//**

   \param[in]     x        The pixel's x
   \param[in]     y        Its y
   \param[in]     brite    Its red, green and blue (0.0 to 1.0)

   A pixel worked out by the ray tracer, components 0.0 to 1.0

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_rgb(int x, int y, const double *brite)
{
   guint32 rgb = 0;
   int     k;
   for(k = 0; k < 3; k++)
   {
      double v = brite[k] * 255.0 + 0.5;
      rgb = rgb << 8 | (guint32)(v < 0 ? 0 : v > 255 ? 255 : v);
   }
   put(x, y, rgb);
}

/************************************************************************/
/*>void lx_image_rgb4(int n, int r, int g, int b)
   ----------------------------------------------
*//**

   \param[in]     n        The colour's number (0 to 31)
   \param[in]     r        Its red (0 to 15)
   \param[in]     g        Its green
   \param[in]     b        Its blue

   The Amiga palette CPK's preview draws with: 32 colours, 32-63 the same
   at half brightness (Extra-Halfbrite)

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_rgb4(int n, int r, int g, int b)
{
   if(n < 0 || n >= 32) return;
   img_pal[n]      = (guint32)(((r & 15) * 0x11) << 16 |
                               ((g & 15) * 0x11) << 8 | (b & 15) * 0x11);
   img_pal[n + 32] = (guint32)((((r & 15) >> 1) * 0x11) << 16 |
                               (((g & 15) >> 1) * 0x11) << 8 |
                               ((b & 15) >> 1) * 0x11);
}

/************************************************************************/
/*>void lx_image_pen(int pen)
   --------------------------
*//**

   \param[in]     pen      The pen (0 to 63)

   The pen lx_image_circle() draws in.

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_pen(int pen)
{
   img_pen = pen & 63;
}


/************************************************************************/
/*>void lx_image_circle(int x, int y, int r)
   -----------------------------------------
*//**

   \param[in]     x        The centre's x (pixels)
   \param[in]     y        Its y
   \param[in]     r        The radius

   A filled circle in the picture, in the pen.

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_circle(int x, int y, int r)
{
   cairo_t *cr;
   guint32  c = img_pal[img_pen];
   if(!image) return;
   cr = cairo_create(image);
   cairo_set_source_rgb(cr, (c >> 16 & 255) / 255.0,
                        (c >> 8 & 255) / 255.0, (c & 255) / 255.0);
   cairo_arc(cr, x + 0.5, y + 0.5, r, 0, 2 * G_PI);
   cairo_fill(cr);
   cairo_destroy(cr);
}

/************************************************************************/
/*>int lx_image_poll(void)
   -----------------------
*//**

   \return                 TRUE if the user has asked to stop

   Show what has been drawn; TRUE if the user has asked to stop (a click
   or Escape in the picture, or closing it)

-  31.12.26 Original   By: CLAUDE
*/
int lx_image_poll(void)
{
   static gint64 last = 0;
   gint64        now = g_get_monotonic_time();
   int           r;
   if(now - last > 40000 || img_interrupt)
   {
      if(img_area) gtk_widget_queue_draw(img_area);
      pump();
      last = now;
   }
   r = img_interrupt;
   img_interrupt = 0;
   return(r);
}

/************************************************************************/
/*>void lx_image_wait(void)
   ------------------------
*//**

   Show the finished picture and wait until it is clicked or closed

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_wait(void)
{
   script_go();
   if(!img_win || !gtk_widget_get_visible(img_win)) return;
   gtk_widget_queue_draw(img_area);
   img_waiting = 1;
   while(img_waiting && gtk_widget_get_visible(img_win))
      gtk_main_iteration();
   img_waiting = 0;
}

/************************************************************************/
/*>void lx_image_show(void)
   ------------------------
*//**

   Shows what has been drawn in the picture.

-  31.12.26 Original   By: CLAUDE
*/
void lx_image_show(void)
{
   if(img_area) gtk_widget_queue_draw(img_area);
   pump();
}

/************************************************************************/
/*>static void be32(FILE *fp, guint32 v)
   -------------------------------------
*//**

   \param[in]     fp       The file
   \param[in]     v        The value

   The picture as an IFF ILBM: 24 bit planes (8 red, 8 green, 8 blue,
   lowest bit first), no CMAP, the BODY uncompressed: the "deep ILBM"
   that Amiga paint and image programs read

-  31.12.26 Original   By: CLAUDE
*/
static void be32(FILE *fp, guint32 v)
{
   putc((int)(v >> 24), fp); putc((int)(v >> 16 & 255), fp);
   putc((int)(v >> 8 & 255), fp); putc((int)(v & 255), fp);
}
/************************************************************************/
/*>static void be16(FILE *fp, guint v)
   -----------------------------------
*//**

   \param[in]     fp       The file
   \param[in]     v        The value

   16 bits, big-endian.

-  31.12.26 Original   By: CLAUDE
*/
static void be16(FILE *fp, guint v)
{
   putc((int)(v >> 8 & 255), fp); putc((int)(v & 255), fp);
}

/************************************************************************/
/*>static int save_ilbm(const char *file)
   --------------------------------------
*//**

   \param[in]     file     The file's name
   \return                 TRUE if written

   Saves the picture as an IFF ILBM (be32()).

-  31.12.26 Original   By: CLAUDE
*/
static int save_ilbm(const char *file)
{
   FILE          *fp;
   int            rowbytes = ((img_w + 15) / 16) * 2, x, y, c, b;
   guint32        body = (guint32)rowbytes * 24 * (guint32)img_h;
   unsigned char *row = g_malloc((gsize)rowbytes),
                 *data = cairo_image_surface_get_data(image);
   int            stride = cairo_image_surface_get_stride(image);
   if((fp = fopen(file, "wb")) == NULL)
   {
      g_free(row);
      return(0);
   }
   fwrite("FORM", 1, 4, fp);
   be32(fp, 4 + 8 + 20 + 8 + body + (body & 1));
   fwrite("ILBM", 1, 4, fp);
   fwrite("BMHD", 1, 4, fp); be32(fp, 20);
   be16(fp, (guint)img_w); be16(fp, (guint)img_h);   /* size           */
   be16(fp, 0); be16(fp, 0);                         /* position       */
   putc(24, fp);                                     /* planes         */
   putc(0, fp);                                      /* no mask        */
   putc(0, fp);                                      /* uncompressed   */
   putc(0, fp);                                      /* pad            */
   be16(fp, 0);                                      /* transparent    */
   putc(1, fp); putc(1, fp);                         /* aspect 1:1     */
   be16(fp, (guint)img_w); be16(fp, (guint)img_h);   /* page           */
   fwrite("BODY", 1, 4, fp); be32(fp, body);
   for(y = 0; y < img_h; y++)
   {
      const guint32 *px = (const guint32 *)(data + (size_t)y * stride);
      for(c = 16; c >= 0; c -= 8)  /* red, green, blue                 */
         for(b = 0; b < 8; b++)
         {
            memset(row, 0, (size_t)rowbytes);
            for(x = 0; x < img_w; x++)
               if(px[x] >> (c + b) & 1)
                  row[x >> 3] |= (unsigned char)(0x80 >> (x & 7));
            fwrite(row, 1, (size_t)rowbytes, fp);
         }
   }
   if(body & 1) putc(0, fp);
   g_free(row);
   return(fclose(fp) == 0);
}

/************************************************************************/
/*>int lx_image_export(const char *file, const char *format)
   ---------------------------------------------------------
*//**

   \param[in]     file     The file's name
   \param[in]     format   "iff", "png" or "jpeg"
   \return                 TRUE if written

   The picture as "iff", "png" or "jpeg"

-  31.12.26 Original   By: CLAUDE
*/
int lx_image_export(const char *file, const char *format)
{
   int ok = 0;
   if(!image) return(0);
   cairo_surface_flush(image);
   if(!strcmp(format, "iff"))
      ok = save_ilbm(file);
   else if(!strcmp(format, "png"))
      ok =
         cairo_surface_write_to_png(image, file) == CAIRO_STATUS_SUCCESS;
   else
   {
      GdkPixbuf *pb =
         gdk_pixbuf_get_from_surface(image, 0, 0, img_w, img_h);
      if(pb)
      {
         ok = gdk_pixbuf_save(pb, file, format, NULL,
                              !strcmp(format, "jpeg") ? "quality" : NULL,
                              "95", NULL);
         g_object_unref(pb);
      }
   }
   if(scripted)
   {
      printf("EXPORT: %s %s -> %s\n", format, file,
             ok ? "OK" : "failed");
      fflush(stdout);
   }
   if(!ok)
      lx_message(0, "Unable to write the picture", file, NULL, NULL);
   return(ok);
}

/************************************************************************/
/*>int lx_image_save(const char *file)
   -----------------------------------
*//**

   \param[in]     file     The file's name
   \return                 TRUE if written (else a message)

   Saves the picture as a PNG file.

-  31.12.26 Original   By: CLAUDE
*/
int lx_image_save(const char *file)
{
   int ok;
   if(!image) return(0);
   cairo_surface_flush(image);
   ok = cairo_surface_write_to_png(image, file) == CAIRO_STATUS_SUCCESS;
   if(!ok)
      lx_message(0, "Unable to write the picture", file, NULL, NULL);
   return(ok);
}

/* ================================================================    */
/* Test script                                                         */
/* ================================================================    */
/* MOG_GTK_SCRIPT names a file of commands, one a line, run in turn once
 * the window is up, for testing without a person (e.g. on a headless
 * X server, which shows nothing on the desktop). While a script
 * runs, no dialog is shown: file choosers, messages and dialogs take
 * the answers the script gave beforehand and print what they were asked
 * on stdout (FILE:, MESSAGE:, DIALOG:).
 *
 *   menu File/Open      choose a menu item (labels, any case)
 *   menushot FILE PATH     open the menu PATH ("File" or "File/Open")
 *                          and write a picture of the window with it
 *                          (and the menus it is in) open
 *   menus                  list the menu items (MENU:), ticks, greyed
 *   file PATH              answer the next file chooser with PATH
 *   answer ok|cancel       answer the next question
 *   dialog ok|cancel|apply answer the next dialog (default: OK); or N,
 *                          the id of one of its own buttons
 *   entry N TEXT           set the next dialog's text field N
 *   choice N K             in the next dialog, pick choice K (0 = first)
 *                          of its choices N (0 = the first set)
 *   toggle N V             in the next dialog, tick check box N
 *                          (0 = first) (V 1) or untick it (V 0)
 *   button N FRAMES        hold control button N (0 = first) for FRAMES
 *   press N                a mouse press and release on button N, as GTK
 *                          sends them (one step)
 *   leave N                the pointer leaves button N
 *   panel                  print PANEL: and the panel's sections shown,
 *                          then (scrolls) if it is taller than its room
 *   tooltips               print TOOLTIPS: and, for each button, 1 if
 *                          its tooltip is on, else 0
 *   status                 print STATUS: and the status bar's text
 *   pngframe FILE          write the next frame shown (as a held
 *                          button's) to a PNG file
 *   sensitive              print SENSITIVE: and, for each button, 1 if
 *                          it is active, 0 if greyed out
 *   click X Y              click in the display
 *   rclick X Y             right-click in the display (31.12.26)
 *   resize W H             resize the window
 *   png FILE               write the display to a PNG file
 *   command LINE           run LINE as a macro's command ("OPENMOG
 *                          x.mog")
 *   view                   print VIEW: OpenGL, N atoms, then
 *                          VIEW: j x y z h dispx dispy for each atom,
 *                          as now shown (with OpenGL, the view so far
 *                          given to the atoms first)
 *   shot FILE              write a picture of the whole window
 *   drag B DX DY           drag in the display from its centre: B is
 *                          left or right, +shift or +ctrl added for keys
 *   image FILE             write CPK's picture to a PNG file
 *   imageshot FILE         write a picture of CPK's picture window
 *   imageclick             click in CPK's picture window
 *   shots DIR              from now on, also picture each dialog there
 *   wait MS                pause
 *   close                  close the window (as its close button)
 *   results                print RESULTS: closed, or open, its size
 *                          (W H), the number of lines and "main" and
 *                          MoGLi's window's width, then RESULTS: and
 *                          each line
 *   close results          close the results window (its close button)
 *   sequence, motif, seqclick, seqtip, seqlabel, seqcolour, seqmenu,
 *   seqpng, close sequence the sequence window's (mog_seq.c's
 *                          LxSeqScript())
 *   key ACCEL              press a key, as gtk_accelerator_parse() names
 *                          it ("<Control>q"): the menus' shortcuts;
 *                          "key Escape" (and the waits before it) also
 *                          while a macro runs, which it stops
 *   quit [CODE]            exit at once
 * Lines starting with # are comments.
*/
static GQueue script = G_QUEUE_INIT;
static int    script_running = 0;

/************************************************************************/
/*>static GtkWidget *find_item(GtkWidget *shell, const char *name)
   ---------------------------------------------------------------
*//**

   \param[in]     shell    The menu
   \param[in]     name     An item's label (any case)
   \return                 The item (NULL if there is none, or it is
                           hidden)

   A menu's item by its label.

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *find_item(GtkWidget *shell, const char *name)
{
   GList     *l,
             *kids = gtk_container_get_children(GTK_CONTAINER(shell));
   GtkWidget *found = NULL;
   for(l = kids; l && !found; l = l->next)
      if(GTK_IS_MENU_ITEM(l->data) &&
         !gtk_widget_get_no_show_all(l->data))  /* lx_menu_remove()    */
      {
         const char *t = gtk_menu_item_get_label(GTK_MENU_ITEM(l->data));
         if(t && !g_ascii_strcasecmp(t, name)) found = l->data;
      }
   g_list_free(kids);
   return(found);
}

/************************************************************************/
/*>static void print_menus(GtkWidget *shell, const char *prefix, int on)
   ---------------------------------------------------------------------
*//**

   \param[in]     shell    The menu
   \param[in]     prefix   Its path ("File/Open")
   \param[in]     on       Flag: the menus above it are active

   The menus' items (MENU:); on FALSE: a menu above them greyed out, as
   they are then too

-  31.12.26 Original   By: CLAUDE
*/
static void print_menus(GtkWidget *shell, const char *prefix, int on)
{
   GList *l, *kids = gtk_container_get_children(GTK_CONTAINER(shell));
   for(l = kids; l; l = l->next)
      if(GTK_IS_MENU_ITEM(l->data) &&
         !GTK_IS_SEPARATOR_MENU_ITEM(l->data) &&
         !gtk_widget_get_no_show_all(l->data))  /* lx_menu_remove()    */
      {
         GtkWidget  *sub  =
            gtk_menu_item_get_submenu(GTK_MENU_ITEM(l->data));
         const char *t    =
            gtk_menu_item_get_label(GTK_MENU_ITEM(l->data));
         char       *path =
            g_strconcat(prefix, prefix[0] ? "/" : "", t, NULL);
         int         live = on && gtk_widget_is_sensitive(l->data);
         if(sub) print_menus(sub, path, live);
         else    printf("MENU: %s%s%s\n", path,
                        GTK_IS_CHECK_MENU_ITEM(l->data) ?
                        (gtk_check_menu_item_get_active(
                            GTK_CHECK_MENU_ITEM(l->data)) ?
                         " [x]" : " [ ]")
                        : "",
                        live ? "" : " (off)");
         g_free(path);
      }
   g_list_free(kids);
}

/************************************************************************/
/*>static int script_menu(const char *path)
   ----------------------------------------
*//**

   \param[in]     path     The item's path ("File/Open/MoG File")
   \return                 1 if there is such an item (chosen, unless it
                           is greyed out); 0 if there is not

   The script's "menu": chooses a menu item by its path.

-  31.12.26 Original   By: CLAUDE
*/
static int script_menu(const char *path)
{
   char     **parts = g_strsplit(path, "/", -1);
   GtkWidget *shell = menubar, *item = NULL;
   int        i;
   for(i = 0; parts[i] && shell; i++)
   {
      if(!(item = find_item(shell, parts[i]))) break;
      shell = gtk_menu_item_get_submenu(GTK_MENU_ITEM(item));
   }
   g_strfreev(parts);
   if(!item || shell) return(0);
   if(!gtk_widget_is_sensitive(item))
   {
      printf("MENU: %s is disabled\n", path);
      return(1);
   }
   gtk_menu_item_activate(GTK_MENU_ITEM(item));
   return(1);
}

/************************************************************************/
/*>static void waitShown(int ms)
   -----------------------------
*//**

   \param[in]     ms       How long (milliseconds)

   Handles GTK's events for that long: a menu opened, drawn.

-  31.12.26 Original   By: CLAUDE
*/
static void waitShown(int ms)
{
   gint64 end = g_get_monotonic_time() + (gint64)ms * 1000;

   while(g_get_monotonic_time() < end)
   {
      pump();
      g_usleep(10000);
   }
}

/************************************************************************/
/*>static void screenShot(GtkWidget *window, const char *file)
   -----------------------------------------------------------
*//**

   \param[in]     window   A window (a requester), shown
   \param[in]     file     The PNG file to write

   A picture of the window as the X server shows it (drawn by GTK as
   it would be for the user), once it has been drawn.

-  31.12.26 Original   By: CLAUDE
*/
static void screenShot(GtkWidget *window, const char *file)
{
   GdkWindow   *root = gdk_get_default_root_window();
   GdkRectangle frame;
   GdkPixbuf   *pixbuf;

   gtk_widget_show_all(window);
   gtk_window_present(GTK_WINDOW(window));
   waitShown(600);
   gdk_window_get_frame_extents(gtk_widget_get_window(window), &frame);
   pixbuf = gdk_pixbuf_get_from_window(root, frame.x, frame.y,
                                       frame.width, frame.height);
   if(pixbuf)
   {
      gdk_pixbuf_save(pixbuf, file, "png", NULL, NULL);
      g_object_unref(pixbuf);
   }
}

/************************************************************************/
/*>int LxShotDialog(void *dialog, const char *name)
   ------------------------------------------------
*//**

   \param[in]     dialog   One of GTK's own requesters (a GtkWidget),
                           made as MoGLi makes it, not run
   \param[in]     name     Its picture's name (the file name.png)
   \return                 1 if a script's "shots" wanted a picture of
                           it (taken); 0 if not. With dialog NULL, only
                           whether it would want one

   For a script with "shots": the requester a script answers without
   showing it (the file chooser, the colour chooser, a message, About,
   Print), shown and pictured. The caller destroys it.

-  31.12.26 Original   By: CLAUDE
*/
int LxShotDialog(void *dialog, const char *name)
{
   char *file, *base;

   if(!scripted || !shot_dir) return(0);
   if(!dialog) return(1);
   base = g_strdelimit(g_strdup(name), "/\n", '-');
   file = g_strdup_printf("%s/%s.png", shot_dir, base);
   screenShot(dialog, file);
   g_free(file);
   g_free(base);
   return(1);
}

/************************************************************************/
/*>static int menuShot(char *arg)
   ------------------------------
*//**

   \param[in,out] arg      "FILE PATH": the picture's file, and the
                           menu's path ("Display" or "Display/Labels")
   \return                 1 if there is such a menu; 0 if not

   The script's "menushot": opens the menu (each menu it is in too,
   its item selected), then writes a picture of the screen from the
   window's corner to the furthest menu's (the X server's own: the
   menus are windows of their own), and closes them.

-  31.12.26 Original   By: CLAUDE
*/
static int menuShot(char *arg)
{
   char       *path = arg + strcspn(arg, " "), **parts;
   GtkWidget  *shell = menubar, *item = NULL;
   GdkWindow  *root = gdk_get_default_root_window();
   GdkRectangle box, frame;
   GdkPixbuf  *pixbuf;
   int         i, right, bottom, ok = 1;

   if(*path) *path++ = '\0';
   parts = g_strsplit(path, "/", -1);
   gdk_window_get_frame_extents(gtk_widget_get_window(win), &box);
   right  = box.x + box.width;
   bottom = box.y + box.height;
   for(i = 0; parts[i] && ok; i++)
   {
      if(!shell || !(item = find_item(shell, parts[i])))
      {
         ok = 0;
         break;
      }
      gtk_menu_shell_select_item(GTK_MENU_SHELL(shell), item);
      shell = gtk_menu_item_get_submenu(GTK_MENU_ITEM(item));
      if(!shell)
      {
         ok = 0;
         break;
      }
      if(i == 0) gtk_menu_shell_select_first(GTK_MENU_SHELL(shell),
                                             FALSE);
      gtk_menu_shell_deselect(GTK_MENU_SHELL(shell));
      waitShown(400);
      gdk_window_get_frame_extents(
         gtk_widget_get_window(gtk_widget_get_toplevel(shell)), &frame);
      right  = MAX(right, frame.x + frame.width);
      bottom = MAX(bottom, frame.y + frame.height);
   }
   g_strfreev(parts);
   if(ok)
   {
      right  = MIN(right, gdk_window_get_width(root));
      bottom = MIN(bottom, gdk_window_get_height(root));
      pixbuf = gdk_pixbuf_get_from_window(root, box.x, box.y,
                                          right - box.x, bottom - box.y);
      if(pixbuf)
      {
         gdk_pixbuf_save(pixbuf, arg, "png", NULL, NULL);
         g_object_unref(pixbuf);
      }
   }
   gtk_menu_shell_deactivate(GTK_MENU_SHELL(menubar));
   waitShown(100);
   return(ok);
}

/************************************************************************/
/*>static void script_command(char *line)
   --------------------------------------
*//**

   \param[in,out] line     The command, and its arguments

   Runs one of the script's commands (MOG_GTK_SCRIPT; README.linux):
   menu, click, drag, key, file, dialog, png, wait, quit and the others.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 menushot   By: CLAUDE
-  01.01.27 command   By: CLAUDE
-  01.01.27 panel   By: CLAUDE
*/
static void script_command(char *line)
{
   char *arg = line + strcspn(line, " \t");
   char  cmd[16];
   int   a = 0, b = 0;
   g_strlcpy(cmd, line, MIN(sizeof(cmd), (size_t)(arg - line) + 1));
   while(*arg == ' ' || *arg == '\t') arg++;
   sscanf(arg, "%d %d", &a, &b);

   if(!strcmp(cmd, "menu"))
   {
      if(!script_menu(arg))
      {
         fprintf(stderr, "MoGLi script: no menu item %s\n", arg);
         exit(2);
      }
   }
   else if(!strcmp(cmd, "menushot"))
   {
      if(!menuShot(arg))
      {
         fprintf(stderr, "MoGLi script: no menu %s\n", arg);
         exit(2);
      }
   }
   else if(!strcmp(cmd, "menus"))
   {
      print_menus(menubar, "", TRUE);
      fflush(stdout);
   }
   else if(!strcmp(cmd, "file"))
   {
      g_free(pend_file);
      pend_file = g_strdup(arg);
   }
   else if(!strcmp(cmd, "answer"))
      g_queue_push_tail(&pend_answers,
                        GINT_TO_POINTER(!strcmp(arg, "ok")));
   else if(!strcmp(cmd, "dialog"))
      g_queue_push_tail(&pend_dialogs, GINT_TO_POINTER(
         !strcmp(arg, "ok") ? GTK_RESPONSE_OK :
         !strcmp(arg, "apply") ? LX_APPLY :
         isdigit((unsigned char)arg[0]) ? a : GTK_RESPONSE_CANCEL));
   else if(!strcmp(cmd, "image"))
      lx_image_save(arg);
   else if(!strcmp(cmd, "imageshot"))
      {
         if(img_win) shot(img_win, arg);
      }
   else if(!strcmp(cmd, "imageclick"))
      image_clicked();
   else if(!strcmp(cmd, "entry"))
      g_queue_push_tail(&pend_entries, g_strdup(arg));
   else if(!strcmp(cmd, "choice"))
      g_queue_push_tail(&pend_choices, g_strdup(arg));
   else if(!strcmp(cmd, "toggle"))
      g_queue_push_tail(&sPendToggles, g_strdup(arg));
   else if(!strcmp(cmd, "reset"))
      g_queue_push_tail(&sPendResets, GINT_TO_POINTER(atoi(arg) + 1));
   else if(!strcmp(cmd, "tab"))                   /* tab N (29.12.26)  */
      sPendTab = atoi(arg);
   else if(!strcmp(cmd, "check"))                 /* check ROW 0|1     */
      g_queue_push_tail(&sPendActions, g_strdup_printf("c %s", arg));
   else if(!strcmp(cmd, "action"))                /* action LABEL      */
   {
      g_queue_push_tail(&sPendActions,
                        g_strdup_printf("p %s%s%s", arg,
                                        pend_file ? "\t" : "",
                                        pend_file ? pend_file : ""));
      g_free(pend_file);
      pend_file = NULL;
   }
   else if(!strcmp(cmd, "activate"))              /* activate ROW      */
   {
      g_queue_push_tail(&sPendActions, g_strdup_printf("a %s", arg));
      g_queue_push_tail(&pend_dialogs, GINT_TO_POINTER(LX_ACTIVATE));
   }
   else if(!strcmp(cmd, "button"))
   {
      if(a < 0 || a >= npanel || busy || !on_gadget) return;
      held = 1;
      hold_count = b > 0 ? b : 1;
      busy++;
      on_gadget(panel_gadgets[a]);
      busy--;
      held = 0;
      hold_count = 0;
   }
   else if(!strcmp(cmd, "press") || !strcmp(cmd, "leave"))
   {
      GdkEvent  *e;
      GtkWidget *w;
      if(a < 0 || a >= npanel || !(w = panel_buttons[a]) ||
         !gtk_widget_get_window(w))
         return;
      if(!strcmp(cmd, "press"))
      {
         int k;
         mousePressed();                 /* as eventFilter() sees it   */
         for(k = 0; k < 2; k++)                 /* press, then release */
         {
            e = gdk_event_new(k ? GDK_BUTTON_RELEASE : GDK_BUTTON_PRESS);
            e->button.window = g_object_ref(gtk_widget_get_window(w));
            e->button.button = 1;
            e->button.x = e->button.y = 2;
            e->button.time = GDK_CURRENT_TIME;
            gdk_event_set_device(e, pointer_device());
            gtk_widget_event(w, e);
            gdk_event_free(e);
         }
      }
      else
      {
         e = gdk_event_new(GDK_LEAVE_NOTIFY);
         e->crossing.window = g_object_ref(gtk_widget_get_window(w));
         e->crossing.mode   = GDK_CROSSING_NORMAL;
         e->crossing.detail = GDK_NOTIFY_ANCESTOR;
         e->crossing.x      = e->crossing.y = -5;  /* off the button   */
         e->crossing.time   = GDK_CURRENT_TIME;
         gdk_event_set_device(e, pointer_device());
         gtk_widget_event(w, e);
         gdk_event_free(e);
      }
   }
   else if(!strcmp(cmd, "view"))
   {
      if(on_view_report) on_view_report();
      fflush(stdout);
   }
   else if(!strcmp(cmd, "command"))
   {
      if(!on_command || !on_command(arg))
      {
         fprintf(stderr, "MoGLi script: command not run: %s\n", arg);
         exit(2);
      }
   }
   else if(!strcmp(cmd, "status"))
   {
      printf("STATUS: %s\n", status_text ? status_text : "");
      fflush(stdout);
   }
   else if(!strcmp(cmd, "sensitive"))
   {
      int k;
      printf("SENSITIVE:");
      for(k = 0; k < npanel; k++)
         printf(" %d", panel_buttons[k] &&
                       gtk_widget_get_sensitive(panel_buttons[k]));
      printf("\n");
      fflush(stdout);
   }
   else if(!strcmp(cmd, "panel"))
   {
      int k;
      GtkWidget *scroll = gtk_widget_get_ancestor(panel,
                                    GTK_TYPE_SCROLLED_WINDOW);
      printf("PANEL:");
      for(k = 0; k < sNSections; k++)
         if(gtk_widget_get_visible(sSectionGrid[k]))
            printf(" %s", sSectionName[k]);
      /* taller than its room: it scrolls                              */
      if(scroll && gtk_widget_get_allocated_height(panel) >
                   gtk_widget_get_allocated_height(scroll))
         printf(" (scrolls)");
      printf("\n");
      fflush(stdout);
   }
   else if(!strcmp(cmd, "tooltips"))
   {
      int k;
      printf("TOOLTIPS:");
      for(k = 0; k < npanel; k++)
         printf(" %d", panel_buttons[k] &&
                       gtk_widget_get_has_tooltip(panel_buttons[k]));
      printf("\n");
      fflush(stdout);
   }
   else if(!strcmp(cmd, "click") || !strcmp(cmd, "rclick"))
   {
      /* pressed and let go without moving, as by the mouse (rclick:
         the right button; 31.12.26)
      */
      mousePressed();                    /* as eventFilter() sees it   */
      drag.button = cmd[0] == 'r' ? 3 : 1; drag.dragging = 0;
      drag.x0 = a; drag.y0 = b;
      drag_release();
   }
   else if(!strcmp(cmd, "drag"))
   {
      /* drag left|middle|right[+shift|+ctrl] DX DY: from the display's
         centre, in ten steps
      */
      char            but[32] = "";
      double          dx = 0, dy = 0, x0, y0;
      int             k;
      GdkModifierType st = 0;
      sscanf(arg, "%31s %lf %lf", but, &dx, &dy);
      if(strstr(but, "+shift")) st |= GDK_SHIFT_MASK;
      if(strstr(but, "+ctrl"))  st |= GDK_CONTROL_MASK;
      x0 = area ? gtk_widget_get_allocated_width(area) / 2.0 : 0;
      y0 = area ? gtk_widget_get_allocated_height(area) / 2.0 : 0;
      drag.button   = !strncmp(but, "right", 5)  ? 3 :
                      !strncmp(but, "middle", 6) ? 2 : 1;
      drag.dragging = 0;
      drag.x0 = x0; drag.y0 = y0;
      for(k = 1; k <= 10; k++)
      {
         drag_motion(x0 + dx * k / 10.0, y0 + dy * k / 10.0, st);
         drag_flush(0);
      }
      drag_release();
   }
   else if(!strcmp(cmd, "wheel"))
      wheel_zoom(a);                  /* wheel N: N notches, < 0 up    */
   else if(!strcmp(cmd, "resize"))
      gtk_window_resize(GTK_WINDOW(win), a, b);
   else if(!strcmp(cmd, "shot"))
      shot(win, arg);
   else if(!strcmp(cmd, "shots"))
   {
      g_free(shot_dir);
      shot_dir = g_strdup(arg);
   }
   else if(!strcmp(cmd, "png"))
      lx_save_png(arg);
   else if(!strcmp(cmd, "pngframe"))
   {
      g_free(frame_png);
      frame_png = g_strdup(arg);
   }
   else if(!strcmp(cmd, "close") && !strcmp(arg, "results"))
      LxResultsClose();
   else if(LxSeqScript(cmd, arg))           /* mog_seq.c's (30.12.26)  */
      ;
   else if(!strcmp(cmd, "close"))
      on_delete(win, NULL, NULL);
   else if(!strcmp(cmd, "results"))
      scriptResults();
   else if(!strcmp(cmd, "key"))
   {
      guint           k = 0;
      GdkModifierType m = 0;
      gtk_accelerator_parse(arg, &k, &m);
      if(!k || !gtk_accel_groups_activate(G_OBJECT(win), k, m))
      {
         fprintf(stderr, "MoGLi script: no shortcut %s\n", arg);
         exit(2);
      }
   }
   else if(!strcmp(cmd, "quit"))
      exit(a);
   else if(strcmp(cmd, "wait") && line[0] != '#' && line[0])
   {
      fprintf(stderr, "MoGLi script: unknown command %s\n", line);
      exit(2);
   }
}

/************************************************************************/
/*>static gboolean script_step(gpointer data)
   ------------------------------------------
*//**

   \param[in]     data     Unused
   \return                 G_SOURCE_CONTINUE while there are commands to
                           come

   One command per call. The next is queued before this one runs, so that
   it can run inside it: a click while MoGLi waits for one. Otherwise
   commands wait for the one before to finish, and for anything else
   MoGLi is busy with: the file named on the command line, read once the
   window is up, would otherwise refuse the menus that come while it is
   read, and be cut short by a quit (leaving its temporary file).

-  31.12.26 Original   By: CLAUDE
*/
static gboolean script_step(gpointer data)
{
   char *line;
   int   ms = 10;
   (void)data;
   line = g_queue_peek_head(&script);    /* a key (after a wait) ...   */
   if((script_running || busy) && !waiting &&
      !(sMacroRunning && line && (!strncmp(line, "key ", 4) ||
                                  !strncmp(line, "wait", 4))))
      return(G_SOURCE_CONTINUE);   /* ... reaches a running macro      */
   if(!(line = g_queue_pop_head(&script)))
   {
      if(!script_running) exit(0);     /* the end: as "quit 0"         */
      return(G_SOURCE_CONTINUE);
   }
   if(!strncmp(line, "wait", 4)) ms = MAX(10, atoi(line + 4));
   g_timeout_add(ms, script_step, NULL);
   script_running++;
   script_command(line);
   script_running--;
   g_free(line);
   return(G_SOURCE_REMOVE);
}

/************************************************************************/
/*>static void script_start(const char *file)
   ------------------------------------------
*//**

   \param[in]     file     The script's file

   Reads the script (MOG_GTK_SCRIPT): its commands, one a line (blank
   lines and # comments left out), run once there is a window
   (script_go()). Exits if it cannot be read.

-  31.12.26 Original   By: CLAUDE
*/
static void script_start(const char *file)
{
   char  *text = NULL, **lines;
   int    i;
   if(!g_file_get_contents(file, &text, NULL, NULL))
   {
      fprintf(stderr, "MoGLi: cannot read script %s\n", file);
      exit(2);
   }
   lines = g_strsplit(text, "\n", -1);
   for(i = 0; lines[i]; i++)
   {
      g_strstrip(lines[i]);
      if(lines[i][0] && lines[i][0] != '#')
         g_queue_push_tail(&script, g_strdup(lines[i]));
   }
   g_strfreev(lines);
   g_free(text);
   scripted = 1;
}

/************************************************************************/
/*>static void script_go(void)
   ---------------------------
*//**

   The script runs from the main loop once there is a window to drive
   (lx_show, lx_main, lx_image_wait). Until then (Convert's and
   UnConvert's dialogs) each dialog runs it to the line answering it.

-  31.12.26 Original   By: CLAUDE
*/
static void script_go(void)
{
   if(scripted && !script_live)
   {
      script_live = 1;
      g_timeout_add(50, script_step, NULL);
   }
}

/************************************************************************/
/*>static void script_until_answer(void)
   -------------------------------------
*//**

   Runs the script's commands until one answers the dialog that is open;
   exits if there are none left.

-  31.12.26 Original   By: CLAUDE
*/
static void script_until_answer(void)
{
   char *line;
   while(!script_live && g_queue_is_empty(&pend_dialogs) &&
         (line = g_queue_pop_head(&script)) != NULL)
   {
      script_command(line);
      g_free(line);
   }
   if(!script_live && g_queue_is_empty(&script) &&
      g_queue_is_empty(&pend_dialogs))
      exit(0);                         /* the end: as "quit 0"         */
}

/************************************************************************/
/*>static void shot(GtkWidget *w, const char *file)
   ------------------------------------------------
*//**

   \param[in]     w        The window
   \param[in]     file     The PNG file's name

   A picture of a window, as GTK draws it

-  31.12.26 Original   By: CLAUDE
*/
static void shot(GtkWidget *w, const char *file)
{
   cairo_surface_t *s;
   cairo_t         *cr;
   int              W, H;
   pump();
   W = gtk_widget_get_allocated_width(w);
   H = gtk_widget_get_allocated_height(w);
   if(W <= 1 || H <= 1)
   {
      GtkRequisition nat;
      gtk_widget_get_preferred_size(w, NULL, &nat);
      W = nat.width; H = nat.height;
   }
   s  = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
   cr = cairo_create(s);
   gtk_widget_draw(w, cr);
   cairo_destroy(cr);
   cairo_surface_write_to_png(s, file);
   cairo_surface_destroy(s);
}
