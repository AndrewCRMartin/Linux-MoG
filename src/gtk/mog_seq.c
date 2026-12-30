/************************************************************************/
/**

   Program:    MoGLi
   \file       mog_seq.c

   \version    V1.2.0
   \date       31.12.26
   \brief      Display > Window > Sequence's window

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
   The sequence window: each protein chain shown is a row of its
   residues' 1-letter codes, N- to C-terminus, with the chain's name at
   the left (which stays there as the rows scroll) and, above the row,
   a tick and the number of each residue numbered 10, 20, ... (its
   residue number, as read: none where a number is missing), and a
   tick with no number over each residue with an insertion code (82A,
   82B, ...). The rows scroll both ways
   when they do not fit. A residue's tooltip is its label; a click on
   it labels it in the display. At the top, Motif Search: the residues
   of each run matching what is typed (any case) are highlighted as it
   is typed, Label labels them all and Colour colours them all (a
   colour chosen from the colour chooser). A right click on a residue
   highlighted offers Label and Colour for the match it is in alone
   (the first, where matches overlap).

   It knows nothing of MoGLi's atoms: MoGLi gives it the rows
   (LxSeqSet()) and says, by row and residue index, what a tooltip
   says and how residues are labelled (LXSEQCALLS: sequence.c).

**************************************************************************

   Usage:
   ======
   LxSeqOpen() opens it (or brings it to the front), LxSeqClose()
   closes it, LxSeqSet() gives it its rows; LxSeqScript() runs the test
   scripts' commands for it (mog_gtk.c's script_command()).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    30.12.26 Original   By: CLAUDE
-  V1.1.0    31.12.26 Colour, and a match's own Label and Colour by a
                      right click   By: CLAUDE
-  V1.2.0    31.12.26 Tall enough for two rows at first; a tick, with
                      no number, over each residue with an insertion
                      code   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>
#include "mog_gtk.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_SEQ_PAD      6           /* pixels around the rows          */
#define LX_SEQ_TICK     4           /* a tick's length                 */
#define LX_SEQ_GAP      6           /* between rows                    */
#define LX_SEQ_MOTIF    12          /* the motif box's width (chars)   */
#define LX_SEQ_FONT     "Monospace 10"
#define LX_SEQ_NUMFONT  "Sans 7"

/************************************************************************/
/* Globals
*/
/* A row, as LxSeqSet() was given it, which residues the motif
   matches (lit) and, for each, where the first match it is in starts
   (start; -1: none)
*/
typedef struct
{
   char  *name, *code, *insert, *ss;
   int   *resnum, *start;
   guint8 *lit;
   int    nres;
}  SEQROW;

static GtkWidget  *sSeqWin    = NULL,     /* the window                */
                  *sSeqArea   = NULL,     /* the rows' drawing area    */
                  *sSeqScroll = NULL,     /* its scrolled window       */
                  *sSeqEntry  = NULL,     /* Motif Search              */
                  *sSeqLabel  = NULL,     /* Label                     */
                  *sSeqColour = NULL,     /* Colour                    */
                  *sSeqMenu   = NULL;     /* a match's popup menu      */
static LXSEQCALLS  sSeqCalls;
static SEQROW     *sSeqRows   = NULL;
static int         sSeqNRows  = 0,
                   sMotifLength = 0,      /* the motif's letters       */
                   sMotifColour = LX_RGB | 0xFFFF00, /* Colour's last  */
                   sMenuRow   = -1,       /* the popup menu's match:   */
                   sMenuStart = -1;       /* its row and first residue */
/* The layout (seqMeasure()): a letter's cell width, the numbers' and
   letters' heights, a row's height and the names' column's width
*/
static int         sCellWidth = 10,
                   sNumHeight = 9,
                   sLetterHeight = 16,
                   sRowHeight = 36,
                   sNameWidth = 30;

/************************************************************************/
/* Prototypes
*/
static void     freeRows(void);
static void     seqMeasure(void);
static void     seqSize(void);
static void     findMotif(void);
static int      seqHit(double x, double y, int *row, int *res);
static void     drawTick(cairo_t *cr, PangoLayout *numbers,
                         const SEQROW *seq, int i, double middle,
                         double top);
static int      initialHeight(GtkWidget *bar);
static void     drawText(cairo_t *cr, PangoLayout *layout,
                         const char *text, double x, double y,
                         int centred);
static void     drawRow(cairo_t *cr, PangoLayout *letters,
                        PangoLayout *numbers, int row, double left,
                        double right);
static void     drawNames(cairo_t *cr, PangoLayout *letters,
                          double left, double top, double bottom);
static gboolean seqDraw(GtkWidget *widget, cairo_t *cr, gpointer data);
static gboolean seqTip(GtkWidget *widget, gint x, gint y,
                       gboolean keyboard, GtkTooltip *tooltip,
                       gpointer data);
static gboolean seqPress(GtkWidget *widget, GdkEventButton *event,
                         gpointer data);
static void     labelResidue(int row, int res);
static void     motifChanged(GtkEditable *editable, gpointer data);
static int      collectLit(int **rows, int **residues);
static void     labelClicked(GtkButton *button, gpointer data);
static int      chooseColour(void);
static void     colourResidues(const int *rows, const int *residues,
                               int n);
static void     colourClicked(GtkButton *button, gpointer data);
static int      matchFor(int row, int res);
static void     matchResidues(int **rows, int **residues);
static void     matchLabel(GtkMenuItem *item, gpointer data);
static void     matchColour(GtkMenuItem *item, gpointer data);
static GtkWidget *matchMenu(void);
static void     scrolled(GtkAdjustment *adjustment, gpointer data);
static void     forgetWindow(void);
static gboolean seqClosed(GtkWidget *widget, GdkEvent *event,
                          gpointer data);
static GtkWidget *motifBar(void);
static void     seqPump(void);
static void     scriptReport(void);
static void     scriptPicture(const char *file);
static int      scriptResidue(const char *arg, int *row, int *res);
static void     scriptMenu(const char *arg);

