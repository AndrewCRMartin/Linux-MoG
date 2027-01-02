/************************************************************************/
/**

   Program:    MoGLi
   \file       cartoon.c

   \version    V1.8.0
   \date       02.01.27
   \brief      Render > Display As > Cartoon: helices, strands and coil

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
   The cartoon of the amino acids drawn as Cartoon (Display As, or Set
   Style's Zone and Chain), from each residue's secondary structure
   (BiopLib's DSSP, secstruc.c, as the molecule was read). A residue
   is in it if its
   CA is shown; consecutive residues (the same chain, CAs at most
   LX_CARTOON_JOIN apart) make a piece of chain.

   In each piece, a run of at least 3 helix residues is a cylinder
   (gHelixRadius) down the middle of the helix, from level with the
   first residue's CA to level with the last's (its end discs' planes
   through them). The helix's axis runs through a point LX_HELIX_AXIS
   inside each CA, on the bisector of the angle its neighbours' CAs
   make; the cylinder is the straight line fitting those points best,
   unless the helix bends (its axis's halves meet at more than
   LX_HELIX_BEND): then a single curve (a quadratic Bezier curve, its
   ends on its halves' lines, its middle control point fitted to the
   axis by least squares).

   A run of at least 3 strand residues is an arrow (gStrandWidth wide,
   gStrandThick thick) from the first CA to the last, through the
   middles of the CAs between (smoothing the pleat), its wide side in
   each residue's CA-C-O plane (the CA-CA-CA plane's perpendicular,
   without C or O), turning smoothly between them; its head, half as
   wide again, starts a residue before the end.

   Everything else (coil, and helices and strands too short) is a tube
   (gCoilRadius) through every CA of the stretch, from the CA where the
   strand before it ends to the CA where the next starts (a
   centripetal Catmull-Rom spline, which passes through each without
   loops or overshoot). At a helix, the tube meets the middle of the
   cylinder's end disc, square to it, by way of the point
   LX_HELIX_EXIT out from it along the axis.

   Where a piece of chain meets residues drawn otherwise (ball and
   stick, wireframe, CPK and the like), its tube goes on to them: from
   the residue before's C (its CA if its C is not shown) and to the
   residue after's N (its CA if its N is not shown), as a bond would.

   Each part takes its residues' colours (their CAs'), blended along
   it. The cartoon is made again only when the atoms, their colours or
   styles, or the sizes change. Move Group and Torsion are greyed out
   while there is a cartoon (LxModifyAllowed(), setstyle.c).

   A right click on a part (a helix, strand or coil, found in the
   cartoon's triangles as last drawn: the nearest at the click, or
   within LX_DOT_REACH pixels of it) puts a dot at each of its CAs,
   at the pixel a click labels it at (LxGLPick()), in a colour
   standing out on it (the opposite hue), outlined. A right click
   again, or any turn, move or zoom, takes them away.

**************************************************************************

   Usage:
   ======
   LxCartoonScene(), as the display is drawn (LxGLDraw()), gives
   OpenGL the cartoon (lx_gl_cartoon()); LxIsCartoon() tells the rest
   of the display which atoms are in it.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE
-  V1.1.0    31.12.26 Helices down their axes; coil square to their
                      end discs; centripetal splines   By: CLAUDE
-  V1.2.0    31.12.26 A right click's dots on a part's CAs
                      (LxCartoonRightClick())   By: CLAUDE
-  V1.3.0    31.12.26 Worms: every residue as coil   By: CLAUDE
-  V1.4.0    31.12.26 LxCartoonRemake()   By: CLAUDE
-  V1.4.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.5.0    31.12.26 A piece of chain's tube joined to the residues
                      drawn otherwise either side   By: CLAUDE
-  V1.6.0    31.12.26 LxCartoonShown()   By: CLAUDE
-  V1.7.0    01.01.27 hitAt(): not where Clip cuts the display away
                      By: CLAUDE
-  V1.8.0    02.01.27 Clip takes whole residues away: each vertex's
                      residue; the triangles of those it takes left out
                      (clipCut(), triCut(), shownTriangles())
                      By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_CARTOON_JOIN 4.3         /* consecutive residues' CAs (A)   */
#define LX_CARTOON_MIN  3           /* a helix's or strand's residues  */
#define LX_HELIX_AXIS   2.3         /* a CA from the helix's axis (A)  */
#define LX_HELIX_BEND   20.0        /* degrees: less, a straight helix */
#define LX_HELIX_CURVED 7           /* residues for a curved helix     */
#define LX_HELIX_EXIT   1.5         /* A: coil leaves a helix's disc   */
#define LX_HEAD_WIDTH   1.5         /* an arrowhead's width, by body's */
#define LX_SIDES        16          /* a tube's sides                  */
#define LX_STEPS        6           /* a curve's samples per residue   */
#define LX_DOT_RADIUS   4           /* a CA's dot (pixels)             */
#define LX_DOT_REACH    3 /* pixels a right click may miss by          */

/************************************************************************/
/* Globals
*/
double gHelixRadius = LX_HELIX_RADIUS,
       gStrandWidth = LX_STRAND_WIDTH,
       gStrandThick = LX_STRAND_THICK,
       gCoilRadius  = LX_COIL_RADIUS;

/* A residue of the cartoon: its CA, C and O (-1: none) and secondary
   structure, and its colours (as drawn, and behind: depth cueing)
*/
typedef struct
{
   int   ca, c, o, ss;
   float col[3], dim[3];
}  CTRES;

/* A sample along a part: where, its direction, the strand's wide
   side's normal, its colours and the residue nearest (index into
   sRes: Clip, 02.01.27)
*/
typedef struct
{
   double pos[3], tan[3], normal[3];
   float  col[3], dim[3];
   int    res;
}  CTSAMPLE;

/* A helix's end, for the coil joining it: the middle of its end disc,
   and the direction out of the disc (along the axis)
*/
typedef struct
{
   double pos[3], out[3];
}  CTEND;

/* A part of the cartoon (a helix, strand or coil): its residues, whose
   CAs a right click on it puts dots on (index into sRes)
*/
typedef struct
{
   int first, last;
}  CTELEMENT;

static CTRES             *sRes     = NULL;
static int                sNRes    = 0;
static CTSAMPLE          *sSample  = NULL;
static int                sMaxSample = 0;
static LxGLSurfaceVertex *sVerts   = NULL;
static unsigned int      *sTri     = NULL;
static int                sNVerts  = 0,
                          sMaxVerts = 0,
                          sNTri    = 0,
                          sMaxTri  = 0,
                          sChanged = TRUE;
static unsigned long      sSum     = 0;
/* The parts, which is being made, and each triangle's part            */
static CTELEMENT         *sElem    = NULL;
static int                sNElem   = 0,
                          sMaxElem = 0,
                          sCurElem = -1,
                         *sTriElem = NULL;
/* Clip (02.01.27): each vertex's residue (index into sRes), whether
   Clip takes each residue away, the triangles shown (those of
   residues it does not) and whether it did at the last draw
*/
static int               *sVertRes = NULL;
static char              *sResCut  = NULL;
static unsigned int      *sShown   = NULL;
static int                sNShown  = 0,
                          sCutLast = FALSE;
/* The dots a right click put up: their CAs (index into mol[]) and
   pixels then
*/
static int               *sDotAtom = NULL,
                         *sDotX    = NULL,
                         *sDotY    = NULL,
                          sNDots   = 0;

/************************************************************************/
/* Prototypes
*/
static double clampSize(double size, double low, double high);
static void   sub(const double a[3], const double b[3], double out[3]);
static double dot(const double a[3], const double b[3]);
static void   cross(const double a[3], const double b[3],
                    double out[3]);
static double unit(double v[3]);
static void   perpendicular(const double t[3], double out[3]);
static void   atomPos(int j, double pos[3]);
static void   colourOf(int j, float col[3], float dim[3]);
static int    isNamed(int j, const char *name);
static unsigned long atomSum(void);
static int    collect(void);
static int    joined(int a, int b);
static int    sameResidue(int a, int b);
static int    linkAtom(int ca, int forward, double pos[3]);
static int    addVertex(const double pos[3], const double normal[3],
                        const CTSAMPLE *s);
static void   addTri(int a, int b, int c);
static int    samples(int n);
static void   blend(int from, double u, CTSAMPLE *s);
static void   splineAt(const double q[4][3], const double knot[4],
                       double t, double pos[3]);
static void   splinePoint(const double (*p)[3], int n, double u,
                          double pos[3], double tan[3]);
static void   tube(int n, double radius, int caps);
static void   capDisc(const CTSAMPLE *s, const double frame[2][3],
                      double radius, int forward);
static void   coil(int from, int to, const CTEND *start,
                   const CTEND *end, const double *lead,
                   const double *tail);
static void   helixAxis(int s, int e, double (*axis)[3], int *nAxis);
static void   lineFit(const double (*p)[3], int n, const double way[3],
                      double centre[3], double dir[3]);
static void   project(const double point[3], const double centre[3],
                      const double dir[3], double out[3]);
static void   fitControl(const double (*axis)[3], int nAxis,
                         double bez[3][3]);
static void   helixCurve(int s, int e, double bez[3][3]);
static void   helixEnd(const double bez[3][3], int last, CTEND *end);
static void   helix(int s, int e, const double bez[3][3]);
static void   strandNormal(int i, const double last[3], double out[3]);
static int    strandSamples(int s, int e);
static void   slabFaces(int from, int to, const double *halfWidth);
static void   endFace(const CTSAMPLE *s, double halfWidth, int forward);
static void   strand(int s, int e);
static int    elementEnd(int from, int last, int *type);
static void   piece(int first, int last);
static void   makeCartoon(void);
static void   newElement(int first, int last);
static void   coilElement(int from, int to, int after, int before);
static int    inTriangle(const double *p0, const double *p1,
                         const double *p2, double x, double y,
                         double *z);
static int    hitAt(const double (*screen)[3], double x, double y);
static int    elementAt(int x, int y);
static unsigned long contrast(int colour);
static void   disc(struct RastPort *rport, int x, int y, int radius,
                   unsigned long rgb);
