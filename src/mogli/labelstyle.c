/************************************************************************/
/**

   Program:    MoGLi
   \file       labelstyle.c

   \version    V1.3.1
   \date       31.12.26
   \brief      Display > Labels > Style: the labels' colour, font,
               style and size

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
   The labels (atom labels, and the other text in the label colour:
   the torsion angle) have one colour (labelpen), font (labelfont, a
   PostScript font name) and size (labelsize, in points), on the
   screen and in the PostScript and PDF plots alike (the HPGL plot
   takes the size alone). The font is one of three families, each
   Regular, Bold, Italic or Bold Italic: Sans (Helvetica in the
   plots), Serif (Times) and Monospace (Courier, as at first).
   mog.def's LABELFONT and LABELSIZE set them at the start; a
   LABELFONT not among them is kept for the plots, the screen using
   the family and style its name suggests.

**************************************************************************

   Usage:
   ======
   LxLabelStyle() is Display > Labels > Style; LxLabelFontApply()
   gives the screen the font after mog.def is read. File >
   Preferences (prefs.c) offers the same fonts: LxLabelFamilies(),
   LxLabelStyles(), LxLabelFontParse() and LxLabelFontName().

**************************************************************************

   Revision History:
   =================
-  V1.0.0    28.12.26 Original (Display > Labels > Colour was
                      LxLabelColour() in colour.c)   By: CLAUDE
-  V1.1.0    28.12.26 The fonts for File > Preferences   By: CLAUDE
-  V1.1.1    29.12.26 The requester stays open on Apply   By: CLAUDE
-  V1.2.0    30.12.26 "Hide labels of hidden atoms" (gLabelHide)
                      By: CLAUDE
-  V1.3.0    31.12.26 Cancel undoes Apply   By: CLAUDE
-  V1.3.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_NFAMILY        3          /* Sans, Serif, Monospace         */
#define LX_NSTYLE         4          /* Regular, Bold, Italic, both    */
#define LX_MONOSPACE      2          /* the family at first            */

/************************************************************************/
/* Globals
*/
typedef struct
{
   const char *family,               /* Cairo's name for it            */
              *ps[LX_NSTYLE];        /* PostScript's, by style         */
}  LXLABELFONT;

/* Each atom's label hidden while the atom is hidden behind a sphere or
   bond (LxGLLabelDepth()); FALSE: all drawn over everything, as before
   (30.12.26)
*/
int gLabelHide = TRUE;

static const LXLABELFONT sFonts[LX_NFAMILY] =
{
   {"Sans",      {"Helvetica", "Helvetica-Bold", "Helvetica-Oblique",
                  "Helvetica-BoldOblique"}},
   {"Serif",     {"Times-Roman", "Times-Bold", "Times-Italic",
                  "Times-BoldItalic"}},
   {"Monospace", {"Courier", "Courier-Bold", "Courier-Oblique",
                  "Courier-BoldOblique"}}
};

/* The families' and styles' names, as the requesters list them        */
static const char *const sFamilyNames[LX_NFAMILY + 1] =
{
   "Sans (Helvetica)", "Serif (Times)", "Monospace (Courier)", NULL
};
static const char *const sStyleNames[LX_NSTYLE + 1] =
{
   "Regular", "Bold", "Italic", "Bold Italic", NULL
};

/************************************************************************/
/* Prototypes
*/
static void parseLabelFont(const char *name, int *family, int *style);
static int  hasWord(const char *name, const char *word);
static void restoreStyle(const char *font, int colour, int size,
                         int hide);
static LxDialog *labelStyleDialog(int *colour, int *family,
                                  int *style, int *size, int *hide);

