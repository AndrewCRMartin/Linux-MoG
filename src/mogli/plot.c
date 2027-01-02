/************************************************************************/
/**

   Program:    MoGLi
   \file       plot.c

   \version    V1.4.1
   \date       02.01.27
   \brief      File > Plot's requester, and File > Print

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
   File > Plot (LxPlot()) asks, in one requester, for the plot's
   format (radio buttons: PNG, PDF, Colour PostScript, Black & White
   PostScript, HPGL), then for its file, and writes it, as the
   Amiga's File > Plot sub-menu and File > Paper did:

   - The paper, for PDF, PostScript and HPGL: A3, A4, A5, B4, B5,
     Letter, Legal or Tabloid, portrait or landscape, or Custom (a
     width and height), in millimetres or inches. The picture is
     fitted to the page (gPlotFit): as large as it can be inside the
     margin, the window's shape, centred; or, with Fit unticked, its
     size and offset (from the page's lower left) are as typed in, as
     File > Paper's were (PSxpicsize, PSypicsize, PSxoffset,
     PSyoffset; mog.def's SIZE and OFFSET untick Fit). The page's size
     goes in the PostScript (gPSPageWidth, gPSPageHeight; not an
     EPSF's), and so the PDF. Encapsulated PostScript (EPSF) and
     Outline (boxit) are File > Paper's. HPGL takes the picture's
     size, its offset as before.
   - Black outlines round the atoms, for PDF and PostScript
     (gPlotAtomOutlines, at first on): each sphere outlined in black
     (psballs.c), so that light ones show on white paper; File >
     Print's too.
   - The background colour, for PDF and Colour PostScript
     (gPlotBackground, at first on): the picture filled with it, as on
     the screen; or else on white paper, a colour too light to see on
     white drawn black (LxColourPlot(), pdfplot.c). File > Print is
     always on white paper.
   With a cartoon, worms, a surface or a slab, the PDF and PostScript
   plots (and File > Print) are a picture of the display, drawn again
   at the plot's size (LxPlotPixels(), as the PNG is), as OpenGL alone
   can draw them (LxPicturePlot(), pdfplot.c).
   - The pixels, for PNG: as the window (its picture, as before), two
     or four times the window's, 1920 x 1080, 3840 x 2160, or Custom.
     Other than the window's, the picture is drawn again at that size
     (pngAtSize()): the view k times bigger, k the most that fits it
     (the rest the background), its labels' text and lines k times as
     big.

   File > Print (LxPrintPlot()) opens the system's print dialog
   (LxPrint(), src/gtk/mog_print.c) and prints the picture as a PDF
   in the screen's colours on white paper, as Colour PostScript has
   them, fitted to the paper chosen there, inside the margin set here.

**************************************************************************

   Usage:
   ======
   LxPlot() and LxPrintPlot(), from the File menu (main.c).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    28.12.26 Original   By: CLAUDE
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.1.0    31.12.26 Black outlines round the atoms, or not
                      (gPlotAtomOutlines)   By: CLAUDE
-  V1.2.0    31.12.26 The background colour, or not (gPlotBackground)
                      By: CLAUDE
-  V1.3.0    31.12.26 LxPlotPixels(): the display drawn again for the
                      PDF and PostScript plots' pictures   By: CLAUDE
-  V1.4.0    31.12.26 LxPlotCommand() and the plot settings' functions:
                      PLOT, PAPER and the like   By: CLAUDE
-  V1.4.1    02.01.27 The requester's OK labelled OK, not Plot
                      By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dos.h>                   /* getcd() (SAS/C; the shim)        */

#include "includes.h"
#include "mog.h"
#include "ps.h"
#include "pdfplot.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_FORMAT_PNG      0          /* File > Plot's formats         */
#define LX_FORMAT_PDF      1
#define LX_FORMAT_PSCOLOUR 2
#define LX_FORMAT_PSBW     3
#define LX_FORMAT_HPGL     4

#define LX_PAPER_A4        1          /* sPapers[]: at first           */
#define LX_PAPER_CUSTOM    8          /* typed in                      */
#define LX_NPAPER          9

#define LX_PIXELS_WINDOW   0          /* sPixelSizes[]: the window's   */
#define LX_PIXELS_CUSTOM   5          /* typed in                      */
#define LX_NPIXELS         6
#define LX_PIXELS_MAX      10000      /* each way                      */

#define LX_MM              (72.0 / 25.4)       /* points a millimetre  */
#define LX_INCH            72.0                /* points an inch       */
#define LX_FIELD           16         /* a number's field (bytes)      */

/* The requester's entries (a script's entry numbers)                  */
#define E_PAPER            0          /* drop-down lists               */
#define E_ORIENT           1
#define E_UNITS            2
#define E_PAGEW            3          /* the page: width, height       */
#define E_PAGEH            4
#define E_MARGIN           5
#define E_PICW             6          /* the picture: size, offset     */
#define E_PICH             7
#define E_OFFX             8
#define E_OFFY             9
#define E_PIXELS           10         /* drop-down list                */
#define E_PIXW             11         /* the PNG's pixels              */
#define E_PIXH             12
#define T_FIT              0          /* its toggles                   */
#define T_EPSF             1
#define T_OUTLINE          2
#define T_ATOMOUTLINES     3
#define T_BACKGROUND       4