static int    dotsOn(int element);
static void   current(void);
static int    clipCut(void);
static int    triCut(int t);
static void   shownTriangles(void);
int           RefreshDisplay(int flag);              /* rou2a.c        */

/************************************************************************/
/*>static double clampSize(double size, double low, double high)
   -------------------------------------------------------------
*//**

   \param[in]     size     A size
   \param[in]     low      Its least
   \param[in]     high     Its most
   \return                 It, kept to its range

-  31.12.26 Original   By: CLAUDE
*/
static double clampSize(double size, double low, double high)
{
   return(size < low ? low : (size > high ? high : size));
}

/************************************************************************/
/*>void LxSetCartoonSizes(double helix, double width, double thick,
                          double coil)
   ----------------------------------------------------------------
*//**

   \param[in]     helix    A helix's cylinder's radius (A)
   \param[in]     width    A strand's arrow's width
   \param[in]     thick    Its thickness
   \param[in]     coil     A coil's tube's radius

   The cartoon's sizes, each kept to its range; it is made again.

-  31.12.26 Original   By: CLAUDE
*/
void LxSetCartoonSizes(double helix, double width, double thick,
                       double coil)
{
   gHelixRadius = clampSize(helix, LX_HELIX_RADIUS_MIN,
                            LX_HELIX_RADIUS_MAX);
   gStrandWidth = clampSize(width, LX_STRAND_WIDTH_MIN,
                            LX_STRAND_WIDTH_MAX);
   gStrandThick = clampSize(thick, LX_STRAND_THICK_MIN,
                            LX_STRAND_THICK_MAX);
   gCoilRadius  = clampSize(coil, LX_COIL_RADIUS_MIN,
                            LX_COIL_RADIUS_MAX);
   sSum = 0;                               /* made again               */
}

/************************************************************************/
/*>void LxCartoonRemake(void)
   --------------------------
*//**

   The cartoon is made again when next drawn: the residues' secondary
   structure has changed (LxSetLowerCaseCoil(), secstruc.c).

-  31.12.26 Original   By: CLAUDE
*/
void LxCartoonRemake(void)
{
   sSum = 0;
}

/************************************************************************/
/*>static void sub(const double a[3], const double b[3], double out[3])
   --------------------------------------------------------------------
*//**

   \param[in]     a        A vector
   \param[in]     b        Another
   \param[out]    out      a - b

-  31.12.26 Original   By: CLAUDE
*/
static void sub(const double a[3], const double b[3], double out[3])
{
   out[0] = a[0] - b[0];
   out[1] = a[1] - b[1];
   out[2] = a[2] - b[2];
}

/************************************************************************/
/*>static double dot(const double a[3], const double b[3])
   -------------------------------------------------------
*//**

   \param[in]     a        A vector
   \param[in]     b        Another
   \return                 Their dot product

-  31.12.26 Original   By: CLAUDE
*/
static double dot(const double a[3], const double b[3])
{
   return(a[0] * b[0] + a[1] * b[1] + a[2] * b[2]);
}

/************************************************************************/
/*>static void cross(const double a[3], const double b[3],
                     double out[3])
   -------------------------------------------------------
*//**

   \param[in]     a        A vector
   \param[in]     b        Another
   \param[out]    out      a x b (not a or b)

-  31.12.26 Original   By: CLAUDE
*/
static void cross(const double a[3], const double b[3], double out[3])
{
   out[0] = a[1] * b[2] - a[2] * b[1];
   out[1] = a[2] * b[0] - a[0] * b[2];
   out[2] = a[0] * b[1] - a[1] * b[0];
}

/************************************************************************/
/*>static double unit(double v[3])
   -------------------------------
*//**

   \param[in,out] v        A vector, made a unit one (if not 0)
   \return                 Its length before

-  31.12.26 Original   By: CLAUDE
*/
static double unit(double v[3])
{
   double length = sqrt(dot(v, v));

   if(length > 1.0e-9)
   {
      v[0] /= length;
      v[1] /= length;
      v[2] /= length;
   }
   return(length);
}

/************************************************************************/
/*>static void perpendicular(const double t[3], double out[3])
   -----------------------------------------------------------
*//**

   \param[in]     t        A unit vector
   \param[out]    out      A unit vector at right angles to it

-  31.12.26 Original   By: CLAUDE
*/
static void perpendicular(const double t[3], double out[3])
{
   double axis[3] = {0.0, 0.0, 0.0};

   axis[(fabs(t[0]) < fabs(t[1])) ? (fabs(t[0]) < fabs(t[2]) ? 0 : 2)
                                  : (fabs(t[1]) < fabs(t[2]) ? 1 : 2)]
      = 1.0;
   cross(t, axis, out);
   unit(out);
}

/************************************************************************/
/*>static void atomPos(int j, double pos[3])
   -----------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[out]    pos      Where it is now (its x, y, z)

-  31.12.26 Original   By: CLAUDE
*/
static void atomPos(int j, double pos[3])
{
   pos[0] = mol[j].x;
   pos[1] = mol[j].y;
   pos[2] = mol[j].z;
}

/************************************************************************/
/*>static void colourOf(int j, float col[3], float dim[3])
   -------------------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[out]    col      Its colour (0 to 1)
   \param[out]    dim      Its colour behind (depth cueing: LxCue())

-  31.12.26 Original   By: CLAUDE
*/
static void colourOf(int j, float col[3], float dim[3])
{
   unsigned long rgb[2];
   int           c;

   rgb[0] = lx_rgb(LxCue(mol[j].atcol, FALSE));
   rgb[1] = lx_rgb(LxCue(mol[j].atcol, TRUE));
   for(c = 0; c < 3; c++)
   {
      col[c] = (float)((rgb[0] >> (16 - 8 * c)) & 0xFF) / 255.0f;
      dim[c] = (float)((rgb[1] >> (16 - 8 * c)) & 0xFF) / 255.0f;
   }
}

/************************************************************************/
/*>static int isNamed(int j, const char *name)
   -------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     name     An atom name ("CA")
   \return                 TRUE if atom j has it (spaces ignored)

-  31.12.26 Original   By: CLAUDE
*/
static int isNamed(int j, const char *name)
{
   char own[8];
   int  k, length;

   for(k = length = 0; mol[j].atnam[k] && length < 7; k++)
      if(mol[j].atnam[k] != ' ') own[length++] = mol[j].atnam[k];
   own[length] = '\0';
   return(!strcmp(own, name));
}

/************************************************************************/
/*>static unsigned long atomSum(void)
   ----------------------------------
*//**

   \return                 A sum of all that the cartoon is made from
                           (the atoms' places, colours, styles and
                           whether they are shown; depth cueing; the
                           sizes): a change, a different sum

-  31.12.26 Original   By: CLAUDE
*/
static unsigned long atomSum(void)
{
   unsigned long sum = 2166136261UL;
   double        values[6];
   int           j, k;

   for(j = 0; j < NAtom; j++)
   {
      values[0] = mol[j].x;
      values[1] = mol[j].y;
      values[2] = mol[j].z;
      values[3] = mol[j].atcol;
      values[4] = LxIsCartoon(j) ? LxRawStyle(j) + 1 : 0;
      values[5] = LX_HIDE(j);
      for(k = 0; k < 6; k++)
         sum = (sum ^ (unsigned long)(long)floor(values[k] * 1000.0))
               * 16777619UL;
   }
   values[0] = gHelixRadius + 3.0 * gStrandWidth + 7.0 * gStrandThick +
               11.0 * gCoilRadius;
   values[1] = DepthCueFlag * 1000 + LxDimming;
   for(k = 0; k < 2; k++)
      sum = (sum ^ (unsigned long)(long)floor(values[k] * 1000.0))
            * 16777619UL;
   return(sum ? sum : 1);
}

/************************************************************************/
/*>static int collect(void)
   ------------------------
*//**

   \return                 How many residues the cartoon has (sRes):
                           each amino acid whose CA is shown and drawn
                           as Cartoon or Worms (coil, whatever its
                           secondary structure), with its C and O if
                           it has them

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Worms
*/
static int collect(void)
{
   int first, last, j;

   free(sRes);
   sNRes = 0;
   if((sRes = (CTRES *)calloc((size_t)(NAtom > 0 ? NAtom : 1),
                              sizeof(CTRES))) == NULL)
      return(0);
   for(first = 0; first < NAtom; first = last + 1)
   {
      CTRES *res = &sRes[sNRes];

      for(last = first; last + 1 < NAtom &&
          mol[last + 1].resnum == mol[first].resnum &&
          mol[last + 1].insert[0] == mol[first].insert[0] &&
          mol[last + 1].chain[0] == mol[first].chain[0]; last++);
      res->ca = res->c = res->o = -1;
      for(j = first; j <= last; j++)
      {
         if(isNamed(j, "CA"))     res->ca = j;
         else if(isNamed(j, "C")) res->c  = j;
         else if(isNamed(j, "O")) res->o  = j;
      }
      if(res->ca < 0 || LX_HIDE(res->ca) || !LxIsCartoon(res->ca))
         continue;
      res->ss = (LxRawStyle(res->ca) == LX_WORMS) ? LX_SS_COIL
                                                  : mol[res->ca].ss;
      colourOf(res->ca, res->col, res->dim);
      sNRes++;
   }
   return(sNRes);
}

/************************************************************************/
/*>static int joined(int a, int b)
   -------------------------------
*//**

   \param[in]     a        A residue of the cartoon (index into sRes)
   \param[in]     b        The next
   \return                 TRUE if they are consecutive in a chain:
                           the same chain, CAs at most LX_CARTOON_JOIN
                           apart

-  31.12.26 Original   By: CLAUDE
*/
static int joined(int a, int b)
{
   double pa[3], pb[3], d[3];

   if(mol[sRes[a].ca].chain[0] != mol[sRes[b].ca].chain[0])
      return(FALSE);
   atomPos(sRes[a].ca, pa);
   atomPos(sRes[b].ca, pb);
   sub(pa, pb, d);
   return(dot(d, d) <= LX_CARTOON_JOIN * LX_CARTOON_JOIN);
}