/************************************************************************/
/*>static void freeRows(void)
   --------------------------
*//**

   The rows (sSeqRows) freed: none.

-  30.12.26 Original   By: CLAUDE
*/
static void freeRows(void)
{
   int i;

   for(i = 0; i < sSeqNRows; i++)
   {
      g_free(sSeqRows[i].name);
      g_free(sSeqRows[i].code);
      g_free(sSeqRows[i].insert);
      g_free(sSeqRows[i].ss);
      g_free(sSeqRows[i].resnum);
      g_free(sSeqRows[i].start);
      g_free(sSeqRows[i].lit);
   }
   g_free(sSeqRows);
   sSeqRows  = NULL;
   sSeqNRows = 0;
}

/************************************************************************/
/*>static void seqMeasure(void)
   ----------------------------
*//**

   The layout from the fonts: a letter's cell (LX_SEQ_FONT's widest
   letter, W, and a pixel more), the numbers' height (LX_SEQ_NUMFONT),
   a row's height (numbers, tick, letters and a gap) and the names'
   column, as wide as the widest name.

-  30.12.26 Original   By: CLAUDE
*/
static void seqMeasure(void)
{
   PangoLayout          *layout;
   PangoFontDescription *font;
   int                   width, height, i;

   layout = gtk_widget_create_pango_layout(sSeqArea, "W");
   font   = pango_font_description_from_string(LX_SEQ_FONT);
   pango_layout_set_font_description(layout, font);
   pango_layout_get_pixel_size(layout, &width, &height);
   sCellWidth    = width + 1;
   sLetterHeight = height;
   sNameWidth    = 2 * width;
   for(i = 0; i < sSeqNRows; i++)
   {
      pango_layout_set_text(layout, sSeqRows[i].name, -1);
      pango_layout_get_pixel_size(layout, &width, &height);
      if(width + 2 * LX_SEQ_PAD > sNameWidth)
         sNameWidth = width + 2 * LX_SEQ_PAD;
   }
   pango_font_description_free(font);
   font = pango_font_description_from_string(LX_SEQ_NUMFONT);
   pango_layout_set_font_description(layout, font);
   pango_layout_set_text(layout, "0123456789", -1);
   pango_layout_get_pixel_size(layout, &width, &sNumHeight);
   pango_font_description_free(font);
   g_object_unref(layout);
   sRowHeight = sNumHeight + LX_SEQ_TICK + sLetterHeight + LX_SEQ_GAP;
}

/************************************************************************/
/*>static void seqSize(void)
   -------------------------
*//**

   The drawing area as big as the rows (the longest, all of them), so
   that the scrolled window scrolls it as needed.

-  30.12.26 Original   By: CLAUDE
*/
static void seqSize(void)
{
   int i, longest = 0;

   for(i = 0; i < sSeqNRows; i++)
      if(sSeqRows[i].nres > longest) longest = sSeqRows[i].nres;
   gtk_widget_set_size_request(sSeqArea,
                               sNameWidth + longest * sCellWidth +
                               2 * LX_SEQ_PAD,
                               LX_SEQ_PAD + sSeqNRows * sRowHeight);
}

/************************************************************************/
/*>static void findMotif(void)
   ---------------------------
*//**

   Each row's residues lit where a run of them matches the motif typed
   (any case), each with where the first match it is in starts; none
   lit if nothing is typed.

-  30.12.26 Original   By: CLAUDE
-  31.12.26 Where each match starts, and the motif's length
*/
static void findMotif(void)
{
   const char *motif = sSeqEntry
                       ? gtk_entry_get_text(GTK_ENTRY(sSeqEntry)) : "";
   int         length = (int)strlen(motif), i, start, k;

   sMotifLength = length;
   for(i = 0; i < sSeqNRows; i++)
   {
      SEQROW *row = &sSeqRows[i];

      memset(row->lit, 0, (size_t)(row->nres > 0 ? row->nres : 1));
      for(k = 0; k < row->nres; k++) row->start[k] = -1;
      if(length == 0) continue;
      for(start = 0; start + length <= row->nres; start++)
      {
         for(k = 0; k < length; k++)
         {
            if(g_ascii_toupper(row->code[start + k]) !=
               g_ascii_toupper(motif[k]))
               break;
         }
         if(k < length) continue;
         memset(row->lit + start, 1, (size_t)length);
         for(k = start; k < start + length; k++)
            if(row->start[k] < 0) row->start[k] = start;
      }
   }
}

/************************************************************************/
/*>static int seqHit(double x, double y, int *row, int *res)
   ---------------------------------------------------------
*//**

   \param[in]     x        A point in the drawing area
   \param[in]     y
   \param[out]    row      The row there
   \param[out]    res      The residue (its index in the row)
   \return                 TRUE if it is on a residue (not on the
                           names, which stay at the left)

-  30.12.26 Original   By: CLAUDE
*/
static int seqHit(double x, double y, int *row, int *res)
{
   GtkScrolledWindow *scroll = GTK_SCROLLED_WINDOW(sSeqScroll);
   double             left   = gtk_adjustment_get_value(
                                  gtk_scrolled_window_get_hadjustment(
                                     scroll));

   if(x < left + sNameWidth || y < LX_SEQ_PAD) return(FALSE);
   *row = (int)((y - LX_SEQ_PAD) / sRowHeight);
   if(*row >= sSeqNRows) return(FALSE);
   x -= sNameWidth + LX_SEQ_PAD;
   if(x < 0.0) return(FALSE);
   *res = (int)(x / sCellWidth);
   return(*res < sSeqRows[*row].nres);
}

/************************************************************************/
/*>static void drawText(cairo_t *cr, PangoLayout *layout,
                        const char *text, double x, double y,
                        int centred)
   ---------------------------------------------------------
*//**

   \param[in,out] cr       The drawing area's Cairo context
   \param[in,out] layout   A layout in the font wanted
   \param[in]     text     The text
   \param[in]     x        Its left (or, if centred, its middle)
   \param[in]     y        Its top
   \param[in]     centred  TRUE: x is its middle

-  30.12.26 Original   By: CLAUDE
*/
static void drawText(cairo_t *cr, PangoLayout *layout, const char *text,
                     double x, double y, int centred)
{
   int width, height;

   pango_layout_set_text(layout, text, -1);
   pango_layout_get_pixel_size(layout, &width, &height);
   cairo_move_to(cr, centred ? x - width / 2.0 : x, y);
   pango_cairo_show_layout(cr, layout);
}