/************************************************************************/
/* Globals
*/
/* Fit the picture to the page (mog.def's SIZE and OFFSET: not)        */
int gPlotFit = TRUE;
/* The PDF's and PostScript's spheres outlined in black                */
int gPlotAtomOutlines = TRUE;
/* The PDF and Colour PostScript on the background colour (or else on
   white paper)
*/
int gPlotBackground = TRUE;

/* A paper: its name and size (points), portrait                       */
typedef struct
{
   const char *name;
   double      width, height;
} PAPER;

static const PAPER sPapers[LX_NPAPER] =
{
   {"A3",     841.89, 1190.55}, {"A4",     595.28,  841.89},
   {"A5",     419.53,  595.28}, {"B4",     708.66, 1000.63},
   {"B5",     498.90,  708.66}, {"Letter", 612.00,  792.00},
   {"Legal",  612.00, 1008.00}, {"Tabloid", 792.00, 1224.00},
   {"Custom",   0.00,    0.00}
};

/* PNG pixel sizes: times the window's (<= 4) or pixels                */
static const int sPixelSizes[LX_NPIXELS][2] =
{
   {1, 1}, {2, 2}, {4, 4}, {1920, 1080}, {3840, 2160}, {0, 0}
};

/* File > Plot's settings, kept for the next                           */
static int    sFormat       = LX_FORMAT_PDF,
              sPaper        = LX_PAPER_A4,
              sLandscape    = FALSE,
              sInches       = FALSE,
              sPixels       = LX_PIXELS_WINDOW,
              sPixelWidth   = 1920,
              sPixelHeight  = 1080;
static double sCustomWidth  = 595.28,          /* points               */
              sCustomHeight = 841.89,
              sMargin       = 15.0 * LX_MM;

/* While the requester is open: what its fields were last filled from,
   so that a change refills only what follows from it (all of it as
   they are filled from their buffers: LxDialogFilling())
*/
typedef struct
{
   int    paper, landscape, inches, fit, pixels;
   double pageWidth, pageHeight, margin;
} SHOWN;

/************************************************************************/
/* Prototypes
*/
int IFFPlot(APTR object);                        /* rou1.c             */
int HPGLPlot(APTR object);
int MakeDispArray(void);                         /* rou2a.c            */
static void pagePoints(int paper, int landscape, double *width,
                       double *height);
static void fitPicture(double width, double height, double margin,
                       double picture[4]);
static void plotPage(void);
static void pixelSize(int pixels, int *width, int *height);
static void setDisplay(int width, int height);
static int pngAtSize(char *file, int width, int height);
static int renderAtSize(int width, int height, const char *file,
                        unsigned char **pixels, int white);
static void plotPNG(void);
static void showLength(LxDialog *d, int entry, double points,
                       int inches);
static double readLength(const char *text, int inches);
static void changeUnits(LxDialog *d, SHOWN *shown, int inches);
static void showPaper(LxDialog *d, SHOWN *shown, int inches);
static void showPicture(LxDialog *d, SHOWN *shown, int inches);
static void showPixels(LxDialog *d, SHOWN *shown);
static void plotChanged(LxDialog *d, void *data);
static void fillFields(char fields[][LX_FIELD]);
static int readFields(char fields[][LX_FIELD]);
static void addFields(LxDialog *d, char fields[][LX_FIELD], int *lists);
static int plotDialog(void);
static int printPDF(const char *pdf, double width, double height,
                    void *data);

/************************************************************************/
/*>static void pagePoints(int paper, int landscape, double *width,
                          double *height)
   ---------------------------------------------------------------
*//**

   \param[in]     paper     An sPapers[] number
   \param[in]     landscape TRUE: turned, wider than tall
   \param[out]    width     The page's width (points)
   \param[out]    height    Its height

   Custom's is sCustomWidth x sCustomHeight, as given, either way.

-  28.12.26 Original   By: CLAUDE
*/
static void pagePoints(int paper, int landscape, double *width,
                       double *height)
{
   double turn;

   if(paper == LX_PAPER_CUSTOM)
   {
      *width  = sCustomWidth;
      *height = sCustomHeight;
      return;
   }
   *width  = sPapers[paper].width;
   *height = sPapers[paper].height;
   if(landscape)
   {
      turn    = *width;
      *width  = *height;
      *height = turn;
   }
}

/************************************************************************/
/*>static void fitPicture(double width, double height, double margin,
                          double picture[4])
   -----------------------------------------------------------------
*//**

   \param[in]     width    The page's width (points)
   \param[in]     height   Its height
   \param[in]     margin   Its margin, all round (points)
   \param[out]    picture  The picture's width, height, x and y offset
                           (from the page's lower left), in inches, as
                           PSxpicsize, PSypicsize, PSxoffset, PSyoffset

   As big as it can be inside the margin, the shape of the window, in
   the middle of the page.

-  28.12.26 Original   By: CLAUDE
*/
static void fitPicture(double width, double height, double margin,
                       double picture[4])
{
   double shape = (double)ScrHeight / (double)ScrWidth,
          room  = width  - 2.0 * margin,
          tall  = height - 2.0 * margin;

   if(room < 1.0) room = 1.0;
   if(tall < 1.0) tall = 1.0;
   if(room * shape > tall) room = tall / shape;
   picture[0] = room / LX_INCH;
   picture[1] = room * shape / LX_INCH;
   picture[2] = (width  - room) / 2.0 / LX_INCH;
   picture[3] = (height - room * shape) / 2.0 / LX_INCH;
}

