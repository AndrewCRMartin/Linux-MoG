/************************************************************************/
/**

   Program:    MoGLi
   \file       pdfplot.c

   \version    V1.3.0
   \date       01.01.27
   \brief      File > Plot > PDF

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
   File > Plot > PDF (the GTK build only; README.linux).

   The plot is File > Plot > PostScript's (doPSPlot(), rou2b.c): the
   same picture, place and size on the page (File > Paper), line
   widths and labels, but in the colours on the screen: the background
   colour fills the picture, each bond and cross is drawn in the colour
   DrawIt() (rou2a.c) draws it in, darker if depth cueing makes it so,
   and the labels and the outline in the label colour (Render > Set
   Colours, Display > Background Colour, Display > Labels > Style;
   src/mogli/colour.c). With
   Display As > Ball and Stick or CPK, shaded spheres in those colours
   (LxPSSpheres(), psballs.c).

   It is written, as PostScript, to a temporary file, which Ghostscript
   (gs, its pdfwrite device) makes the PDF file. With EPSF set in
   File > Paper, the page is cropped to the picture (gs -dEPSCrop),
   as an EPS file would be.

   File > Plot > PostScript > Colour is the same plot (LxColourPlot()),
   written as the PostScript file itself. With File > Plot's
   Background colour off (gPlotBackground), either is on white paper:
   no background, and a colour too light to see on white (a white
   carbon, white labels) drawn black; File > Print always is.
   PostScript > Black & White is the Amiga's plot (doPSPlot()). Both
   through PSPlot() (rou1.c), as gPSColour says.

   What only OpenGL draws (a cartoon or worms, a surface, a slab):
   each of these plots, and File > Print, is then a picture of the
   display, drawn again at LX_PICTURE_DPI as on the screen (with its
   labels; in greys for Black & White; on white for white paper), as
   an image in the PostScript (LxPicturePlot()).

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    16.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.1.0    31.12.26 The PDF and Colour PostScript on the background
                      colour or white paper (gPlotBackground)
                      By: CLAUDE
-  V1.2.0    31.12.26 PDF and PostScript of what only OpenGL draws
                      (cartoon, worms, surfaces, a slab) as a picture of
                      the display (LxPicturePlot())   By: CLAUDE
-  V1.3.0    01.01.27 LxPlotAsPicture(): with Clip too   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dos.h>                   /* getcd() (SAS/C; the shim)        */
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <zlib.h>

#include "includes.h"
#include "mog.h"
#include "AmigaSupp.h"
#include "ps.h"
#include "CSClip.h"
#include "mog_convert.h"
#include "pdfplot.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_PICTURE_DPI    300         /* a picture plot's pixels: an   */
#define LX_PICTURE_PIXELS 3840        /* inch's, and the most each way */
#define LX_A85_COLUMNS    72          /* ASCII85 characters a line     */

/************************************************************************/
/* Globals
*/
/* ASCII85 being written: the bytes of a group of 4 so far, and the
   line so far
*/
typedef struct
{
   unsigned char group[4];
   int           n, column;
   char          line[LX_A85_COLUMNS + 2];
} A85;

extern int ScaleForPlot(void);                   /* rou2b.c            */
extern int PSPlot(APTR object);                  /* rou1.c             */

/* File > Plot > PostScript: Colour (LxColourPlot()) or Black & White
   (doPSPlot())
*/
int gPSColour = TRUE;

/* LxColourPlot() is on white paper (File > Print; Background colour
   off)
*/
static int sPaper = FALSE;

/************************************************************************/
/* Prototypes
*/
static int cross_colour(int j);
static void ps_colour(int colour);
static void ps_half(int a, int b);
static void ps_square(void);
static int ps_to_pdf(const char *ps, const char *pdf);
static void a85Text(A85 *a, const char *text);
static void a85Group(A85 *a, int n);
static void a85Put(A85 *a, const unsigned char *data, size_t n);
static void a85End(A85 *a);
static int psImage(const unsigned char *rgb, int width, int height,
                   int mono);

