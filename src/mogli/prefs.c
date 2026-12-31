/************************************************************************/
/**

   Program:    MoGLi
   \file       prefs.c

   \version    V1.6.1
   \date       31.12.26
   \brief      File > Preferences: the defaults MoGLi starts with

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
   The preferences file (~/.config/mogli/preferences, or MOG_DATA's:
   LxPrefsFile()) is read at the start, before mog.def, which can
   override it. It holds mog.def's commands, a keyword and its values
   a line ('!' starts a comment): any of them, though File >
   Preferences writes these:

      ANIMSPEED    frames a second while a panel button is held
      DISPLAY      the display's width + 100 (as mog.def's) and height
      BACKCOLOUR   the background's colour (#RRGGBB)
      COLOUR       the colour atoms and bonds are drawn in at first
      LABELPEN     the labels' colour
      LABELFONT    their font (a PostScript name) and LABELSIZE size
      DEPTHCUE     depth cueing on at the start (NODEPTHCUE: off)
      DIMMING      depth cueing's dimming (%), and DIMSTYLE GRADUAL
                   or STEP
      ROTSTEP, TRANSSTEP, MAGSTEP   the steps (degrees, units, x)
      BALLRADIUS, STICKRADIUS       Ball and Stick's radii (A)
      WIRERADIUS, BACKBONERADIUS    Wireframe's and a CA backbone's
                                    bonds' radii (A)
      SHININESS, AMBIENTLIGHT, LIGHTPOSITION
                   Render > Settings' lighting (lighting.c)
      HELIXRADIUS, STRANDWIDTH, STRANDTHICK, COILRADIUS
                   the cartoon's sizes (A; cartoon.c)
      LOWERCOIL    lower case e, h, g and b as coil (NOLOWERCOIL:
                   not; secstruc.c)

   The requester shows these defaults: hard-coded (main.c and
   others), then as the file sets them. A Reset button gives back a
   hard-coded one. When anything differs, OK becomes Save, which
   writes them all (keeping the file's other lines) and makes those
   changed take effect now as well.

**************************************************************************

   Usage:
   ======
   LxReadPreferences() from ReadDefaults(); LxPreferences() is File >
   Preferences.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    28.12.26 Original (File > Preferences was lx_preferences()
                      in mog_gtk.c: the animation speed, in an .ini
                      file, and the ball and stick sizes)   By: CLAUDE
-  V1.1.0    28.12.26 Depth cueing on at the start; the colours'
                      defaults black, green and white, not pens
                      By: CLAUDE
-  V1.2.0    29.12.26 Spacefill: shininess, ambient light and the
                      light's position   By: CLAUDE
-  V1.2.1    29.12.26 The requester in two columns, to fit the
                      screen   By: CLAUDE
-  V1.3.0    29.12.26 Three stick sizes (Ball and Stick's,
                      Wireframe's and a CA backbone's), a Reset for
                      the sizes; balls up to 1A   By: CLAUDE
-  V1.4.0    29.12.26 Five tabs (Display, Depth cueing, Animation,
                      Labels, Render) in place of the two columns;
                      Current, the settings in use   By: CLAUDE
-  V1.4.1    30.12.26 Depth cueing's check boxes in one row; Render's
                      radii first, under headings, then Spacefill
                      under a line   By: CLAUDE
-  V1.5.0    31.12.26 A Cartoon tab: Render > Settings' cartoon sizes
                      By: CLAUDE
-  V1.6.0    31.12.26 The Cartoon tab's Lower case e, h, g and b as
                      coil   By: CLAUDE
-  V1.6.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <math.h>
#include <glib.h>
#include <glib/gstdio.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_DISPLAY_MIN   200         /* the display's least size, and  */
#define LX_DISPLAY_MAX   10000       /* its greatest (pixels)          */
#define LX_ROT_DEFAULT   15.0        /* the steps at first             */
#define LX_TRANS_DEFAULT 1.0
#define LX_MAG_DEFAULT   1.1
#define LX_DIM_DEFAULT   33          /* depth cueing's dimming (%)     */
#define LX_BACK_DEFAULT  (LX_RGB | 0x000000) /* black                  */
#define LX_DRAW_DEFAULT  (LX_RGB | 0x00FF00) /* green                  */
#define LX_LABEL_DEFAULT (LX_RGB | 0xFFFFFF) /* white                  */
#define LX_FONT_DEFAULT  "Courier"
#define LX_SIZE_DEFAULT  8           /* points                         */
#define LX_NUMBER        16          /* a number's text                */
#define LX_NCARTOON      4           /* the cartoon's sizes            */
#define LX_TOGGLE_LOWER  2           /* Cartoon's check box            */


/************************************************************************/
/* Globals
*/
typedef struct
{
   int    anim,                      /* frames a second                */
          width, height,             /* the display (0: the default)   */
          back, draw, label,         /* colours                        */
          family, style, size,       /* the labels' font               */
          depthcue, dimming, gradual,
          ball,                      /* hundredths of an A             */
          stick[LX_NSTICK],          /* the same: ballstick.c's three  */
          shine, ambient,            /* Render > Settings' (%)         */
          lightLR, lightUD,          /* its light (degrees)            */
          cartoon[LX_NCARTOON],      /* hundredths of an A: a helix's
                                        radius, a strand's width and
                                        thickness, a coil's radius
                                     */
          lowerCoil;                 /* lower case e, h, g, b as coil  */
   double rot, trans, mag;
}  LXPREFS;

/* The requester's entries' numbers (a script's), as it adds them      */
typedef struct
{
   int width, back, draw, label, family, size, rot, trans, mag,
       dimming, anim, shine, ball, cartoon;
}  LXPREFENTRIES;

