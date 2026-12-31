/************************************************************************/
/**

   Program:    MoGLi
   \file       psballs.c

   \version    V1.5.0
   \date       31.12.26
   \brief      Display As's spheres in the PostScript and PDF plots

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
   With Render > Display As > Ball and Stick or CPK, or atoms given a
   style or a CA trace by Render > Set Style, File > Plot > PostScript
   (doPSPlot(), rou2b.c) and File > Plot > PDF (pdfplot.c) draw the
   molecule as the display does: a sphere on each Ball and Stick or CPK
   atom shown, of its radius (LxBallRadius(), ballstick.c), and the
   bonds, each half by its atom's style (a CPK atom's is inside its
   sphere; a Wireframe atom's starts at its centre, and an unbonded one
   is a cross), with the CA traces' links as bonds.

   Each sphere is a radial shading (PostScript's shfill, LanguageLevel
   3), lit as on the display (Render > Spacefill Style: lighting.c):
   from a highlight towards the light to its colour to a dark rim. In
   the PDF plot and PostScript > Colour they are in the screen's
   colours (darker if behind, with depth cueing), as are Ball and
   Stick's bonds; on PostScript's white paper a near-white bond is
   black. PostScript > Black & White's are white shaded to grey, their
   bonds black. Each sphere is outlined in black too, so that light
   ones (white carbons) show on white paper, unless File > Plot's
   Black outlines round the atoms is off (gPlotAtomOutlines).
   With no depth buffer on paper, the spheres and bond halves are
   painted back to front, each half from the rim of its own sphere, so
   that nearer ones cover those behind. All of it is clipped to the
   picture.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    27.12.26 Original
-  V1.0.1    27.12.26 The PostScript plot's spheres and bonds in colour,
                      not grey
-  V1.1.0    27.12.26 Three styles (LX_PLOT_*): PDF, PostScript > Colour
                      and PostScript > Black & White (grey again)
-  V1.2.0    27.12.26 Ball and Stick's bonds as wide as Stick size
-  V1.3.0    27.12.26 Each atom by its own style (Render > Set Style):
                      Wireframe atoms among the others (their bonds
                      from their centres, a cross if unbonded), and the
                      CA traces' links
-  V1.4.0    29.12.26 The spheres lit by Render > Spacefill Style's
                      settings   By: CLAUDE
-  V1.4.1    29.12.26 Each atom's bonds as wide as its own radius
                      (LxStickRadius())   By: CLAUDE
-  V1.4.2    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.5.0    31.12.26 Spheres outlined as File > Plot says (for the
                      PDF too)   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "includes.h"
#include "mog.h"
#include "ps.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_PS_SPHERE 0             /* a sphere: one atom               */
#define LX_PS_HALF   1             /* a bond's half: a's to b          */
#define LX_PS_CROSS  2             /* an unbonded Wireframe atom       */

/************************************************************************/
/* Globals
*/
/* One thing to paint: a sphere or a bond's half, at depth z           */
typedef struct
{
   REAL z;
   int  kind,
        a,
        b;
}  LXPSITEM;

/************************************************************************/
/* Prototypes
*/
static double pointsPerAngstrom(void);
static void atomPoints(int j, double *x, double *y);
static int compareDepth(const void *p, const void *q);
static void rgb(int colour, double c[3]);
static void psSphere(int j, double ppa, int style);
static void psHalf(int a, int b, double ppa, int style);
static void psCross(int j, int style);
static int addHalves(LXPSITEM *items, int n, int a, int b);
static int collectItems(LXPSITEM *items);

/************************************************************************/
/*>static double pointsPerAngstrom(void)
   -------------------------------------
*//**

   \return                 Points on the page for an Angstrom

   The plot's scale, as ScaleForPlot() (rou2b.c) makes it: the part of
   the molecule on the display, squared up, across the picture's larger
   side.

-  27.12.26 Original   By: CLAUDE
*/
static double pointsPerAngstrom(void)
{
   double width  = 2.0 * HalfScrWidth  * mol[0].h,
          height = 2.0 * HalfScrHeight * mol[0].h / Aspect,
          scale  = (width > height) ? width : height,
          side   = (PSxpicsize > PSypicsize) ? PSxpicsize : PSypicsize;

   return((scale > 0.0) ? side * 72.0 / scale : 0.0);
}

/************************************************************************/
/*>static void atomPoints(int j, double *x, double *y)
   ---------------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[out]    x        Its place on the page, in points
   \param[out]    y

   Where atom j is on the page (its PSx, PSy from ScaleForPlot(), as the
   prologue's xunits and yunits make them).

-  27.12.26 Original   By: CLAUDE
*/
static void atomPoints(int j, double *x, double *y)
{
   double xoff = EPSF ? 0.0 : PSxoffset,
          yoff = EPSF ? 0.0 : PSyoffset;

   *x = (mol[j].PSx * PSxpicsize + xoff) * 72.0;
   *y = (mol[j].PSy * PSypicsize + yoff) * 72.0;
}