/************************************************************************/
/*>static int cross_colour(int j)
   ------------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \return                 The colour (LX_RGB | 0xRRGGBB)

   The screen's colour for an unlinked atom's cross, as DrawIt() chooses
   it (src/mogli/colour.c)

-  31.12.26 Original   By: CLAUDE
*/
static int cross_colour(int j)
{
   return(LxHalfColour(j, DoGroups || DoTorsion));
}

/************************************************************************/
/*>static void ps_colour(int colour)
   ---------------------------------
*//**

   \param[in]     colour   The colour (LX_RGB | 0xRRGGBB, or a standard
                           colour)

   setrgbcolor: a colour (LX_RGB | 0xRRGGBB, or a standard colour); on
   white paper (sPaper) black if too light to see there

-  31.12.26 Original   By: CLAUDE
*/
static void ps_colour(int colour)
{
   char          buf[80];
   unsigned long c = lx_rgb(colour);
   double        v[3];
   v[0] = ((c >> 16) & 0xFF) / 255.0;
   v[1] = ((c >> 8) & 0xFF) / 255.0;
   v[2] = (c & 0xFF) / 255.0;
   if(sPaper && LxNearWhite(v)) v[0] = v[1] = v[2] = 0.0;
   snprintf(buf, sizeof(buf), "%.4f %.4f %.4f setrgbcolor\n",
            v[0], v[1], v[2]);
   myputs(PSFile, buf);
}

/************************************************************************/
/*>static void ps_half(int a, int b)
   ---------------------------------
*//**

   \param[in]     a        The atom the half bond starts at (its index in
                           mol[])
   \param[in]     b        The atom at the bond's other end

   The half of the bond from atom a to atom b nearer a: to 5dp, clipped
   to the picture, as doPSPlot()

-  31.12.26 Original   By: CLAUDE
*/
static void ps_half(int a, int b)
{
   int groups = (DoGroups || DoTorsion),
       x1i    = (int)(100000.0 * mol[a].PSx),
       y1i    = (int)(100000.0 * mol[a].PSy),
       x2i    = (int)(100000.0 * (mol[a].PSx + mol[b].PSx) / 2.0),
       y2i    = (int)(100000.0 * (mol[a].PSy + mol[b].PSy) / 2.0);
   if(CSClip(&x1i, &y1i, &x2i, &y2i, 0, 0, 100000, 100000)) return;
   PSThick((DepthCueFlag && mol[a].z < 0.0) ? 0.5 : 1.0);
   ps_colour(LxHalfColour(a, groups));
   myputs(PSFile, "newpath\n");
   PSMove(x1i / 100000.0, y1i / 100000.0);
   PSDraw(x2i / 100000.0, y2i / 100000.0);
   PSStroke();
}

/************************************************************************/
/*>static void ps_square(void)
   ---------------------------
*//**

   The picture's square, (0,0) to (1,1)

-  31.12.26 Original   By: CLAUDE
*/
static void ps_square(void)
{
   myputs(PSFile, "newpath\n");
   PSMove(0.0, 0.0);
   PSDraw(1.0, 0.0);
   PSDraw(1.0, 1.0);
   PSDraw(0.0, 1.0);
   myputs(PSFile, "closepath\n");
}