static LXPREFS       sPrefs;         /* the defaults (the file's)      */
static int           sRead = FALSE;  /* sPrefs set                     */
static LXPREFENTRIES sEntry;
static int           sChanged;       /* a field differs from before    */

/* The keywords File > Preferences writes: the file's lines with them
   are replaced, its others kept
*/
static const char *const sKeywords[] =
{
   "ANIMSPEED", "DISPLAY", "BACKCOLOUR", "COLOUR", "LABELPEN",
   "LABELFONT", "LABELSIZE", "DEPTHCUE", "NODEPTHCUE", "DIMMING",
   "DIMSTYLE", "ROTSTEP",
   "TRANSSTEP", "MAGSTEP", "BALLRADIUS", "STICKRADIUS", "SHININESS",
   "AMBIENTLIGHT", "LIGHTPOSITION", "WIRERADIUS", "BACKBONERADIUS",
   "HELIXRADIUS", "STRANDWIDTH", "STRANDTHICK", "COILRADIUS",
   "LOWERCOIL", "NOLOWERCOIL", NULL
};
#define LX_PREFS_HEAD1 "! MoGLi preferences (File > Preferences); " \
                       "as mog.def"
#define LX_PREFS_HEAD2 "! DISPLAY: the display's width + 100, " \
                       "and height"

/************************************************************************/
/* Prototypes
*/
static void currentPrefs(LXPREFS *prefs);
static int  ourLine(const char *line);
static void writePrefs(FILE *fp, const LXPREFS *prefs);
static int  savePrefs(const LXPREFS *prefs);
static void setColourText(LxDialog *d, int entry, int colour);
static void setNumber(LxDialog *d, int entry, int number);
static void resetDisplay(LxDialog *d, void *data);
static void resetSizes(LxDialog *d, void *data);
static void addSizeRows(LxDialog *d, LXPREFS *prefs);
static void resetColour(LxDialog *d, void *data);
static void resetFont(LxDialog *d, void *data);
static void resetStep(LxDialog *d, void *data);
static void prefsChanged(LxDialog *d, void *data);
static void addDisplayTab(LxDialog *d, LXPREFS *prefs, char *width,
                          char *height);
static void addLabelTab(LxDialog *d, LXPREFS *prefs);
static void addAnimationTab(LxDialog *d, LXPREFS *prefs,
                            char steps[3][LX_NUMBER]);
static void addDepthTab(LxDialog *d, LXPREFS *prefs);
static void addRenderTab(LxDialog *d, LXPREFS *prefs);
static void resetCartoon(LxDialog *d, void *data);
static void addCartoonTab(LxDialog *d, LXPREFS *prefs);
static void currentFill(LxDialog *d, void *data);
static void resetLighting(LxDialog *d, void *data);
static void readSteps(LXPREFS *prefs, char steps[3][LX_NUMBER],
                      const char *width, const char *height);
static void applyColours(const LXPREFS *now, const LXPREFS *old);
static void applyPrefs(const LXPREFS *now, const LXPREFS *old);
static int  prefsDialog(LXPREFS *prefs);

/************************************************************************/
/*>static void currentPrefs(LXPREFS *prefs)
   ----------------------------------------
*//**

   \param[out]    prefs    The settings as they are (the display: as
                           DISPLAY gave it, else 0, the default; the
                           colours as given: standard colours 0-15
                           are known only when the display is open)

-  28.12.26 Original   By: CLAUDE
-  29.12.26 Spacefill Style's lighting
-  29.12.26 Three stick sizes
-  31.12.26 The cartoon's sizes
-  31.12.26 Lower case e, h, g and b as coil
*/
static void currentPrefs(LXPREFS *prefs)
{
   int i;

   prefs->anim    = LxAnimSpeed();
   prefs->width   = DispOverride ? ScrWidth  : 0;
   prefs->height  = DispOverride ? ScrHeight : 0;
   prefs->back    = LxBackground;
   prefs->draw    = gDrawColour;
   prefs->label   = labelpen;
   LxLabelFontParse(labelfont, &prefs->family, &prefs->style);
   prefs->size    = labelsize;
   prefs->depthcue = DepthCueFlag;
   prefs->dimming = LxDimming;
   prefs->gradual = gGradualDim;
   prefs->ball    = LX_CENTI(gBallRadius);
   for(i = 0; i < LX_NSTICK; i++)
      prefs->stick[i] = LX_CENTI(gStickRadius[i]);
   prefs->rot     = rotstep;
   prefs->trans   = transstep;
   prefs->mag     = magstep;
   LxGetLighting(&prefs->shine, &prefs->ambient, &prefs->lightLR,
                 &prefs->lightUD);
   prefs->cartoon[0] = LX_CENTI(gHelixRadius);
   prefs->cartoon[1] = LX_CENTI(gStrandWidth);
   prefs->cartoon[2] = LX_CENTI(gStrandThick);
   prefs->cartoon[3] = LX_CENTI(gCoilRadius);
   prefs->lowerCoil  = LxLowerCaseCoil();
}

/************************************************************************/
/*>void LxReadPreferences(void)
   ----------------------------
*//**

   Reads the preferences file (mog.def's commands, as at the start),
   if there is one in this form (one of before 28.12.26, an .ini file,
   gives the animation speed alone: mog_gtk.c), and keeps the
   defaults it leaves for File > Preferences. Call before mog.def is
   read.

-  28.12.26 Original   By: CLAUDE
*/
void LxReadPreferences(void)
{
   struct FileHandle *fh;
   char              *file = LxPrefsFile(FALSE);

   if(!LxPrefsOld(file) &&
      (fh = (struct FileHandle *)Open(file, MODE_OLDFILE)) != NULL)
   {
      Interpret(fh, 1);
      Close((BPTR)fh);
   }
   g_free(file);
   currentPrefs(&sPrefs);
   sRead = TRUE;
}