/************************************************************************/
/*>static void plotPage(void)
   --------------------------
*//**

   For a PDF, PostScript or HPGL plot: the page's size (gPSPageWidth,
   gPSPageHeight) as File > Plot gives it, and, if it fits it
   (gPlotFit), the picture's size and offset (PSxpicsize ...), to the
   window's shape now.

-  28.12.26 Original   By: CLAUDE
*/
static void plotPage(void)
{
   double picture[4];

   pagePoints(sPaper, sLandscape, &gPSPageWidth, &gPSPageHeight);
   if(gPlotFit)
   {
      fitPicture(gPSPageWidth, gPSPageHeight, sMargin, picture);
      PSxpicsize = picture[0];
      PSypicsize = picture[1];
      PSxoffset  = picture[2];
      PSyoffset  = picture[3];
   }
}

/************************************************************************/
/*>static void pixelSize(int pixels, int *width, int *height)
   ----------------------------------------------------------
*//**

   \param[in]     pixels   An sPixelSizes[] number
   \param[out]    width    The PNG's width (pixels)
   \param[out]    height   Its height

   Custom's is sPixelWidth x sPixelHeight.

-  28.12.26 Original   By: CLAUDE
*/
static void pixelSize(int pixels, int *width, int *height)
{
   if(pixels == LX_PIXELS_CUSTOM)
   {
      *width  = sPixelWidth;
      *height = sPixelHeight;
   }
   else if(sPixelSizes[pixels][0] <= 4)            /* times the window */
   {
      *width  = ScrWidth  * sPixelSizes[pixels][0];
      *height = ScrHeight * sPixelSizes[pixels][1];
   }
   else
   {
      *width  = sPixelSizes[pixels][0];
      *height = sPixelSizes[pixels][1];
   }
}

/************************************************************************/
/*>static void setDisplay(int width, int height)
   ---------------------------------------------
*//**

   \param[in]     width    The display's width (pixels)
   \param[in]     height   Its height

   MoGLi's display that size, the molecule drawn again in it, centred,
   as when the window is resized (main.c's LxResized()).

-  28.12.26 Original   By: CLAUDE
*/
static void setDisplay(int width, int height)
{
   ScrWidth      = width;
   ScreenWidth   = ScrWidth + 100;
   HalfScrWidth  = ScrWidth / 2.0;
   ScrHeight     = height;
   HalfScrHeight = ScrHeight / 2.0;
   MakeDispArray();
   SetView1();
   rp = rp1;
   RefreshDisplay(1);
   SwapView(MyScreen);
}

/************************************************************************/
/*>static int pngAtSize(char *file, int width, int height)
   -------------------------------------------------------
*//**

   \param[in]     file     The PNG file
   \param[in]     width    Its width (pixels)
   \param[in]     height   Its height
   \return                 TRUE if written

   The display drawn again width x height and saved (renderAtSize()).

-  28.12.26 Original   By: CLAUDE
-  31.12.26 renderAtSize()
*/
static int pngAtSize(char *file, int width, int height)
{
   return(renderAtSize(width, height, file, NULL, FALSE));
}

/************************************************************************/
/*>unsigned char *LxPlotPixels(int width, int height, int white)
   -------------------------------------------------------------
*//**

   \param[in]     width    The picture's width (pixels)
   \param[in]     height   Its height
   \param[in]     white    TRUE: on white, not the background colour
   \return                 Its pixels, from the top row down, each red,
                           green and blue (a byte each; freed with
                           free()); NULL if it could not be drawn (a
                           message has said so)

   The display drawn again width x height (renderAtSize()), for the PDF
   and PostScript plots of what only OpenGL draws (pdfplot.c).

-  31.12.26 Original   By: CLAUDE
*/
unsigned char *LxPlotPixels(int width, int height, int white)
{
   unsigned char *pixels = NULL;

   renderAtSize(width, height, NULL, &pixels, white);
   return(pixels);
}