/************************************************************************/
/*>static int compareDepth(const void *p, const void *q)
   -----------------------------------------------------
*//**

   \param[in]     p        A thing to paint (LXPSITEM)
   \param[in]     q        Another
   \return                 <0 if p is further back than q, >0 if nearer

   For qsort(): back to front; at the same depth, a bond's half before
   a sphere, so that the sphere covers the half's end.

-  27.12.26 Original   By: CLAUDE
*/
static int compareDepth(const void *p, const void *q)
{
   const LXPSITEM *a = (const LXPSITEM *)p,
                  *b = (const LXPSITEM *)q;

   if(a->z < b->z) return(-1);
   if(a->z > b->z) return(1);
   if(a->kind != b->kind) return((a->kind == LX_PS_HALF) ? -1 : 1);
   return(a->a - b->a);
}

/************************************************************************/
/*>static void rgb(int colour, double c[3])
   ----------------------------------------
*//**

   \param[in]     colour   A colour (LX_RGB | 0xRRGGBB, or a standard
                           colour)
   \param[out]    c        Its red, green and blue, 0 to 1

-  27.12.26 Original   By: CLAUDE
*/
static void rgb(int colour, double c[3])
{
   unsigned long v = lx_rgb(colour);

   c[0] = ((v >> 16) & 0xFF) / 255.0;
   c[1] = ((v >> 8)  & 0xFF) / 255.0;
   c[2] = (v & 0xFF) / 255.0;
}

/************************************************************************/
/*>int LxNearWhite(const double c[3])
   ----------------------------------
*//**

   \param[in]     c        A colour: red, green and blue, 0 to 1
   \return                 TRUE if it is too light to see on white paper

   Its brightness (luma) over 0.85: drawn black on paper instead.

-  27.12.26 Original   By: CLAUDE
*/
int LxNearWhite(const double c[3])
{
   return(0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2] > 0.85);
}

/************************************************************************/
/*>static void psSphere(int j, double ppa, int style)
   --------------------------------------------------
*//**

   \param[in]     j        The atom (index into mol[])
   \param[in]     ppa      Points for an Angstrom
   \param[in]     style    LX_PLOT_SCREEN, LX_PLOT_PAPER or
                           LX_PLOT_MONO (mog.h)

   Paints atom j's sphere: a radial shading from a highlight up and to
   the left of its centre, through its colour (the screen's, darker if
   behind; white for LX_PLOT_MONO), to a dark rim; outlined in black
   if File > Plot says so (gPlotAtomOutlines).

-  27.12.26 Original   By: CLAUDE
-  27.12.26 In colour for PostScript too (was white to grey)
-  27.12.26 style for paper: grey again for Black & White
-  27.12.26 LxCueDepth(): Gradual dimming too
-  29.12.26 Render > Spacefill Style's lighting
-  31.12.26 Outlined as File > Plot says (was on paper alone)
*/
static void psSphere(int j, double ppa, int style)
{
   char   buf[1024];
   double x, y, r = LxBallRadius(j) * ppa,
          c[3],
          hi[3], lo[3],
          light[3], shine, dark;
   int    k, shininess, ambient, lr, ud;

   if(style == LX_PLOT_MONO)
      c[0] = c[1] = c[2] = 1.0;
   else
      rgb(LxCueDepth(LxBallColour(j), mol[j].z), c);
   /* Spacefill Style's lighting (lighting.c): the highlight's
      whiteness by the shininess, the rim's darkness by the ambient
      light, the highlight towards the light (0.6, 0.25 and up and to
      the left at first, as before 29.12.26)
   */
   LxGetLighting(&shininess, &ambient, &lr, &ud);
   LxLightDirection(light);
   shine = 0.012 * shininess;
   if(shine > 1.0) shine = 1.0;
   dark  = ambient / 100.0 + ((style == LX_PLOT_MONO) ? 0.2 : 0.0);
   if(dark > 1.0) dark = 1.0;
   for(k = 0; k < 3; k++)
   {
      hi[k] = c[k] + shine * (1.0 - c[k]);
      lo[k] = dark * c[k];
   }
   atomPoints(j, &x, &y);

   snprintf(buf, sizeof(buf),
            "gsave %.6g %.6g translate %.6g dup scale\n"
            "<< /ShadingType 3 /ColorSpace /DeviceRGB "
            "/Coords [%.4g %.4g 0 0 0 1]\n"
            "   /Function << /FunctionType 3 /Domain [0 1] "
            "/Bounds [0.3] /Encode [0 1 0 1]\n"
            "      /Functions [<< /FunctionType 2 /Domain [0 1] "
            "/N 1 /C0 [%.6g %.6g %.6g] /C1 [%.6g %.6g %.6g] >>\n"
            "                  << /FunctionType 2 /Domain [0 1] "
            "/N 1 /C0 [%.6g %.6g %.6g] /C1 [%.6g %.6g %.6g] >>] >>\n"
            ">> shfill\n",
            x, y, r, 1.04 * light[0], 0.83 * light[1],
            hi[0], hi[1], hi[2], c[0], c[1], c[2],
            c[0], c[1], c[2], lo[0], lo[1], lo[2]);
   myputs(PSFile, buf);
   if(gPlotAtomOutlines)             /* outlined (File > Plot)         */
   {
      snprintf(buf, sizeof(buf),
               "newpath 0 0 1 0 360 arc %.6g setlinewidth 0 setgray "
               "stroke\n", (r > 0.0) ? 0.5 / r : 0.0);
      myputs(PSFile, buf);
   }
   myputs(PSFile, "grestore\n");
}