/************************************************************************/
/*>void LxColourPlot(char *FName, int paper)
   -----------------------------------------
*//**

   \param[in]     FName    The file's name, for its header
   \param[in]     paper    TRUE: on white paper (File > Print; File
                           > Plot with Background colour off): no
                           background, and colours too light to see
                           on white drawn black; FALSE: on the screen's
                           background colour

   doPSPlot()'s plot, to PSFile, in the screen's colours: whatever
   Display As shows (Wireframe's bonds and crosses, or the spheres of
   Ball and Stick and CPK: LxPSSpheres()), and the labels.

-  16.12.26 Original (colour_plot(), the PDF plot's)   By: CLAUDE
-  27.12.26 LxColourPlot(): paper too, for PostScript > Colour
-  27.12.26 Gradual dimming (LxCueRange())
-  31.12.26 As a picture if OpenGL alone can draw it (LxPicturePlot())
*/
void LxColourPlot(char *FName, int paper)
{
   int    j, linknum, offset;
   char   string[24];

   if(LxPlotAsPicture())
   {
      LxPicturePlot(FName, paper, FALSE);
      return;
   }
   sPaper = paper;
   PSInit(FName, "MoG, Copyright SciTech Software, 1991", 0.0, 0.0);
   ScaleForPlot();
   LxCueRange();                      /* Gradual dimming's depths      */

   /* The background (not on paper)                                    */
   if(!paper)
   {
      ps_colour(LxBackground);
      ps_square();
      myputs(PSFile, "fill\n");
   }
   if(boxit)
   {
      PSThick(1.0);
      ps_colour(labelpen);
      ps_square();
      myputs(PSFile, "stroke\n");
   }

   /* Display As > Ball and Stick or CPK, or Set Style's styles and CA
      backbones: drawn by LxPSSpheres(); all Wireframe here
   */
   for(j = (LxPSSpheres(paper ? LX_PLOT_PAPER : LX_PLOT_SCREEN) ?
            NAtom : 0);
       j < NAtom; j++)
   {
      if(mol[j].unlinked)
      {
         if(LX_HIDE(j)) continue;
         PSThick((DepthCueFlag && mol[j].z < 0.0) ? 0.5 : 1.0);
         ps_colour(cross_colour(j));
         myputs(PSFile, "newpath\n");
         PSCross(mol[j].PSx, mol[j].PSy, 4.0);
         continue;
      }
      for(linknum = 0; linknum < MAXLINK && mol[j].link[linknum] != 0;
          linknum++)
      {
         offset = mol[j].link[linknum];
         if(LX_HIDE(j) || LX_HIDE(j+offset)) continue;
         /* In halves, as on the screen (LxGLDraw()): each in its
            nearer atom's colour, thinner if that atom is behind
         */
         ps_half(j, j+offset);
         ps_half(j+offset, j);
      }
   }

   /* The labels, as doPSPlot() writes them                            */
   ps_colour(labelpen);
   PSFont(labelfont, labelsize);
   for(j = 0; j < NAtom; j++)
   {
      if(mol[j].label && !LX_HIDE(j))
      {
         LxAtomLabel(j, string, sizeof(string));
         if(mol[j].PSx > 0.0 && mol[j].PSx < 1.0 &&
            mol[j].PSy > 0.0 && mol[j].PSy < 1.0)
            PSLText(mol[j].PSx, mol[j].PSy, string);
      }
   }
   PSEnd();
   sPaper = FALSE;
}

/************************************************************************/
/*>int LxPlotAsPicture(void)
   -------------------------
*//**

   \return                 TRUE if the display has what only OpenGL
                           draws (a cartoon or worms, a surface, or a
                           slab or Clip cutting the atoms): the PDF
                           and PostScript plots are then a picture of
                           it (LxPicturePlot())

-  31.12.26 Original   By: CLAUDE
-  01.01.27 Clip too   By: CLAUDE
*/
int LxPlotAsPicture(void)
{
   return(LxCartoonShown() || LxSurfaceShown() ||
          LxSlabDepth() != 0.0 || LxClipWidth(LX_CLIP_X) != 0.0 ||
          LxClipWidth(LX_CLIP_Y) != 0.0);
}