/************************************************************************/
/*>static int ourLine(const char *line)
   ------------------------------------
*//**

   \param[in]     line     A line of the preferences file
   \return                 TRUE if File > Preferences writes it: its
                           heading, or a line with one of sKeywords

-  28.12.26 Original   By: CLAUDE
*/
static int ourLine(const char *line)
{
   size_t length;
   int    i;

   while(*line == ' ' || *line == '\t') line++;
   if(!strncmp(line, LX_PREFS_HEAD1, strlen(LX_PREFS_HEAD1)) ||
      !strncmp(line, LX_PREFS_HEAD2, strlen(LX_PREFS_HEAD2)))
   {
      return(TRUE);
   }
   for(length = 0; line[length] && !isspace((unsigned char)line[length]);
       length++);
   for(i = 0; sKeywords[i]; i++)
   {
      if(length == strlen(sKeywords[i]) &&
         !strncasecmp(line, sKeywords[i], length))
      {
         return(TRUE);
      }
   }
   return(FALSE);
}

/************************************************************************/
/*>static void writePrefs(FILE *fp, const LXPREFS *prefs)
   ------------------------------------------------------
*//**

   \param[in]     fp       The preferences file, being written
   \param[in]     prefs    The defaults

   Writes the heading and a line for each of sKeywords.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 SHININESS, AMBIENTLIGHT and LIGHTPOSITION
-  29.12.26 WIRERADIUS and BACKBONERADIUS
-  31.12.26 HELIXRADIUS, STRANDWIDTH, STRANDTHICK and COILRADIUS
-  31.12.26 LOWERCOIL or NOLOWERCOIL
*/
static void writePrefs(FILE *fp, const LXPREFS *prefs)
{
   fprintf(fp, "%s\n%s\n", LX_PREFS_HEAD1, LX_PREFS_HEAD2);
   fprintf(fp, "ANIMSPEED   %d\n", prefs->anim);
   fprintf(fp, "DISPLAY     %d %d\n", prefs->width + 100,
           prefs->height);
   fprintf(fp, "BACKCOLOUR  #%06lX\n", lx_rgb(prefs->back));
   fprintf(fp, "COLOUR      #%06lX\n", lx_rgb(prefs->draw));
   fprintf(fp, "LABELPEN    #%06lX\n", lx_rgb(prefs->label));
   fprintf(fp, "LABELFONT   %s\n",
           LxLabelFontName(prefs->family, prefs->style));
   fprintf(fp, "LABELSIZE   %d\n", prefs->size);
   fprintf(fp, "%s\n", prefs->depthcue ? "DEPTHCUE" : "NODEPTHCUE");
   fprintf(fp, "DIMMING     %d\n", prefs->dimming);
   fprintf(fp, "DIMSTYLE    %s\n", prefs->gradual ? "GRADUAL" : "STEP");
   fprintf(fp, "ROTSTEP     %g\n", prefs->rot);
   fprintf(fp, "TRANSSTEP   %g\n", prefs->trans);
   fprintf(fp, "MAGSTEP     %g\n", prefs->mag);
   fprintf(fp, "BALLRADIUS  %.2f\n", LX_UNCENTI(prefs->ball));
   fprintf(fp, "STICKRADIUS %.2f\n",
           LX_UNCENTI(prefs->stick[LX_STICK_BALL]));
   fprintf(fp, "WIRERADIUS  %.2f\n",
           LX_UNCENTI(prefs->stick[LX_STICK_WIRE]));
   fprintf(fp, "BACKBONERADIUS %.2f\n",
           LX_UNCENTI(prefs->stick[LX_STICK_TRACE]));
   fprintf(fp, "SHININESS   %d\n", prefs->shine);
   fprintf(fp, "AMBIENTLIGHT %d\n", prefs->ambient);
   fprintf(fp, "LIGHTPOSITION %d %d\n", prefs->lightLR, prefs->lightUD);
   fprintf(fp, "HELIXRADIUS %.2f\n", LX_UNCENTI(prefs->cartoon[0]));
   fprintf(fp, "STRANDWIDTH %.2f\n", LX_UNCENTI(prefs->cartoon[1]));
   fprintf(fp, "STRANDTHICK %.2f\n", LX_UNCENTI(prefs->cartoon[2]));
   fprintf(fp, "COILRADIUS  %.2f\n", LX_UNCENTI(prefs->cartoon[3]));
   fprintf(fp, "%s\n", prefs->lowerCoil ? "LOWERCOIL" : "NOLOWERCOIL");
}

/************************************************************************/
/*>static int savePrefs(const LXPREFS *prefs)
   ------------------------------------------
*//**

   \param[in]     prefs    The defaults
   \return                 TRUE if saved

   Writes the preferences file: these, then the other lines of the
   one read (if it is of this form: an .ini file's are dropped). A
   message says if it cannot be written.

-  28.12.26 Original   By: CLAUDE
*/
static int savePrefs(const LXPREFS *prefs)
{
   char  *file = LxPrefsFile(TRUE), *from = LxPrefsFile(FALSE),
         *dir  = g_path_get_dirname(file), *text = NULL, **lines;
   FILE  *fp   = NULL;
   int    i, ok;

   if(!LxPrefsOld(from)) g_file_get_contents(from, &text, NULL, NULL);
   if(g_mkdir_with_parents(dir, 0700) == 0)
      fp = fopen(file, "w");
   if(fp != NULL)
   {
      writePrefs(fp, prefs);
      lines = g_strsplit(text ? text : "", "\n", -1);
      for(i = 0; lines[i]; i++)
      {
         if(lines[i][0] && !ourLine(lines[i]))
            fprintf(fp, "%s\n", lines[i]);
      }
      g_strfreev(lines);
   }
   ok = (fp != NULL && fclose(fp) == 0);
   if(!ok)
   {
      char *message = g_strdup_printf("Cannot save the preferences "
                                      "in %s", file);
      ReqMessage(DWindow, message, 0);
      g_free(message);
   }
   g_free(text);
   g_free(dir);
   g_free(from);
   g_free(file);
   return(ok);
}