/************************************************************************/
/*>static int renderAtSize(int width, int height, const char *file,
                           unsigned char **pixels, int white)
   ----------------------------------------------------------------
*//**

   \param[in]     width    The picture's width (pixels)
   \param[in]     height   Its height
   \param[in]     file     NULL, or the PNG file to save it as
   \param[out]    pixels   With no file: its pixels (LxRenderPixels())
   \param[in]     white    TRUE: on white, not the background colour
   \return                 TRUE if drawn (and saved)

   The display drawn again width x height (LxRenderBegin()), the view
   scale times bigger, scale the most that fits it, and saved or its
   pixels kept; then the window's display as it was: each atom's h
   (its scale) put back as it was, not zoomed back (no rounding), and
   the background colour. On white, a label colour too light to see
   on it is black, as the PDF and PostScript plots have it.

-  28.12.26 Original (pngAtSize())   By: CLAUDE
-  31.12.26 Its pixels, or on white, for the PDF and PostScript plots
*/
static int renderAtSize(int width, int height, const char *file,
                        unsigned char **pixels, int white)
{
   int    keepWidth  = ScrWidth,
          keepHeight = ScrHeight,
          keepColour = LxBackground,
          keepLabel  = labelpen,
          ok         = FALSE,
          pixelWidth, pixelHeight,
          j;
   double scale      = (double)width / ScrWidth;
   REAL   *keep;

   if((double)height / ScrHeight < scale)
      scale = (double)height / ScrHeight;
   LxGLBake();
   if((keep = (REAL *)malloc((NAtom + 1) * sizeof(REAL))) == NULL)
   {
      ReqMessage(DWindow, "No memory for the picture", 0);
      return(FALSE);
   }
   for(j = 0; j < NAtom; j++) keep[j] = mol[j].h;
   if(white)
   {
      unsigned long rgb = lx_rgb(labelpen);
      double        c[3];

      c[0] = ((rgb >> 16) & 0xFF) / 255.0;
      c[1] = ((rgb >> 8)  & 0xFF) / 255.0;
      c[2] =  (rgb        & 0xFF) / 255.0;
      if(LxNearWhite(c)) labelpen = LX_RGB | 0x000000;
      LxBackground = LX_RGB | 0xFFFFFF;
   }
   if(LxRenderBegin(width, height, scale))
   {
      LxGLCrossScale(scale);
      LxGLZoom(scale);
      setDisplay(width, height);
      if(file)
      {
         ok = LxRenderSave(file);
      }
      else
      {
         *pixels = LxRenderPixels(&pixelWidth, &pixelHeight);
         ok      = (*pixels != NULL);
         if(!ok) ReqMessage(DWindow, "No memory for the picture", 0);
      }
      LxRenderEnd();
      LxGLCrossScale(1.0);
      for(j = 0; j < NAtom; j++) mol[j].h = keep[j];
      LxBackground = keepColour;
      labelpen     = keepLabel;
      setDisplay(keepWidth, keepHeight);
   }
   else
   {
      LxBackground = keepColour;
      labelpen     = keepLabel;
      ReqMessage(DWindow, "Unable to draw the picture", 0);
   }
   free(keep);
   return(ok);
}

/************************************************************************/
/*>static void plotPNG(void)
   -------------------------
*//**

   File > Plot's PNG: the window's picture (IFFPlot()), or drawn again
   at the pixels chosen, after the file requester.

-  28.12.26 Original   By: CLAUDE
*/
static void plotPNG(void)
{
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];
   static int  firstCall = TRUE;
   int         width, height;

   pixelSize(sPixels, &width, &height);
   if(sPixels == LX_PIXELS_WINDOW ||
      (width == ScrWidth && height == ScrHeight))
   {
      IFFPlot(NULL);
      return;
   }
   if(firstCall)
   {
      firstCall = FALSE;
      fname[0]  = '\0';
      getcd(0, fdir);
      file[0]   = '\0';
   }
   if(GetAFile(AslBase, DWindow, MyScreen, "Write PNG Picture",
               fname, fdir, file))
   {
      WaitPointer(DWindow);
      pngAtSize(file, width, height);
      ClearPointerV2(DWindow);
   }
   RefreshDisplay(0);
}

/************************************************************************/
/*>static void showLength(LxDialog *d, int entry, double points,
                          int inches)
   -------------------------------------------------------------
*//**

   \param[in]     d        File > Plot's requester
   \param[in]     entry    A length's field
   \param[in]     points   The length (points)
   \param[in]     inches   TRUE: shown in inches; FALSE: millimetres

-  28.12.26 Original   By: CLAUDE
*/
static void showLength(LxDialog *d, int entry, double points, int inches)
{
   char text[LX_FIELD];

   if(inches) snprintf(text, sizeof(text), "%.2f", points / LX_INCH);
   else       snprintf(text, sizeof(text), "%.1f", points / LX_MM);
   LxDialogSetEntryText(d, entry, text);
}

/************************************************************************/
/*>static double readLength(const char *text, int inches)
   ------------------------------------------------------
*//**

   \param[in]     text     A length, as typed
   \param[in]     inches   TRUE: in inches; FALSE: millimetres
   \return                 It in points

-  28.12.26 Original   By: CLAUDE
*/
static double readLength(const char *text, int inches)
{
   return(atof(text) * (inches ? LX_INCH : LX_MM));
}

/************************************************************************/
/*>static void changeUnits(LxDialog *d, SHOWN *shown, int inches)
   --------------------------------------------------------------
*//**

   \param[in]     d        File > Plot's requester
   \param[in,out] shown    What its fields show: their units
   \param[in]     inches   The units chosen now

   If the units have changed, each length (page, margin, picture,
   offset) is shown again in them, the same length.

-  28.12.26 Original   By: CLAUDE
*/
static void changeUnits(LxDialog *d, SHOWN *shown, int inches)
{
   int entry;

   if(inches == shown->inches) return;
   for(entry = E_PAGEW; entry <= E_OFFY; entry++)
   {
      showLength(d, entry,
                 readLength(LxDialogEntryText(d, entry), shown->inches),
                 inches);
   }
   shown->inches = inches;
}

/************************************************************************/
/*>static void showPaper(LxDialog *d, SHOWN *shown, int inches)
   ------------------------------------------------------------
*//**

   \param[in]     d        File > Plot's requester
   \param[in,out] shown    What its fields show: the paper
   \param[in]     inches   The units

   The page's size, as the paper and orientation chosen give it, if
   either has changed (Custom's as typed in; orientation then greyed
   out).

-  28.12.26 Original   By: CLAUDE
*/
static void showPaper(LxDialog *d, SHOWN *shown, int inches)
{
   int    paper     = LxDialogComboActive(d, E_PAPER),
          landscape = LxDialogComboActive(d, E_ORIENT);
   double width, height;

   if(paper < 0 || paper >= LX_NPAPER) paper = LX_PAPER_A4;
   if(paper != LX_PAPER_CUSTOM &&
      (paper != shown->paper || landscape != shown->landscape))
   {
      pagePoints(paper, landscape, &width, &height);
      showLength(d, E_PAGEW, width, inches);
      showLength(d, E_PAGEH, height, inches);
   }
   shown->paper     = paper;
   shown->landscape = landscape;
}