/************************************************************************/
/*>static int sameResidue(int a, int b)
   ------------------------------------
*//**

   \param[in]     a        An atom (index into mol[])
   \param[in]     b        Another
   \return                 TRUE if they are in the same residue (its
                           number, insertion code and chain)

-  31.12.26 Original   By: CLAUDE
*/
static int sameResidue(int a, int b)
{
   return(mol[a].resnum    == mol[b].resnum &&
          mol[a].insert[0] == mol[b].insert[0] &&
          mol[a].chain[0]  == mol[b].chain[0]);
}

/************************************************************************/
/*>static int linkAtom(int ca, int forward, double pos[3])
   -------------------------------------------------------
*//**

   \param[in]     ca       The CA at an end of a piece of chain (index
                           into mol[])
   \param[in]     forward  TRUE: the residue after it; FALSE: before
   \param[out]    pos      Where the piece's tube goes on to
   \return                 TRUE if it goes on (pos set)

   The residue next to ca's in the chain (in mol[], the same chain),
   if it is drawn otherwise (not in the cartoon: ball and stick,
   wireframe, CPK and the like): its N (after) or its C (before), as
   a bond would join them, or its CA if that is not shown. Only if
   that atom is within LX_CARTOON_JOIN of ca (no gap in the chain).

-  31.12.26 Original   By: CLAUDE
*/
static int linkAtom(int ca, int forward, double pos[3])
{
   int    step = forward ? 1 : -1, j = ca, k, link = -1, alpha = -1;
   double here[3], d[3];

   while(j >= 0 && j < NAtom && sameResidue(j, ca)) j += step;
   if(j < 0 || j >= NAtom || mol[j].chain[0] != mol[ca].chain[0])
      return(FALSE);
   for(k = j; k >= 0 && k < NAtom && sameResidue(k, j); k += step)
   {
      if(LX_HIDE(k) || LxIsCartoon(k)) continue;
      if(isNamed(k, forward ? "N" : "C")) link  = k;
      else if(isNamed(k, "CA"))           alpha = k;
   }
   if(link < 0) link = alpha;
   if(link < 0) return(FALSE);
   atomPos(ca, here);
   atomPos(link, pos);
   sub(pos, here, d);
   return(dot(d, d) <= LX_CARTOON_JOIN * LX_CARTOON_JOIN);
}

/************************************************************************/
/*>static int addVertex(const double pos[3], const double normal[3],
                        const CTSAMPLE *s)
   -----------------------------------------------------------------
*//**

   \param[in]     pos      Where
   \param[in]     normal   Its normal (a unit vector)
   \param[in]     s        The sample it is made from: its colours and
                           residue
   \return                 Its number (-1: out of memory)

-  31.12.26 Original   By: CLAUDE
-  02.01.27 The sample's colours and residue (for Clip)   By: CLAUDE
*/
static int addVertex(const double pos[3], const double normal[3],
                     const CTSAMPLE *s)
{
   LxGLSurfaceVertex *v;
   int               *res;
   int                c, max;

   if(sNVerts == sMaxVerts)
   {
      max = sMaxVerts ? 2 * sMaxVerts : 4096;
      v = (LxGLSurfaceVertex *)realloc(sVerts, (size_t)max *
                                       sizeof(LxGLSurfaceVertex));
      if(!v) return(-1);
      sVerts = v;
      res = (int *)realloc(sVertRes, (size_t)max * sizeof(int));
      if(!res) return(-1);
      sVertRes  = res;
      sMaxVerts = max;
   }
   v = &sVerts[sNVerts];
   for(c = 0; c < 3; c++)
   {
      v->pos[c]    = (float)pos[c];
      v->normal[c] = (float)normal[c];
      v->col[c]    = s->col[c];
      v->dim[c]    = s->dim[c];
   }
   sVertRes[sNVerts] = s->res;
   return(sNVerts++);
}

/************************************************************************/
/*>static void addTri(int a, int b, int c)
   ---------------------------------------
*//**

   \param[in]     a        A triangle's vertices (numbers)
   \param[in]     b
   \param[in]     c

   Added, and the part being made (sCurElem) noted as its part.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Its part
*/
static void addTri(int a, int b, int c)
{
   unsigned int *t;

   if(a < 0 || b < 0 || c < 0) return;
   if(sNTri + 3 > sMaxTri)
   {
      int  max = sMaxTri ? 2 * sMaxTri : 8192,
          *e;

      t = (unsigned int *)realloc(sTri, (size_t)max *
                                  sizeof(unsigned int));
      if(!t) return;
      sTri = t;
      e = (int *)realloc(sTriElem, (size_t)(max / 3 + 1) * sizeof(int));
      if(!e) return;
      sTriElem = e;
      sMaxTri  = max;
   }
   sTriElem[sNTri / 3] = sCurElem;      /* its part (a right click)    */
   sTri[sNTri++] = (unsigned int)a;
   sTri[sNTri++] = (unsigned int)b;
   sTri[sNTri++] = (unsigned int)c;
}

/************************************************************************/
/*>static int samples(int n)
   -------------------------
*//**

   \param[in]     n        How many samples are wanted
   \return                 TRUE if sSample has room for them

-  31.12.26 Original   By: CLAUDE
*/
static int samples(int n)
{
   CTSAMPLE *s;

   if(n <= sMaxSample) return(TRUE);
   s = (CTSAMPLE *)realloc(sSample, (size_t)n * sizeof(CTSAMPLE));
   if(!s) return(FALSE);
   sSample    = s;
   sMaxSample = n;
   return(TRUE);
}

/************************************************************************/
/*>static void blend(int from, double u, CTSAMPLE *s)
   ---------------------------------------------------
*//**

   \param[in]     from     A residue (index into sRes)
   \param[in]     u        How far on from it, in residues (0 to the
                           part's last)
   \param[out]    s        A sample there: its colour (col), the two
                           residues' either side blended, its colour
                           behind (dim) and the residue nearer (res)

-  31.12.26 Original   By: CLAUDE
-  02.01.27 The sample's; its residue   By: CLAUDE
*/
static void blend(int from, double u, CTSAMPLE *s)
{
   int    a = from + (int)floor(u), b, c;
   double f = u - floor(u);

   if(a >= sNRes - 1)
   {
      a = sNRes - 1;
      f = 0.0;
   }
   b = (a + 1 < sNRes) ? a + 1 : a;
   for(c = 0; c < 3; c++)
   {
      s->col[c] = (float)((1.0 - f) * sRes[a].col[c] +
                          f * sRes[b].col[c]);
      s->dim[c] = (float)((1.0 - f) * sRes[a].dim[c] +
                          f * sRes[b].dim[c]);
   }
   s->res = (f < 0.5) ? a : b;
}

/************************************************************************/
/*>static void splineAt(const double q[4][3], const double knot[4],
                        double t, double pos[3])
   ----------------------------------------------------------------
*//**

   \param[in]     q        Four points
   \param[in]     knot     Their knots (increasing)
   \param[in]     t        Where, from knot[1] to knot[2]
   \param[out]    pos      The point there, between q[1] and q[2]

   A Catmull-Rom segment for any knots (Barry and Goldman's pyramid).

-  31.12.26 Original   By: CLAUDE
*/
static void splineAt(const double q[4][3], const double knot[4],
                     double t, double pos[3])
{
   double a[3][3], b[2][3];
   int    k, c;

   for(k = 0; k < 3; k++)
      for(c = 0; c < 3; c++)
         a[k][c] = ((knot[k + 1] - t) * q[k][c] +
                    (t - knot[k]) * q[k + 1][c]) /
                   (knot[k + 1] - knot[k]);
   for(k = 0; k < 2; k++)
      for(c = 0; c < 3; c++)
         b[k][c] = ((knot[k + 2] - t) * a[k][c] +
                    (t - knot[k]) * a[k + 1][c]) /
                   (knot[k + 2] - knot[k]);
   for(c = 0; c < 3; c++)
      pos[c] = ((knot[2] - t) * b[0][c] + (t - knot[1]) * b[1][c]) /
               (knot[2] - knot[1]);
}

/************************************************************************/
/*>static void splinePoint(const double (*p)[3], int n, double u,
                           double pos[3], double tan[3])
   --------------------------------------------------------------
*//**

   \param[in]     p        Points the curve passes through
   \param[in]     n        How many (at least 2)
   \param[in]     u        Where on it: 0 (at p[0]) to n-1 (at p[n-1])
   \param[out]    pos      The point there
   \param[out]    tan      The curve's direction there (a unit vector)

   A centripetal Catmull-Rom spline through them (each knot on from
   the last by the square root of the distance: no loops or overshoot
   where the points are unevenly spaced), the ends' missing neighbours
   taken as reflections (so it leaves p[0] towards p[1]).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Centripetal
*/
static void splinePoint(const double (*p)[3], int n, double u,
                        double pos[3], double tan[3])
{
   double q[4][3], knot[4], d[3], t, h, ahead[3], behind[3];
   int    i = (int)floor(u), k, c;

   if(i >= n - 1) i = n - 2;
   if(i < 0)      i = 0;
   for(c = 0; c < 3; c++)
   {
      q[0][c] = (i > 0)     ? p[i - 1][c] : 2.0 * p[i][c] - p[i + 1][c];
      q[1][c] = p[i][c];
      q[2][c] = p[i + 1][c];
      q[3][c] = (i + 2 < n) ? p[i + 2][c] : 2.0 * p[i + 1][c] - p[i][c];
   }
   knot[0] = 0.0;
   for(k = 1; k < 4; k++)
   {
      sub(q[k], q[k - 1], d);
      knot[k] = knot[k - 1] + sqrt(sqrt(dot(d, d))) + 1.0e-6;
   }
   t = knot[1] + (u - i) * (knot[2] - knot[1]);
   splineAt((const double (*)[3])q, knot, t, pos);
   h = 1.0e-3 * (knot[2] - knot[1]);
   splineAt((const double (*)[3])q, knot,
            (t + h < knot[2]) ? t + h : knot[2], ahead);
   splineAt((const double (*)[3])q, knot,
            (t - h > knot[1]) ? t - h : knot[1], behind);
   sub(ahead, behind, tan);
   if(unit(tan) < 1.0e-12)
   {
      sub(p[i + 1], p[i], tan);
      unit(tan);
   }
}