/************************************************************************/
/*>static void drawRow(cairo_t *cr, PangoLayout *letters,
                       PangoLayout *numbers, int row, double left,
                       double right)
   ---------------------------------------------------------------
*//**

   \param[in,out] cr       The drawing area's Cairo context
   \param[in,out] letters  A layout in LX_SEQ_FONT
   \param[in,out] numbers  A layout in LX_SEQ_NUMFONT
   \param[in]     row      The row (index into sSeqRows)
   \param[in]     left     The left of what is to be drawn
   \param[in]     right    Its right

   The row's residues between left and right: their ticks (drawTick())
   above, then each letter, on yellow where it is lit.

-  30.12.26 Original   By: CLAUDE
-  31.12.26 Ticks by drawTick()
*/
static void drawRow(cairo_t *cr, PangoLayout *letters,
                    PangoLayout *numbers, int row, double left,
                    double right)
{
   const SEQROW *seq   = &sSeqRows[row];
   double        top   = LX_SEQ_PAD + row * sRowHeight,
                 base  = sNameWidth + LX_SEQ_PAD,
                 lineY = top + sNumHeight + LX_SEQ_TICK;
   int           first = (int)((left - base) / sCellWidth) - 2,
                 last  = (int)((right - base) / sCellWidth) + 2, i;
   char          text[16];

   if(first < 0) first = 0;
   if(last >= seq->nres) last = seq->nres - 1;
   for(i = first; i <= last; i++)
   {
      double middle = base + (i + 0.5) * sCellWidth;

      if(seq->lit[i])
      {
         cairo_set_source_rgb(cr, 1.0, 0.85, 0.3);
         cairo_rectangle(cr, base + i * sCellWidth, lineY, sCellWidth,
                         sLetterHeight);
         cairo_fill(cr);
      }
      cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
      text[0] = seq->code[i];
      text[1] = '\0';
      drawText(cr, letters, text, middle, lineY, TRUE);
      drawTick(cr, numbers, seq, i, middle, top);
   }
}

/************************************************************************/
/*>static void drawTick(cairo_t *cr, PangoLayout *numbers,
                        const SEQROW *seq, int i, double middle,
                        double top)
   ---------------------------------------------------------------
*//**

   \param[in,out] cr       The drawing area's Cairo context
   \param[in,out] numbers  A layout in LX_SEQ_NUMFONT
   \param[in]     seq      A row
   \param[in]     i        A residue in it
   \param[in]     middle   The residue's middle (x)
   \param[in]     top      The row's top

   The residue's tick, and its number above, if its number ends in 0;
   a tick alone if it has an insertion code (82A); else nothing.

-  30.12.26 Original (drawRow()'s)   By: CLAUDE
-  31.12.26 Taken out of drawRow(); a tick alone for an insertion code
*/
static void drawTick(cairo_t *cr, PangoLayout *numbers,
                     const SEQROW *seq, int i, double middle,
                     double top)
{
   double tick = top + sNumHeight;
   char   text[16];

   if(seq->insert[i] == ' ' && seq->resnum[i] % 10 != 0) return;
   cairo_set_source_rgb(cr, 0.4, 0.4, 0.4);
   cairo_move_to(cr, middle, tick);
   cairo_line_to(cr, middle, tick + LX_SEQ_TICK - 1);
   cairo_set_line_width(cr, 1.0);
   cairo_stroke(cr);
   if(seq->insert[i] != ' ') return;
   snprintf(text, sizeof(text), "%d", seq->resnum[i]);
   drawText(cr, numbers, text, middle, top, TRUE);
}

/************************************************************************/
/*>static void drawNames(cairo_t *cr, PangoLayout *letters, double left,
                         double top, double bottom)
   ----------------------------------------------------------------------
*//**

   \param[in,out] cr       The drawing area's Cairo context
   \param[in,out] letters  A layout in LX_SEQ_FONT
   \param[in]     left     Where the names' column is now (the view's
                           left, as it is scrolled)
   \param[in]     top      The top of what is to be drawn
   \param[in]     bottom   Its bottom

   The names' column, grey, over the rows: each row's name by its
   letters.

-  30.12.26 Original   By: CLAUDE
*/
static void drawNames(cairo_t *cr, PangoLayout *letters, double left,
                      double top, double bottom)
{
   int i;

   cairo_set_source_rgb(cr, 0.9, 0.9, 0.9);
   cairo_rectangle(cr, left, top, sNameWidth, bottom - top);
   cairo_fill(cr);
   cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
   for(i = 0; i < sSeqNRows; i++)
   {
      double y = LX_SEQ_PAD + i * sRowHeight + sNumHeight + LX_SEQ_TICK;

      if(y + sLetterHeight < top || y > bottom) continue;
      drawText(cr, letters, sSeqRows[i].name, left + LX_SEQ_PAD, y,
               FALSE);
   }
}

/************************************************************************/
/*>static gboolean seqDraw(GtkWidget *widget, cairo_t *cr,
                           gpointer data)
   -------------------------------------------------------
*//**

   \param[in]     widget   The drawing area
   \param[in,out] cr       Its Cairo context
   \param[in]     data     Unused
   \return                 TRUE: drawn

   The rows on white (those in what is to be drawn), and the names'
   column at the view's left.

-  30.12.26 Original   By: CLAUDE
*/
static gboolean seqDraw(GtkWidget *widget, cairo_t *cr, gpointer data)
{
   GtkAdjustment        *across = gtk_scrolled_window_get_hadjustment(
                                     GTK_SCROLLED_WINDOW(sSeqScroll));
   PangoLayout          *letters, *numbers;
   PangoFontDescription *font;
   double                left, top, right, bottom;
   int                   i;

   (void)data;
   cairo_clip_extents(cr, &left, &top, &right, &bottom);
   cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
   cairo_paint(cr);
   letters = gtk_widget_create_pango_layout(widget, NULL);
   font    = pango_font_description_from_string(LX_SEQ_FONT);
   pango_layout_set_font_description(letters, font);
   pango_font_description_free(font);
   numbers = gtk_widget_create_pango_layout(widget, NULL);
   font    = pango_font_description_from_string(LX_SEQ_NUMFONT);
   pango_layout_set_font_description(numbers, font);
   pango_font_description_free(font);
   for(i = 0; i < sSeqNRows; i++)
   {
      double rowTop = LX_SEQ_PAD + i * sRowHeight;

      if(rowTop + sRowHeight < top || rowTop > bottom) continue;
      drawRow(cr, letters, numbers, i, left, right);
   }
   drawNames(cr, letters, gtk_adjustment_get_value(across), top,
             bottom);
   g_object_unref(letters);
   g_object_unref(numbers);
   return(TRUE);
}