/************************************************************************/
/*>static void setColourText(LxDialog *d, int entry, int colour)
   -------------------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     entry    A colour button's entry number
   \param[in]     colour   Its colour

-  28.12.26 Original   By: CLAUDE
*/
static void setColourText(LxDialog *d, int entry, int colour)
{
   char text[LX_NUMBER];

   sprintf(text, "#%06lX", lx_rgb(colour));
   LxDialogSet(d, entry, text);
}

/************************************************************************/
/*>static void setNumber(LxDialog *d, int entry, int number)
   ---------------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     entry    One of its entries: a slider or drop-down
                           list
   \param[in]     number   Its value (a list's item number)

-  29.12.26 Original   By: CLAUDE
*/
static void setNumber(LxDialog *d, int entry, int number)
{
   char text[LX_NUMBER];

   sprintf(text, "%d", number);
   LxDialogSet(d, entry, text);
}

/************************************************************************/
/*>static void resetDisplay(LxDialog *d, void *data)
   -------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     Unused

   The display size's Reset: the hard-coded default.

-  28.12.26 Original   By: CLAUDE
*/
static void resetDisplay(LxDialog *d, void *data)
{
   char text[LX_NUMBER];

   (void)data;
   sprintf(text, "%d", gDefaultDisplayWidth);
   LxDialogSet(d, sEntry.width, text);
   sprintf(text, "%d", gDefaultDisplayHeight);
   LxDialogSet(d, sEntry.width + 1, text);
}

/************************************************************************/
/*>static void resetColour(LxDialog *d, void *data)
   ------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     The colour button's entry number (an int)

   A colour's Reset: the background black, the drawing colour green,
   the labels white.

-  28.12.26 Original   By: CLAUDE
*/
static void resetColour(LxDialog *d, void *data)
{
   int entry = GPOINTER_TO_INT(data);

   setColourText(d, entry, entry == sEntry.back ? LX_BACK_DEFAULT :
                           entry == sEntry.draw ? LX_DRAW_DEFAULT
                                                : LX_LABEL_DEFAULT);
}

/************************************************************************/
/*>static void resetFont(LxDialog *d, void *data)
   ----------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     Unused

   The labels' font's Reset: Monospace (Courier), Regular, 8 points.

-  28.12.26 Original   By: CLAUDE
*/
static void resetFont(LxDialog *d, void *data)
{
   char text[LX_NUMBER];
   int  family, style;

   (void)data;
   LxLabelFontParse(LX_FONT_DEFAULT, &family, &style);
   sprintf(text, "%d", family);
   LxDialogSet(d, sEntry.family, text);
   sprintf(text, "%d", style);
   LxDialogSet(d, sEntry.family + 1, text);
   sprintf(text, "%d", LX_SIZE_DEFAULT);
   LxDialogSet(d, sEntry.size, text);
}

/************************************************************************/
/*>static void resetStep(LxDialog *d, void *data)
   ----------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     The step's entry number (an int)

   A step's Reset: rotation 15 degrees, translation 1, zoom 1.1.

-  28.12.26 Original   By: CLAUDE
*/
static void resetStep(LxDialog *d, void *data)
{
   char text[LX_NUMBER];
   int  entry = GPOINTER_TO_INT(data);

   sprintf(text, "%g", entry == sEntry.rot   ? LX_ROT_DEFAULT   :
                       entry == sEntry.trans ? LX_TRANS_DEFAULT
                                             : LX_MAG_DEFAULT);
   LxDialogSet(d, entry, text);
}

/************************************************************************/
/*>static void prefsChanged(LxDialog *d, void *data)
   -------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     Unused

   A field has changed: OK is Save while any shows other than it did.

-  28.12.26 Original   By: CLAUDE
*/
static void prefsChanged(LxDialog *d, void *data)
{
   (void)data;
   sChanged = LxDialogChanged(d);
   LxDialogSetOkLabel(d, sChanged ? "_Save" : "_OK");
}

/************************************************************************/
/*>static void resetSizes(LxDialog *d, void *data)
   -----------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     Ball size's entry number (an int)

   The ball and stick sizes' Reset: balls 0.30A, every stick 0 (a
   pixel across).

-  29.12.26 Original   By: CLAUDE
*/
static void resetSizes(LxDialog *d, void *data)
{
   char text[LX_NUMBER];
   int  entry = GPOINTER_TO_INT(data), i;

   sprintf(text, "%d", LX_CENTI(LX_BALL_RADIUS));
   LxDialogSet(d, entry, text);
   sprintf(text, "%d", LX_CENTI(LX_BOND_RADIUS));
   for(i = 1; i <= LX_NSTICK; i++)
      LxDialogSet(d, entry + i, text);
}