/************************************************************************/
/*>static void psHalf(int a, int b, double ppa, int style)
   -------------------------------------------------------
*//**

   \param[in]     a        The bond's atom whose half this is
   \param[in]     b        Its other atom
   \param[in]     ppa      Points for an Angstrom
   \param[in]     style    LX_PLOT_SCREEN, LX_PLOT_PAPER (a near-white
                           half drawn black on the white paper) or
                           LX_PLOT_MONO (black)

   Paints the half of the bond a-b nearer a, from the rim of a's sphere
   to the bond's middle (nothing if the sphere covers it), in its
   atom's screen colour: thinner if a is behind, with depth cueing, as
   the plots draw bonds.

-  27.12.26 Original   By: CLAUDE
-  27.12.26 In colour for PostScript too (was black), near-white
            black on paper
-  27.12.26 style: black again for Black & White
-  27.12.26 As wide as the bonds' cylinders (Stick size), if wider
-  27.12.26 From a Wireframe atom's centre (Set Style)
-  29.12.26 As wide as its atom's bonds (LxStickRadius())
*/
static void psHalf(int a, int b, double ppa, int style)
{
   char   buf[512];
   double xa, ya, xb, yb, dx, dy, len, width,
          r = (LxAtomStyle(a) == LX_WIREFRAME) ? 0.0
                                               : LxBallRadius(a) * ppa,
          c[3];

   atomPoints(a, &xa, &ya);
   atomPoints(b, &xb, &yb);
   dx  = (xb - xa) / 2.0;
   dy  = (yb - ya) / 2.0;
   len = sqrt(dx * dx + dy * dy);
   if(len <= r) return;

   rgb(LxHalfColour(a, DoGroups || DoTorsion), c);
   if(style == LX_PLOT_MONO ||
      (style == LX_PLOT_PAPER && LxNearWhite(c)))
   {
      c[0] = c[1] = c[2] = 0.0;      /* black (white on white)         */
   }
   width = (DepthCueFlag && mol[a].z < 0.0) ? 0.5 : 1.0;
   if(2.0 * LxStickRadius(a) * ppa > width)     /* Stick size          */
      width = 2.0 * LxStickRadius(a) * ppa;
   snprintf(buf, sizeof(buf),
            "%.6g %.6g %.6g setrgbcolor %.6g setlinewidth newpath\n"
            "%.6g %.6g moveto %.6g %.6g lineto stroke\n",
            c[0], c[1], c[2], width,
            xa + dx * r / len, ya + dy * r / len, xa + dx, ya + dy);
   myputs(PSFile, buf);
}

/************************************************************************/
/*>static void psCross(int j, int style)
   -------------------------------------
*//**

   \param[in]     j        An unbonded Wireframe atom (index into mol[])
   \param[in]     style    LX_PLOT_SCREEN, LX_PLOT_PAPER (near-white
                           drawn black) or LX_PLOT_MONO (black)

   Paints atom j's cross, as the plots draw an unbonded atom: in its
   colour, thinner if behind, with depth cueing.

-  27.12.26 Original   By: CLAUDE
*/
static void psCross(int j, int style)
{
   char   buf[128];
   double c[3];

   rgb(LxHalfColour(j, DoGroups || DoTorsion), c);
   if(style == LX_PLOT_MONO ||
      (style == LX_PLOT_PAPER && LxNearWhite(c)))
   {
      c[0] = c[1] = c[2] = 0.0;      /* black (white on white)         */
   }
   snprintf(buf, sizeof(buf),
            "%.6g %.6g %.6g setrgbcolor %.6g setlinewidth newpath\n",
            c[0], c[1], c[2],
            (DepthCueFlag && mol[j].z < 0.0) ? 0.5 : 1.0);
   myputs(PSFile, buf);
   PSCross(mol[j].PSx, mol[j].PSy, 4.0);
}