/************************************************************************/
/*>static void showPicture(LxDialog *d, SHOWN *shown, int inches)
   --------------------------------------------------------------
*//**

   \param[in]     d        File > Plot's requester
   \param[in,out] shown    What its fields show: the page and margin
                           the picture was fitted to
   \param[in]     inches   The units

   With Fit ticked, the picture's size and offset fitted to the page
   and margin shown, if they (or Fit) have changed; with it unticked,
   as they are (to be typed in, from the last fitted).

-  28.12.26 Original   By: CLAUDE
*/
static void showPicture(LxDialog *d, SHOWN *shown, int inches)
{
   int    fit    = LxDialogToggleActive(d, T_FIT), k;
   double width  = readLength(LxDialogEntryText(d, E_PAGEW), inches),
          height = readLength(LxDialogEntryText(d, E_PAGEH), inches),
          margin = readLength(LxDialogEntryText(d, E_MARGIN), inches),
          picture[4];

   if(fit && (!shown->fit || width != shown->pageWidth ||
              height != shown->pageHeight || margin != shown->margin))
   {
      fitPicture(width, height, margin, picture);
      for(k = 0; k < 4; k++)
      {
         showLength(d, E_PICW + k, picture[k] * LX_INCH, inches);
      }
   }
   shown->fit        = fit;
   shown->pageWidth  = width;
   shown->pageHeight = height;
   shown->margin     = margin;
}

/************************************************************************/
/*>static void showPixels(LxDialog *d, SHOWN *shown)
   -------------------------------------------------
*//**

   \param[in]     d        File > Plot's requester
   \param[in,out] shown    What its fields show: the pixel size chosen

   The PNG's width and height, as the size chosen gives them, if it
   has changed (Custom's as typed in).

-  28.12.26 Original   By: CLAUDE
*/
static void showPixels(LxDialog *d, SHOWN *shown)
{
   int  pixels = LxDialogComboActive(d, E_PIXELS),
        width, height;
   char text[LX_FIELD];

   if(pixels < 0 || pixels >= LX_NPIXELS) pixels = LX_PIXELS_WINDOW;
   if(pixels != LX_PIXELS_CUSTOM && pixels != shown->pixels)
   {
      pixelSize(pixels, &width, &height);
      snprintf(text, sizeof(text), "%d", width);
      LxDialogSetEntryText(d, E_PIXW, text);
      snprintf(text, sizeof(text), "%d", height);
      LxDialogSetEntryText(d, E_PIXH, text);
   }
   shown->pixels = pixels;
}

/************************************************************************/
/*>static void plotChanged(LxDialog *d, void *data)
   ------------------------------------------------
*//**

   \param[in]     d        File > Plot's requester
   \param[in,out] data     Its SHOWN

   A field has changed: what follows from it shown again, and what
   does not apply greyed out (PNG: the paper; the others: the pixels;
   Fit: the picture's size and offset, or else the margin; Custom: the
   page's size, or else the orientation; EPSF and the atoms' outlines
   for PDF and PostScript; the background for PDF and Colour
   PostScript).

-  28.12.26 Original   By: CLAUDE
-  31.12.26 The atoms' outlines
-  31.12.26 The background
*/
static void plotChanged(LxDialog *d, void *data)
{
   SHOWN *shown  = data;
   int    format = LxDialogChoiceValue(d, 0),
          inches = (LxDialogComboActive(d, E_UNITS) == 1),
          paper  = (format != LX_FORMAT_PNG),
          custom, fit;

   if(LxDialogFilling(d))                /* as the buffers have them   */
   {
      shown->paper  = shown->landscape = shown->pixels = -1;
      shown->fit    = FALSE;
      shown->inches = inches;
   }
   changeUnits(d, shown, inches);
   showPaper(d, shown, inches);
   showPicture(d, shown, inches);
   showPixels(d, shown);
   custom = (shown->paper == LX_PAPER_CUSTOM);
   fit    = shown->fit;
   LxDialogEntriesSensitive(d, E_PAPER, E_UNITS, paper);
   LxDialogEntriesSensitive(d, E_ORIENT, E_ORIENT, paper && !custom);
   LxDialogEntriesSensitive(d, E_PAGEW, E_PAGEH, paper && custom);
   LxDialogEntriesSensitive(d, E_MARGIN, E_MARGIN, paper && fit);
   LxDialogEntriesSensitive(d, E_PICW, E_OFFY, paper && !fit);
   LxDialogToggleSensitive(d, T_FIT, paper);
   LxDialogToggleSensitive(d, T_EPSF,
                           paper && format != LX_FORMAT_HPGL);
   LxDialogToggleSensitive(d, T_OUTLINE, paper);
   LxDialogToggleSensitive(d, T_ATOMOUTLINES,
                           paper && format != LX_FORMAT_HPGL);
   LxDialogToggleSensitive(d, T_BACKGROUND,
                           format == LX_FORMAT_PDF ||
                           format == LX_FORMAT_PSCOLOUR);
   LxDialogEntriesSensitive(d, E_PIXELS, E_PIXELS, !paper);
   LxDialogEntriesSensitive(d, E_PIXW, E_PIXH,
                            !paper && shown->pixels == LX_PIXELS_CUSTOM);
}