/************************************************************************/
/*>void LxPicturePlot(char *FName, int paper, int mono)
   ----------------------------------------------------
*//**

   \param[in]     FName    The file's name, for its header
   \param[in]     paper    TRUE: on white paper (no background)
   \param[in]     mono     TRUE: in greys (PostScript > Black & White;
                           on white paper)

   The plot, to PSFile, as a picture: the display drawn again as on
   the screen (cartoon, worms, surfaces, the slab, the labels and all;
   LxPlotPixels()), LX_PICTURE_DPI pixels an inch (at most
   LX_PICTURE_PIXELS each way), filling the plot's picture (xoffset,
   yoffset, xpicsize, ypicsize) as the screen's picture would; then
   File > Paper's Outline round it. File > Plot's Black outlines round
   the atoms do not apply.

-  31.12.26 Original   By: CLAUDE
*/
void LxPicturePlot(char *FName, int paper, int mono)
{
   unsigned char *rgb;
   double         most = (PSxpicsize > PSypicsize) ? PSxpicsize
                                                   : PSypicsize,
                  dpi  = LX_PICTURE_DPI;
   int            width, height;

   if(most * dpi > LX_PICTURE_PIXELS && most > 0.0)
      dpi = LX_PICTURE_PIXELS / most;
   width  = (int)(PSxpicsize * dpi + 0.5);
   height = (int)(PSypicsize * dpi + 0.5);
   if(width  < 1) width  = 1;
   if(height < 1) height = 1;
   rgb = LxPlotPixels(width, height, paper || mono);

   sPaper = paper || mono;            /* the Outline black if light    */
   PSInit(FName, "MoG, Copyright SciTech Software, 1991", 0.0, 0.0);
   if(rgb)
   {
      myputs(PSFile, "% The display as a picture (MoGLi)\n"
                     "gsave xoffset 72 mul yoffset 72 mul translate\n"
                     "xpicsize 72 mul ypicsize 72 mul scale\n");
      if(!psImage(rgb, width, height, mono))
         ReqMessage(DWindow, "No memory for the picture", 0);
      myputs(PSFile, "grestore\n");
      free(rgb);
   }
   if(boxit)
   {
      PSThick(1.0);
      ps_colour(mono ? LX_RGB : labelpen);
      ps_square();
      myputs(PSFile, "stroke\n");
   }
   PSEnd();
   sPaper = FALSE;
}

/************************************************************************/
/*>static int psImage(const unsigned char *rgb, int width, int height,
                      int mono)
   -------------------------------------------------------------------
*//**

   \param[in]     rgb      A picture's pixels, from the top row down,
                           each red, green and blue (a byte each)
   \param[in]     width    Its width (pixels)
   \param[in]     height   Its height
   \param[in]     mono     TRUE: in greys
   \return                 TRUE if written; FALSE if out of memory

   The picture to PSFile as an image filling the unit square
   (LanguageLevel 3's image dictionary), its pixels compressed (zlib:
   FlateDecode) and written as ASCII85.

-  31.12.26 Original   By: CLAUDE
*/
static int psImage(const unsigned char *rgb, int width, int height,
                   int mono)
{
   char           text[512];
   unsigned char *row, out[16384];
   z_stream       zip;
   A85            a85;
   int            channels = mono ? 1 : 3, x, y, result = Z_OK;

   if((row = (unsigned char *)malloc((size_t)width * channels)) == NULL)
      return(FALSE);
   memset(&zip, 0, sizeof(zip));
   if(deflateInit(&zip, 6) != Z_OK)
   {
      free(row);
      return(FALSE);
   }
   snprintf(text, sizeof(text),
            "/Device%s setcolorspace\n"
            "<< /ImageType 1 /Width %d /Height %d /BitsPerComponent 8\n"
            "   /Decode [%s] /ImageMatrix [%d 0 0 %d 0 %d]\n"
            "   /DataSource currentfile /ASCII85Decode filter "
            "/FlateDecode filter\n"
            ">> image\n",
            mono ? "Gray" : "RGB", width, height,
            mono ? "0 1" : "0 1 0 1 0 1", width, -height, height);
   myputs(PSFile, text);
   memset(&a85, 0, sizeof(a85));
   for(y = 0; y < height && result != Z_STREAM_ERROR; y++)
   {
      const unsigned char *in = rgb + (size_t)y * width * 3;

      if(mono)
      {
         for(x = 0; x < width; x++, in += 3)
            row[x] = (unsigned char)((299 * in[0] + 587 * in[1] +
                                      114 * in[2] + 500) / 1000);
      }
      else
      {
         memcpy(row, in, (size_t)width * 3);
      }
      zip.next_in  = row;
      zip.avail_in = (uInt)(width * channels);
      do
      {
         zip.next_out  = out;
         zip.avail_out = sizeof(out);
         result = deflate(&zip, (y == height - 1) ? Z_FINISH
                                                  : Z_NO_FLUSH);
         a85Put(&a85, out, sizeof(out) - zip.avail_out);
      }  while(zip.avail_out == 0 && result != Z_STREAM_ERROR);
   }
   deflateEnd(&zip);
   a85End(&a85);
   free(row);
   return(TRUE);
}