/************************************************************************/
/*>static void addSizeRows(LxDialog *d, LXPREFS *prefs)
   ----------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows

   Under headings: Ball-and-stick's Ball radius and Stick radius,
   Wireframe's Radius and CA trace's Radius, as Render > Settings has
   them, in hundredths of an A; a Reset for them all (resetSizes()) on
   the last.

-  29.12.26 Original (from addDisplayRows())   By: CLAUDE
-  29.12.26 For the Render tab: radii
-  30.12.26 Under headings
*/
static void addSizeRows(LxDialog *d, LXPREFS *prefs)
{
   static const char *const heading[LX_NSTICK] =
      {NULL, "Wireframe", "CA trace"};
   static const char *const label[LX_NSTICK] =
      {"Stick radius:", "Radius:", "Radius:"};
   int first, i;

   lx_dialog_heading(d, "Ball-and-stick");
   first = LxDialogScalePlaces(d, "Ball radius:", &prefs->ball,
                               LX_CENTI(LX_BALL_RADIUS_MIN),
                               LX_CENTI(LX_BALL_RADIUS_MAX), 2,
                               "\xc3\x85");
   sEntry.ball = first;
   for(i = 0; i < LX_NSTICK; i++)
   {
      if(heading[i]) lx_dialog_heading(d, heading[i]);
      LxDialogScalePlaces(d, label[i], &prefs->stick[i], 0,
                          LX_CENTI(LX_BOND_RADIUS_MAX), 2,
                          "\xc3\x85");
   }
   LxDialogResetButton(d, resetSizes, GINT_TO_POINTER(first));
}

/************************************************************************/
/*>static void addDisplayTab(LxDialog *d, LXPREFS *prefs, char *width,
                             char *height)
   -------------------------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows
   \param[in,out] width    The display's width's text
   \param[in,out] height   Its height's

   The Display tab: Size (entries 0 and 1), Background (2) and Drawing
   colour (3), each with a Reset.

-  28.12.26 Original (addDisplayRows())   By: CLAUDE
-  29.12.26 Three stick sizes (addSizeRows())
-  29.12.26 A tab; the sizes to the Render tab
*/
static void addDisplayTab(LxDialog *d, LXPREFS *prefs, char *width,
                          char *height)
{
   static const int         sizes[2] = {6, 6};
   static const char *const names[2] = {"X", "Y"};
   void                    *bufs[2];

   bufs[0] = width;
   bufs[1] = height;
   LxDialogTab(d, "Display");
   sEntry.width = LxDialogEntryCount(d);
   lx_dialog_entries(d, "Size:", 2, bufs, sizes, names);
   LxDialogResetButton(d, resetDisplay, NULL);
   sEntry.back = LxDialogColour(d, "Background:", &prefs->back);
   LxDialogResetButton(d, resetColour, GINT_TO_POINTER(sEntry.back));
   sEntry.draw = LxDialogColour(d, "Drawing colour:", &prefs->draw);
   LxDialogResetButton(d, resetColour, GINT_TO_POINTER(sEntry.draw));
}

/************************************************************************/
/*>static void addLabelTab(LxDialog *d, LXPREFS *prefs)
   ----------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows

   The Labels tab: Colour (entry 9), Font and its Style (10 and 11;
   their Reset the Size's too) and Size (12).

-  28.12.26 Original (addLabelRows())   By: CLAUDE
-  29.12.26 A tab
*/
static void addLabelTab(LxDialog *d, LXPREFS *prefs)
{
   static const char *const names[2] = {"", "Style"};
   const char *const       *items[2];
   int                     *values[2];

   items[0]  = LxLabelFamilies();
   items[1]  = LxLabelStyles();
   values[0] = &prefs->family;
   values[1] = &prefs->style;
   LxDialogTab(d, "Labels");
   sEntry.label = LxDialogColour(d, "Colour:", &prefs->label);
   LxDialogResetButton(d, resetColour, GINT_TO_POINTER(sEntry.label));
   sEntry.family = LxDialogEntryCount(d);
   LxDialogLists(d, "Font:", 2, names, items, values);
   LxDialogResetButton(d, resetFont, NULL);
   sEntry.size = lx_dialog_scale(d, "Size:", &prefs->size,
                                 LX_LABEL_SIZE_MIN, LX_LABEL_SIZE_MAX,
                                 "pt");
}

/************************************************************************/
/*>static void addAnimationTab(LxDialog *d, LXPREFS *prefs,
                               char steps[3][LX_NUMBER])
   ---------------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows
   \param[in,out] steps    The rotation, translation and zoom steps'
                           texts

   The Animation tab: Speed (entry 5), and the Rotate, Translate and
   Zoom steps (6 to 8), each step with a Reset.

-  28.12.26 Original (addStepRows())   By: CLAUDE
-  29.12.26 A tab, with the speed
*/
static void addAnimationTab(LxDialog *d, LXPREFS *prefs,
                            char steps[3][LX_NUMBER])
{
   LxDialogTab(d, "Animation");
   sEntry.anim = lx_dialog_scale(d, "Speed:", &prefs->anim,
                                 LX_FPS_MIN, LX_FPS_MAX, "fps");
   sEntry.rot = lx_dialog_entry(d, "Rotate step:", steps[0], LX_NUMBER,
                                "degrees");
   LxDialogResetButton(d, resetStep, GINT_TO_POINTER(sEntry.rot));
   sEntry.trans = lx_dialog_entry(d, "Translate step:", steps[1],
                                  LX_NUMBER, "units");
   LxDialogResetButton(d, resetStep, GINT_TO_POINTER(sEntry.trans));
   sEntry.mag = lx_dialog_entry(d, "Zoom step:", steps[2], LX_NUMBER,
                                "\xc3\x97");
   LxDialogResetButton(d, resetStep, GINT_TO_POINTER(sEntry.mag));
}