/************************************************************************/
/*>static void capDisc(const CTSAMPLE *s, const double frame[2][3],
                       double radius, int forward)
   ----------------------------------------------------------------
*//**

   \param[in]     s        A tube's end sample
   \param[in]     frame    Its frame there (two unit vectors at right
                           angles to its direction)
   \param[in]     radius   The tube's radius
   \param[in]     forward  TRUE at its far end (facing on), else its
                           near end (facing back)

   The disc closing the tube's end.

-  31.12.26 Original   By: CLAUDE
*/
static void capDisc(const CTSAMPLE *s, const double frame[2][3],
                    double radius, int forward)
{
   double normal[3], pos[3], angle;
   int    centre, first = -1, k, c, v;

   for(c = 0; c < 3; c++) normal[c] = forward ? s->tan[c] : -s->tan[c];
   centre = addVertex(s->pos, normal, s);
   for(k = 0; k < LX_SIDES; k++)
   {
      angle = 2.0 * PI * k / LX_SIDES;
      for(c = 0; c < 3; c++)
         pos[c] = s->pos[c] + radius * (cos(angle) * frame[0][c] +
                                        sin(angle) * frame[1][c]);
      v = addVertex(pos, normal, s);
      if(k == 0) first = v;
   }
   for(k = 0; k < LX_SIDES; k++)
   {
      int a = first + k, b = first + (k + 1) % LX_SIDES;

      if(forward) addTri(centre, a, b);
      else        addTri(centre, b, a);
   }
}

/************************************************************************/
/*>static void tube(int n, double radius, int caps)
   ------------------------------------------------
*//**

   \param[in]     n        sSample's samples along it (at least 2)
   \param[in]     radius   Its radius
   \param[in]     caps     TRUE: its ends closed

   A tube along the samples, its frame carried along without twisting
   (each turned from the last by the least rotation), its normals
   pointing out from its centre line.

-  31.12.26 Original   By: CLAUDE
*/
static void tube(int n, double radius, int caps)
{
   double frame[2][3], first[2][3], normal[3], pos[3], angle, d;
   int    i, k, c, base, prev = -1;

   perpendicular(sSample[0].tan, frame[0]);
   cross(sSample[0].tan, frame[0], frame[1]);
   memcpy(first, frame, sizeof(frame));
   for(i = 0; i < n; i++)
   {
      if(i > 0)                         /* the frame carried along     */
      {
         d = dot(frame[0], sSample[i].tan);
         for(c = 0; c < 3; c++) frame[0][c] -= d * sSample[i].tan[c];
         unit(frame[0]);
         cross(sSample[i].tan, frame[0], frame[1]);
      }
      for(k = 0; k < LX_SIDES; k++)
      {
         angle = 2.0 * PI * k / LX_SIDES;
         for(c = 0; c < 3; c++)
         {
            normal[c] = cos(angle) * frame[0][c] +
                        sin(angle) * frame[1][c];
            pos[c]    = sSample[i].pos[c] + radius * normal[c];
         }
         addVertex(pos, normal, &sSample[i]);
      }
      base = sNVerts - LX_SIDES;
      for(k = 0; prev >= 0 && k < LX_SIDES; k++)
      {
         int a = prev + k, b = prev + (k + 1) % LX_SIDES,
             e = base + k, f = base + (k + 1) % LX_SIDES;

         addTri(a, b, f);
         addTri(a, f, e);
      }
      prev = base;
   }
   if(!caps) return;
   capDisc(&sSample[0], (const double (*)[3])first, radius, FALSE);
   capDisc(&sSample[n - 1], (const double (*)[3])frame, radius, TRUE);
}

/************************************************************************/
/*>static void coil(int from, int to, const CTEND *start,
                    const CTEND *end, const double *lead,
                    const double *tail)
   ------------------------------------------------------
*//**

   \param[in]     from     A residue (index into sRes): where the tube
                           starts (the CA where a strand ends, or a
                           piece of chain starts; a helix's end)
   \param[in]     to       A later one: where it ends
   \param[in]     start    NULL, or the end of the helix that ends at
                           from: the tube starts at its end disc's
                           middle, square to the disc
   \param[in]     end      NULL, or the start of the helix that starts
                           at to: the tube ends square to its disc, at
                           its middle
   \param[in]     lead     NULL, or a point the tube starts at before
                           from (an atom of a residue drawn otherwise:
                           linkAtom())
   \param[in]     tail     NULL, or a point it ends at after to

   The coil's tube through every CA from from to to (but a helix's, in
   place of which it meets the helix's end disc square, the point
   LX_HELIX_EXIT out from its middle along the axis on the way).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Square to a helix's end disc, from its middle
-  31.12.26 lead and tail: on to residues drawn otherwise
*/
static void coil(int from, int to, const CTEND *start,
                 const CTEND *end, const double *lead,
                 const double *tail)
{
   double (*points)[3], *place, u, f, at;
   int      n = to - from + 1, np = 0, steps, i, k, c;

   if(n + (lead != NULL) + (tail != NULL) < 2) return;
   points = (double (*)[3])malloc((size_t)(n + 4) * sizeof(*points));
   place  = (double *)malloc((size_t)(n + 4) * sizeof(double));
   if(!points || !place)
   {
      free(points);
      free(place);
      return;
   }
   if(lead)
   {
      for(c = 0; c < 3; c++) points[np][c] = lead[c];
      place[np++] = 0.0;  /* in from's colour                          */
   }
   if(start)
   {
      for(c = 0; c < 3; c++)
      {
         points[np][c]     = start->pos[c];
         points[np + 1][c] = start->pos[c] +
                             LX_HELIX_EXIT * start->out[c];
      }
      place[np++] = 0.0;
      place[np++] = 0.25;
   }
   for(k = start ? from + 1 : from; k <= (end ? to - 1 : to); k++)
   {
      atomPos(sRes[k].ca, points[np]);
      place[np++] = k - from;
   }
   if(end)
   {
      for(c = 0; c < 3; c++)
      {
         points[np][c]     = end->pos[c] + LX_HELIX_EXIT * end->out[c];
         points[np + 1][c] = end->pos[c];
      }
      place[np++] = to - from - 0.25;
      place[np++] = to - from;
   }
   if(tail)
   {
      for(c = 0; c < 3; c++) points[np][c] = tail[c];
      place[np++] = to - from;  /* in to's colour                      */
   }
   steps = (np - 1) * LX_STEPS + 1;
   if(samples(steps))
   {
      for(i = 0; i < steps; i++)
      {
         u = (double)i / LX_STEPS;
         splinePoint((const double (*)[3])points, np, u, sSample[i].pos,
                     sSample[i].tan);
         k  = (i == steps - 1) ? np - 2 : i / LX_STEPS;
         f  = u - k;
         at = place[k] + f * (place[k + 1] - place[k]);
         blend(from, at, &sSample[i]);
      }
      tube(steps, gCoilRadius, TRUE);
   }
   free(points);
   free(place);
}

/************************************************************************/
/*>static void helixAxis(int s, int e, double (*axis)[3], int *nAxis)
   ------------------------------------------------------------------
*//**

   \param[in]     s        A residue (index into sRes)
   \param[in]     e        A later one
   \param[out]    axis     Points on a helix's axis, one for each
                           residue between them (e - s - 1 at most)
   \param[out]    nAxis    How many

   Each point LX_HELIX_AXIS from its CA, along the bisector of the
   angle its neighbours' CAs make there (towards the axis).

-  31.12.26 Original   By: CLAUDE
*/
static void helixAxis(int s, int e, double (*axis)[3], int *nAxis)
{
   double prev[3], here[3], next[3], a[3], b[3];
   int    i, c;

   *nAxis = 0;
   for(i = s + 1; i < e; i++)
   {
      atomPos(sRes[i - 1].ca, prev);
      atomPos(sRes[i].ca, here);
      atomPos(sRes[i + 1].ca, next);
      sub(prev, here, a);
      sub(next, here, b);
      unit(a);
      unit(b);
      for(c = 0; c < 3; c++) a[c] += b[c];
      if(unit(a) < 1.0e-6) continue;
      for(c = 0; c < 3; c++)
         axis[*nAxis][c] = here[c] + LX_HELIX_AXIS * a[c];
      (*nAxis)++;
   }
}

/************************************************************************/
/*>static void lineFit(const double (*p)[3], int n, const double way[3],
                       double centre[3], double dir[3])
   ---------------------------------------------------------------------
*//**

   \param[in]     p        Points (at least 2)
   \param[in]     n        How many
   \param[in]     way      The way the line should run
   \param[out]    centre   Their centroid, on the line
   \param[out]    dir      The line's direction (a unit vector), the
                           way way runs

   The straight line fitting them best (least squares: their
   covariance's principal axis, by power iteration from first to
   last).

-  31.12.26 Original   By: CLAUDE
*/
static void lineFit(const double (*p)[3], int n, const double way[3],
                    double centre[3], double dir[3])
{
   double cov[3][3], d[3], next[3];
   int    i, k, c, it;

   memset(cov, 0, sizeof(cov));
   for(c = 0; c < 3; c++) centre[c] = 0.0;
   for(i = 0; i < n; i++)
      for(c = 0; c < 3; c++) centre[c] += p[i][c] / n;
   for(i = 0; i < n; i++)
   {
      sub(p[i], centre, d);
      for(c = 0; c < 3; c++)
         for(k = 0; k < 3; k++) cov[c][k] += d[c] * d[k];
   }
   sub(p[n - 1], p[0], dir);
   if(unit(dir) < 1.0e-9) memcpy(dir, way, sizeof(next));
   for(it = 0; it < 20; it++)
   {
      for(c = 0; c < 3; c++)
         next[c] = cov[c][0] * dir[0] + cov[c][1] * dir[1] +
                   cov[c][2] * dir[2];
      if(unit(next) < 1.0e-9) break;
      memcpy(dir, next, sizeof(next));
   }
   if(dot(dir, way) < 0.0)
      for(c = 0; c < 3; c++) dir[c] = -dir[c];
   unit(dir);
}