/************************************************************************/
/*>static void a85Text(A85 *a, const char *text)
   ---------------------------------------------
*//**

   \param[in,out] a        The ASCII85 being written
   \param[in]     text     Its next characters

   To PSFile, LX_A85_COLUMNS characters a line.

-  31.12.26 Original   By: CLAUDE
*/
static void a85Text(A85 *a, const char *text)
{
   for(; *text; text++)
   {
      a->line[a->column++] = *text;
      if(a->column == LX_A85_COLUMNS)
      {
         a->line[a->column++] = '\n';
         a->line[a->column]   = '\0';
         myputs(PSFile, a->line);
         a->column = 0;
      }
   }
}

/************************************************************************/
/*>static void a85Group(A85 *a, int n)
   -----------------------------------
*//**

   \param[in,out] a        The ASCII85 being written: its group
   \param[in]     n        How many of the group's bytes there are (1
                           to 4; fewer at the end)

   The group as ASCII85: n + 1 characters ('z' for 4 zero bytes).

-  31.12.26 Original   By: CLAUDE
*/
static void a85Group(A85 *a, int n)
{
   unsigned long value = 0;
   char          text[6];
   int           k;

   for(k = 0; k < 4; k++)
      value = value * 256 + (k < n ? a->group[k] : 0);
   if(n == 4 && value == 0)
   {
      a85Text(a, "z");
      return;
   }
   for(k = 4; k >= 0; k--)
   {
      text[k] = (char)('!' + value % 85);
      value  /= 85;
   }
   text[n + 1] = '\0';
   a85Text(a, text);
}

/************************************************************************/
/*>static void a85Put(A85 *a, const unsigned char *data, size_t n)
   ---------------------------------------------------------------
*//**

   \param[in,out] a        The ASCII85 being written
   \param[in]     data     Its next bytes
   \param[in]     n        How many

-  31.12.26 Original   By: CLAUDE
*/
static void a85Put(A85 *a, const unsigned char *data, size_t n)
{
   while(n--)
   {
      a->group[a->n++] = *data++;
      if(a->n == 4)
      {
         a85Group(a, 4);
         a->n = 0;
      }
   }
}

/************************************************************************/
/*>static void a85End(A85 *a)
   --------------------------
*//**

   \param[in,out] a        The ASCII85 being written

   Its last bytes, its end (~>) and the rest of its line.

-  31.12.26 Original   By: CLAUDE
*/
static void a85End(A85 *a)
{
   if(a->n) a85Group(a, a->n);
   a85Text(a, "~>");
   a->line[a->column++] = '\n';
   a->line[a->column]   = '\0';
   myputs(PSFile, a->line);
   a->column = 0;
}

/************************************************************************/
/*>static int ps_to_pdf(const char *ps, const char *pdf)
   -----------------------------------------------------
*//**

   \param[in]     ps       The PostScript file's name
   \param[in]     pdf      The PDF file's name
   \return                 0 if done; 1 if there is no gs; 2 if gs failed

   Ghostscript: PostScript file ps as PDF file pdf. 0: done; 1: no gs; 2:
   gs failed. A picture plot's image is kept as it is (Flate, not
   JPEG).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Images lossless
*/
static int ps_to_pdf(const char *ps, const char *pdf)
{
   char  out[SMALLBUFF + 32];
   const char *argv[16];
   int   n = 0, status;
   pid_t pid;

   snprintf(out, sizeof(out), "-sOutputFile=%s", pdf);
   argv[n++] = "gs";
   argv[n++] = "-q";
   argv[n++] = "-dSAFER";
   argv[n++] = "-dBATCH";
   argv[n++] = "-dNOPAUSE";
   argv[n++] = "-sDEVICE=pdfwrite";
   /* A picture plot's image lossless (Flate, not JPEG)                */
   argv[n++] = "-dAutoFilterColorImages=false";
   argv[n++] = "-dColorImageFilter=/FlateEncode";
   argv[n++] = "-dAutoFilterGrayImages=false";
   argv[n++] = "-dGrayImageFilter=/FlateEncode";
   if(EPSF) argv[n++] = "-dEPSCrop";
   argv[n++] = out;
   argv[n++] = ps;
   argv[n]   = NULL;

   fflush(stdout);
   if((pid = fork()) < 0) return(2);
   if(pid == 0)
   {
      execvp("gs", (char *const *)argv);
      _exit(127);                      /* no gs                        */
   }
   if(waitpid(pid, &status, 0) < 0 || !WIFEXITED(status)) return(2);
   if(WEXITSTATUS(status) == 127) return(1);
   return(WEXITSTATUS(status) ? 2 : 0);
}