/************************************************************************/
/*>static int addHalves(LXPSITEM *items, int n, int a, int b)
   ----------------------------------------------------------
*//**

   \param[in,out] items    The things to paint
   \param[in]     n        How many there are so far
   \param[in]     a        A bond's (or a CA trace link's) atom
   \param[in]     b        Its other atom
   \return                 How many there are now

   The bond a-b's two halves, each at the depth of its middle, but not
   a CPK atom's (inside its sphere).

-  27.12.26 Original (from collectItems())   By: CLAUDE
*/
static int addHalves(LXPSITEM *items, int n, int a, int b)
{
   int k, from, to;

   for(k = 0; k < 2; k++)
   {
      from = k ? b : a;
      to   = k ? a : b;
      if(LxAtomStyle(from) == LX_CPK) continue;
      items[n].z    = (3.0 * mol[from].z + mol[to].z) / 4.0;
      items[n].kind = LX_PS_HALF;
      items[n].a    = from;
      items[n].b    = to;
      n++;
   }
   return(n);
}

/************************************************************************/
/*>static int collectItems(LXPSITEM *items)
   ----------------------------------------
*//**

   \param[out]    items    The spheres, crosses and bond halves to
                           paint, room for NAtom * (3 + 2 * MAXLINK)
   \return                 How many there are

   For each atom shown: a sphere at its depth (Ball and Stick, CPK) or,
   if it is Wireframe and unbonded, a cross; its bonds to atoms shown,
   and its CA trace link (Set Style), each as two halves.

-  27.12.26 Original   By: CLAUDE
-  27.12.26 By each atom's style; crosses; the CA traces
*/
static int collectItems(LXPSITEM *items)
{
   int  j, k, i,
        n = 0;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      if(LxAtomStyle(j) != LX_WIREFRAME || mol[j].unlinked)
      {
         items[n].z    = mol[j].z;
         items[n].kind = (LxAtomStyle(j) != LX_WIREFRAME)
                         ? LX_PS_SPHERE : LX_PS_CROSS;
         items[n].a    = items[n].b = j;
         n++;
      }
      if((i = LxTraceNext(j)) >= 0) n = addHalves(items, n, j, i);
      if(mol[j].unlinked) continue;
      for(k = 0; k < MAXLINK && mol[j].link[k] != 0; k++)
      {
         i = j + mol[j].link[k];
         if(!LX_HIDE(i)) n = addHalves(items, n, j, i);
      }
   }
   return(n);
}

/************************************************************************/
/*>int LxPSSpheres(int style)
   --------------------------
*//**

   \param[in]     style    LX_PLOT_SCREEN: the PDF plot, on the
                           background colour; LX_PLOT_PAPER: PostScript
                           > Colour, on white paper; LX_PLOT_MONO:
                           PostScript > Black & White (mog.h)
   \return                 TRUE if it drew the molecule (any atom
                           shown Ball and Stick or CPK, or in a CA
                           trace: LxAnyStyled()); FALSE for all
                           Wireframe, which the plot draws itself, as
                           before

   Unless all is Wireframe, writes the molecule to PSFile after
   ScaleForPlot(): its spheres, crosses and bonds, back to front,
   clipped to the picture. The labels are the caller's.

-  27.12.26 Original   By: CLAUDE
-  27.12.26 In colour for PostScript too: colour became paper
-  27.12.26 paper became style: Colour or Black & White PostScript
-  27.12.26 Gradual dimming: LxCueRange()
-  27.12.26 Each atom by its own style (Set Style)
*/
int LxPSSpheres(int style)
{
   LXPSITEM *items;
   double   ppa;
   int      n, i;

   if(!LxAnyStyled()) return(FALSE);
   if(NAtom <= 0) return(TRUE);

   items = (LXPSITEM *)malloc((size_t)NAtom * (3 + 2 * MAXLINK) *
                              sizeof(LXPSITEM));
   if(items == NULL) return(FALSE);   /* as Wireframe, then            */
   n   = collectItems(items);
   qsort(items, (size_t)n, sizeof(LXPSITEM), compareDepth);
   LxCueRange();                         /* Gradual dimming's depths   */
   ppa = pointsPerAngstrom();

   myputs(PSFile, "gsave newpath 0 xunits 0 yunits moveto "
                  "1 xunits 0 yunits lineto\n"
                  "1 xunits 1 yunits lineto 0 xunits 1 yunits lineto "
                  "closepath clip newpath 1 setlinecap\n");
   for(i = 0; i < n; i++)
   {
      if(items[i].kind == LX_PS_SPHERE)
         psSphere(items[i].a, ppa, style);
      else if(items[i].kind == LX_PS_CROSS)
         psCross(items[i].a, style);
      else
         psHalf(items[i].a, items[i].b, ppa, style);
   }
   myputs(PSFile, "grestore\n");

   free(items);
   return(TRUE);
}