/************************************************************************/
/*>static void project(const double point[3], const double centre[3],
                       const double dir[3], double out[3])
   -------------------------------------------------------------------
*//**

   \param[in]     point    A point
   \param[in]     centre   A point on a line
   \param[in]     dir      The line's direction (a unit vector)
   \param[out]    out      The point on the line nearest point

-  31.12.26 Original   By: CLAUDE
*/
static void project(const double point[3], const double centre[3],
                    const double dir[3], double out[3])
{
   double v[3], t;
   int    c;

   sub(point, centre, v);
   t = dot(v, dir);
   for(c = 0; c < 3; c++) out[c] = centre[c] + t * dir[c];
}

/************************************************************************/
/*>static void fitControl(const double (*axis)[3], int nAxis,
                          double bez[3][3])
   ----------------------------------------------------------
*//**

   \param[in]     axis     Points on a helix's axis
   \param[in]     nAxis    How many
   \param[in,out] bez      A quadratic Bezier curve: its ends given
                           (bez[0], bez[2]), its middle control point
                           (bez[1]) fitted

   The middle control point fitting the curve to the axis points by
   least squares, each at its place along the line between the ends.

-  31.12.26 Original (helixControl())   By: CLAUDE
-  31.12.26 The ends given
*/
static void fitControl(const double (*axis)[3], int nAxis,
                       double bez[3][3])
{
   double line[3], v[3], length2, t, w, sumW = 0.0,
          sumV[3] = {0.0, 0.0, 0.0};
   int    k, c;

   sub(bez[2], bez[0], line);
   length2 = dot(line, line);
   for(k = 0; length2 > 0.0 && k < nAxis; k++)
   {
      sub(axis[k], bez[0], v);
      t = dot(v, line) / length2;
      t = (t < 0.05) ? 0.05 : (t > 0.95 ? 0.95 : t);
      w = 2.0 * t * (1.0 - t);
      for(c = 0; c < 3; c++)
         sumV[c] += w * (axis[k][c] - (1.0 - t) * (1.0 - t) * bez[0][c] -
                         t * t * bez[2][c]);
      sumW += w * w;
   }
   for(c = 0; c < 3; c++)
      bez[1][c] = (sumW > 0.0) ? sumV[c] / sumW
                               : 0.5 * (bez[0][c] + bez[2][c]);
}

/************************************************************************/
/*>static void helixCurve(int s, int e, double bez[3][3])
   ------------------------------------------------------
*//**

   \param[in]     s        A helix's first residue (index into sRes)
   \param[in]     e        Its last
   \param[out]    bez      Its cylinder's centre line: a quadratic
                           Bezier curve's control points

   Down the middle of the helix: a straight line fitted to its axis
   points (helixAxis(); for a helix too short to give two, its
   neighbours' CAs too), from level with s's CA (the point on it
   nearest) to level with e's. A helix of at least LX_HELIX_CURVED
   residues whose axis's halves meet at more than LX_HELIX_BEND is a
   single curve instead: from level with s's CA on the first half's
   line to level with e's on the second half's, the middle control
   point fitted to all the axis points. If there is no axis to be
   had, straight from CA to CA.

-  31.12.26 Original   By: CLAUDE
*/
static void helixCurve(int s, int e, double bez[3][3])
{
   double (*axis)[3], cs[3], ce[3], way[3], centre[3], dir[3],
          centre2[3], dir2[3], d[3];
   int      nAxis, half, c, bent = FALSE;

   atomPos(sRes[s].ca, cs);
   atomPos(sRes[e].ca, ce);
   sub(ce, cs, way);
   for(c = 0; c < 3; c++)
   {
      bez[0][c] = cs[c];
      bez[1][c] = 0.5 * (cs[c] + ce[c]);
      bez[2][c] = ce[c];
   }
   if((axis = (double (*)[3])malloc((size_t)(e - s + 3) *
                                    sizeof(*axis))) == NULL) return;
   helixAxis(s, e, axis, &nAxis);
   if(nAxis < 2)
      helixAxis((s > 0 && joined(s - 1, s)) ? s - 1 : s,
                (e + 1 < sNRes && joined(e, e + 1)) ? e + 1 : e,
                axis, &nAxis);
   if(nAxis >= 2)
   {
      half = nAxis / 2;
      if(e - s + 1 >= LX_HELIX_CURVED && nAxis >= 4)
      {
         lineFit((const double (*)[3])axis, half + 1, way, centre, dir);
         lineFit((const double (*)[3])(axis + half), nAxis - half, way,
                 centre2, dir2);
         bent = (dot(dir, dir2) < cos(LX_HELIX_BEND * PI / 180.0));
      }
      if(!bent)
      {
         lineFit((const double (*)[3])axis, nAxis, way, centre, dir);
         memcpy(centre2, centre, sizeof(centre));
         memcpy(dir2, dir, sizeof(dir));
      }
      project(cs, centre,  dir,  bez[0]);
      project(ce, centre2, dir2, bez[2]);
      sub(bez[2], bez[0], d);
      if(dot(d, way) <= 0.0)                /* nonsense: CA to CA      */
      {
         memcpy(bez[0], cs, sizeof(cs));
         memcpy(bez[2], ce, sizeof(ce));
         bent = FALSE;
      }
      for(c = 0; c < 3; c++) bez[1][c] = 0.5 * (bez[0][c] + bez[2][c]);
      if(bent) fitControl((const double (*)[3])axis, nAxis, bez);
   }
   free(axis);
}

/************************************************************************/
/*>static void helixEnd(const double bez[3][3], int last, CTEND *end)
   ------------------------------------------------------------------
*//**

   \param[in]     bez      A helix's centre line (helixCurve())
   \param[in]     last     TRUE: its far end; FALSE: its start
   \param[out]    end      The middle of its disc there, and the
                           direction out of the disc, along the axis

-  31.12.26 Original   By: CLAUDE
*/
static void helixEnd(const double bez[3][3], int last, CTEND *end)
{
   memcpy(end->pos, bez[last ? 2 : 0], sizeof(end->pos));
   if(last) sub(bez[2], bez[1], end->out);
   else     sub(bez[0], bez[1], end->out);
   if(unit(end->out) < 1.0e-9)
   {
      if(last) sub(bez[2], bez[0], end->out);
      else     sub(bez[0], bez[2], end->out);
      unit(end->out);
   }
}

/************************************************************************/
/*>static void helix(int s, int e, const double bez[3][3])
   -------------------------------------------------------
*//**

   \param[in]     s        A helix's first residue (index into sRes)
   \param[in]     e        Its last
   \param[in]     bez      Its centre line (helixCurve())

   Its cylinder along the line, closed at the ends.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Along the axis (helixCurve())
*/
static void helix(int s, int e, const double bez[3][3])
{
   double t;
   int    steps = (e - s) * LX_STEPS + 1, i, c;

   if(!samples(steps)) return;
   for(i = 0; i < steps; i++)
   {
      t = (double)i / (steps - 1);
      for(c = 0; c < 3; c++)
      {
         sSample[i].pos[c] = (1.0 - t) * (1.0 - t) * bez[0][c] +
                             2.0 * t * (1.0 - t) * bez[1][c] +
                             t * t * bez[2][c];
         sSample[i].tan[c] = 2.0 * (1.0 - t) * (bez[1][c] - bez[0][c]) +
                             2.0 * t * (bez[2][c] - bez[1][c]);
      }
      if(unit(sSample[i].tan) < 1.0e-9)
      {
         sub(bez[2], bez[0], sSample[i].tan);
         unit(sSample[i].tan);
      }
      blend(s, t * (e - s), &sSample[i]);
   }
   tube(steps, gHelixRadius, TRUE);
}

/************************************************************************/
/*>static void strandNormal(int i, const double last[3], double out[3])
   --------------------------------------------------------------------
*//**

   \param[in]     i        A strand's residue (index into sRes)
   \param[in]     last     The residue before's normal (0: none)
   \param[out]    out      The normal to its CA-C-O plane (a unit
                           vector), on the same side as last's

   Without C or O, the normal to the CA-CA-CA plane's normal and the
   chain's direction instead (in the sheet, as the CA-C-O plane is).

-  31.12.26 Original   By: CLAUDE
*/
static void strandNormal(int i, const double last[3], double out[3])
{
   double ca[3], c[3], o[3], a[3], b[3], side[3];

   atomPos(sRes[i].ca, ca);
   if(sRes[i].c >= 0 && sRes[i].o >= 0)
   {
      atomPos(sRes[i].c, c);
      atomPos(sRes[i].o, o);
      sub(c, ca, a);
      sub(o, c, b);
      cross(a, b, out);
   }
   else
   {
      atomPos(sRes[i > 0 ? i - 1 : i].ca, a);
      atomPos(sRes[i + 1 < sNRes ? i + 1 : i].ca, b);
      sub(ca, a, c);
      sub(b, ca, o);
      cross(c, o, side);                /* across the sheet            */
      sub(b, a, c);
      cross(side, c, out);
   }
   if(unit(out) < 1.0e-9) perpendicular(last, out);
   if(dot(out, last) < 0.0)
   {
      out[0] = -out[0]; out[1] = -out[1]; out[2] = -out[2];
   }
}