/************************************************************************/
/*>static void addDepthTab(LxDialog *d, LXPREFS *prefs)
   ----------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows

   The Depth cueing tab: On at the start (toggle 0) and Gradual
   dimming (toggle 1), side by side, and Dimming (entry 4).

-  29.12.26 Original (from prefsDialog())   By: CLAUDE
-  30.12.26 The check boxes in one row
*/
static void addDepthTab(LxDialog *d, LXPREFS *prefs)
{
   static const char *const labels[2] = {"On at the start",
                                         "Gradual dimming"};
   int                     *values[2];

   values[0] = &prefs->depthcue;
   values[1] = &prefs->gradual;
   LxDialogTab(d, "Depth cueing");
   LxDialogToggles(d, 2, labels, values);
   sEntry.dimming = lx_dialog_scale(d, "Dimming:", &prefs->dimming, 0,
                                    100, "%");
}

/************************************************************************/
/*>static void resetLighting(LxDialog *d, void *data)
   --------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     The Spacefill heading's first slider's
                           entry number (an int)

   The Spacefill rows' Reset: shininess 50%, ambient light 25%, the
   light 22 degrees left and 25 up.

-  29.12.26 Original   By: CLAUDE
*/
static void resetLighting(LxDialog *d, void *data)
{
   static const int values[4] = {LX_SHININESS_DEFAULT,
                                 LX_AMBIENT_DEFAULT,
                                 LX_LIGHT_LR_DEFAULT,
                                 LX_LIGHT_UD_DEFAULT};
   char text[LX_NUMBER];
   int  entry = GPOINTER_TO_INT(data), i;

   for(i = 0; i < 4; i++)
   {
      sprintf(text, "%d", values[i]);
      LxDialogSet(d, entry + i, text);
   }
}

/************************************************************************/
/*>static void addRenderTab(LxDialog *d, LXPREFS *prefs)
   -----------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows

   The Render tab (Render > Settings'): the Ball radius and stick radii
   (entries 13 to 16; addSizeRows()); under a line, Spacefill's
   Shininess, Ambient light and the light's Right and Up (17 to 20), a
   Reset for them all on the last.

-  29.12.26 Original (addSpacefillRows())   By: CLAUDE
-  29.12.26 A tab, with the sizes
-  30.12.26 The sizes first, the lighting under a line
*/
static void addRenderTab(LxDialog *d, LXPREFS *prefs)
{
   int first;

   LxDialogTab(d, "Render");
   addSizeRows(d, prefs);
   LxDialogSeparator(d);
   lx_dialog_heading(d, "Spacefill");
   first = lx_dialog_scale(d, "Shininess:", &prefs->shine, 0, 100,
                           "%");
   sEntry.shine = first;
   lx_dialog_scale(d, "Ambient light:", &prefs->ambient, 0, 100, "%");
   lx_dialog_scale(d, "Light right (- left):", &prefs->lightLR,
                   -LX_LIGHT_MAX, LX_LIGHT_MAX, "\xc2\xb0");
   lx_dialog_scale(d, "Light up (- down):", &prefs->lightUD,
                   -LX_LIGHT_MAX, LX_LIGHT_MAX, "\xc2\xb0");
   LxDialogResetButton(d, resetLighting, GINT_TO_POINTER(first));
}

/************************************************************************/
/*>static void resetCartoon(LxDialog *d, void *data)
   -------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     Unused

   The Cartoon tab's Reset: a helix 1.5A, a strand 3A wide and 0.5A
   thick, a coil 0.4A; lower case e, h, g and b not coil.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Lower case e, h, g and b as coil off
*/
static void resetCartoon(LxDialog *d, void *data)
{
   static const double values[LX_NCARTOON] = {LX_HELIX_RADIUS,
                                              LX_STRAND_WIDTH,
                                              LX_STRAND_THICK,
                                              LX_COIL_RADIUS};
   int i;

   (void)data;
   for(i = 0; i < LX_NCARTOON; i++)
      setNumber(d, sEntry.cartoon + i, LX_CENTI(values[i]));
   LxDialogSetToggle(d, LX_TOGGLE_LOWER, FALSE);
}

/************************************************************************/
/*>static void addCartoonTab(LxDialog *d, LXPREFS *prefs)
   ------------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in,out] prefs    The defaults it shows

   The Cartoon tab (Render > Settings' Cartoon): Helix radius, Strand
   width and thickness and Coil radius (entries 21 to 24, hundredths
   of an A), a Reset for them all (resetCartoon()) on the last, and
   Lower case e, h, g and b as coil (toggle 2) under them.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Lower case e, h, g and b as coil
*/
static void addCartoonTab(LxDialog *d, LXPREFS *prefs)
{
   static const char *const label[LX_NCARTOON] =
      {"Helix radius:", "Strand width:", "Strand thickness:",
       "Coil radius:"};
   static const double low[LX_NCARTOON] =
      {LX_HELIX_RADIUS_MIN, LX_STRAND_WIDTH_MIN, LX_STRAND_THICK_MIN,
       LX_COIL_RADIUS_MIN};
   static const double high[LX_NCARTOON] =
      {LX_HELIX_RADIUS_MAX, LX_STRAND_WIDTH_MAX, LX_STRAND_THICK_MAX,
       LX_COIL_RADIUS_MAX};
   int i, entry;

   LxDialogTab(d, "Cartoon");
   for(i = 0; i < LX_NCARTOON; i++)
   {
      entry = LxDialogScalePlaces(d, label[i], &prefs->cartoon[i],
                                  LX_CENTI(low[i]), LX_CENTI(high[i]),
                                  2, "\xc3\x85");
      if(i == 0) sEntry.cartoon = entry;
   }
   LxDialogResetButton(d, resetCartoon, NULL);
   lx_dialog_toggle(d, "Lower case e, h, g and b as coil",
                    &prefs->lowerCoil, -1, -1);
}