/************************************************************************/
/*>static int hasWord(const char *name, const char *word)
   ------------------------------------------------------
*//**

   \param[in]     name     A font name
   \param[in]     word     A word, in lower case
   \return                 Whether word is in name, in any case

-  28.12.26 Original   By: CLAUDE
*/
static int hasWord(const char *name, const char *word)
{
   size_t length = strlen(word);

   for(; *name; name++)
   {
      if(!strncasecmp(name, word, length)) return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>static void parseLabelFont(const char *name, int *family, int *style)
   ---------------------------------------------------------------------
*//**

   \param[in]     name     A PostScript font name (labelfont)
   \param[out]    family   Its family (sFonts' index)
   \param[out]    style    Its style: 0 Regular, 1 Bold, 2 Italic, 3
                           Bold Italic

   One of sFonts' names (in any case) is that font; any other is taken
   by the words in it: Helvetica or Arial is Sans, Times Serif, and
   anything else Monospace; Bold, and Italic or Oblique, its style.

-  28.12.26 Original   By: CLAUDE
*/
static void parseLabelFont(const char *name, int *family, int *style)
{
   int f, s;

   for(f = 0; f < LX_NFAMILY; f++)
   {
      for(s = 0; s < LX_NSTYLE; s++)
      {
         if(!strcasecmp(name, sFonts[f].ps[s]))
         {
            *family = f;
            *style  = s;
            return;
         }
      }
   }
   *family = (hasWord(name, "helvetica") || hasWord(name, "arial")) ? 0
             : hasWord(name, "times") ? 1 : LX_MONOSPACE;
   *style  = (hasWord(name, "bold") ? 1 : 0) +
             ((hasWord(name, "italic") || hasWord(name, "oblique"))
              ? 2 : 0);
}

/************************************************************************/
/*>void LxLabelFontApply(void)
   ---------------------------
*//**

   Gives the screen's text (lx_text()) the labels' font and size:
   labelfont's family and style, labelsize points.

-  28.12.26 Original   By: CLAUDE
*/
void LxLabelFontApply(void)
{
   int family, style;

   parseLabelFont(labelfont, &family, &style);
   LxTextFont(sFonts[family].family, style & 1, (style & 2) != 0,
              (double)labelsize);
}

/************************************************************************/
/*>static LxDialog *labelStyleDialog(int *colour, int *family,
                                     int *style, int *size, int *hide)
   ----------------------------------------------------------------------
*//**

   \param[in,out] colour   The labels' colour
   \param[in,out] family   Their font's family (sFonts' index)
   \param[in,out] style    Its style (0-3)
   \param[in,out] size     Its size in points
   \param[in,out] hide     Hide the labels of hidden atoms
   \return                 The requester, to be run (and freed)

   The requester: Colour (entry 0, the colour chooser), Font and Style
   (entries 1 and 2, drop-down lists), Size (entry 3, a slider) and
   "Hide labels of hidden atoms" (toggle 0).

-  28.12.26 Original   By: CLAUDE
-  29.12.26 Made, not run: it stays open on Apply
-  30.12.26 Hide labels of hidden atoms
*/
static LxDialog *labelStyleDialog(int *colour, int *family,
                                  int *style, int *size, int *hide)
{
   static const char *const names[]  = {"", "Style"};
   const char *const       *items[2];
   int                     *values[2];
   LxDialog *dialog;

   items[0]  = sFamilyNames;
   items[1]  = sStyleNames;
   values[0] = family;
   values[1] = style;

   dialog = lx_dialog_new("Label Style",
                     "The atom labels' (and torsion angle's) colour, "
                     "font and size, on the screen and in the plots");
   lx_dialog_entries_colour(dialog, "Colour:", 0, NULL, NULL, NULL,
                            NULL, colour);
   LxDialogEntriesChoices(dialog, "Font:", 0, NULL, NULL, NULL, 2,
                          names, items, values);
   lx_dialog_scale(dialog, "Size:", size, LX_LABEL_SIZE_MIN,
                   LX_LABEL_SIZE_MAX, "pt");
   lx_dialog_toggle(dialog, "Hide labels of hidden atoms", hide, -1, -1);
   return(dialog);
}

/************************************************************************/
/*>void LxLabelStyle(void)
   -----------------------
*//**

   Display > Labels > Style: its requester, until OK or Cancel. Apply
   (and OK) sets labelpen, labelfont, labelsize and gLabelHide and
   redraws; Cancel puts them back as they were when it was opened
   (restoreStyle()), though Apply has been pressed.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 The requester stays open on Apply
-  30.12.26 Hide labels of hidden atoms (gLabelHide)
-  31.12.26 Cancel puts back what Apply changed
*/
void LxLabelStyle(void)
{
   int       colour = labelpen,
             size   = labelsize,
             hide   = gLabelHide,
             applied = FALSE,
             family, style, ret;
   const int oldColour = labelpen,         /* for Cancel               */
             oldSize   = labelsize,
             oldHide   = gLabelHide;
   char      font[sizeof(labelfont)];
   LxDialog *dialog;

   strcpy(font, labelfont);

   parseLabelFont(labelfont, &family, &style);
   if(size < LX_LABEL_SIZE_MIN) size = LX_LABEL_SIZE_MIN;
   if(size > LX_LABEL_SIZE_MAX) size = LX_LABEL_SIZE_MAX;
   dialog = labelStyleDialog(&colour, &family, &style, &size, &hide);
   do
   {
      ret = lx_dialog_run(dialog, "_OK", "_Apply");
      if(ret == LX_OK || ret == LX_APPLY)
      {
         labelpen  = colour;
         labelsize = size;
         gLabelHide = hide;
         strcpy(labelfont, sFonts[family].ps[style]);
         LxLabelFontApply();
         RefreshDisplay(TRUE);
         applied = TRUE;
      }
   }  while(ret == LX_APPLY);
   lx_dialog_free(dialog);
   if(ret != LX_OK && applied)             /* Cancel: as it was before */
      restoreStyle(font, oldColour, oldSize, oldHide);
}

/************************************************************************/
/*>static void restoreStyle(const char *font, int colour, int size,
                            int hide)
   ----------------------------------------------------------------
*//**

   \param[in]     font     The labels' font before the requester
   \param[in]     colour   Their colour
   \param[in]     size     Their size
   \param[in]     hide     gLabelHide

   Display > Labels > Style's Cancel after Apply: the labels as they
   were, redrawn.

-  31.12.26 Original   By: CLAUDE
*/
static void restoreStyle(const char *font, int colour, int size,
                         int hide)
{
   labelpen   = colour;
   labelsize  = size;
   gLabelHide = hide;
   strcpy(labelfont, font);
   LxLabelFontApply();
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxLabelFontParse(const char *name, int *family, int *style)
   ----------------------------------------------------------------
*//**

   \param[in]     name     A PostScript font name (labelfont)
   \param[out]    family   Its family (LxLabelFamilies()' index)
   \param[out]    style    Its style (LxLabelStyles()' index)

   parseLabelFont(), for File > Preferences.

-  28.12.26 Original   By: CLAUDE
*/
void LxLabelFontParse(const char *name, int *family, int *style)
{
   parseLabelFont(name, family, style);
}

/************************************************************************/
/*>const char *LxLabelFontName(int family, int style)
   --------------------------------------------------
*//**

   \param[in]     family   A family (LxLabelFamilies()' index)
   \param[in]     style    A style (LxLabelStyles()' index)
   \return                 Its PostScript font name (Courier at first)

-  28.12.26 Original   By: CLAUDE
*/
const char *LxLabelFontName(int family, int style)
{
   if(family < 0 || family >= LX_NFAMILY) family = LX_MONOSPACE;
   if(style  < 0 || style  >= LX_NSTYLE)  style  = 0;
   return(sFonts[family].ps[style]);
}

/************************************************************************/
/*>const char *const *LxLabelFamilies(void)
   ----------------------------------------
*//**

   \return                 The fonts' families' names, NULL after the
                           last

-  28.12.26 Original   By: CLAUDE
*/
const char *const *LxLabelFamilies(void)
{
   return(sFamilyNames);
}

/************************************************************************/
/*>const char *const *LxLabelStyles(void)
   --------------------------------------
*//**

   \return                 The fonts' styles' names, NULL after the
                           last

-  28.12.26 Original   By: CLAUDE
*/
const char *const *LxLabelStyles(void)
{
   return(sStyleNames);
}