/************************************************************************/
/*>static gboolean seqTip(GtkWidget *widget, gint x, gint y,
                          gboolean keyboard, GtkTooltip *tooltip,
                          gpointer data)
   ----------------------------------------------------------------
*//**

   \param[in]     widget   The drawing area (unused)
   \param[in]     x        The pointer, in it
   \param[in]     y
   \param[in]     keyboard Unused
   \param[in,out] tooltip  The tooltip
   \param[in]     data     Unused
   \return                 TRUE (a tooltip) over a residue

   Its label (LXSEQCALLS' tip()), as the residue's tooltip.

-  30.12.26 Original   By: CLAUDE
*/
static gboolean seqTip(GtkWidget *widget, gint x, gint y,
                       gboolean keyboard, GtkTooltip *tooltip,
                       gpointer data)
{
   char text[64];
   int  row, res;

   (void)widget; (void)keyboard; (void)data;
   if(!sSeqCalls.tip || !seqHit(x, y, &row, &res)) return(FALSE);
   sSeqCalls.tip(row, res, text, sizeof(text));
   gtk_tooltip_set_text(tooltip, text);
   return(TRUE);
}

/************************************************************************/
/*>static void labelResidue(int row, int res)
   ------------------------------------------
*//**

   \param[in]     row      A row (index into sSeqRows)
   \param[in]     res      A residue in it

   The residue labelled in the display (LXSEQCALLS' label()); not
   while MoGLi is busy (LxBusy()).

-  30.12.26 Original   By: CLAUDE
*/
static void labelResidue(int row, int res)
{
   if(sSeqCalls.label && !LxBusy()) sSeqCalls.label(&row, &res, 1);
}

/************************************************************************/
/*>static gboolean seqPress(GtkWidget *widget, GdkEventButton *event,
                            gpointer data)
   ------------------------------------------------------------------
*//**

   \param[in]     widget   The drawing area (unused)
   \param[in]     event    The press
   \param[in]     data     Unused
   \return                 TRUE if it was on a residue

   A left click on a residue labels it in the display; a right click
   on one highlighted pops up the menu of the match it is in (Label,
   Colour).

-  30.12.26 Original   By: CLAUDE
-  31.12.26 A right click: the match's menu
*/
static gboolean seqPress(GtkWidget *widget, GdkEventButton *event,
                         gpointer data)
{
   int row, res;

   (void)widget; (void)data;
   if(event->type != GDK_BUTTON_PRESS ||
      !seqHit(event->x, event->y, &row, &res))
   {
      return(FALSE);
   }
   if(event->button == 1)
   {
      labelResidue(row, res);
   }
   else if(event->button == 3)
   {
      if(!matchFor(row, res)) return(FALSE);
      gtk_menu_popup_at_pointer(GTK_MENU(sSeqMenu), (GdkEvent *)event);
   }
   else
   {
      return(FALSE);
   }
   return(TRUE);
}

/************************************************************************/
/*>static void motifChanged(GtkEditable *editable, gpointer data)
   --------------------------------------------------------------
*//**

   \param[in]     editable Motif Search (unused)
   \param[in]     data     Unused

   Each letter typed (or taken away): the matches found and drawn.

-  30.12.26 Original   By: CLAUDE
*/
static void motifChanged(GtkEditable *editable, gpointer data)
{
   (void)editable; (void)data;
   findMotif();
   if(sSeqArea) gtk_widget_queue_draw(sSeqArea);
}

/************************************************************************/
/*>static int collectLit(int **rows, int **residues)
   -------------------------------------------------
*//**

   \param[out]    rows     Each residue lit's row (g_free() it)
   \param[out]    residues Its index in the row (g_free() it)
   \return                 How many residues are lit

   The residues lit, listed (MoGLi may give the window its rows again
   while they are labelled or coloured).

-  30.12.26 Original (labelClicked()'s)   By: CLAUDE
-  31.12.26 Taken out of labelClicked() for colourClicked() too
*/
static int collectLit(int **rows, int **residues)
{
   int n = 0, total = 1, i, k;

   for(i = 0; i < sSeqNRows; i++) total += sSeqRows[i].nres;
   *rows     = g_new(int, total);
   *residues = g_new(int, total);
   for(i = 0; i < sSeqNRows; i++)
   {
      for(k = 0; k < sSeqRows[i].nres; k++)
      {
         if(!sSeqRows[i].lit[k]) continue;
         (*rows)[n]       = i;
         (*residues)[n++] = k;
      }
   }
   return(n);
}

/************************************************************************/
/*>static void labelClicked(GtkButton *button, gpointer data)
   ----------------------------------------------------------
*//**

   \param[in]     button   Label (unused)
   \param[in]     data     Unused

   Every residue lit labelled in the display, at once (LXSEQCALLS'
   label()); not while MoGLi is busy (LxBusy()).

-  30.12.26 Original   By: CLAUDE
-  31.12.26 By collectLit()
*/
static void labelClicked(GtkButton *button, gpointer data)
{
   int *rows, *residues, n;

   (void)button; (void)data;
   if(!sSeqCalls.label || LxBusy()) return;
   n = collectLit(&rows, &residues);
   if(n > 0) sSeqCalls.label(rows, residues, n);
   g_free(rows);
   g_free(residues);
}