/************************************************************************/
/*>static void fillFields(char fields[][LX_FIELD])
   -----------------------------------------------
*//**

   \param[out]    fields   The requester's text fields' buffers
                           (E_PAGEW ... E_PIXH; the lists' unused), as
                           the settings are now

-  28.12.26 Original   By: CLAUDE
*/
static void fillFields(char fields[][LX_FIELD])
{
   double length[7], scale = sInches ? LX_INCH : LX_MM;
   int    k;

   pagePoints(sPaper, sLandscape, &length[0], &length[1]);
   length[2] = sMargin;
   length[3] = PSxpicsize * LX_INCH;
   length[4] = PSypicsize * LX_INCH;
   length[5] = PSxoffset  * LX_INCH;
   length[6] = PSyoffset  * LX_INCH;
   for(k = 0; k < 7; k++)
   {
      snprintf(fields[E_PAGEW + k], LX_FIELD, sInches ? "%.2f" : "%.1f",
               length[k] / scale);
   }
   snprintf(fields[E_PIXW], LX_FIELD, "%d", sPixelWidth);
   snprintf(fields[E_PIXH], LX_FIELD, "%d", sPixelHeight);
}

/************************************************************************/
/*>static int readFields(char fields[][LX_FIELD])
   ----------------------------------------------
*//**

   \param[in]     fields   The requester's text fields, as OK left
                           them (sPaper ... sInches already set)
   \return                 TRUE if they make sense (lengths and pixels
                           above 0); FALSE (a message said so) if not,
                           and nothing is changed

-  28.12.26 Original   By: CLAUDE
*/
static int readFields(char fields[][LX_FIELD])
{
   double length[7];
   int    width  = atoi(fields[E_PIXW]),
          height = atoi(fields[E_PIXH]),
          k;

   for(k = 0; k < 7; k++)
   {
      length[k] = readLength(fields[E_PAGEW + k], sInches);
      if(length[k] <= 0.0 && k < 5)
      {
         ReqMessage(DWindow, "A size must be more than 0", 0);
         return(FALSE);
      }
   }
   if(width < 1 || height < 1 ||
      width > LX_PIXELS_MAX || height > LX_PIXELS_MAX)
   {
      ReqMessage(DWindow, "Pixels must be 1 to 10000 each way", 0);
      return(FALSE);
   }
   if(sPaper == LX_PAPER_CUSTOM)
   {
      sCustomWidth  = length[0];
      sCustomHeight = length[1];
   }
   sMargin    = length[2];
   PSxpicsize = length[3] / LX_INCH;
   PSypicsize = length[4] / LX_INCH;
   PSxoffset  = length[5] / LX_INCH;
   PSyoffset  = length[6] / LX_INCH;
   if(sPixels == LX_PIXELS_CUSTOM)
   {
      sPixelWidth  = width;
      sPixelHeight = height;
   }
   return(TRUE);
}

/************************************************************************/
/*>static void addFields(LxDialog *d, char fields[][LX_FIELD],
                         int *lists)
   -----------------------------------------------------------
*//**

   \param[in,out] d        File > Plot's requester, its format added
   \param[in]     fields   Buffers for its text fields
   \param[in,out] lists    Its drop-down lists' items chosen (paper,
                           orientation, units, pixels)

   Its fields after the format, in their entry numbers' order.

-  28.12.26 Original   By: CLAUDE
-  31.12.26 Black outlines round the atoms
-  31.12.26 Background colour
*/
static void addFields(LxDialog *d, char fields[][LX_FIELD], int *lists)
{
   static const char *const paperNames[] = {"", "Orientation",
                                            "Units"};
   static const char *const orients[]    = {"Portrait", "Landscape",
                                            NULL};
   static const char *const units[]      = {"mm", "inches", NULL};
   static const char *const sizeNames[]  = {"Width", "Height"};
   static const char *const placeNames[] = {"X", "Y"};
   static const char *const pixelNames[] = {""};
   static const char *const pixelItems[] = {"As the window",
      "Twice the window", "4 times the window", "1920 x 1080",
      "3840 x 2160", "Custom", NULL};
   static const char *papers[LX_NPAPER + 1];
   static const int   sizes[2] = {LX_FIELD, LX_FIELD};
   const char *const *items[3],
              *const *pixels[1];
   int        *values[3],
              *pixel[1];
   void       *page[2],
              *pic[2],
              *off[2],
              *pix[2],
              *margin[1];
   int         k;

   items[0]  = papers;
   items[1]  = orients;
   items[2]  = units;
   pixels[0] = pixelItems;
   for(k = 0; k < 3; k++) values[k] = &lists[k];
   pixel[0]  = &lists[3];
   page[0]   = fields[E_PAGEW];
   page[1]   = fields[E_PAGEH];
   pic[0]    = fields[E_PICW];
   pic[1]    = fields[E_PICH];
   off[0]    = fields[E_OFFX];
   off[1]    = fields[E_OFFY];
   pix[0]    = fields[E_PIXW];
   pix[1]    = fields[E_PIXH];
   margin[0] = fields[E_MARGIN];
   for(k = 0; k < LX_NPAPER; k++) papers[k] = sPapers[k].name;
   papers[LX_NPAPER] = NULL;
   lx_dialog_heading(d, "Paper (PDF, PostScript, HPGL)");
   LxDialogLists(d, "Paper:", 3, paperNames, items, values);
   lx_dialog_entries(d, "Page:", 2, page, sizes, sizeNames);
   lx_dialog_toggle(d, "Fit the picture to the page", &gPlotFit,
                    -1, -1);
   lx_dialog_entries(d, "Margin:", 1, margin, sizes, NULL);
   lx_dialog_entries(d, "Picture:", 2, pic, sizes, sizeNames);
   lx_dialog_entries(d, "Offset:", 2, off, sizes, placeNames);
   lx_dialog_toggle(d, "Encapsulated PostScript (EPSF)", &EPSF, -1, -1);
   lx_dialog_toggle(d, "Outline", &boxit, -1, -1);
   lx_dialog_toggle(d, "Black outlines round the atoms",
                    &gPlotAtomOutlines, -1, -1);
   lx_dialog_toggle(d, "Background colour", &gPlotBackground, -1, -1);
   lx_dialog_heading(d, "Picture (PNG)");
   LxDialogLists(d, "Pixels:", 1, pixelNames, pixels, pixel);
   lx_dialog_entries(d, "Size:", 2, pix, sizes, sizeNames);
}