/************************************************************************/
/*>static void readSteps(LXPREFS *prefs, char steps[3][LX_NUMBER],
                         const char *width, const char *height)
   ---------------------------------------------------------------
*//**

   \param[in,out] prefs    The defaults, from the requester
   \param[in]     steps    The steps' texts
   \param[in]     width    The display's width's text
   \param[in]     height   Its height's

   The numbers typed in, each kept to its range (one that is not a
   number left as it was): the display 200 to 10000 pixels, rotation
   0.01 to 180 degrees, translation 0.001 to 1000 units, zoom 1.001 to
   10 times.

-  28.12.26 Original   By: CLAUDE
*/
static void readSteps(LXPREFS *prefs, char steps[3][LX_NUMBER],
                      const char *width, const char *height)
{
   double value;
   int    number;

   if(sscanf(width, "%d", &number) == 1)
      prefs->width  = RANGECHECK(number, LX_DISPLAY_MIN, LX_DISPLAY_MAX);
   if(sscanf(height, "%d", &number) == 1)
      prefs->height = RANGECHECK(number, LX_DISPLAY_MIN, LX_DISPLAY_MAX);
   if(sscanf(steps[0], "%lf", &value) == 1)
      prefs->rot   = RANGECHECK(value, 0.01, 180.0);
   if(sscanf(steps[1], "%lf", &value) == 1)
      prefs->trans = RANGECHECK(value, 0.001, 1000.0);
   if(sscanf(steps[2], "%lf", &value) == 1)
      prefs->mag   = RANGECHECK(value, 1.001, 10.0);
}

/************************************************************************/
/*>static void applyColours(const LXPREFS *now, const LXPREFS *old)
   ----------------------------------------------------------------
*//**

   \param[in]     now      The new defaults
   \param[in]     old      Those before

   The colours and label font that have changed, now: a new drawing
   colour recolours the atoms and bonds in the old one.

-  28.12.26 Original   By: CLAUDE
*/
static void applyColours(const LXPREFS *now, const LXPREFS *old)
{
   int j, k, was = LxColour(gDrawColour);

   if(now->back  != old->back)  LxBackground = now->back;
   if(now->label != old->label) labelpen     = now->label;
   if(now->draw  != old->draw)
   {
      gDrawColour = now->draw;
      for(j = 0; j < NAtom; j++)
      {
         if(mol[j].atcol == was) mol[j].atcol = now->draw;
         for(k = 0; k < MAXLINK; k++)
         {
            if(mol[j].colour[k] == was) mol[j].colour[k] = now->draw;
         }
      }
   }
   if(now->family != old->family || now->style != old->style ||
      now->size   != old->size)
   {
      strcpy(labelfont, LxLabelFontName(now->family, now->style));
      labelsize = now->size;
      LxLabelFontApply();
   }
}