/************************************************************************/
/*>static int chooseColour(void)
   -----------------------------
*//**

   \return                 TRUE if a colour was chosen (sMotifColour),
                           FALSE if the chooser was cancelled

   The colour chooser, "Motif Colour", starting at the colour last
   chosen (yellow at first).

-  31.12.26 Original   By: CLAUDE
*/
static int chooseColour(void)
{
   int colour = sMotifColour;

   if(!lx_choose_colour("Motif Colour", &colour)) return(FALSE);
   sMotifColour = colour;
   return(TRUE);
}

/************************************************************************/
/*>static void colourResidues(const int *rows, const int *residues,
                              int n)
   ----------------------------------------------------------------
*//**

   \param[in]     rows     Residues' rows
   \param[in]     residues Their indices in the rows
   \param[in]     n        How many

   A colour chosen (chooseColour()), the residues coloured in it in
   the display (LXSEQCALLS' colour()); nothing while MoGLi is busy
   (LxBusy()).

-  31.12.26 Original   By: CLAUDE
*/
static void colourResidues(const int *rows, const int *residues, int n)
{
   if(!sSeqCalls.colour || n <= 0 || LxBusy()) return;
   if(chooseColour()) sSeqCalls.colour(rows, residues, n, sMotifColour);
}

/************************************************************************/
/*>static void colourClicked(GtkButton *button, gpointer data)
   -----------------------------------------------------------
*//**

   \param[in]     button   Colour (unused)
   \param[in]     data     Unused

   Every residue lit coloured in a colour chosen.

-  31.12.26 Original   By: CLAUDE
*/
static void colourClicked(GtkButton *button, gpointer data)
{
   int *rows, *residues, n;

   (void)button; (void)data;
   n = collectLit(&rows, &residues);
   colourResidues(rows, residues, n);
   g_free(rows);
   g_free(residues);
}

/************************************************************************/
/*>static int matchFor(int row, int res)
   -------------------------------------
*//**

   \param[in]     row      A row (index into sSeqRows)
   \param[in]     res      A residue in it
   \return                 TRUE if the residue is lit

   The popup menu's match (sMenuRow, sMenuStart): the first that the
   residue is in.

-  31.12.26 Original   By: CLAUDE
*/
static int matchFor(int row, int res)
{
   if(row < 0 || row >= sSeqNRows || res < 0 ||
      res >= sSeqRows[row].nres || sSeqRows[row].start[res] < 0)
   {
      return(FALSE);
   }
   sMenuRow   = row;
   sMenuStart = sSeqRows[row].start[res];
   return(TRUE);
}

/************************************************************************/
/*>static void matchResidues(int **rows, int **residues)
   -----------------------------------------------------
*//**

   \param[out]    rows     The popup menu's match's residues' row,
                           sMotifLength of them (g_free() it)
   \param[out]    residues Their indices in it (g_free() it)

-  31.12.26 Original   By: CLAUDE
*/
static void matchResidues(int **rows, int **residues)
{
   int k;

   *rows     = g_new(int, sMotifLength > 0 ? sMotifLength : 1);
   *residues = g_new(int, sMotifLength > 0 ? sMotifLength : 1);
   for(k = 0; k < sMotifLength; k++)
   {
      (*rows)[k]     = sMenuRow;
      (*residues)[k] = sMenuStart + k;
   }
}

/************************************************************************/
/*>static void matchLabel(GtkMenuItem *item, gpointer data)
   --------------------------------------------------------
*//**

   \param[in]     item     The popup menu's Label (unused)
   \param[in]     data     Unused

   The match's residues labelled in the display; not while MoGLi is
   busy (LxBusy()).

-  31.12.26 Original   By: CLAUDE
*/
static void matchLabel(GtkMenuItem *item, gpointer data)
{
   int *rows, *residues;

   (void)item; (void)data;
   if(sMenuRow < 0 || !sSeqCalls.label || LxBusy()) return;
   matchResidues(&rows, &residues);
   sSeqCalls.label(rows, residues, sMotifLength);
   g_free(rows);
   g_free(residues);
}

/************************************************************************/
/*>static void matchColour(GtkMenuItem *item, gpointer data)
   ---------------------------------------------------------
*//**

   \param[in]     item     The popup menu's Colour (unused)
   \param[in]     data     Unused

   The match's residues coloured in a colour chosen.

-  31.12.26 Original   By: CLAUDE
*/
static void matchColour(GtkMenuItem *item, gpointer data)
{
   int *rows, *residues;

   (void)item; (void)data;
   if(sMenuRow < 0) return;
   matchResidues(&rows, &residues);
   colourResidues(rows, residues, sMotifLength);
   g_free(rows);
   g_free(residues);
}

/************************************************************************/
/*>static GtkWidget *matchMenu(void)
   ---------------------------------
*//**

   \return                 The popup menu of a match (a right click on
                           a residue highlighted): Label, Colour...

-  31.12.26 Original   By: CLAUDE
*/
static GtkWidget *matchMenu(void)
{
   GtkWidget *menu   = gtk_menu_new(),
             *label  = gtk_menu_item_new_with_label("Label"),
             *colour =
                gtk_menu_item_new_with_label("Colour\xe2\x80\xa6");

   g_signal_connect(label, "activate", G_CALLBACK(matchLabel), NULL);
   g_signal_connect(colour, "activate", G_CALLBACK(matchColour), NULL);
   gtk_menu_shell_append(GTK_MENU_SHELL(menu), label);
   gtk_menu_shell_append(GTK_MENU_SHELL(menu), colour);
   gtk_widget_show_all(menu);
   return(menu);
}

/************************************************************************/
/*>static void scrolled(GtkAdjustment *adjustment, gpointer data)
   --------------------------------------------------------------
*//**

   \param[in]     adjustment The horizontal scroll bar's (unused)
   \param[in]     data       Unused

   Scrolled across: all drawn again, so that the names stay at the
   left.

-  30.12.26 Original   By: CLAUDE
*/
static void scrolled(GtkAdjustment *adjustment, gpointer data)
{
   (void)adjustment; (void)data;
   if(sSeqArea) gtk_widget_queue_draw(sSeqArea);
}