/************************************************************************/
/*>void LxPDFPlot(void)
   --------------------
*//**

   File > Plot > PDF: asks for a file's name, then plots the picture as
   doPSPlot() does, into a temporary PostScript file which Ghostscript
   makes the PDF file: on the background colour, or white paper, as
   File > Plot says (gPlotBackground).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 On white paper if File > Plot says so
*/
void LxPDFPlot(void)
{
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];
   static int  firstcall = TRUE;

   if(firstcall)
   {
      firstcall = FALSE;
      fname[0]  = '\0';
      getcd(0, fdir);
      file[0]   = '\0';
   }

   if(GetAFile(AslBase, DWindow, MyScreen, "Write PDF File",
               fname, fdir, file))
   {
      WaitPointer(DWindow);
      LxWritePDF(file, !gPlotBackground);
      ClearPointerV2(DWindow);
   }

   RefreshDisplay(0);
}

/************************************************************************/
/*>int LxWritePDF(char *file, int paper)
   -------------------------------------
*//**

   \param[in]     file     The PDF file to write
   \param[in]     paper    TRUE: on white paper (File > Print, or
                           File > Plot with Background colour off);
                           FALSE: on the screen's background
   \return                 TRUE if written; FALSE if not (a message
                           has said why)

   LxColourPlot()'s PostScript, to a temporary file, made the PDF by
   Ghostscript (ps_to_pdf()), on the page File > Plot gives it
   (gPSPageWidth, gPSPageHeight; the PostScript's setpagedevice).

-  28.12.26 Original (from LxPDFPlot())   By: CLAUDE
*/
int LxWritePDF(char *file, int paper)
{
   char ps[SMALLBUFF];
   int  result;

   if(!mc_temp_file(ps, sizeof(ps), ".ps") ||
      (PSFile = (struct FileHandle *)Open(ps, MODE_NEWFILE)) == NULL)
   {
      ReqMessage(DWindow, "Unable to open file", 0);
      return(FALSE);
   }
   LxColourPlot(file, paper);
   Close((BPTR)PSFile);
   PSFile = NULL;
   result = ps_to_pdf(ps, file);
   remove(ps);
   if(result == 1)
   {
      ReqMessage(DWindow,
                 "PDF needs Ghostscript (gs), which is not installed",
                 0);
   }
   else if(result)
   {
      ReqMessage(DWindow, "Unable to write the PDF file", 0);
   }
   return(result == 0);
}

/************************************************************************/
/*>void LxPSPlotColour(void)
   -------------------------
*//**

   File > Plot > PostScript > Colour (Ctrl+P, as PostScript was): the
   PostScript plot in the screen's colours, on the background colour
   or white paper (gPlotBackground; LxColourPlot(), through PSPlot()'s
   file requester).

-  27.12.26 Original   By: CLAUDE
-  31.12.26 On the background colour too
*/
void LxPSPlotColour(void)
{
   gPSColour = TRUE;
   PSPlot(NULL);
}

/************************************************************************/
/*>void LxPSPlotBW(void)
   ---------------------
*//**

   File > Plot > PostScript > Black & White: the Amiga's black and
   white PostScript plot (doPSPlot(), through PSPlot()), its spheres
   white shaded to grey with Ball and Stick or CPK.

-  27.12.26 Original   By: CLAUDE
*/
void LxPSPlotBW(void)
{
   gPSColour = FALSE;
   PSPlot(NULL);
}