/************************************************************************/
/*>static int strandSamples(int s, int e)
   --------------------------------------
*//**

   \param[in]     s        A strand's first residue (index into sRes)
   \param[in]     e        Its last
   \return                 How many samples (sSample) along it: from
                           s's CA, through the middles between the CAs,
                           to e's CA; each with its normal (the
                           residues' CA-C-O planes', blended)

-  31.12.26 Original   By: CLAUDE
*/
static int strandSamples(int s, int e)
{
   double (*points)[3], (*normals)[3], last[3] = {0.0, 0.0, 1.0},
          a[3], b[3], d;
   int    n = e - s + 1, m = n, steps = (m - 1) * LX_STEPS + 1, i, k, c;

   points  = (double (*)[3])malloc((size_t)m * sizeof(*points));
   normals = (double (*)[3])malloc((size_t)n * sizeof(*normals));
   if(!points || !normals || !samples(steps))
   {
      free(points); free(normals);
      return(0);
   }
   for(k = 0; k < n; k++)
   {
      strandNormal(s + k, last, normals[k]);
      memcpy(last, normals[k], sizeof(last));
   }
   atomPos(sRes[s].ca, points[0]);
   atomPos(sRes[e].ca, points[m - 1]);
   for(k = 1; k < m - 1; k++)
   {
      atomPos(sRes[s + k - 1].ca, a);
      atomPos(sRes[s + k].ca, b);
      for(c = 0; c < 3; c++) points[k][c] = 0.5 * (a[c] + b[c]);
   }
   for(i = 0; i < steps; i++)
   {
      double u = (double)i / LX_STEPS, f = u - floor(u);
      int    r = (int)floor(u) < n - 1 ? (int)floor(u) : n - 2;

      if(r == n - 2 && u >= n - 1) f = 1.0;
      splinePoint((const double (*)[3])points, m, u, sSample[i].pos,
                  sSample[i].tan);
      for(c = 0; c < 3; c++)
         sSample[i].normal[c] = (1.0 - f) * normals[r][c] +
                                f * normals[r + 1][c];
      d = dot(sSample[i].normal, sSample[i].tan);
      for(c = 0; c < 3; c++)
         sSample[i].normal[c] -= d * sSample[i].tan[c];
      if(unit(sSample[i].normal) < 1.0e-9)
         perpendicular(sSample[i].tan, sSample[i].normal);
      blend(s, u, &sSample[i]);
   }
   free(points);
   free(normals);
   return(steps);
}

/************************************************************************/
/*>static void slabFaces(int from, int to, const double *halfWidth)
   ----------------------------------------------------------------
*//**

   \param[in]     from      The first sample (index into sSample)
   \param[in]     to        The last
   \param[in]     halfWidth Half the arrow's width at each sample
                            (indexed as sSample)

   The arrow's four long faces from sample from to to: its top and
   bottom (facing along its normal, and against it) and its edges
   (facing out, tilted back where it narrows), each flat-shaded.

-  31.12.26 Original   By: CLAUDE
*/
static void slabFaces(int from, int to, const double *halfWidth)
{
   static const double corner[4][2] = {{-1, 1}, {1, 1}, {1, -1},
                                       {-1, -1}};
   double side[3], pos[2][3], normal[3], ht = 0.5 * gStrandThick, slope;
   int    i, f, c, k, prev[2] = {-1, -1}, here[2];

   for(f = 0; f < 4; f++)
   {
      for(i = from; i <= to; i++)
      {
         const CTSAMPLE *s = &sSample[i];

         cross(s->tan, s->normal, side);
         for(k = 0; k < 2; k++)
            for(c = 0; c < 3; c++)
               pos[k][c] = s->pos[c] +
                  corner[(f + k) % 4][0] * halfWidth[i] * side[c] +
                  corner[(f + k) % 4][1] * ht * s->normal[c];
         slope = (i < to) ? (halfWidth[i + 1] - halfWidth[i]) /
                            (1.0 / LX_STEPS * 3.8) : 0.0;
         for(c = 0; c < 3; c++)
         {
            if(f == 0)      normal[c] =  s->normal[c];
            else if(f == 2) normal[c] = -s->normal[c];
            else            normal[c] = ((f == 1) ? side[c] : -side[c]) -
                                        slope * s->tan[c];
         }
         unit(normal);
         here[0] = addVertex(pos[0], normal, s);
         here[1] = addVertex(pos[1], normal, s);
         if(i > from && prev[0] >= 0)
         {
            addTri(prev[0], prev[1], here[1]);
            addTri(prev[0], here[1], here[0]);
         }
         prev[0] = here[0];
         prev[1] = here[1];
      }
      prev[0] = prev[1] = -1;
   }
}

/************************************************************************/
/*>static void endFace(const CTSAMPLE *s, double halfWidth, int forward)
   ---------------------------------------------------------------------
*//**

   \param[in]     s         A sample of the arrow
   \param[in]     halfWidth Half its width there
   \param[in]     forward   TRUE: facing on along it, else back

   A flat rectangle across the arrow there: its start, or the back of
   its head.

-  31.12.26 Original   By: CLAUDE
*/
static void endFace(const CTSAMPLE *s, double halfWidth, int forward)
{
   static const double corner[4][2] = {{-1, 1}, {1, 1}, {1, -1},
                                       {-1, -1}};
   double side[3], pos[3], normal[3], ht = 0.5 * gStrandThick;
   int    v[4], k, c;

   cross(s->tan, s->normal, side);
   for(c = 0; c < 3; c++) normal[c] = forward ? s->tan[c] : -s->tan[c];
   for(k = 0; k < 4; k++)
   {
      for(c = 0; c < 3; c++)
         pos[c] = s->pos[c] + corner[k][0] * halfWidth * side[c] +
                  corner[k][1] * ht * s->normal[c];
      v[k] = addVertex(pos, normal, s);
   }
   if(forward)
   {
      addTri(v[0], v[1], v[2]);
      addTri(v[0], v[2], v[3]);
   }
   else
   {
      addTri(v[0], v[2], v[1]);
      addTri(v[0], v[3], v[2]);
   }
}

/************************************************************************/
/*>static void strand(int s, int e)
   --------------------------------
*//**

   \param[in]     s        A strand's first residue (index into sRes)
   \param[in]     e        Its last

   Its arrow: the body gStrandWidth wide to a residue before the end
   (the last sample but LX_STEPS), then the head, LX_HEAD_WIDTH times
   as wide, narrowing to a point at e's CA; closed at its start and
   behind its head.

-  31.12.26 Original   By: CLAUDE
*/
static void strand(int s, int e)
{
   double *halfWidth, hw = 0.5 * gStrandWidth;
   int     steps = strandSamples(s, e), head, i;

   if(steps < 2) return;
   head = steps - 1 - LX_STEPS;
   if(head < 1) head = 1;
   if((halfWidth = (double *)malloc((size_t)steps *
                                    sizeof(double))) == NULL)
      return;
   for(i = 0; i <= head; i++) halfWidth[i] = hw;
   slabFaces(0, head, halfWidth);
   for(i = head; i < steps; i++)
      halfWidth[i] = LX_HEAD_WIDTH * hw * (steps - 1 - i) /
                     (steps - 1 - head);
   slabFaces(head, steps - 1, halfWidth);
   endFace(&sSample[0], hw, FALSE);
   endFace(&sSample[head], LX_HEAD_WIDTH * hw, FALSE);
   free(halfWidth);
}

/************************************************************************/
/*>static int elementEnd(int from, int last, int *type)
   ----------------------------------------------------
*//**

   \param[in]     from     A residue of a piece of chain (index into
                           sRes)
   \param[in]     last     The piece's last
   \param[out]    type     What the run from from is: LX_SS_HELIX or
                           LX_SS_STRAND (at least LX_CARTOON_MIN of
                           them), else LX_SS_COIL
   \return                 The run's last residue

-  31.12.26 Original   By: CLAUDE
*/
static int elementEnd(int from, int last, int *type)
{
   int end = from;

   while(end < last && sRes[end + 1].ss == sRes[from].ss) end++;
   *type = sRes[from].ss;
   if(*type != LX_SS_COIL && end - from + 1 < LX_CARTOON_MIN)
      *type = LX_SS_COIL;
   return(end);
}

/************************************************************************/
/*>static void piece(int first, int last)
   --------------------------------------
*//**

   \param[in]     first    A piece of chain's first residue (index
                           into sRes)
   \param[in]     last     Its last

   Its helices and strands, and the coil between (and at its ends),
   each coil from the CA where the part before ends to the CA where
   the next starts, or from and to a helix's end disc, square to it.
   Each is a part (newElement(), coilElement()), for a right click.
   Where the residue before or after is drawn otherwise, the coil at
   that end goes on to it (linkAtom()).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Coil square to a helix's end discs
-  31.12.26 Its parts
-  31.12.26 On to the residues either side drawn otherwise
*/
static void piece(int first, int last)
{
   double  bez[3][3], leadPos[3], tailPos[3], *lead, *tail;
   CTEND   prev, next;
   int     from = first, end, type, coilFrom = first, afterHelix = FALSE,
           after = FALSE;

   lead = linkAtom(sRes[first].ca, FALSE, leadPos) ? leadPos : NULL;
   tail = linkAtom(sRes[last].ca,  TRUE,  tailPos) ? tailPos : NULL;
   while(from <= last)
   {
      end = elementEnd(from, last, &type);
      if(type == LX_SS_COIL)
      {
         from = end + 1;
         continue;
      }
      coilElement(coilFrom, from, after, TRUE);
      if(type == LX_SS_HELIX)
      {
         helixCurve(from, end, bez);
         helixEnd((const double (*)[3])bez, FALSE, &next);
         coil(coilFrom, from, afterHelix ? &prev : NULL, &next,
              after ? NULL : lead, NULL);
         newElement(from, end);
         helix(from, end, (const double (*)[3])bez);
         helixEnd((const double (*)[3])bez, TRUE, &prev);
      }
      else
      {
         coil(coilFrom, from, afterHelix ? &prev : NULL, NULL,
              after ? NULL : lead, NULL);
         newElement(from, end);
         strand(from, end);
      }
      afterHelix = (type == LX_SS_HELIX);
      after      = TRUE;
      coilFrom   = end;
      from       = end + 1;
   }
   coilElement(coilFrom, last, after, FALSE);
   coil(coilFrom, last, afterHelix ? &prev : NULL, NULL,
        after ? NULL : lead, tail);
}

/************************************************************************/
/*>static void makeCartoon(void)
   -----------------------------
*//**

   The cartoon made again: its residues, then each piece of chain.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Its parts too
*/
static void makeCartoon(void)
{
   int first, last;

   sNVerts = sNTri = sNElem = 0;
   sCurElem = -1;
   if(!collect()) return;
   for(first = 0; first < sNRes; first = last + 1)
   {
      for(last = first; last + 1 < sNRes && joined(last, last + 1);
          last++);
      piece(first, last);
   }
}