/************************************************************************/
/*>static void forgetWindow(void)
   ------------------------------
*//**

   The window gone: no widgets, no rows.

-  30.12.26 Original   By: CLAUDE
*/
static void forgetWindow(void)
{
   sSeqWin = sSeqArea = sSeqScroll = sSeqEntry = sSeqLabel = NULL;
   sSeqColour = sSeqMenu = NULL;
   sMenuRow   = sMenuStart = -1;
   freeRows();
}

/************************************************************************/
/*>static gboolean seqClosed(GtkWidget *widget, GdkEvent *event,
                             gpointer data)
   -------------------------------------------------------------
*//**

   \param[in]     widget   The window (unused)
   \param[in]     event    Unused
   \param[in]     data     Unused
   \return                 FALSE: the window goes

   Its close button: MoGLi is told (LXSEQCALLS' closed(): Display >
   Window > Sequence unticked).

-  30.12.26 Original   By: CLAUDE
*/
static gboolean seqClosed(GtkWidget *widget, GdkEvent *event,
                          gpointer data)
{
   (void)widget; (void)event; (void)data;
   forgetWindow();
   if(sSeqCalls.closed) sSeqCalls.closed();
   return(FALSE);
}

/************************************************************************/
/*>static GtkWidget *motifBar(void)
   --------------------------------
*//**

   \return                 The bar at the top: "Motif Search:", its
                           box (sSeqEntry), Label (sSeqLabel) and
                           Colour (sSeqColour)

-  30.12.26 Original   By: CLAUDE
-  31.12.26 Colour
*/
static GtkWidget *motifBar(void)
{
   GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);

   gtk_container_set_border_width(GTK_CONTAINER(bar), 4);
   gtk_box_pack_start(GTK_BOX(bar), gtk_label_new("Motif Search:"),
                      FALSE, FALSE, 0);
   sSeqEntry = gtk_entry_new();
   gtk_entry_set_width_chars(GTK_ENTRY(sSeqEntry), LX_SEQ_MOTIF);
   gtk_widget_set_tooltip_text(sSeqEntry, "Residues (1-letter codes): "
                               "each run of them is highlighted");
   g_signal_connect(sSeqEntry, "changed", G_CALLBACK(motifChanged),
                    NULL);
   gtk_box_pack_start(GTK_BOX(bar), sSeqEntry, FALSE, FALSE, 0);
   sSeqLabel = gtk_button_new_with_label("Label");
   gtk_widget_set_tooltip_text(sSeqLabel, "Label the residues "
                               "highlighted in the display");
   g_signal_connect(sSeqLabel, "clicked", G_CALLBACK(labelClicked),
                    NULL);
   gtk_box_pack_start(GTK_BOX(bar), sSeqLabel, FALSE, FALSE, 0);
   sSeqColour = gtk_button_new_with_label("Colour\xe2\x80\xa6");
   gtk_widget_set_tooltip_text(sSeqColour, "Colour the residues "
                               "highlighted in the display");
   g_signal_connect(sSeqColour, "clicked", G_CALLBACK(colourClicked),
                    NULL);
   gtk_box_pack_start(GTK_BOX(bar), sSeqColour, FALSE, FALSE, 0);
   return(bar);
}

/************************************************************************/
/*>static int initialHeight(GtkWidget *bar)
   ----------------------------------------
*//**

   \param[in]     bar      The motif bar (motifBar())
   \return                 The window's height at first: as high as the
                           results window opens, but at least enough
                           for the bar, two rows and a horizontal
                           scroll bar

-  31.12.26 Original   By: CLAUDE
*/
static int initialHeight(GtkWidget *bar)
{
   GtkWidget *across = gtk_scrolled_window_get_hscrollbar(
                          GTK_SCROLLED_WINDOW(sSeqScroll));
   int        width, height, barHeight, scrollHeight = 0, need;

   LxResultsInitialSize(&width, &height);
   gtk_widget_show_all(bar);
   gtk_widget_get_preferred_height(bar, NULL, &barHeight);
   if(across)
   {
      gtk_widget_show(across);
      gtk_widget_get_preferred_height(across, NULL, &scrollHeight);
   }
   need = barHeight + LX_SEQ_PAD + 2 * sRowHeight + scrollHeight;
   return(need > height ? need : height);
}

/************************************************************************/
/*>void LxSeqOpen(const LXSEQCALLS *calls)
   ---------------------------------------
*//**

   \param[in]     calls    What a residue's tooltip says, how residues
                           are labelled and coloured and what to do
                           when the window is closed

   The window opened, with no rows yet (LxSeqSet()), as wide as the
   results window opens (LxResultsInitialSize()) and as high, or high
   enough for two rows (initialHeight()), resizable, and put where it
   was left (LxRememberPlace()); brought to the front if it is open
   already.

-  30.12.26 Original   By: CLAUDE
-  31.12.26 A match's popup menu; high enough for two rows
*/
void LxSeqOpen(const LXSEQCALLS *calls)
{
   GtkWidget *box, *bar;
   int        width, height;

   sSeqCalls = *calls;
   if(sSeqWin)
   {
      gtk_window_present(GTK_WINDOW(sSeqWin));
      return;
   }
   LxResultsInitialSize(&width, &height);
   sSeqWin = gtk_window_new(GTK_WINDOW_TOPLEVEL);
   gtk_window_set_title(GTK_WINDOW(sSeqWin), "MoGLi Sequence");
   LxRememberPlace(sSeqWin);
   g_signal_connect(sSeqWin, "delete-event", G_CALLBACK(seqClosed),
                    NULL);
   box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
   bar = motifBar();
   gtk_box_pack_start(GTK_BOX(box), bar, FALSE, FALSE, 0);
   sSeqScroll = gtk_scrolled_window_new(NULL, NULL);
   gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sSeqScroll),
                                  GTK_POLICY_AUTOMATIC,
                                  GTK_POLICY_AUTOMATIC);
   g_signal_connect(gtk_scrolled_window_get_hadjustment(
                       GTK_SCROLLED_WINDOW(sSeqScroll)),
                    "value-changed", G_CALLBACK(scrolled), NULL);
   sSeqArea = gtk_drawing_area_new();
   gtk_widget_add_events(sSeqArea, GDK_BUTTON_PRESS_MASK);
   gtk_widget_set_has_tooltip(sSeqArea, TRUE);
   g_signal_connect(sSeqArea, "draw", G_CALLBACK(seqDraw), NULL);
   g_signal_connect(sSeqArea, "query-tooltip", G_CALLBACK(seqTip), NULL);
   g_signal_connect(sSeqArea, "button-press-event", G_CALLBACK(seqPress),
                    NULL);
   sSeqMenu = matchMenu();
   gtk_menu_attach_to_widget(GTK_MENU(sSeqMenu), sSeqArea, NULL);
   gtk_container_add(GTK_CONTAINER(sSeqScroll), sSeqArea);
   gtk_box_pack_start(GTK_BOX(box), sSeqScroll, TRUE, TRUE, 0);
   gtk_container_add(GTK_CONTAINER(sSeqWin), box);
   seqMeasure();
   seqSize();
   gtk_window_set_default_size(GTK_WINDOW(sSeqWin), width,
                               initialHeight(bar));
   gtk_widget_show_all(sSeqWin);
}