/************************************************************************/
/*>static void applyPrefs(const LXPREFS *now, const LXPREFS *old)
   --------------------------------------------------------------
*//**

   \param[in]     now      The new defaults
   \param[in]     old      Those before

   Those that have changed take effect now (the others stay as they
   are), and the display is redrawn.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 Spacefill Style's lighting
-  29.12.26 Three stick sizes
-  31.12.26 The cartoon's sizes
-  31.12.26 Lower case e, h, g and b as coil
*/
static void applyPrefs(const LXPREFS *now, const LXPREFS *old)
{
   int i;

   if(now->anim != old->anim) LxSetAnimSpeed(now->anim);
   applyColours(now, old);
   if(now->depthcue != old->depthcue)
   {
      DepthCueFlag = now->depthcue;
      if(DepthCueFlag)
      {
         Check(&MenuDepthCue);
         SetDCColours(MyScreen);
      }
      else
      {
         Uncheck(&MenuDepthCue);
         ResetDCColours(MyScreen);
      }
   }
   if(now->dimming != old->dimming) LxDimming   = now->dimming;
   if(now->gradual != old->gradual) gGradualDim = now->gradual;
   if(now->rot != old->rot)
   {
      rotstep = now->rot;
      sinxrot = sinyrot = sinzrot = sin(PI * rotstep / 180.0);
      cosxrot = cosyrot = coszrot = cos(PI * rotstep / 180.0);
   }
   if(now->trans != old->trans) transstep = now->trans;
   if(now->mag   != old->mag)   magstep   = now->mag;
   if(now->ball  != old->ball)  LxSetBallRadius(LX_UNCENTI(now->ball));
   for(i = 0; i < LX_NSTICK; i++)
   {
      if(now->stick[i] != old->stick[i])
         LxSetStickRadius(i, LX_UNCENTI(now->stick[i]));
   }
   if(now->width != old->width || now->height != old->height)
      LxSetDisplaySize(now->width, now->height);
   if(now->shine   != old->shine   || now->ambient != old->ambient ||
      now->lightLR != old->lightLR || now->lightUD != old->lightUD)
      LxSetLighting(now->shine, now->ambient, now->lightLR,
                    now->lightUD);
   if(memcmp(now->cartoon, old->cartoon, sizeof(now->cartoon)))
      LxSetCartoonSizes(LX_UNCENTI(now->cartoon[0]),
                        LX_UNCENTI(now->cartoon[1]),
                        LX_UNCENTI(now->cartoon[2]),
                        LX_UNCENTI(now->cartoon[3]));
   if(now->lowerCoil != old->lowerCoil)
      LxSetLowerCaseCoil(now->lowerCoil);
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>static void currentFill(LxDialog *d, void *data)
   ------------------------------------------------
*//**

   \param[in,out] d        The requester
   \param[in]     data     Unused

   Its Current button: every field shows the setting in use now (as
   the other menus and commands have made it; the display's size as
   it is), to be saved with Save.

-  29.12.26 Original   By: CLAUDE
-  31.12.26 The cartoon's sizes
-  31.12.26 Lower case e, h, g and b as coil
*/
static void currentFill(LxDialog *d, void *data)
{
   LXPREFS now;
   char    text[LX_NUMBER];
   int     width, height, i;

   (void)data;
   currentPrefs(&now);
   LxDisplaySize(&width, &height);
   if(width <= 0 || height <= 0)            /* none: as MoGLi has it   */
   {
      width  = ScrWidth;
      height = ScrHeight;
   }
   setNumber(d, sEntry.width, width);
   setNumber(d, sEntry.width + 1, height);
   setColourText(d, sEntry.back, LxColour(now.back));
   setColourText(d, sEntry.draw, LxColour(now.draw));
   setColourText(d, sEntry.label, LxColour(now.label));
   LxDialogSetToggle(d, 0, now.depthcue);
   LxDialogSetToggle(d, 1, now.gradual);
   setNumber(d, sEntry.dimming, now.dimming);
   setNumber(d, sEntry.anim, now.anim);
   sprintf(text, "%g", now.rot);
   LxDialogSet(d, sEntry.rot, text);
   sprintf(text, "%g", now.trans);
   LxDialogSet(d, sEntry.trans, text);
   sprintf(text, "%g", now.mag);
   LxDialogSet(d, sEntry.mag, text);
   setNumber(d, sEntry.family, now.family);
   setNumber(d, sEntry.family + 1, now.style);
   setNumber(d, sEntry.size, now.size);
   setNumber(d, sEntry.shine, now.shine);
   setNumber(d, sEntry.shine + 1, now.ambient);
   setNumber(d, sEntry.shine + 2, now.lightLR);
   setNumber(d, sEntry.shine + 3, now.lightUD);
   setNumber(d, sEntry.ball, now.ball);
   for(i = 0; i < LX_NSTICK; i++)
      setNumber(d, sEntry.ball + 1 + i, now.stick[i]);
   for(i = 0; i < LX_NCARTOON; i++)
      setNumber(d, sEntry.cartoon + i, now.cartoon[i]);
   LxDialogSetToggle(d, LX_TOGGLE_LOWER, now.lowerCoil);
}

/************************************************************************/
/*>static int prefsDialog(LXPREFS *prefs)
   --------------------------------------
*//**

   \param[in,out] prefs    The defaults shown: set from it if Save is
                           pressed
   \return                 TRUE if Save was (anything changed)

   The requester: six tabs, Display, Depth cueing, Animation, Labels,
   Render and Cartoon (entries 0-3, 4, 5-8, 9-12, 13-20 and 21-24;
   toggles 0 and 1 in Depth cueing, 2 in Cartoon), with OK and Cancel
   under them and Current (currentFill()) at the bottom left.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 Spacefill
-  29.12.26 Two columns
-  29.12.26 Three stick sizes
-  29.12.26 Five tabs; Current
-  31.12.26 Cartoon
-  31.12.26 Cartoon's toggle
*/
static int prefsDialog(LXPREFS *prefs)
{
   LxDialog *d;
   char      width[LX_NUMBER], height[LX_NUMBER],
             steps[3][LX_NUMBER], *file = LxPrefsFile(TRUE), *text;
   int       saved;

   sprintf(width, "%d", prefs->width);
   sprintf(height, "%d", prefs->height);
   sprintf(steps[0], "%g", prefs->rot);
   sprintf(steps[1], "%g", prefs->trans);
   sprintf(steps[2], "%g", prefs->mag);
   text = g_strdup_printf("The defaults MoGLi starts with, kept in\n"
                          "%s.\nSave keeps them, and makes those "
                          "changed take effect now. Current shows the "
                          "settings in use now.", file);
   d = lx_dialog_new("MoGLi Preferences", text);
   addDisplayTab(d, prefs, width, height);
   addDepthTab(d, prefs);
   addAnimationTab(d, prefs, steps);
   addLabelTab(d, prefs);
   addRenderTab(d, prefs);
   addCartoonTab(d, prefs);
   LxDialogFootAction(d, "Current", currentFill, NULL);
   sChanged = FALSE;
   LxDialogOnChange(d, prefsChanged, NULL);
   saved = (lx_dialog_run(d, "_OK", NULL) == LX_OK && sChanged);
   if(saved) readSteps(prefs, steps, width, height);
   lx_dialog_free(d);
   g_free(text);
   g_free(file);
   return(saved);
}

/************************************************************************/
/*>void LxPreferences(void)
   ------------------------
*//**

   File > Preferences: the requester; Save writes the preferences file
   and makes the defaults changed take effect.

-  28.12.26 Original   By: CLAUDE
*/
void LxPreferences(void)
{
   LXPREFS prefs, old;

   if(!sRead) currentPrefs(&sPrefs);
   sRead = TRUE;
   if(sPrefs.width <= 0 || sPrefs.height <= 0) /* the default's        */
   {
      sPrefs.width  = gDefaultDisplayWidth;
      sPrefs.height = gDefaultDisplayHeight;
   }
   sPrefs.back  = LxColour(sPrefs.back); /* as #RRGGBB                 */
   sPrefs.draw  = LxColour(sPrefs.draw);
   sPrefs.label = LxColour(sPrefs.label);
   prefs = old = sPrefs;
   if(!prefsDialog(&prefs)) return;
   sPrefs = prefs;
   if(savePrefs(&prefs)) applyPrefs(&prefs, &old);
}