/************************************************************************/
/*>static void newElement(int first, int last)
   -------------------------------------------
*//**

   \param[in]     first    A part's first residue (index into sRes)
   \param[in]     last     Its last

   A part (a helix, strand or coil) begun: the triangles made from now
   on are its (addTri()).

-  31.12.26 Original   By: CLAUDE
*/
static void newElement(int first, int last)
{
   CTELEMENT *e;

   if(sNElem >= sMaxElem)
   {
      int max = sMaxElem ? 2 * sMaxElem : 64;

      if((e = (CTELEMENT *)realloc(sElem, (size_t)max *
                                   sizeof(CTELEMENT))) == NULL)
      {
         sCurElem = -1;
         return;
      }
      sElem    = e;
      sMaxElem = max;
   }
   sElem[sNElem].first = first;
   sElem[sNElem].last  = last;
   sCurElem            = sNElem++;
}

/************************************************************************/
/*>static void coilElement(int from, int to, int after, int before)
   ----------------------------------------------------------------
*//**

   \param[in]     from     Where a coil's tube starts (index into sRes)
   \param[in]     to       Where it ends
   \param[in]     after    TRUE: from is the end of a helix or strand
   \param[in]     before   TRUE: to is the start of one

   The coil begun as a part: its own residues (not the helix's or
   strand's at its ends; those at its ends if it has none).

-  31.12.26 Original   By: CLAUDE
*/
static void coilElement(int from, int to, int after, int before)
{
   int first = after ? from + 1 : from,
       last  = before ? to - 1 : to;

   if(first > last)
   {
      first = from;
      last  = to;
   }
   newElement(first, last);
}

/************************************************************************/
/*>static int inTriangle(const double *p0, const double *p1,
                         const double *p2, double x, double y,
                         double *z)
   ---------------------------------------------------------
*//**

   \param[in]     p0       A triangle's corners on the screen: x, y and
                           depth (LxGLProjectPoint())
   \param[in]     p1
   \param[in]     p2
   \param[in]     x        A point on the screen
   \param[in]     y
   \param[out]    z        The triangle's depth there
   \return                 TRUE if the point is inside it

-  31.12.26 Original   By: CLAUDE
*/
static int inTriangle(const double *p0, const double *p1,
                      const double *p2, double x, double y, double *z)
{
   double d = (p1[1] - p2[1]) * (p0[0] - p2[0]) +
              (p2[0] - p1[0]) * (p0[1] - p2[1]),
          w0, w1, w2;

   if(fabs(d) < 1.0e-12) return(FALSE);
   w0 = ((p1[1] - p2[1]) * (x - p2[0]) + (p2[0] - p1[0]) * (y - p2[1]))
        / d;
   w1 = ((p2[1] - p0[1]) * (x - p2[0]) + (p0[0] - p2[0]) * (y - p2[1]))
        / d;
   w2 = 1.0 - w0 - w1;
   if(w0 < 0.0 || w1 < 0.0 || w2 < 0.0) return(FALSE);
   *z = w0 * p0[2] + w1 * p1[2] + w2 * p2[2];
   return(TRUE);
}

/************************************************************************/
/*>static int hitAt(const double (*screen)[3], double x, double y)
   ---------------------------------------------------------------
*//**

   \param[in]     screen   Each vertex on the screen: x, y and depth
   \param[in]     x        A point on the screen
   \param[in]     y
   \return                 The part (index into sElem) seen there: the
                           nearest triangle's, inside the slab, of a
                           residue Clip does not take away; -1 if none

-  31.12.26 Original   By: CLAUDE
-  01.01.27 Clip   By: CLAUDE
-  02.01.27 Clip's by the residue (triCut())   By: CLAUDE
*/
static int hitAt(const double (*screen)[3], double x, double y)
{
   double z, best = 0.0, slab = LxSlabDepth();
   int    t, found = -1;

   for(t = 0; t < sNTri / 3; t++)
   {
      if(triCut(t)) continue;                    /* Clip took it away  */
      if(!inTriangle(screen[sTri[3 * t]], screen[sTri[3 * t + 1]],
                     screen[sTri[3 * t + 2]], x, y, &z))
         continue;
      if(slab > 0.0 && fabs(z) > slab) continue; /* cut away           */
      if(found < 0 || z > best)
      {
         best  = z;
         found = sTriElem[t];
      }
   }
   return(found);
}

/************************************************************************/
/*>static int elementAt(int x, int y)
   ----------------------------------
*//**

   \param[in]     x        A click's pixel
   \param[in]     y
   \return                 The part of the cartoon (index into sElem)
                           seen at it, or (a thin coil being hard to
                           hit) nearest it, within LX_DOT_REACH pixels;
                           -1 if none

   The cartoon as last drawn, on the screen as it is now.

-  31.12.26 Original   By: CLAUDE
*/
static int elementAt(int x, int y)
{
   double (*screen)[3], pos[3], h = (NAtom > 0) ? mol[0].h : 1.0;
   int      k, c, reach, dx, dy, found = -1;

   if(sNTri == 0 || sNElem == 0) return(-1);
   screen = (double (*)[3])malloc((size_t)sNVerts * sizeof(*screen));
   if(!screen) return(-1);
   for(k = 0; k < sNVerts; k++)
   {
      for(c = 0; c < 3; c++) pos[c] = sVerts[k].pos[c];
      LxGLProjectPoint(pos, h, &screen[k][0], &screen[k][1],
                       &screen[k][2]);
   }
   for(reach = 0; reach <= LX_DOT_REACH && found < 0; reach++)
      for(dy = -reach; dy <= reach && found < 0; dy++)
         for(dx = -reach; dx <= reach && found < 0; dx++)
         {
            if(abs(dx) != reach && abs(dy) != reach) continue;
            found = hitAt((const double (*)[3])screen, x + dx + 0.5,
                          y + dy + 0.5);
         }
   free(screen);
   return(found);
}

/************************************************************************/
/*>static unsigned long contrast(int colour)
   -----------------------------------------
*//**

   \param[in]     colour   An atom's colour (atcol)
   \return                 A colour (0xRRGGBB) that stands out on it:
                           the opposite hue, full and bright (yellow
                           on a grey, white or black); never the
                           background's

-  31.12.26 Original   By: CLAUDE
*/
static unsigned long contrast(int colour)
{
   unsigned long rgb = lx_rgb(LxCue(colour, FALSE)), out;
   double        v[3], high, low, hue, f;
   int           c, sector;

   for(c = 0; c < 3; c++) v[c] = ((rgb >> (16 - 8 * c)) & 0xFF) / 255.0;
   high = v[0] > v[1] ? (v[0] > v[2] ? v[0] : v[2])
                      : (v[1] > v[2] ? v[1] : v[2]);
   low  = v[0] < v[1] ? (v[0] < v[2] ? v[0] : v[2])
                      : (v[1] < v[2] ? v[1] : v[2]);
   if(high <= 0.0 || (high - low) / high < 0.2)
   {
      out = 0xFFFF00UL;
   }
   else
   {
      if(high == v[0])      hue = (v[1] - v[2]) / (high - low);
      else if(high == v[1]) hue = 2.0 + (v[2] - v[0]) / (high - low);
      else                  hue = 4.0 + (v[0] - v[1]) / (high - low);
      hue = fmod(hue + 3.0 + 6.0, 6.0);        /* the opposite hue     */
      sector = (int)hue;
      f      = hue - sector;
      switch(sector)
      {
      case 0:  v[0] = 1.0;     v[1] = f;       v[2] = 0.0;     break;
      case 1:  v[0] = 1.0 - f; v[1] = 1.0;     v[2] = 0.0;     break;
      case 2:  v[0] = 0.0;     v[1] = 1.0;     v[2] = f;       break;
      case 3:  v[0] = 0.0;     v[1] = 1.0 - f; v[2] = 1.0;     break;
      case 4:  v[0] = f;       v[1] = 0.0;     v[2] = 1.0;     break;
      default: v[0] = 1.0;     v[1] = 0.0;     v[2] = 1.0 - f; break;
      }
      out = 0;
      for(c = 0; c < 3; c++)
         out = (out << 8) | (unsigned long)(v[c] * 255.0 + 0.5);
   }
   if(out == (lx_rgb(LxBackground) & 0xFFFFFFUL)) out ^= 1UL;
   return(out);
}

/************************************************************************/
/*>static void disc(struct RastPort *rport, int x, int y, int radius,
                    unsigned long rgb)
   -----------------------------------------------------------------
*//**

   \param[in]     rport    Where to draw (MoGLi's overlay)
   \param[in]     x        Its middle (pixels)
   \param[in]     y
   \param[in]     radius   Its radius (pixels)
   \param[in]     rgb      Its colour (0xRRGGBB)

   A filled disc.

-  31.12.26 Original   By: CLAUDE
*/
static void disc(struct RastPort *rport, int x, int y, int radius,
                 unsigned long rgb)
{
   int dy, across;

   lx_set_pen(rport, (int)(LX_RGB | (rgb & 0xFFFFFFUL)));
   for(dy = -radius; dy <= radius; dy++)
   {
      across = (int)sqrt((double)(radius * radius - dy * dy) + 0.5);
      lx_rect_fill(rport, x - across, y + dy, x + across, y + dy);
   }
}