/************************************************************************/
/*>static int plotDialog(void)
   ---------------------------
*//**

   \return                 TRUE if OK was pressed and the fields make
                           sense: the settings are then as they say

   File > Plot's requester: the format (choice 0), then the paper and
   picture (addFields()). A script's entries: Paper 0, Orientation 1,
   Units 2, Page 3-4, Margin 5, Picture 6-7, Offset 8-9, Pixels 10,
   Size 11-12; toggles: Fit 0, EPSF 1, Outline 2, Black outlines round
   the atoms 3, Background colour 4.

-  28.12.26 Original   By: CLAUDE
-  02.01.27 OK, not Plot   By: CLAUDE
*/
static int plotDialog(void)
{
   static const char *const formats[] = {"PNG", "PDF",
      "Colour PostScript", "Black & White PostScript", "HPGL"};
   static const int values[] = {LX_FORMAT_PNG, LX_FORMAT_PDF,
      LX_FORMAT_PSCOLOUR, LX_FORMAT_PSBW, LX_FORMAT_HPGL};
   char      fields[E_PIXH + 1][LX_FIELD];
   int       lists[4],
             keep[3],
             format   = sFormat,
             ok;
   SHOWN     shown;
   LxDialog *dialog;

   lists[0] = sPaper;
   lists[1] = sLandscape;
   lists[2] = sInches;
   lists[3] = sPixels;
   keep[0]  = gPlotFit;
   keep[1]  = EPSF;
   keep[2]  = boxit;
   memset(fields, 0, sizeof(fields));
   fillFields(fields);
   memset(&shown, 0, sizeof(shown));      /* plotChanged() fills it    */
   dialog = lx_dialog_new("Plot", NULL);
   lx_dialog_choice(dialog, "Format:", &format, 5, formats, values);
   addFields(dialog, fields, lists);
   LxDialogOnChange(dialog, plotChanged, &shown);
   ok = (lx_dialog_run(dialog, "_OK", NULL) == LX_OK);
   lx_dialog_free(dialog);
   if(ok)
   {
      sFormat = format;
      sPaper  = lists[0];
      sLandscape = lists[1];
      sInches = lists[2];
      sPixels = lists[3];
      ok = readFields(fields);
   }
   if(!ok)                         /* the toggles as they were         */
   {
      gPlotFit = keep[0];
      EPSF     = keep[1];
      boxit    = keep[2];
   }
   return(ok);
}

/************************************************************************/
/*>void LxPlot(void)
   -----------------
*//**

   File > Plot: the requester, then the format's file requester and
   plot (IFFPlot(), LxPDFPlot(), PSPlot() through LxPSPlotColour() or
   LxPSPlotBW(), HPGLPlot()), on the page it gives.

-  28.12.26 Original   By: CLAUDE
*/
void LxPlot(void)
{
   if(!plotDialog())
   {
      RefreshDisplay(0);
      return;
   }
   if(sFormat == LX_FORMAT_PNG)
   {
      plotPNG();
      return;
   }
   plotPage();
   switch(sFormat)
   {
   case LX_FORMAT_PDF:
      LxPDFPlot();
      break;
   case LX_FORMAT_PSCOLOUR:
      LxPSPlotColour();
      break;
   case LX_FORMAT_PSBW:
      LxPSPlotBW();
      break;
   default:
      HPGLPlot(NULL);
      break;
   }
}