/************************************************************************/
/*>void LxSeqClose(void)
   ---------------------
*//**

   The window closed (Display > Window > Sequence unticked): MoGLi is
   not told (LXSEQCALLS' closed() is for its close button).

-  30.12.26 Original   By: CLAUDE
*/
void LxSeqClose(void)
{
   GtkWidget *gone = sSeqWin;

   if(!gone) return;
   forgetWindow();
   gtk_widget_destroy(gone);
}

/************************************************************************/
/*>int LxSeqIsOpen(void)
   ---------------------
*//**

   \return                 TRUE if the window is open

-  30.12.26 Original   By: CLAUDE
*/
int LxSeqIsOpen(void)
{
   return(sSeqWin != NULL);
}

/************************************************************************/
/*>void LxSeqSet(const LXSEQROW *rows, int nrow)
   ---------------------------------------------
*//**

   \param[in]     rows     The rows: each protein chain shown
   \param[in]     nrow     How many

   The window's rows from now on (copied), the motif typed found in
   them, and drawn; nothing if the window is not open.

-  30.12.26 Original   By: CLAUDE
*/
void LxSeqSet(const LXSEQROW *rows, int nrow)
{
   int i, n;

   if(!sSeqWin) return;
   freeRows();
   sSeqRows  = g_new0(SEQROW, nrow > 0 ? nrow : 1);
   sSeqNRows = nrow;
   for(i = 0; i < nrow; i++)
   {
      n = rows[i].nres;
      sSeqRows[i].nres   = n;
      sSeqRows[i].name   = g_strdup(rows[i].name);
      sSeqRows[i].code   = g_memdup2(rows[i].code, (gsize)n + 1);
      sSeqRows[i].insert = g_memdup2(rows[i].insert, (gsize)n + 1);
      sSeqRows[i].ss     = rows[i].ss ? g_strdup(rows[i].ss) : NULL;
      sSeqRows[i].resnum = g_memdup2(rows[i].resnum,
                                     (gsize)(n > 0 ? n : 1) *
                                     sizeof(int));
      sSeqRows[i].lit    = g_malloc0((gsize)(n > 0 ? n : 1));
      sSeqRows[i].start  = g_new(int, n > 0 ? n : 1);
   }
   seqMeasure();
   findMotif();
   seqSize();
   gtk_widget_queue_draw(sSeqArea);
}

/************************************************************************/
/*>static void seqPump(void)
   -------------------------
*//**

   GTK's events handled until the window is shown and laid out (the
   rows' area as big as they are, so their scroll bars set), for at
   most a second: for the test scripts.

-  30.12.26 Original   By: CLAUDE
*/
static void seqPump(void)
{
   gint64 until = g_get_monotonic_time() + G_USEC_PER_SEC;
   int    width, height;

   do
   {
      while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
      if(!sSeqArea) return;
      gtk_widget_get_size_request(sSeqArea, &width, &height);
      if(gtk_widget_get_mapped(sSeqArea) &&
         gtk_widget_get_allocated_width(sSeqArea) >= width &&
         gtk_widget_get_allocated_height(sSeqArea) >= height)
         break;
      g_usleep(5000);
   }  while(g_get_monotonic_time() < until);
}

/************************************************************************/
/*>static void scriptReport(void)
   ------------------------------
*//**

   A test script's "sequence": SEQUENCE: closed; or SEQUENCE: open, the
   window's width and height, "hscroll" and "vscroll", each 1 if its
   scroll bar is needed, else 0, and "rows" and how many rows the view
   has room for whole; then for each row SEQUENCE: its name and
   letters, SEQTICKS: its name and the numbers ticked (a tick without
   a number, for an insertion code, in brackets: [82A]), SEQLIT: its
   name and a ^ under each residue lit (else .), and SEQSS: its name
   and each residue's secondary structure (H helix, E strand, - coil).

-  30.12.26 Original   By: CLAUDE
-  31.12.26 rows; insertion codes' ticks
-  31.12.26 SEQSS
*/
static void scriptReport(void)
{
   GtkAdjustment *across, *down;
   int            width, height, i, k;

   if(!sSeqWin)
   {
      printf("SEQUENCE: closed\n");
      fflush(stdout);
      return;
   }
   seqPump();
   across = gtk_scrolled_window_get_hadjustment(
               GTK_SCROLLED_WINDOW(sSeqScroll));
   down   = gtk_scrolled_window_get_vadjustment(
               GTK_SCROLLED_WINDOW(sSeqScroll));
   gtk_window_get_size(GTK_WINDOW(sSeqWin), &width, &height);
   printf("SEQUENCE: open %d %d hscroll %d vscroll %d rows %d\n",
          width, height,
          gtk_adjustment_get_upper(across) >
          gtk_adjustment_get_page_size(across),
          gtk_adjustment_get_upper(down) >
          gtk_adjustment_get_page_size(down),
          (int)((gtk_adjustment_get_page_size(down) - LX_SEQ_PAD) /
                sRowHeight));
   for(i = 0; i < sSeqNRows; i++)
   {
      printf("SEQUENCE: %s %s\nSEQTICKS: %s", sSeqRows[i].name,
             sSeqRows[i].code, sSeqRows[i].name);
      for(k = 0; k < sSeqRows[i].nres; k++)
      {
         if(sSeqRows[i].insert[k] != ' ')
            printf(" [%d%c]", sSeqRows[i].resnum[k],
                   sSeqRows[i].insert[k]);
         else if(sSeqRows[i].resnum[k] % 10 == 0)
            printf(" %d", sSeqRows[i].resnum[k]);
      }
      printf("\nSEQLIT: %s ", sSeqRows[i].name);
      for(k = 0; k < sSeqRows[i].nres; k++)
         putchar(sSeqRows[i].lit[k] ? '^' : '.');
      putchar('\n');
      if(sSeqRows[i].ss)
         printf("SEQSS: %s %s\n", sSeqRows[i].name, sSeqRows[i].ss);
   }
   fflush(stdout);
}