/************************************************************************/
/*>static int dotsOn(int element)
   ------------------------------
*//**

   \param[in]     element  A part of the cartoon (index into sElem)
   \return                 How many dots: one at each of its residues'
                           CAs that can be clicked (not hidden or
                           outside the slab)

   Each at the CA's pixel, where a click picks it (LxGLPick()), the
   view first given to the atoms (LxGLBake()) as the display will be.
   Under a script, printed (DOTS: and each pixel, x,y).

-  31.12.26 Original   By: CLAUDE
*/
static int dotsOn(int element)
{
   int n = sElem[element].last - sElem[element].first + 1, i, j;

   sNDots = 0;
   sDotAtom = (int *)realloc(sDotAtom, (size_t)n * sizeof(int));
   sDotX    = (int *)realloc(sDotX, (size_t)n * sizeof(int));
   sDotY    = (int *)realloc(sDotY, (size_t)n * sizeof(int));
   if(!sDotAtom || !sDotX || !sDotY) return(0);
   LxGLBake();
   for(i = sElem[element].first; i <= sElem[element].last; i++)
   {
      if(LX_UNSEEN(j = sRes[i].ca)) continue;
      sDotAtom[sNDots] = j;
      LxGLProject(j, &sDotX[sNDots], &sDotY[sNDots]);
      sNDots++;
   }
   if(LxScripted())
   {
      printf("DOTS:");
      for(i = 0; i < sNDots; i++) printf(" %d,%d", sDotX[i], sDotY[i]);
      printf("\n");
      fflush(stdout);
   }
   return(sNDots);
}

/************************************************************************/
/*>void LxCartoonRightClick(int x, int y)
   --------------------------------------
*//**

   \param[in]     x        A right click's pixel in the display
   \param[in]     y

   The display's right click (LxOnRightClick(), mog_gtk.c): with dots
   up, they go; else, on a part of the cartoon (a helix, strand or
   coil: elementAt()), a dot at each of its CAs, where a click labels
   it, in a colour standing out on the cartoon there (contrast()).
   The view is first given to the atoms and the cartoon made again if
   they have moved (current()): after a turn the display may not have
   been drawn again (EndDisplay()), the cartoon still as it was before
   the turn was given to them.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 The cartoon made again first if the atoms have moved
*/
void LxCartoonRightClick(int x, int y)
{
   int element;

   if(sNDots > 0)
   {
      LxCartoonDotsOff();
      RefreshDisplay(TRUE);
      return;
   }
   LxGLBake();                     /* the cartoon as the atoms are now */
   current();
   if((element = elementAt(x, y)) < 0) return;
   if(dotsOn(element) > 0) RefreshDisplay(FALSE);
}

/************************************************************************/
/*>void LxCartoonDots(struct RastPort *rport)
   ------------------------------------------
*//**

   \param[in]     rport    MoGLi's overlay (as the labels are drawn)

   The dots a right click put up, over everything; none (and gone for
   good) if any CA is no longer where it was: the molecule turned,
   moved or zoomed (which take them away too: LxCartoonDotsOff()), or
   changed.

-  31.12.26 Original   By: CLAUDE
*/
void LxCartoonDots(struct RastPort *rport)
{
   int i, x, y;

   for(i = 0; i < sNDots; i++)
   {
      if(sDotAtom[i] >= NAtom) break;
      LxGLProject(sDotAtom[i], &x, &y);
      if(abs(x - sDotX[i]) > 1 || abs(y - sDotY[i]) > 1) break;
   }
   if(i < sNDots)
   {
      LxCartoonDotsOff();
      return;
   }
   for(i = 0; i < sNDots; i++)
   {
      unsigned long rgb = contrast(mol[sDotAtom[i]].atcol),
                    red = (rgb >> 16) & 0xFF, green = (rgb >> 8) & 0xFF,
                    blue = rgb & 0xFF;

      disc(rport, sDotX[i], sDotY[i], LX_DOT_RADIUS + 1,
           (red + green + blue > 384) ? 0x000000UL : 0xFFFFFFUL);
      disc(rport, sDotX[i], sDotY[i], LX_DOT_RADIUS, rgb);
   }
}

/************************************************************************/
/*>void LxCartoonDotsOff(void)
   ---------------------------
*//**

   The dots a right click put up taken away (not drawn again), as any
   turn, move or zoom does (glview.c). Under a script, DOTS: off.

-  31.12.26 Original   By: CLAUDE
*/
void LxCartoonDotsOff(void)
{
   if(sNDots == 0) return;
   sNDots = 0;
   if(LxScripted())
   {
      printf("DOTS: off\n");
      fflush(stdout);
   }
}

/************************************************************************/
/*>int LxIsCartoon(int j)
   ----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is drawn as part of the cartoon
                           (not as an atom): an amino acid's, its style
                           Cartoon or Worms (Move Group and Torsion
                           are greyed out then: LxModifyAllowed())

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Worms
*/
int LxIsCartoon(int j)
{
   int style = LxRawStyle(j);

   if(style != LX_CARTOON && style != LX_WORMS) return(FALSE);
   return(LxIsAminoAcid(mol[j].resnam));
}

/************************************************************************/
/*>int LxCartoonShown(void)
   ------------------------
*//**

   \return                 TRUE if there is a cartoon (or worms) on
                           the display: an atom shown in it

-  31.12.26 Original   By: CLAUDE
*/
int LxCartoonShown(void)
{
   int j;

   for(j = 0; j < NAtom; j++)
      if(!LX_HIDE(j) && LxIsCartoon(j)) return(TRUE);
   return(FALSE);
}

/************************************************************************/
/*>int LxCartoonHidden(int j)
   --------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is in the cartoon but not its
                           residue's CA: not drawn, labelled or picked
                           (its CA is, on the cartoon)

-  31.12.26 Original   By: CLAUDE
*/
int LxCartoonHidden(int j)
{
   return(LxIsCartoon(j) && !isNamed(j, "CA"));
}

/************************************************************************/
/*>double LxCartoonExtent(int j)
   -----------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 How far (A) the cartoon may be in front of
                           it, a CA in the cartoon: a helix's radius,
                           half a strand's width, a coil's radius; 0
                           for an atom not in the cartoon

   So that its label is anchored in front of the cartoon, hidden only
   by what is in front of that.

-  31.12.26 Original   By: CLAUDE
*/
double LxCartoonExtent(int j)
{
   if(!LxIsCartoon(j)) return(0.0);
   switch(mol[j].ss)
   {
   case LX_SS_HELIX:
      return(gHelixRadius);
   case LX_SS_STRAND:
      return(0.5 * gStrandWidth);
   }
   return(gCoilRadius);
}

/************************************************************************/
/*>void LxCartoonScene(void)
   -------------------------
*//**

   As the display is drawn (LxGLDraw()): the cartoon to OpenGL
   (lx_gl_cartoon()), made again if anything it is made from has
   changed (current()).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 current()
*/
void LxCartoonScene(void)
{
   current();
}

/************************************************************************/
/*>static void current(void)
   -------------------------
*//**

   The cartoon made again if anything it is made from has changed (the
   atoms moved: a turn given to them, LxGLBake(), and the like), and
   to OpenGL (lx_gl_cartoon(), which keeps the vertices and triangles
   it is given: they may have moved): with Clip, only the triangles of
   the residues it does not take away (clipCut(), shownTriangles()).

-  31.12.26 Original (from LxCartoonScene())   By: CLAUDE
-  02.01.27 Clip's residues left out   By: CLAUDE
*/
static void current(void)
{
   unsigned long sum;
   double        h = (NAtom > 0) ? mol[0].h : 1.0;

   if(NAtom == 0)
   {
      lx_gl_cartoon(NULL, 0, NULL, 0, TRUE, 1.0);
      sSum = 0;
      sNVerts = sNTri = sNElem = 0;
      return;
   }
   if((sum = atomSum()) != sSum)
   {
      makeCartoon();
      sSum     = sum;
      sChanged = TRUE;
   }
   if(clipCut() || sChanged) shownTriangles();
   if(sCutLast) lx_gl_cartoon(sVerts, sNVerts, sShown, sNShown,
                              sChanged, h);
   else         lx_gl_cartoon(sVerts, sNVerts, sTri, sNTri, sChanged, h);
   sChanged = FALSE;
}

/************************************************************************/
/*>static int clipCut(void)
   ------------------------
*//**

   \return                 TRUE if the residues Clip takes away
                           (LxClipped()) are not those it took at the
                           last draw (the cartoon's triangles shown
                           must change: sChanged set)

   Which residues Clip takes away, as the display is shown now
   (sResCut, sCutLast).

-  02.01.27 Original   By: CLAUDE
*/
static int clipCut(void)
{
   int  i, on, changed = sChanged;
   char cut;

   on = (LxClipWidth(LX_CLIP_X) > 0.0 || LxClipWidth(LX_CLIP_Y) > 0.0);
   if(on != sCutLast) changed = TRUE;
   sCutLast = on;
   if(!on) return(changed);
   if(!(sResCut = (char *)realloc(sResCut, (size_t)(sNRes > 0 ? sNRes
                                                              : 1))))
   {
      sCutLast = FALSE;
      return(TRUE);
   }
   for(i = 0; i < sNRes; i++)
   {
      cut = (char)(LxClipped(sRes[i].ca) != 0);
      if(!changed && cut != sResCut[i]) changed = TRUE;
      sResCut[i] = cut;
   }
   if(changed) sChanged = TRUE;
   return(changed);
}

/************************************************************************/
/*>static int triCut(int t)
   ------------------------
*//**

   \param[in]     t        A triangle (its number: sTri[3 t] on)
   \return                 TRUE if Clip takes it away: any of its
                           vertices is of a residue it takes away (as
                           at the last clipCut())

-  02.01.27 Original   By: CLAUDE
*/
static int triCut(int t)
{
   int k, res;

   if(!sCutLast || !sResCut) return(FALSE);
   for(k = 0; k < 3; k++)
   {
      res = sVertRes[sTri[3 * t + k]];
      if(res >= 0 && res < sNRes && sResCut[res]) return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>static void shownTriangles(void)
   --------------------------------
*//**

   The triangles shown with Clip (sShown, sNShown): those of residues
   it does not take away (triCut()).

-  02.01.27 Original   By: CLAUDE
*/
static void shownTriangles(void)
{
   unsigned int *shown;
   int           t, k;

   sNShown = 0;
   if(!sCutLast) return;
   shown = (unsigned int *)realloc(sShown, (size_t)(sNTri > 0 ? sNTri
                                                              : 1) *
                                   sizeof(unsigned int));
   if(!shown) return;
   sShown = shown;
   for(t = 0; t < sNTri / 3; t++)
   {
      if(triCut(t)) continue;
      for(k = 0; k < 3; k++) sShown[sNShown++] = sTri[3 * t + k];
   }
}