/************************************************************************/
/*>static int printPDF(const char *pdf, double width, double height,
                       void *data)
   -----------------------------------------------------------------
*//**

   \param[in]     pdf      The PDF file to write
   \param[in]     width    The page's width (points), as the print
                           dialog's paper and orientation have it
   \param[in]     height   Its height
   \param[in]     data     Unused
   \return                 TRUE if written

   For LxPrint(): the picture fitted to that page inside File > Plot's
   margin, not EPSF, on white paper (LxWritePDF()); File > Plot's
   page and picture as they were after.

-  28.12.26 Original   By: CLAUDE
*/
static int printPDF(const char *pdf, double width, double height,
                    void *data)
{
   double keep[6],
          picture[4];
   int    keepEPSF = EPSF, ok;
   char   file[SMALLBUFF];

   (void)data;
   keep[0] = PSxpicsize;
   keep[1] = PSypicsize;
   keep[2] = PSxoffset;
   keep[3] = PSyoffset;
   keep[4] = gPSPageWidth;
   keep[5] = gPSPageHeight;
   snprintf(file, sizeof(file), "%s", pdf);
   fitPicture(width, height, sMargin, picture);
   PSxpicsize    = picture[0];
   PSypicsize    = picture[1];
   PSxoffset     = picture[2];
   PSyoffset     = picture[3];
   gPSPageWidth  = width;
   gPSPageHeight = height;
   EPSF          = FALSE;
   ok = LxWritePDF(file, TRUE);
   EPSF          = keepEPSF;
   PSxpicsize    = keep[0];
   PSypicsize    = keep[1];
   PSxoffset     = keep[2];
   PSyoffset     = keep[3];
   gPSPageWidth  = keep[4];
   gPSPageHeight = keep[5];
   return(ok);
}

/************************************************************************/
/*>void LxPrintPlot(void)
   ----------------------
*//**

   File > Print (Ctrl+P): the print dialog, then the picture printed
   (printPDF()).

-  28.12.26 Original   By: CLAUDE
*/
void LxPrintPlot(void)
{
   LxGLBake();
   LxPrint("MoGLi", printPDF, NULL);
   RefreshDisplay(0);
}

/************************************************************************/
/*>void LxPlotCommand(int format)
   ------------------------------
*//**

   \param[in]     format   LX_PLOT_PNG, LX_PLOT_PDF, LX_PLOT_PSCOLOUR,
                           LX_PLOT_PSBW or LX_PLOT_HPGL

   A macro's PLOT (commands.c): File > Plot's OK in that format, with
   the settings the requester (or PAPER, MARGIN, PNGSIZE ...) last
   gave; its file is the command's (LxCommandFile()).

-  31.12.26 Original   By: CLAUDE
*/
void LxPlotCommand(int format)
{
   sFormat = format;
   if(sFormat == LX_FORMAT_PNG)
   {
      plotPNG();
      return;
   }
   plotPage();
   switch(sFormat)
   {
   case LX_FORMAT_PDF:
      LxPDFPlot();
      break;
   case LX_FORMAT_PSCOLOUR:
      LxPSPlotColour();
      break;
   case LX_FORMAT_PSBW:
      LxPSPlotBW();
      break;
   default:
      HPGLPlot(NULL);
      break;
   }
}

/************************************************************************/
/*>int LxPlotPaper(const char *name, int landscape)
   ------------------------------------------------
*//**

   \param[in]     name     A paper (A3, A4, A5, B4, B5, Letter, Legal,
                           Tabloid; any case)
   \param[in]     landscape  TRUE: landscape; FALSE: portrait
   \return                 FALSE (nothing changed) if it is not one

   A macro's PAPER (commands.c): File > Plot's Paper and Orientation.

-  31.12.26 Original   By: CLAUDE
*/
int LxPlotPaper(const char *name, int landscape)
{
   int paper;

   for(paper = 0; paper < LX_PAPER_CUSTOM; paper++)
   {
      if(!strcasecmp(name, sPapers[paper].name)) break;
   }
   if(paper == LX_PAPER_CUSTOM) return(FALSE);
   sPaper     = paper;
   sLandscape = landscape;
   return(TRUE);
}

/************************************************************************/
/*>void LxPlotPaperSize(double width, double height)
   -------------------------------------------------
*//**

   \param[in]     width    The paper's width (mm, more than 0)
   \param[in]     height   Its height

   A macro's PAPERSIZE (commands.c): File > Plot's Custom paper, as
   given (portrait).

-  31.12.26 Original   By: CLAUDE
*/
void LxPlotPaperSize(double width, double height)
{
   sPaper        = LX_PAPER_CUSTOM;
   sLandscape    = FALSE;
   sCustomWidth  = width * LX_MM;
   sCustomHeight = height * LX_MM;
}

/************************************************************************/
/*>void LxPlotMargin(double margin)
   --------------------------------
*//**

   \param[in]     margin   The margin (mm, 0 or more)

   A macro's MARGIN (commands.c): File > Plot's Margin, round the
   picture fitted to the page.

-  31.12.26 Original   By: CLAUDE
*/
void LxPlotMargin(double margin)
{
   sMargin = margin * LX_MM;
}

/************************************************************************/
/*>int LxPlotPngSize(int width, int height)
   ----------------------------------------
*//**

   \param[in]     width    The PNG's width (pixels; 0, with height 0:
                           the window's)
   \param[in]     height   Its height
   \return                 FALSE (nothing changed) if not 1 to
                           LX_PIXELS_MAX each way, nor 0 and 0

   A macro's PNGSIZE (commands.c): File > Plot's Pixels, Custom (or
   the window's).

-  31.12.26 Original   By: CLAUDE
*/
int LxPlotPngSize(int width, int height)
{
   if(width == 0 && height == 0)
   {
      sPixels = LX_PIXELS_WINDOW;
      return(TRUE);
   }
   if(width < 1 || height < 1 ||
      width > LX_PIXELS_MAX || height > LX_PIXELS_MAX)
      return(FALSE);
   sPixels      = LX_PIXELS_CUSTOM;
   sPixelWidth  = width;
   sPixelHeight = height;
   return(TRUE);
}