/************************************************************************/
/*>static void scriptPicture(const char *file)
   -------------------------------------------
*//**

   \param[in]     file     A PNG file

   A test script's "seqpng FILE": a picture of the window, as GTK
   draws it.

-  30.12.26 Original   By: CLAUDE
*/
static void scriptPicture(const char *file)
{
   cairo_surface_t *surface;
   cairo_t         *cr;
   int              width, height;

   if(!sSeqWin) return;
   seqPump();
   width   = gtk_widget_get_allocated_width(sSeqWin);
   height  = gtk_widget_get_allocated_height(sSeqWin);
   surface = cairo_image_surface_create(CAIRO_FORMAT_RGB24, width,
                                        height);
   cr      = cairo_create(surface);
   gtk_widget_draw(sSeqWin, cr);
   cairo_destroy(cr);
   cairo_surface_write_to_png(surface, file);
   cairo_surface_destroy(surface);
}

/************************************************************************/
/*>static int scriptResidue(const char *arg, int *row, int *res)
   -------------------------------------------------------------
*//**

   \param[in]     arg      "ROW RES": a row and a residue's index in it
                           (from 0)
   \param[out]    row      The row
   \param[out]    res      The residue
   \return                 TRUE if there is such a residue

-  30.12.26 Original   By: CLAUDE
*/
static int scriptResidue(const char *arg, int *row, int *res)
{
   return(sscanf(arg, "%d %d", row, res) == 2 && *row >= 0 &&
          *row < sSeqNRows && *res >= 0 && *res < sSeqRows[*row].nres);
}

/************************************************************************/
/*>static void scriptMenu(const char *arg)
   ---------------------------------------
*//**

   \param[in]     arg      "ROW RES label" or "ROW RES colour": a
                           residue and the item chosen

   A test script's "seqmenu": a right click on the residue, then its
   menu's Label or Colour; SEQMENU: none if it is not highlighted
   (no menu), else SEQMENU: and the match's row and first residue.

-  31.12.26 Original   By: CLAUDE
*/
static void scriptMenu(const char *arg)
{
   char item[16];
   int  row, res;

   item[0] = '\0';
   if(sscanf(arg, "%d %d %15s", &row, &res, item) < 2 ||
      !matchFor(row, res))
   {
      printf("SEQMENU: none\n");
      fflush(stdout);
      return;
   }
   printf("SEQMENU: %d %d\n", sMenuRow, sMenuStart);
   fflush(stdout);
   if(!strcmp(item, "label"))       matchLabel(NULL, NULL);
   else if(!strcmp(item, "colour")) matchColour(NULL, NULL);
}

/************************************************************************/
/*>int LxSeqScript(const char *cmd, const char *arg)
   -------------------------------------------------
*//**

   \param[in]     cmd      A test script's command
   \param[in]     arg      Its argument
   \return                 TRUE if it is one of the sequence window's

   sequence (scriptReport()); motif TEXT (typed into Motif Search, in
   place of what is there; nothing: emptied); seqclick ROW RES (a click
   on residue RES of row ROW, from 0); seqtip ROW RES (SEQTIP: its
   tooltip); seqlabel (Label pressed); seqcolour (Colour pressed: the
   colour chooser answered as lx_choose_colour() says); seqmenu ROW
   RES label|colour (scriptMenu()); seqpng FILE (scriptPicture());
   close sequence (its close button).

-  30.12.26 Original   By: CLAUDE
-  31.12.26 seqcolour, seqmenu
*/
int LxSeqScript(const char *cmd, const char *arg)
{
   char text[64];
   int  row, res;

   if(!strcmp(cmd, "sequence"))                     scriptReport();
   else if(!strcmp(cmd, "motif"))
   {
      if(sSeqEntry) gtk_entry_set_text(GTK_ENTRY(sSeqEntry), arg);
   }
   else if(!strcmp(cmd, "seqclick"))
   {
      if(scriptResidue(arg, &row, &res)) labelResidue(row, res);
   }
   else if(!strcmp(cmd, "seqtip"))
   {
      text[0] = '\0';
      if(scriptResidue(arg, &row, &res) && sSeqCalls.tip)
         sSeqCalls.tip(row, res, text, sizeof(text));
      printf("SEQTIP: %s\n", text);
      fflush(stdout);
   }
   else if(!strcmp(cmd, "seqlabel"))
   {
      if(sSeqLabel) gtk_button_clicked(GTK_BUTTON(sSeqLabel));
   }
   else if(!strcmp(cmd, "seqcolour"))
   {
      if(sSeqColour) gtk_button_clicked(GTK_BUTTON(sSeqColour));
   }
   else if(!strcmp(cmd, "seqmenu"))                 scriptMenu(arg);
   else if(!strcmp(cmd, "seqpng"))                  scriptPicture(arg);
   else if(!strcmp(cmd, "close") && !strcmp(arg, "sequence"))
   {
      GtkWidget *gone = sSeqWin;

      if(gone)
      {
         seqClosed(gone, NULL, NULL);
         gtk_widget_destroy(gone);
      }
   }
   else return(FALSE);
   return(TRUE);
}
