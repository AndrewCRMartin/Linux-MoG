/************************************************************************/
/**

   Program:    MoGLi
   \file       surface.c

   \version    V1.6.0
   \date       02.01.27
   \brief      Render > Surface: van der Waals, solvent accessible and
               Connolly surfaces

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
   Render > Surface's requester chooses a surface around the atoms
   shown (not hidden by Atom Selection, Hydrogens, Waters or Set
   Style; or, with its All atoms box ticked, around the whole molecule
   while only its CA, N, CA, C or N, CA, C, O atoms are shown, by
   Atom Selection or Set Style: Atom Selection's whole molecule put in
   the view the atoms shown have, LxSelFullView()): none, van der
   Waals (the atoms' spheres, LxVdwRadius()),
   solvent accessible (the surface traced by a probe sphere's centre
   as it rolls over them: each sphere larger by the probe's radius) or
   Connolly (the solvent excluded surface: the probe sphere's own
   surface as it rolls over them, which smooths over the crevices
   between atoms); the probe's radius (1.4A, water, at first); and
   how transparent the surface is (0%, opaque, to 100%, not seen), so
   that the atoms drawn (Display As) can be seen through it.

   The surface is found on a grid (LX_SURF_STEP apart, or further for
   a large molecule) of values that are 0 on the surface, more inside
   it and less outside:
   -  van der Waals: at each point the largest of r - d over the atoms,
      d the distance from the atom and r its radius;
   -  solvent accessible: the same, r larger by the probe's radius;
   -  Connolly: the points outside the solvent accessible surface are
      the places the probe's centre can be: those inside are as far
      inside the Connolly surface as they are further than the
      probe's radius from the nearest of those places (a Euclidean
      distance transform, as EDTSurf does: Xu D, Zhang Y (2009) PLoS
      ONE 4: e8140).
   Spaces that the probe (or, for van der Waals, the outside) cannot
   reach from the grid's edge, cavities inside the molecule, are
   filled in, so that only the outer surface is drawn. The surface is
   then made of triangles (marching tetrahedra: each cube of the grid
   split into 6 tetrahedra; Doi A, Koide A (1991) IEICE Trans E74:
   214-224), each vertex with its normal (the values' gradient) and the
   colour of the atom nearest it (that atom's, as its bonds are,
   darker if behind: depth cueing), or, with the requester's Colour by
   the atoms cleared, its Colour, all of it (darker behind too).

   The display (LxGLDraw(): LxSurfaceScene()) hands OpenGL the
   triangles (lx_gl_surface()), which draws them over the atoms. The
   surface is kept with the atoms: when the view is given to them
   (LxGLBake()), or they are moved together (Recentre, Set View), it
   is moved with them; when they change otherwise (Move Group,
   Torsion, a new molecule, Atom Selection, Hydrogens), it is made
   again. It is not shown during Move Group and Torsion, which change
   the atoms frame by frame as they are dragged.

**************************************************************************

   Usage:
   ======
   Render > Surface (LxSurface()).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    29.12.26 Original   By: CLAUDE
-  V1.1.0    29.12.26 All atoms: the whole molecule's surface while
                      CA or backbone atoms alone are shown
-  V1.2.0    29.12.26 Colour by the atoms, or one Colour for all
-  V1.2.1    29.12.26 The requester stays open on Apply   By: CLAUDE
-  V1.3.0    31.12.26 Cancel undoes Apply (applySurface())
                      By: CLAUDE
-  V1.3.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.4.0    31.12.26 LxSurfaceShown()   By: CLAUDE
-  V1.5.0    31.12.26 LxSurfaceGet(), LxSurfaceSet(): the surface
                      commands   By: CLAUDE
-  V1.6.0    02.01.27 Clip takes whole residues away: the triangles of
                      their atoms left out (clipCut(), shownTriangles())
                      By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "includes.h"
#include "mog.h"
#include "atomsel.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_SURF_NONE      0          /* the surfaces                   */
#define LX_SURF_VDW       1
#define LX_SURF_SAS       2
#define LX_SURF_SES       3
#define LX_SURF_NTYPE     4

#define LX_SURF_PROBE     1.4        /* the probe's radius (A): water  */
#define LX_SURF_PROBE_MIN 0.1
#define LX_SURF_PROBE_MAX 10.0
#define LX_SURF_CLEAR     50         /* transparency (%) at first      */
#define LX_SURF_STEP      0.5        /* the grid's spacing (A)         */
#define LX_SURF_MAXPOINTS 4000000    /* or further, for so many points */
#define LX_SURF_REACH     3.0        /* grid steps filled beyond       */
#define LX_SURF_FAR       1000.0f    /* a value for far from it all    */
#define LX_SURF_SAME      0.001      /* atoms not moved (A)            */
#define LX_SURF_PROBE_LEN 16         /* the probe field's text         */
#define LX_SURF_COLOUR    (LX_RGB | 0xC0C0C0) /* one colour: grey      */

/* A grid point's index from its place (i, j, k)                       */
#define GRIDINDEX(grid, i, j, k)                                        \
   ((((size_t)(k) * (size_t)(grid)->ny) + (size_t)(j)) *                \
    (size_t)(grid)->nx + (size_t)(i))

/************************************************************************/
/* Globals
*/
typedef struct
{
   int            nx, ny, nz;        /* points along x, y and z        */
   double         origin[3],         /* point (0, 0, 0)'s place        */
                  step;              /* the spacing (A)                */
   float         *field;             /* 0 on the surface, + inside     */
   int           *owner;             /* the atom nearest (sAtom[])     */
   unsigned char *open;              /* outside, reached from the edge */
}  SURFGRID;

/* The requester's settings                                            */
static int    sType         = LX_SURF_NONE,
              sTransparency = LX_SURF_CLEAR;
static double sProbe        = LX_SURF_PROBE;

/* The surface made: its vertices (OpenGL's: in MoGLi's coordinates,
   normals out of it), each one's atom (sAtom[] index), its triangles
   (3 vertex numbers each, sNTri numbers), whether they changed since
   OpenGL had them, its atoms' colours then, and its area
*/
static LxGLSurfaceVertex *sVerts      = NULL;
static int               *sVertAtom   = NULL;
static unsigned int      *sTri        = NULL;
static int                sNVerts     = 0,
                          sCapVerts   = 0,
                          sNTri       = 0,
                          sCapTri     = 0,
                          sChanged    = TRUE,
                          sMade       = FALSE;
static unsigned long      sColourSum  = 0;
static double             sArea       = 0.0;

/* Clip (02.01.27): whether it takes each of the surface's atoms'
   residues away (sAtom[] index), the triangles shown (those with no
   vertex of such an atom) and whether it was on at the last draw
*/
static char              *sAtomCut    = NULL;
static unsigned int      *sShown      = NULL;
static int                sNShown     = 0,
                          sCutLast    = FALSE;

/* As it is made: each vertex by the grid's edge it is on (its lower
   point's index times 8 and the way to the other, plus 1; 0 for none)
   in a hash table (edgeVertex())
*/
static size_t *sEdgeKey  = NULL;
static int    *sEdgeVert = NULL;
static size_t  sEdgeCap  = 0,
               sEdgeUsed = 0;

/* How much larger than the atoms' van der Waals spheres those by
   which the surface is coloured are: 0, or the probe's radius for the
   solvent accessible surface
*/
static double sColourAdd = 0.0;

/* The atoms it was made around (sSrc[] indices), where they are; three
   of them (sAtom[] indices) by which it moves with them
*/
static int    *sAtom    = NULL,
               sNAtom   = 0,
               sRef[3]  = {0, 0, 0};
static double *sXYZ     = NULL,
              *sRadius  = NULL;  /* each one's van der Waals radius    */

/* The requester's All atoms box: the surface around the whole
   molecule while only some of its atoms are shown (Atom Selection's
   CA, N, CA, C or N, CA, C, O atoms, or Set Style's)
*/
static int    sAllAtoms = FALSE;

/* The requester's Colour by the atoms box (sByAtom): the surface
   coloured as the atoms nearest it are; cleared, all of it its
   Colour (sColour)
*/
static int    sByAtom   = TRUE,
              sColour   = LX_SURF_COLOUR;

/* The atoms the surface is made around (sourceAtoms()): mol[], or,
   for sAllAtoms while a reduced Atom Selection is shown, the whole
   molecule (sSrcFull) put in the view with the turn and shift
   sSrcRot, sSrcShift; for that, each of its atoms' shown atom
   (mol[] index; -1 for none) and that of its residue whose colour
   it takes (sourceColour()); what the surface was made from
*/
static ENTRY  *sSrc       = NULL,
              *sMadeSrc   = NULL;
static int     sNSrc      = 0,
               sSrcFull   = FALSE,
               sMadeFull  = FALSE,
              *sSrcShown  = NULL,
              *sSrcRes    = NULL;
static const int *sSrcMap = NULL;
static REAL    sSrcRot[3][3],
               sSrcShift[3];

/* The six tetrahedra of a cube (its corners: bit 0 x, 1 y, 2 z), each
   from corner 0 to corner 7, the cubes' tetrahedra meeting face to
   face
*/
static const int sTet[6][4] = {{0, 1, 3, 7}, {0, 1, 5, 7},
                               {0, 2, 3, 7}, {0, 2, 6, 7},
                               {0, 4, 5, 7}, {0, 4, 6, 7}};

/************************************************************************/
/* Prototypes
*/
static void   sourceMaps(const int *map, int nShown);
static void   sourceAtoms(void);
static int    sourceHidden(int j);
static void   sourcePos(int j, double pos[3]);
static int    sourceColour(int j);
static int    surfaceColour(int n);
static int    collectAtoms(void);
static int    sameAtoms(void);
static int    frameOf(const double *p0, const double *p1,
                      const double *p2, double frame[3][3]);
static void   chooseRefs(void);
static int    followAtoms(void);
static void   moveSurface(double rot[3][3], const double shift[3]);
static int    makeGrid(SURFGRID *grid, double add);
static void   freeGrid(SURFGRID *grid);
static void   fillSpheres(SURFGRID *grid, double add);
static void   floodOutside(SURFGRID *grid);
static int    connollyField(SURFGRID *grid);
static int    vdwOwners(SURFGRID *grid, int **owners);
static void   fillProbe(SURFGRID *grid, float *dist, int i, int j,
                        int k);
static int    edgeOfOpen(SURFGRID *grid, int i, int j, int k);
static void   gradientAt(SURFGRID *grid, int i, int j, int k,
                         double grad[3]);
static int    nearerAtom(const float *pos, int na, int nb);
static int    newVertex(SURFGRID *grid, const int *ca, const int *cb);
static size_t edgeHash(size_t key, size_t cap);
static int    growEdges(void);
static int    edgeVertex(SURFGRID *grid, const int *ca, const int *cb);
static int    addTriangle(int va, int vb, int vc);
static void   tetTriangles(SURFGRID *grid, int corner[4][3]);
static int    polygonise(SURFGRID *grid);
static double surfaceArea(void);
static int    makeSurface(void);
static unsigned long colourSum(void);
static void   colourVertices(void);
static int    clipCut(void);
static int    shownAtom(int k);
static void   shownTriangles(void);
static void   surfaceChanged(LxDialog *dialog, void *data);
static LxDialog *surfaceDialog(int *type, char *probe, int *clear,
                               int *all, int *byAtom, int *colour);
static void   applySurface(int type, double radius, int clear, int all,
                           int byAtom, int colour);

/************************************************************************/
/*>static void sourceMaps(const int *map, int nShown)
   --------------------------------------------------
*//**

   \param[in]     map      Each shown atom's index in the whole
                           molecule (sSrc[])
   \param[in]     nShown   The atoms shown (mol[], NAtom)

   For the whole molecule's atoms (sSrc[], sNSrc), their shown atoms
   (sSrcShown[]: mol[] index, -1 if not shown) and their residues'
   (sSrcRes[]: its CA if shown, else its first atom shown; -1 if
   none), by which sourceColour() colours them. If out of memory, none
   (each its own colour).

-  29.12.26 Original   By: CLAUDE
*/
static void sourceMaps(const int *map, int nShown)
{
   size_t room = (size_t)(sNSrc > 0 ? sNSrc : 1) * sizeof(int);
   int    i, j, first, res;

   free(sSrcShown);
   free(sSrcRes);
   sSrcShown = malloc(room);
   sSrcRes   = malloc(room);
   sSrcMap   = map;
   if(!sSrcShown || !sSrcRes)
   {
      free(sSrcShown);
      free(sSrcRes);
      sSrcShown = sSrcRes = NULL;
      return;
   }
   for(j = 0; j < sNSrc; j++) sSrcShown[j] = -1;
   for(i = 0; i < nShown; i++)
      if(map[i] >= 0 && map[i] < sNSrc) sSrcShown[map[i]] = i;
   for(first = 0; first < sNSrc; first = j) /* residue by residue      */
   {
      res = -1;
      for(j = first;
          j < sNSrc && sSrc[j].resnum == sSrc[first].resnum &&
          sSrc[j].chain[0] == sSrc[first].chain[0] &&
          sSrc[j].insert[0] == sSrc[first].insert[0];
          j++)
      {
         if(sSrcShown[j] >= 0 &&
            (res < 0 || !strcmp(sSrc[j].atnam, "CA")))
            res = sSrcShown[j];
      }
      for(i = first; i < j; i++) sSrcRes[i] = res;
   }
}

/************************************************************************/
/*>static void sourceAtoms(void)
   -----------------------------
*//**

   The atoms the surface is made around now: with All atoms
   (sAllAtoms) while a reduced Atom Selection is shown, the whole
   molecule, in the view the shown atoms have (LxSelFullView(),
   atomsel.c; sourceMaps()); else mol[].

-  29.12.26 Original   By: CLAUDE
*/
static void sourceAtoms(void)
{
   const int *map = NULL;
   int        row, col;

   sSrcFull = sAllAtoms &&
              LxSelFullView(&sSrc, &sNSrc, &map, sSrcRot, sSrcShift);
   if(sSrcFull)
   {
      sourceMaps(map, NAtom);
      return;
   }
   sSrc  = mol;
   sNSrc = NAtom;
   for(row = 0; row < 3; row++)
   {
      sSrcShift[row] = 0.0;
      for(col = 0; col < 3; col++) sSrcRot[row][col] = (row == col);
   }
}

/************************************************************************/
/*>static int sourceHidden(int j)
   ------------------------------
*//**

   \param[in]     j        An atom (sSrc[] index)
   \return                 TRUE if the surface leaves it out

   As LX_HIDE() (mog.h), but with All atoms (sAllAtoms) not for Set
   Style's CA, N, CA, C or N, CA, C, O atoms alone.

-  29.12.26 Original   By: CLAUDE
*/
static int sourceHidden(int j)
{
   ENTRY *atom = &sSrc[j];

   if(atom->hidden && !(sAllAtoms && atom->sel >= LX_SEL_CA))
      return(TRUE);
   return((!LxShowH && atom->atnam[0] == 'H') ||
          (!LxShowWater && LxIsWater(atom->resnam)));
}

/************************************************************************/
/*>static void sourcePos(int j, double pos[3])
   -------------------------------------------
*//**

   \param[in]     j        An atom (sSrc[] index)
   \param[out]    pos      Where it is in the view

-  29.12.26 Original   By: CLAUDE
*/
static void sourcePos(int j, double pos[3])
{
   double at[3];
   int    row;

   at[0] = sSrc[j].x;
   at[1] = sSrc[j].y;
   at[2] = sSrc[j].z;
   if(!sSrcFull)
   {
      for(row = 0; row < 3; row++) pos[row] = at[row];
      return;
   }
   for(row = 0; row < 3; row++)
      pos[row] = sSrcRot[row][0] * at[0] + sSrcRot[row][1] * at[1] +
                 sSrcRot[row][2] * at[2] + sSrcShift[row];
}

/************************************************************************/
/*>static int sourceColour(int j)
   ------------------------------
*//**

   \param[in]     j        An atom (sSrc[] index)
   \return                 The colour its part of the surface takes

   Its own (LxBallColour()); of the whole molecule (sSrcFull), its
   shown atom's if it is shown; if not, its residue's shown atom's if
   that has been coloured since the Atom Selection was chosen (a
   Colour By then, which only colours the atoms shown), else its own
   (as it was coloured before).

-  29.12.26 Original   By: CLAUDE
*/
static int sourceColour(int j)
{
   int shown;

   if(!sSrcFull) return(LxBallColour(j));
   if(sSrcShown && (shown = sSrcShown[j]) >= 0)
      return(LxBallColour(shown));
   if(sSrcRes && (shown = sSrcRes[j]) >= 0 &&
      mol[shown].atcol != sSrc[sSrcMap[shown]].atcol)
      return(LxBallColour(shown));
   return(sSrc[j].atcol);
}

/************************************************************************/
/*>static int surfaceColour(int n)
   -------------------------------
*//**

   \param[in]     n        One of the surface's atoms (sAtom[] index)
   \return                 The colour of the surface nearest it: the
                           atom's (sourceColour()), or, with Colour by
                           the atoms cleared, the requester's Colour

-  29.12.26 Original   By: CLAUDE
*/
static int surfaceColour(int n)
{
   return(sByAtom ? sourceColour(sAtom[n]) : sColour);
}

/************************************************************************/
/*>static int collectAtoms(void)
   -----------------------------
*//**

   \return                 FALSE if out of memory

   The atoms the surface is around (sourceAtoms(): not
   sourceHidden()) into sAtom[] (sSrc[] indices), sNAtom, their
   places into sXYZ[] and their van der Waals radii into sRadius[].

-  29.12.26 Original   By: CLAUDE
-  29.12.26 Of the whole molecule too (All atoms), with sRadius[]
*/
static int collectAtoms(void)
{
   size_t room = (size_t)(sNSrc > 0 ? sNSrc : 1);
   int    j;

   free(sAtom);
   free(sXYZ);
   free(sRadius);
   sAtom     = malloc(room * sizeof(int));
   sXYZ      = malloc(room * 3 * sizeof(double));
   sRadius   = malloc(room * sizeof(double));
   sNAtom    = 0;
   sMadeSrc  = sSrc;
   sMadeFull = sSrcFull;
   if(!sAtom || !sXYZ || !sRadius) return(FALSE);
   for(j = 0; j < sNSrc; j++)
   {
      if(sourceHidden(j)) continue;
      sAtom[sNAtom]   = j;
      sourcePos(j, sXYZ + 3 * sNAtom);
      sRadius[sNAtom] = LxNameRadius(sSrc[j].atnam);
      sNAtom++;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int sameAtoms(void)
   --------------------------
*//**

   \return                 TRUE if the atoms the surface is around now
                           are the surface's, where they were (exactly)

-  29.12.26 Original   By: CLAUDE
-  29.12.26 sourceAtoms()'s
*/
static int sameAtoms(void)
{
   double pos[3];
   int    j, n = 0;

   if(sSrc != sMadeSrc || sSrcFull != sMadeFull) return(FALSE);
   for(j = 0; j < sNSrc; j++)
   {
      if(sourceHidden(j)) continue;
      if(n >= sNAtom || sAtom[n] != j) return(FALSE);
      sourcePos(j, pos);
      if(sXYZ[3 * n] != pos[0] || sXYZ[3 * n + 1] != pos[1] ||
         sXYZ[3 * n + 2] != pos[2])
         return(FALSE);
      n++;
   }
   return(n == sNAtom);
}

/************************************************************************/
/*>static int frameOf(const double *p0, const double *p1,
                      const double *p2, double frame[3][3])
   ------------------------------------------------------
*//**

   \param[in]     p0       A point (x, y, z)
   \param[in]     p1       Another
   \param[in]     p2       A third
   \param[out]    frame    Rows: p0 to p1, at right angles to it
                           towards p2, and at right angles to both
                           (unit vectors)
   \return                 FALSE if the points are (nearly) in a line

-  29.12.26 Original   By: CLAUDE
*/
static int frameOf(const double *p0, const double *p1,
                   const double *p2, double frame[3][3])
{
   double len, dot = 0.0;
   int    k;

   for(k = 0; k < 3; k++)
   {
      frame[0][k] = p1[k] - p0[k];
      frame[1][k] = p2[k] - p0[k];
   }
   len = sqrt(frame[0][0] * frame[0][0] + frame[0][1] * frame[0][1] +
              frame[0][2] * frame[0][2]);
   if(len < 1.0e-6) return(FALSE);
   for(k = 0; k < 3; k++) frame[0][k] /= len;
   for(k = 0; k < 3; k++) dot += frame[0][k] * frame[1][k];
   for(k = 0; k < 3; k++) frame[1][k] -= dot * frame[0][k];
   len = sqrt(frame[1][0] * frame[1][0] + frame[1][1] * frame[1][1] +
              frame[1][2] * frame[1][2]);
   if(len < 1.0e-3) return(FALSE);
   for(k = 0; k < 3; k++) frame[1][k] /= len;
   frame[2][0] = frame[0][1] * frame[1][2] - frame[0][2] * frame[1][1];
   frame[2][1] = frame[0][2] * frame[1][0] - frame[0][0] * frame[1][2];
   frame[2][2] = frame[0][0] * frame[1][1] - frame[0][1] * frame[1][0];
   return(TRUE);
}

/************************************************************************/
/*>static void chooseRefs(void)
   ----------------------------
*//**

   sRef[]: three of the surface's atoms well apart (the first, the
   furthest from it, and the furthest from the line through those), by
   which followAtoms() finds how the atoms have moved.

-  29.12.26 Original   By: CLAUDE
*/
static void chooseRefs(void)
{
   double best, dist, frame[3][3];
   int    n, k;

   sRef[0] = sRef[1] = sRef[2] = 0;
   for(n = 1, best = 0.0; n < sNAtom; n++)
   {
      for(k = 0, dist = 0.0; k < 3; k++)
         dist += (sXYZ[3 * n + k] - sXYZ[k]) *
                 (sXYZ[3 * n + k] - sXYZ[k]);
      if(dist > best)
      {
         best    = dist;
         sRef[1] = n;
      }
   }
   for(n = 1, best = 0.0; n < sNAtom; n++)
   {
      if(!frameOf(sXYZ, sXYZ + 3 * sRef[1], sXYZ + 3 * n, frame))
         continue;
      for(k = 0, dist = 0.0; k < 3; k++)
         dist += frame[1][k] * (sXYZ[3 * n + k] - sXYZ[k]);
      if(dist > best)
      {
         best    = dist;
         sRef[2] = n;
      }
   }
}

/************************************************************************/
/*>static int followAtoms(void)
   ----------------------------
*//**

   \return                 TRUE if the surface was moved with its
                           atoms; FALSE if they are not the same atoms
                           moved together (it must be made again)

   If the atoms shown are the surface's, each where a turn and a move
   (the one that takes the three of sRef[] where they are now) puts
   it, the surface is turned and moved so too.

-  29.12.26 Original   By: CLAUDE
-  29.12.26 sourceAtoms()'s
*/
static int followAtoms(void)
{
   double was[3][3], now[3][3], rot[3][3], shift[3], cur[9], at[3],
          pos[3];
   int    j, n = 0, r, c, k;

   if(sSrc != sMadeSrc || sSrcFull != sMadeFull) return(FALSE);
   for(j = 0; j < sNSrc; j++)
      if(!sourceHidden(j) && (n >= sNAtom || sAtom[n++] != j))
         return(FALSE);
   if(n != sNAtom || n < 3) return(FALSE);
   for(r = 0; r < 3; r++) sourcePos(sAtom[sRef[r]], cur + 3 * r);
   if(!frameOf(sXYZ + 3 * sRef[0], sXYZ + 3 * sRef[1],
               sXYZ + 3 * sRef[2], was) ||
      !frameOf(cur, cur + 3, cur + 6, now)) return(FALSE);
   for(r = 0; r < 3; r++)                  /* rot = now' was           */
      for(c = 0; c < 3; c++)
         for(k = 0, rot[r][c] = 0.0; k < 3; k++)
            rot[r][c] += now[k][r] * was[k][c];
   for(r = 0; r < 3; r++)
      for(k = 0, shift[r] = cur[r]; k < 3; k++)
         shift[r] -= rot[r][k] * sXYZ[3 * sRef[0] + k];
   for(n = 0; n < sNAtom; n++)
   {
      sourcePos(sAtom[n], pos);
      for(r = 0; r < 3; r++)
         for(k = 0, at[r] = shift[r]; k < 3; k++)
            at[r] += rot[r][k] * sXYZ[3 * n + k];
      if(fabs(at[0] - pos[0]) > LX_SURF_SAME ||
         fabs(at[1] - pos[1]) > LX_SURF_SAME ||
         fabs(at[2] - pos[2]) > LX_SURF_SAME) return(FALSE);
   }
   moveSurface(rot, shift);
   for(n = 0; n < sNAtom; n++) sourcePos(sAtom[n], sXYZ + 3 * n);
   return(TRUE);
}

/************************************************************************/
/*>static void moveSurface(double rot[3][3], const double shift[3])
   ----------------------------------------------------------------
*//**

   \param[in]     rot      A turn
   \param[in]     shift    Then a move

   Each vertex turned and moved, its normal turned.

-  29.12.26 Original   By: CLAUDE
*/
static void moveSurface(double rot[3][3], const double shift[3])
{
   double pos[3], normal[3];
   int    v, r, k;

   for(v = 0; v < sNVerts; v++)
   {
      for(r = 0; r < 3; r++)
      {
         pos[r]    = shift[r];
         normal[r] = 0.0;
         for(k = 0; k < 3; k++)
         {
            pos[r]    += rot[r][k] * sVerts[v].pos[k];
            normal[r] += rot[r][k] * sVerts[v].normal[k];
         }
      }
      for(r = 0; r < 3; r++)
      {
         sVerts[v].pos[r]    = (float)pos[r];
         sVerts[v].normal[r] = (float)normal[r];
      }
   }
   sChanged = TRUE;
}

/************************************************************************/
/*>static int makeGrid(SURFGRID *grid, double add)
   -----------------------------------------------
*//**

   \param[out]    grid     The grid around the surface's atoms, every
                           point LX_SURF_FAR outside, owned by none
   \param[in]     add      How much larger (A) than the atoms' radii
                           their spheres are
   \return                 FALSE if out of memory

   Spaced LX_SURF_STEP, or more if that would be over
   LX_SURF_MAXPOINTS points, its edge outside the spheres by the probe
   and LX_SURF_REACH steps more.

-  29.12.26 Original   By: CLAUDE
*/
static int makeGrid(SURFGRID *grid, double add)
{
   double low[3]  = {0.0, 0.0, 0.0},
          high[3] = {0.0, 0.0, 0.0},
          margin, volume, rmax = 0.0;
   size_t points, p;
   int    n, k, size[3];

   for(n = 0; n < sNAtom; n++)
   {
      if(sRadius[n] > rmax) rmax = sRadius[n];
      for(k = 0; k < 3; k++)
      {
         if(n == 0 || sXYZ[3 * n + k] < low[k])  low[k]  = sXYZ[3*n+k];
         if(n == 0 || sXYZ[3 * n + k] > high[k]) high[k] = sXYZ[3*n+k];
      }
   }
   grid->step = LX_SURF_STEP;
   for(;;)
   {
      margin = rmax + add + sProbe + (LX_SURF_REACH + 1) * grid->step;
      for(k = 0, volume = 1.0; k < 3; k++)
         volume *= (high[k] - low[k] + 2 * margin) / grid->step + 1;
      if(volume <= LX_SURF_MAXPOINTS) break;
      grid->step *= 1.1;
   }
   for(k = 0; k < 3; k++)
   {
      grid->origin[k] = low[k] - margin;
      size[k] = (int)ceil((high[k] - low[k] + 2 * margin) /
                          grid->step) + 1;
   }
   grid->nx = size[0];
   grid->ny = size[1];
   grid->nz = size[2];
   points = (size_t)size[0] * (size_t)size[1] * (size_t)size[2];
   grid->field = malloc(points * sizeof(float));
   grid->owner = malloc(points * sizeof(int));
   grid->open  = calloc(points, 1);
   if(!grid->field || !grid->owner || !grid->open) return(FALSE);
   for(p = 0; p < points; p++)
   {
      grid->field[p] = -LX_SURF_FAR;
      grid->owner[p] = 0;
   }
   return(TRUE);
}

/************************************************************************/
/*>static void freeGrid(SURFGRID *grid)
   ------------------------------------
*//**

   \param[in,out] grid     A grid, its memory freed

-  29.12.26 Original   By: CLAUDE
*/
static void freeGrid(SURFGRID *grid)
{
   free(grid->field);
   free(grid->owner);
   free(grid->open);
   grid->field = NULL;
   grid->owner = NULL;
   grid->open  = NULL;
}

/************************************************************************/
/*>static void fillSpheres(SURFGRID *grid, double add)
   ---------------------------------------------------
*//**

   \param[in,out] grid     The grid: its values and owners
   \param[in]     add      How much larger (A) than the atoms' radii
                           their spheres are

   Each point within LX_SURF_REACH steps of an atom's sphere (radius r,
   its van der Waals radius and add) given r - d (d its distance from
   the atom) where that is more than it had, and that atom as its
   owner.

-  29.12.26 Original   By: CLAUDE
*/
static void fillSpheres(SURFGRID *grid, double add)
{
   double radius, reach, dx, dy, dz, value;
   int    n, i, j, k, lo[3], hi[3], c;
   size_t p;

   for(n = 0; n < sNAtom; n++)
   {
      radius = sRadius[n] + add;
      reach  = radius + LX_SURF_REACH * grid->step;
      for(c = 0; c < 3; c++)
      {
         lo[c] = (int)floor((sXYZ[3 * n + c] - reach -
                             grid->origin[c]) / grid->step);
         hi[c] = (int)ceil((sXYZ[3 * n + c] + reach -
                            grid->origin[c]) / grid->step);
         if(lo[c] < 0) lo[c] = 0;
      }
      if(hi[0] >= grid->nx) hi[0] = grid->nx - 1;
      if(hi[1] >= grid->ny) hi[1] = grid->ny - 1;
      if(hi[2] >= grid->nz) hi[2] = grid->nz - 1;
      for(k = lo[2]; k <= hi[2]; k++)
      {
         dz = grid->origin[2] + k * grid->step - sXYZ[3 * n + 2];
         for(j = lo[1]; j <= hi[1]; j++)
         {
            dy = grid->origin[1] + j * grid->step - sXYZ[3 * n + 1];
            for(i = lo[0]; i <= hi[0]; i++)
            {
               dx    = grid->origin[0] + i * grid->step - sXYZ[3 * n];
               value = radius - sqrt(dx * dx + dy * dy + dz * dz);
               p     = GRIDINDEX(grid, i, j, k);
               if(value > grid->field[p])
               {
                  grid->field[p] = (float)value;
                  grid->owner[p] = n;
               }
            }
         }
      }
   }
}

/************************************************************************/
/*>static void floodOutside(SURFGRID *grid)
   ----------------------------------------
*//**

   \param[in,out] grid     The grid: which points are open, and its
                           values in cavities

   The points outside (value 0 or less) that can be reached from the
   grid's edge, a step at a time along x, y or z through others, are
   open; any other outside point is in a cavity, and is put inside (a
   step), so that no surface is drawn around it.

-  29.12.26 Original   By: CLAUDE
*/
static void floodOutside(SURFGRID *grid)
{
   static const int moves[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                                   {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
   size_t points = (size_t)grid->nx * grid->ny * grid->nz,
          head = 0, tail = 0, p, q;
   size_t *queue = malloc(points * sizeof(size_t));
   int    i, j, k, m, at[3];

   if(!queue) return;
   for(k = 0; k < grid->nz; k++)              /* the edge's points     */
      for(j = 0; j < grid->ny; j++)
         for(i = 0; i < grid->nx; i++)
         {
            if(i && j && k && i < grid->nx - 1 && j < grid->ny - 1 &&
               k < grid->nz - 1) continue;
            p = GRIDINDEX(grid, i, j, k);
            if(grid->field[p] > 0.0f) continue;
            grid->open[p]  = 1;
            queue[tail++]  = p;
         }
   while(head < tail)
   {
      p     = queue[head++];
      at[0] = (int)(p % (size_t)grid->nx);
      at[1] = (int)((p / (size_t)grid->nx) % (size_t)grid->ny);
      at[2] = (int)(p / ((size_t)grid->nx * grid->ny));
      for(m = 0; m < 6; m++)
      {
         i = at[0] + moves[m][0];
         j = at[1] + moves[m][1];
         k = at[2] + moves[m][2];
         if(i < 0 || j < 0 || k < 0 || i >= grid->nx ||
            j >= grid->ny || k >= grid->nz) continue;
         q = GRIDINDEX(grid, i, j, k);
         if(grid->open[q] || grid->field[q] > 0.0f) continue;
         grid->open[q] = 1;
         queue[tail++] = q;
      }
   }
   free(queue);
   for(p = 0; p < points; p++)
      if(!grid->open[p] && grid->field[p] <= 0.0f)
         grid->field[p] = (float)grid->step;
}

/************************************************************************/
/*>static int edgeOfOpen(SURFGRID *grid, int i, int j, int k)
   ----------------------------------------------------------
*//**

   \param[in]     grid     The grid
   \param[in]     i        A point's place along x
   \param[in]     j        Along y
   \param[in]     k        Along z
   \return                 TRUE if it is open, and a step along x, y or
                           z from one that is not

-  29.12.26 Original   By: CLAUDE
*/
static int edgeOfOpen(SURFGRID *grid, int i, int j, int k)
{
   if(!grid->open[GRIDINDEX(grid, i, j, k)]) return(FALSE);
   if(i == 0 || j == 0 || k == 0 || i == grid->nx - 1 ||
      j == grid->ny - 1 || k == grid->nz - 1) return(FALSE);
   return(!grid->open[GRIDINDEX(grid, i - 1, j, k)] ||
          !grid->open[GRIDINDEX(grid, i + 1, j, k)] ||
          !grid->open[GRIDINDEX(grid, i, j - 1, k)] ||
          !grid->open[GRIDINDEX(grid, i, j + 1, k)] ||
          !grid->open[GRIDINDEX(grid, i, j, k - 1)] ||
          !grid->open[GRIDINDEX(grid, i, j, k + 1)]);
}

/************************************************************************/
/*>static void fillProbe(SURFGRID *grid, float *dist, int i, int j,
                         int k)
   ----------------------------------------------------------------
*//**

   \param[in]     grid     The grid, its values the solvent accessible
                           surface's
   \param[in,out] dist     Each point's distance from the nearest
                           place for the probe's centre, less the
                           probe's radius
   \param[in]     i        An open point at the edge (edgeOfOpen())
   \param[in]     j
   \param[in]     k

   The probe's centre on the solvent accessible surface by that point
   (on its owner's sphere, larger by the probe's radius), and each
   point within LX_SURF_REACH steps of the probe's sphere given its
   distance from that centre, less the probe's radius, where less than
   it had (the squares compared first: no square root unless so).

-  29.12.26 Original   By: CLAUDE
*/
static void fillProbe(SURFGRID *grid, float *dist, int i, int j, int k)
{
   int    n = grid->owner[GRIDINDEX(grid, i, j, k)], c, a, b, e,
          lo[3], hi[3], at[3], max[3];
   double centre[3], len = 0.0, near, d2,
          radius = sRadius[n] + sProbe,
          reach  = sProbe + LX_SURF_REACH * grid->step, d[3];

   at[0]  = i;
   at[1]  = j;
   at[2]  = k;
   max[0] = grid->nx - 1;
   max[1] = grid->ny - 1;
   max[2] = grid->nz - 1;
   for(c = 0; c < 3; c++)
   {
      centre[c] = grid->origin[c] + at[c] * grid->step;
      len += (centre[c] - sXYZ[3 * n + c]) * (centre[c] - sXYZ[3*n+c]);
   }
   len = sqrt(len);
   for(c = 0; c < 3 && len > 0.0; c++)
      centre[c] = sXYZ[3 * n + c] +
                  (centre[c] - sXYZ[3 * n + c]) * radius / len;
   for(c = 0; c < 3; c++)
   {
      lo[c] = (int)floor((centre[c] - reach - grid->origin[c]) /
                         grid->step);
      hi[c] = (int)ceil((centre[c] + reach - grid->origin[c]) /
                        grid->step);
      if(lo[c] < 0) lo[c] = 0;
      if(hi[c] > max[c]) hi[c] = max[c];
   }
   for(e = lo[2]; e <= hi[2]; e++)
   {
      d[2] = grid->origin[2] + e * grid->step - centre[2];
      for(b = lo[1]; b <= hi[1]; b++)
      {
         d[1] = grid->origin[1] + b * grid->step - centre[1];
         for(a = lo[0]; a <= hi[0]; a++)
         {
            size_t p = GRIDINDEX(grid, a, b, e);
            d[0] = grid->origin[0] + a * grid->step - centre[0];
            d2   = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
            near = dist[p] + sProbe;       /* nearer than this?        */
            if(d2 > reach * reach || (near >= 0.0 && d2 >= near * near))
               continue;
            dist[p] = (float)(sqrt(d2) - sProbe);
         }
      }
   }
}

/************************************************************************/
/*>static int connollyField(SURFGRID *grid)
   ----------------------------------------
*//**

   \param[in,out] grid     The grid, its values the solvent accessible
                           surface's (cavities filled), its open points
                           the probe centre's places; on return its
                           values the Connolly surface's
   \return                 FALSE if out of memory

   Each point that is not open: inside the Connolly surface by its
   distance from the nearest place for the probe's centre, less the
   probe's radius (fillProbe(), from those at the edge of the open
   points: none nearer); each open point, the probe's radius outside.

-  29.12.26 Original   By: CLAUDE
*/
static int connollyField(SURFGRID *grid)
{
   size_t points = (size_t)grid->nx * grid->ny * grid->nz, p;
   float *dist   = malloc(points * sizeof(float));
   int    i, j, k;

   if(!dist) return(FALSE);
   for(p = 0; p < points; p++)
      dist[p] = grid->open[p] ? (float)-sProbe : LX_SURF_FAR;
   for(k = 1; k < grid->nz - 1; k++)
      for(j = 1; j < grid->ny - 1; j++)
         for(i = 1; i < grid->nx - 1; i++)
            if(edgeOfOpen(grid, i, j, k)) fillProbe(grid, dist, i, j, k);
   for(p = 0; p < points; p++)
      if(grid->open[p]) dist[p] = (float)-sProbe;
   free(grid->field);
   grid->field = dist;
   return(TRUE);
}

/************************************************************************/
/*>static int vdwOwners(SURFGRID *grid, int **owners)
   --------------------------------------------------
*//**

   \param[in,out] grid     The grid, its values and owners as at first
                           (makeGrid()) on return
   \param[out]    owners   Each point's owner by the atoms' van der
                           Waals spheres (fillSpheres(grid, 0)), to
                           free()
   \return                 FALSE if out of memory

   For the Connolly surface's colours: each vertex its nearest van der
   Waals sphere's atom's, not its solvent accessible sphere's (which,
   in the crevices, can be an atom further in).

-  29.12.26 Original   By: CLAUDE
*/
static int vdwOwners(SURFGRID *grid, int **owners)
{
   size_t points = (size_t)grid->nx * grid->ny * grid->nz, p;

   *owners = malloc(points * sizeof(int));
   if(!*owners) return(FALSE);
   fillSpheres(grid, 0.0);
   memcpy(*owners, grid->owner, points * sizeof(int));
   for(p = 0; p < points; p++)
   {
      grid->field[p] = -LX_SURF_FAR;
      grid->owner[p] = 0;
   }
   return(TRUE);
}

/************************************************************************/
/*>static void gradientAt(SURFGRID *grid, int i, int j, int k,
                          double grad[3])
   -----------------------------------------------------------
*//**

   \param[in]     grid     The grid
   \param[in]     i        A point's place along x
   \param[in]     j        Along y
   \param[in]     k        Along z
   \param[out]    grad     The values' gradient there (central
                           differences; one-sided at the grid's edge)

-  29.12.26 Original   By: CLAUDE
*/
static void gradientAt(SURFGRID *grid, int i, int j, int k,
                       double grad[3])
{
   int at[3], max[3], c, lo[3], hi[3];

   at[0]  = i;
   at[1]  = j;
   at[2]  = k;
   max[0] = grid->nx - 1;
   max[1] = grid->ny - 1;
   max[2] = grid->nz - 1;
   for(c = 0; c < 3; c++)
   {
      memcpy(lo, at, sizeof(at));
      memcpy(hi, at, sizeof(at));
      if(lo[c] > 0)      lo[c]--;
      if(hi[c] < max[c]) hi[c]++;
      grad[c] = (grid->field[GRIDINDEX(grid, hi[0], hi[1], hi[2])] -
                 grid->field[GRIDINDEX(grid, lo[0], lo[1], lo[2])]) /
                ((hi[c] - lo[c]) * grid->step);
   }
}

/************************************************************************/
/*>static int nearerAtom(const float *pos, int na, int nb)
   -------------------------------------------------------
*//**

   \param[in]     pos      A vertex's place
   \param[in]     na       An atom (sAtom[] index)
   \param[in]     nb       Another
   \return                 Whichever's sphere (its van der Waals
                           radius and sColourAdd) is nearer pos

-  29.12.26 Original   By: CLAUDE
*/
static int nearerAtom(const float *pos, int na, int nb)
{
   double gap[2];
   int    atoms[2], m, c;

   if(na == nb) return(na);
   atoms[0] = na;
   atoms[1] = nb;
   for(m = 0; m < 2; m++)
   {
      for(c = 0, gap[m] = 0.0; c < 3; c++)
         gap[m] += (pos[c] - sXYZ[3 * atoms[m] + c]) *
                   (pos[c] - sXYZ[3 * atoms[m] + c]);
      gap[m] = sqrt(gap[m]) - sRadius[atoms[m]] - sColourAdd;
   }
   return(gap[1] < gap[0] ? nb : na);
}

/************************************************************************/
/*>static int newVertex(SURFGRID *grid, const int *ca, const int *cb)
   ------------------------------------------------------------------
*//**

   \param[in]     grid     The grid
   \param[in]     ca       A point's place (i, j, k), inside
   \param[in]     cb       Another's, a step or a diagonal away,
                           outside
   \return                 The vertex's number (-1: out of memory)

   A vertex where the surface crosses from ca to cb (the values
   interpolated), its normal against the values' gradient there (out
   of the surface), its colour the atom's of ca's and cb's owners
   whose sphere is nearer (nearerAtom()).

-  29.12.26 Original   By: CLAUDE
*/
static int newVertex(SURFGRID *grid, const int *ca, const int *cb)
{
   double va = grid->field[GRIDINDEX(grid, ca[0], ca[1], ca[2])],
          vb = grid->field[GRIDINDEX(grid, cb[0], cb[1], cb[2])],
          t  = (va - vb != 0.0) ? va / (va - vb) : 0.5,
          ga[3], gb[3], normal[3], len = 0.0;
   LxGLSurfaceVertex *vertex;
   int                c;

   if(sNVerts == sCapVerts)
   {
      int   cap  = sCapVerts ? 2 * sCapVerts : 4096;
      void *more = realloc(sVerts, (size_t)cap * sizeof(*sVerts)),
           *atom;
      if(more) sVerts = more;
      atom = realloc(sVertAtom, (size_t)cap * sizeof(int));
      if(atom) sVertAtom = atom;
      if(!more || !atom) return(-1);
      sCapVerts = cap;
   }
   vertex = &sVerts[sNVerts];
   gradientAt(grid, ca[0], ca[1], ca[2], ga);
   gradientAt(grid, cb[0], cb[1], cb[2], gb);
   for(c = 0; c < 3; c++)
   {
      vertex->pos[c] = (float)(grid->origin[c] +
                               (ca[c] + t * (cb[c] - ca[c])) *
                               grid->step);
      normal[c] = -(ga[c] + t * (gb[c] - ga[c]));
      len += normal[c] * normal[c];
   }
   len = (len > 0.0) ? sqrt(len) : 1.0;
   for(c = 0; c < 3; c++) vertex->normal[c] = (float)(normal[c] / len);
   sVertAtom[sNVerts] = nearerAtom(vertex->pos,
                     grid->owner[GRIDINDEX(grid, ca[0], ca[1], ca[2])],
                     grid->owner[GRIDINDEX(grid, cb[0], cb[1], cb[2])]);
   return(sNVerts++);
}

/************************************************************************/
/*>static size_t edgeHash(size_t key, size_t cap)
   ----------------------------------------------
*//**

   \param[in]     key      An edge's key (sEdgeKey[])
   \param[in]     cap      The hash table's size, a power of 2
   \return                 Its slot to look in first: the key's bits
                           mixed (Knuth's multiplicative hashing, in
                           C90's unsigned long), so that the
                           edges of points side by side are spread
                           out

-  29.12.26 Original   By: CLAUDE
*/
static size_t edgeHash(size_t key, size_t cap)
{
   unsigned long mixed = ((unsigned long)key ^
                          ((unsigned long)key >> 16)) * 2654435761ul;

   return((size_t)(mixed ^ (mixed >> 15)) & (cap - 1));
}

/************************************************************************/
/*>static int growEdges(void)
   --------------------------
*//**

   \return                 FALSE if out of memory

   The hash table of vertices by edge (sEdgeKey[], sEdgeVert[]) twice
   as large (or made), what it held put in again.

-  29.12.26 Original   By: CLAUDE
*/
static int growEdges(void)
{
   size_t  cap  = sEdgeCap ? 2 * sEdgeCap : ((size_t)1 << 16),
           k, slot;
   size_t *keys = calloc(cap, sizeof(size_t));
   int    *vert = malloc(cap * sizeof(int));

   if(!keys || !vert)
   {
      free(keys);
      free(vert);
      return(FALSE);
   }
   for(k = 0; k < sEdgeCap; k++)
   {
      if(!sEdgeKey[k]) continue;
      for(slot = edgeHash(sEdgeKey[k], cap); keys[slot];
          slot = (slot + 1) & (cap - 1));
      keys[slot] = sEdgeKey[k];
      vert[slot] = sEdgeVert[k];
   }
   free(sEdgeKey);
   free(sEdgeVert);
   sEdgeKey  = keys;
   sEdgeVert = vert;
   sEdgeCap  = cap;
   return(TRUE);
}

/************************************************************************/
/*>static int edgeVertex(SURFGRID *grid, const int *ca, const int *cb)
   -------------------------------------------------------------------
*//**

   \param[in]     grid     The grid
   \param[in]     ca       A point's place (i, j, k), inside
   \param[in]     cb       Another's, outside: along an edge of a
                           tetrahedron (sTet[]), so each of its
                           coordinates the same as ca's or one more,
                           or each the same or one less
   \return                 The number of the vertex on that edge, made
                           (newVertex()) if there was none (-1: out of
                           memory)

   So that the triangles that meet there share it.

-  29.12.26 Original   By: CLAUDE
*/
static int edgeVertex(SURFGRID *grid, const int *ca, const int *cb)
{
   const int *low  = ca, *high = cb;
   size_t     key, slot;
   int        c, way = 0, vertex;

   for(c = 0; c < 3; c++)
      if(cb[c] < ca[c])
      {
         low  = cb;
         high = ca;
      }
   for(c = 0; c < 3; c++)
      if(high[c] > low[c]) way |= (1 << c);
   key = GRIDINDEX(grid, low[0], low[1], low[2]) * 8 + (size_t)way + 1;
   if(2 * (sEdgeUsed + 1) > sEdgeCap && !growEdges()) return(-1);
   for(slot = edgeHash(key, sEdgeCap); sEdgeKey[slot];
       slot = (slot + 1) & (sEdgeCap - 1))
   {
      if(sEdgeKey[slot] == key) return(sEdgeVert[slot]);
   }
   if((vertex = newVertex(grid, ca, cb)) < 0) return(-1);
   sEdgeKey[slot]  = key;
   sEdgeVert[slot] = vertex;
   sEdgeUsed++;
   return(vertex);
}

/************************************************************************/
/*>static int addTriangle(int va, int vb, int vc)
   ----------------------------------------------
*//**

   \param[in]     va       A vertex's number
   \param[in]     vb       Another's
   \param[in]     vc       A third's
   \return                 FALSE if out of memory (or a vertex is -1)

   The triangle va, vb, vc (sTri[]).

-  29.12.26 Original   By: CLAUDE
*/
static int addTriangle(int va, int vb, int vc)
{
   if(va < 0 || vb < 0 || vc < 0) return(FALSE);
   if(sNTri + 3 > sCapTri)
   {
      int   cap  = sCapTri ? 2 * sCapTri : 3 * 8192;
      void *more = realloc(sTri, (size_t)cap * sizeof(unsigned int));
      if(!more) return(FALSE);
      sTri    = more;
      sCapTri = cap;
   }
   sTri[sNTri++] = (unsigned int)va;
   sTri[sNTri++] = (unsigned int)vb;
   sTri[sNTri++] = (unsigned int)vc;
   return(TRUE);
}

/************************************************************************/
/*>static void tetTriangles(SURFGRID *grid, int corner[4][3])
   ----------------------------------------------------------
*//**

   \param[in]     grid     The grid
   \param[in]     corner   A tetrahedron's corners' places (i, j, k)

   The surface's triangles in the tetrahedron: one if one corner is on
   the other side from the rest, two (a quadrilateral) if two are.

-  29.12.26 Original   By: CLAUDE
*/
static void tetTriangles(SURFGRID *grid, int corner[4][3])
{
   int in[4], out[4], nIn = 0, nOut = 0, c;

   for(c = 0; c < 4; c++)
   {
      if(grid->field[GRIDINDEX(grid, corner[c][0], corner[c][1],
                               corner[c][2])] > 0.0f)
         in[nIn++] = c;
      else
         out[nOut++] = c;
   }
   if(nIn == 1 || nIn == 3)
   {
      int one     = (nIn == 1) ? in[0] : out[0],
          *others = (nIn == 1) ? out : in,
          vert[3];
      for(c = 0; c < 3; c++)
      {
         vert[c] = (nIn == 1)
                   ? edgeVertex(grid, corner[one], corner[others[c]])
                   : edgeVertex(grid, corner[others[c]], corner[one]);
      }
      addTriangle(vert[0], vert[1], vert[2]);
   }
   else if(nIn == 2)
   {
      int v00 = edgeVertex(grid, corner[in[0]], corner[out[0]]),
          v01 = edgeVertex(grid, corner[in[0]], corner[out[1]]),
          v11 = edgeVertex(grid, corner[in[1]], corner[out[1]]),
          v10 = edgeVertex(grid, corner[in[1]], corner[out[0]]);
      addTriangle(v00, v01, v11);
      addTriangle(v00, v11, v10);
   }
}

/************************************************************************/
/*>static int polygonise(SURFGRID *grid)
   -------------------------------------
*//**

   \param[in]     grid     The grid, its values made
   \return                 FALSE if out of memory

   The surface's vertices and triangles (sVerts[], sTri[]), from each
   cube of the grid that it crosses (tetTriangles() of its six
   tetrahedra, sTet[]), the vertices shared (edgeVertex()).

-  29.12.26 Original   By: CLAUDE
*/
static int polygonise(SURFGRID *grid)
{
   int i, j, k, c, t, nIn, corner[4][3];

   sNVerts = sNTri = 0;
   sEdgeUsed = 0;
   if(sEdgeCap) memset(sEdgeKey, 0, sEdgeCap * sizeof(size_t));
   for(k = 0; k < grid->nz - 1; k++)
      for(j = 0; j < grid->ny - 1; j++)
         for(i = 0; i < grid->nx - 1; i++)
         {
            for(c = 0, nIn = 0; c < 8; c++)
               if(grid->field[GRIDINDEX(grid, i + (c & 1),
                                        j + ((c >> 1) & 1),
                                        k + ((c >> 2) & 1))] > 0.0f)
                  nIn++;
            if(nIn == 0 || nIn == 8) continue;
            for(t = 0; t < 6; t++)
            {
               for(c = 0; c < 4; c++)
               {
                  corner[c][0] = i + (sTet[t][c] & 1);
                  corner[c][1] = j + ((sTet[t][c] >> 1) & 1);
                  corner[c][2] = k + ((sTet[t][c] >> 2) & 1);
               }
               tetTriangles(grid, corner);
            }
         }
   free(sEdgeKey);
   free(sEdgeVert);
   sEdgeKey  = NULL;
   sEdgeVert = NULL;
   sEdgeCap  = sEdgeUsed = 0;
   return(TRUE);
}

/************************************************************************/
/*>static double surfaceArea(void)
   -------------------------------
*//**

   \return                 The area of the surface's triangles (A^2)

-  29.12.26 Original   By: CLAUDE
*/
static double surfaceArea(void)
{
   double area = 0.0, u[3], w[3], cross[3];
   int    v, c;

   for(v = 0; v + 2 < sNTri; v += 3)
   {
      for(c = 0; c < 3; c++)
      {
         u[c] = sVerts[sTri[v + 1]].pos[c] - sVerts[sTri[v]].pos[c];
         w[c] = sVerts[sTri[v + 2]].pos[c] - sVerts[sTri[v]].pos[c];
      }
      cross[0] = u[1] * w[2] - u[2] * w[1];
      cross[1] = u[2] * w[0] - u[0] * w[2];
      cross[2] = u[0] * w[1] - u[1] * w[0];
      area += 0.5 * sqrt(cross[0] * cross[0] + cross[1] * cross[1] +
                         cross[2] * cross[2]);
   }
   return(area);
}

/************************************************************************/
/*>static int makeSurface(void)
   ----------------------------
*//**

   \return                 FALSE if out of memory (no surface)

   The surface chosen (sType), around the atoms shown: their spheres'
   values on a grid (larger by the probe for solvent accessible and
   Connolly), cavities filled, for Connolly the probe centre's
   distances (its colours by the van der Waals spheres: vdwOwners());
   then its triangles, and OpenGL's copies of them. For
   test scripts (MOG_GTK_SCRIPT), its kind, triangles and area; with
   MOG_GTK_DEBUG, its grid and the time it took.

-  29.12.26 Original   By: CLAUDE
*/
static int makeSurface(void)
{
   static const char *const names[LX_SURF_NTYPE] =
      {"none", "van der Waals", "solvent accessible", "Connolly"};
   SURFGRID grid = {0, 0, 0, {0.0, 0.0, 0.0}, 0.0, NULL, NULL, NULL};
   double   add  = (sType == LX_SURF_VDW) ? 0.0 : sProbe;
   int      ok, *owners = NULL;
   clock_t  start = clock();

   sNVerts  = sNTri = 0;
   sChanged = TRUE;
   sMade    = TRUE;
   sArea    = 0.0;
   sourceAtoms();
   if(!collectAtoms()) return(FALSE);
   chooseRefs();
   if(sNAtom == 0) return(TRUE);
   ok = makeGrid(&grid, add);
   if(ok && sType == LX_SURF_SES) ok = vdwOwners(&grid, &owners);
   if(ok)
   {
      fillSpheres(&grid, add);
      floodOutside(&grid);
      if(sType == LX_SURF_SES) ok = connollyField(&grid);
   }
   if(owners)                         /* the colours by van der Waals  */
   {
      free(grid.owner);
      grid.owner = owners;
   }
   sColourAdd = (sType == LX_SURF_SAS) ? sProbe : 0.0;
   if(ok) ok = polygonise(&grid);
   freeGrid(&grid);
   if(!ok) sNVerts = sNTri = 0;
   sArea = surfaceArea();
   if(getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi surface: grid %d x %d x %d (%.2fA), "
              "%.2fs\n", grid.nx, grid.ny, grid.nz, grid.step,
              (double)(clock() - start) / CLOCKS_PER_SEC);
   if(getenv("MOG_GTK_SCRIPT"))
   {
      printf("SURFACE: %s, probe %.2f, %d atoms, %d triangles, "
             "area %.1f\n", names[sType], sProbe, sNAtom, sNTri / 3,
             sArea);
      fflush(stdout);
   }
   return(ok);
}

/************************************************************************/
/*>static unsigned long colourSum(void)
   ------------------------------------
*//**

   \return                 A sum of the surface's atoms' colours as
                           they are drawn now (and behind): when it
                           changes, so must the surface's

-  29.12.26 Original   By: CLAUDE
-  29.12.26 surfaceColour()'s
*/
static unsigned long colourSum(void)
{
   unsigned long sum = (unsigned long)DepthCueFlag;
   int           n, colour;

   for(n = 0; n < sNAtom; n++)
   {
      colour = surfaceColour(n);
      sum = sum * 31ul + (unsigned long)LxCue(colour, FALSE);
      sum = sum * 31ul + (unsigned long)LxCue(colour, TRUE);
   }
   return(sum);
}

/************************************************************************/
/*>static void colourVertices(void)
   --------------------------------
*//**

   The surface's vertices' colours: each its atom's (LxBallColour(): or
   its group's), or the requester's Colour (surfaceColour()), and that
   behind (depth cueing).

-  29.12.26 Original   By: CLAUDE
-  29.12.26 surfaceColour()'s
*/
static void colourVertices(void)
{
   unsigned long rgb[2];
   int           v, c, colour;

   for(v = 0; v < sNVerts; v++)
   {
      colour = surfaceColour(sVertAtom[v]);
      rgb[0] = lx_rgb(LxCue(colour, FALSE));
      rgb[1] = lx_rgb(LxCue(colour, TRUE));
      for(c = 0; c < 3; c++)
      {
         sVerts[v].col[c] = (float)((rgb[0] >> (16 - 8 * c)) & 0xFF) /
                            255.0f;
         sVerts[v].dim[c] = (float)((rgb[1] >> (16 - 8 * c)) & 0xFF) /
                            255.0f;
      }
   }
}

/************************************************************************/
/*>int LxSurfaceShown(void)
   ------------------------
*//**

   \return                 TRUE if a surface is on the display (one is
                           chosen, and not Move Group or Torsion)

-  31.12.26 Original   By: CLAUDE
*/
int LxSurfaceShown(void)
{
   return(sType != LX_SURF_NONE && !DoGroups && !DoTorsion);
}

/************************************************************************/
/*>void LxSurfaceScene(void)
   -------------------------
*//**

   As the display is drawn (LxGLDraw()): the surface chosen to OpenGL
   (lx_gl_surface()), moved with its atoms if they have moved
   together, made again if they have changed otherwise, its colours
   again if theirs have changed; or none. None during Move Group and
   Torsion, which change the atoms as they are dragged (a protein's
   surface would be made again for each frame): made again after.
   With Clip, only the triangles of the residues it does not take away
   (clipCut(), shownTriangles()).

-  29.12.26 Original   By: CLAUDE
-  02.01.27 Clip's residues left out   By: CLAUDE
*/
void LxSurfaceScene(void)
{
   unsigned long sum;
   double        h = 1.0;

   if(sType == LX_SURF_NONE || DoGroups || DoTorsion)
   {
      lx_gl_surface(NULL, 0, NULL, 0, sChanged, 0.0, 1.0);
      sChanged = TRUE;                  /* to OpenGL again after       */
      return;
   }
   sourceAtoms();
   if(!sMade || !sameAtoms())
   {
      if(!sMade || !followAtoms()) makeSurface();
   }
   sum = colourSum();
   if(sChanged || sum != sColourSum)
   {
      colourVertices();
      sColourSum = sum;
      sChanged   = TRUE;
   }
   if(clipCut() || sChanged) shownTriangles();
   if(NAtom > 0) h = mol[0].h;           /* the zoom                   */
   if(sCutLast)
      lx_gl_surface(sVerts, sNVerts, sShown, sNShown, sChanged,
                    1.0 - sTransparency / 100.0, h);
   else
      lx_gl_surface(sVerts, sNVerts, sTri, sNTri, sChanged,
                    1.0 - sTransparency / 100.0, h);
   sChanged = FALSE;
}

/************************************************************************/
/*>static int clipCut(void)
   ------------------------
*//**

   \return                 TRUE if the surface's atoms whose residues
                           Clip takes away (LxClipped()) are not those
                           it took at the last draw (sChanged set: the
                           triangles shown must change)

   Which of the surface's atoms are in residues Clip takes away, as
   the display is shown now (sAtomCut, sCutLast).

-  02.01.27 Original   By: CLAUDE
*/
static int clipCut(void)
{
   int  k, j, on, changed = sChanged;
   char cut;

   on = (LxClipWidth(LX_CLIP_X) > 0.0 || LxClipWidth(LX_CLIP_Y) > 0.0);
   if(on != sCutLast) changed = TRUE;
   sCutLast = on;
   if(!on) return(changed);
   if(!(sAtomCut = (char *)realloc(sAtomCut,
                                   (size_t)(sNAtom > 0 ? sNAtom : 1))))
   {
      sCutLast = FALSE;
      return(TRUE);
   }
   for(k = 0; k < sNAtom; k++)
   {
      j   = shownAtom(k);
      cut = (char)(j >= 0 && LxClipped(j));
      if(!changed && cut != sAtomCut[k]) changed = TRUE;
      sAtomCut[k] = cut;
   }
   if(changed) sChanged = TRUE;
   return(changed);
}

/************************************************************************/
/*>static int shownAtom(int k)
   ---------------------------
*//**

   \param[in]     k        One of the surface's atoms (sAtom[] index)
   \return                 It in mol[] (index), or, made around the
                           whole molecule (All atoms) while it is not
                           shown, its residue's shown atom; -1 if none

-  02.01.27 Original   By: CLAUDE
*/
static int shownAtom(int k)
{
   int j = sAtom[k];

   if(sMadeFull) j = (sSrcRes && j < sNSrc) ? sSrcRes[j] : -1;
   return((j >= 0 && j < NAtom) ? j : -1);
}

/************************************************************************/
/*>static void shownTriangles(void)
   --------------------------------
*//**

   The triangles shown with Clip (sShown, sNShown): those none of
   whose vertices is of an atom in a residue it takes away (clipCut()).

-  02.01.27 Original   By: CLAUDE
*/
static void shownTriangles(void)
{
   unsigned int *shown;
   int           t, k, a, cut;

   sNShown = 0;
   if(!sCutLast || !sAtomCut) return;
   shown = (unsigned int *)realloc(sShown, (size_t)(sNTri > 0 ? sNTri
                                                              : 1) *
                                   sizeof(unsigned int));
   if(!shown) return;
   sShown = shown;
   for(t = 0; t + 2 < sNTri; t += 3)
   {
      for(k = cut = 0; k < 3 && !cut; k++)
      {
         a   = sVertAtom[sTri[t + k]];
         cut = (a >= 0 && a < sNAtom && sAtomCut[a]);
      }
      if(cut) continue;
      for(k = 0; k < 3; k++) sShown[sNShown++] = sTri[t + k];
   }
}

/************************************************************************/
/*>static void surfaceChanged(LxDialog *dialog, void *data)
   --------------------------------------------------------
*//**

   \param[in]     dialog   Render > Surface's requester
   \param[in]     data     Not used

   Probe radius (entry 0) greyed out unless the surface is solvent
   accessible or Connolly; Transparency (entry 1) with no surface.

-  29.12.26 Original   By: CLAUDE
*/
static void surfaceChanged(LxDialog *dialog, void *data)
{
   int type = LxDialogChoiceValue(dialog, 0);

   (void)data;
   LxDialogEntriesSensitive(dialog, 0, 0,
                            type == LX_SURF_SAS || type == LX_SURF_SES);
   LxDialogEntriesSensitive(dialog, 1, 1, type != LX_SURF_NONE);
}

/************************************************************************/
/*>static LxDialog *surfaceDialog(int *type, char *probe, int *clear,
                                 int *all, int *byAtom, int *colour)
   -----------------------------------------------------------------
*//**

   \param[in,out] type     The surface (LX_SURF_NONE ... LX_SURF_SES)
   \param[in,out] probe    The probe's radius (A), as text
                           (LX_SURF_PROBE_LEN)
   \param[in,out] clear    Its transparency (0-100%)
   \param[in,out] all      TRUE: around all the atoms, while only CA,
                           N, CA, C or N, CA, C, O atoms are shown
   \param[in,out] byAtom   TRUE: coloured as the atoms nearest it
   \param[in,out] colour   Else its colour (LX_RGB | 0xRRGGBB)
   \return                 The requester, to be run (and freed)

   The requester: Surface (choice 0), Probe radius (entry 0),
   Transparency (entry 1, a slider), All atoms (check box 0), Colour
   by the atoms (check box 1) and, to its right, Colour (entry 2, a
   colour button: greyed out while Colour by the atoms is ticked).

-  29.12.26 Original   By: CLAUDE
-  29.12.26 All atoms; Colour by the atoms and Colour
-  29.12.26 Colour on Colour by the atoms' row
-  29.12.26 Made, not run: it stays open on Apply
*/
static LxDialog *surfaceDialog(int *type, char *probe, int *clear,
                               int *all, int *byAtom, int *colour)
{
   static const char *const names[LX_SURF_NTYPE] =
      {"None", "Van der Waals", "Solvent accessible",
       "Connolly (solvent excluded)"};
   static const int values[LX_SURF_NTYPE] =
      {LX_SURF_NONE, LX_SURF_VDW, LX_SURF_SAS, LX_SURF_SES};
   LxDialog *dialog;

   dialog = lx_dialog_new("Surface",
                          "A surface around the atoms shown, which "
                          "the atoms can be seen through");
   lx_dialog_choice(dialog, "Surface:", type, LX_SURF_NTYPE, names,
                    values);
   lx_dialog_entry(dialog, "Probe radius:", probe, LX_SURF_PROBE_LEN,
                   "A");
   lx_dialog_scale(dialog, "Transparency:", clear, 0, 100, "%");
   lx_dialog_toggle(dialog, "All atoms when CA or backbone atoms "
                    "alone are shown", all, -1, -1);
   LxDialogToggleColour(dialog, "Colour by the atoms", byAtom,
                        colour);
   LxDialogOnChange(dialog, surfaceChanged, NULL);
   return(dialog);
}

/************************************************************************/
/*>static void applySurface(int type, double radius, int clear,
                            int all, int byAtom, int colour)
   ------------------------------------------------------------
*//**

   \param[in]     type     The surface (LX_SURF_NONE ...)
   \param[in]     radius   The probe radius (A)
   \param[in]     clear    Transparency (%)
   \param[in]     all      All atoms
   \param[in]     byAtom   Colour by the atoms
   \param[in]     colour   The whole surface's colour otherwise

   Render > Surface's settings: the surface made again if the surface,
   probe radius (for those using it) or All atoms changed (the pointer
   busy meanwhile), and the display redrawn.

-  31.12.26 Original (from LxSurface())   By: CLAUDE
*/
static void applySurface(int type, double radius, int clear, int all,
                         int byAtom, int colour)
{
   if(type != sType || all != sAllAtoms ||
      ((type == LX_SURF_SAS || type == LX_SURF_SES) &&
       radius != sProbe))
   {
      sMade = FALSE;
   }
   sType         = type;
   sProbe        = radius;
   sTransparency = clear;
   sAllAtoms     = all;
   sByAtom       = byAtom;
   sColour       = colour;
   sChanged      = TRUE;
   if(!sMade && sType != LX_SURF_NONE)
   {
      lx_pointer(-1);                   /* busy: Working...            */
      makeSurface();
      lx_pointer(0);
   }
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxSurface(void)
   --------------------
*//**

   Render > Surface: its requester, until OK or Cancel. Apply (and OK)
   takes the surface, probe radius (LX_SURF_PROBE_MIN to
   LX_SURF_PROBE_MAX A, else a message and the requester again),
   transparency, All atoms (sAllAtoms: the surface around the whole
   molecule while Render > Atom Selection or Set Style shows CA, N,
   CA, C or N, CA, C, O atoms alone), Colour by the atoms (sByAtom)
   and Colour (sColour: the whole surface's when Colour by the atoms
   is cleared; only its colours change); the surface is made again if
   the surface, probe radius or All atoms changed (the pointer busy
   meanwhile), and the display redrawn. Not during Move Group or
   Torsion (a message): the Render menu is off then, and a surface
   cannot be switched on or changed. Cancel puts them back as they
   were when it was opened (the surface made again if need be),
   though Apply has been pressed.

-  29.12.26 Original   By: CLAUDE
-  29.12.26 All atoms
-  29.12.26 Colour by the atoms and Colour
-  29.12.26 The requester stays open on Apply
-  31.12.26 Cancel undoes Apply; applySurface()
*/
void LxSurface(void)
{
   char      probe[LX_SURF_PROBE_LEN];
   int       type   = sType,
             clear  = sTransparency,
             all    = sAllAtoms,
             byAtom = sByAtom,
             colour = sColour,
             applied = FALSE,
             ret;
   const int oldType  = sType,             /* for Cancel               */
             oldClear = sTransparency,
             oldAll   = sAllAtoms,
             oldBy    = sByAtom,
             oldColour = sColour;
   const double oldProbe = sProbe;
   double    radius;
   LxDialog *dialog;

   if(DoGroups || DoTorsion)            /* Render is off then too      */
   {
      ReqMessage(DWindow, "Finish Move Group or Torsion first.", 0);
      return;
   }
   snprintf(probe, sizeof(probe), "%.2f", sProbe);
   dialog = surfaceDialog(&type, probe, &clear, &all, &byAtom,
                          &colour);
   do
   {
      ret = lx_dialog_run(dialog, "_OK", "_Apply");
      if(ret != LX_OK && ret != LX_APPLY) break;
      if(sscanf(probe, "%lf", &radius) != 1 ||
         radius < LX_SURF_PROBE_MIN || radius > LX_SURF_PROBE_MAX)
      {
         ReqMessage2(DWindow, "The probe radius must be a number",
                     "from 0.1 to 10 A", 0);
         ret = LX_APPLY;
         continue;
      }
      applySurface(type, radius, clear, all, byAtom, colour);
      applied = TRUE;
   }  while(ret == LX_APPLY);
   lx_dialog_free(dialog);
   if(ret != LX_OK && applied)             /* Cancel: as it was before */
      applySurface(oldType, oldProbe, oldClear, oldAll, oldBy,
                   oldColour);
}

/************************************************************************/
/*>void LxSurfaceGet(LXSURFSET *set)
   ---------------------------------
*//**

   \param[out]    set      Render > Surface's settings, as they are

   For a macro's commands (commands.c): what LxSurfaceSet() is to
   change.

-  31.12.26 Original   By: CLAUDE
*/
void LxSurfaceGet(LXSURFSET *set)
{
   set->type   = sType;
   set->probe  = sProbe;
   set->clear  = sTransparency;
   set->all    = sAllAtoms;
   set->byAtom = sByAtom;
   set->colour = sColour;
}

/************************************************************************/
/*>const char *LxSurfaceSet(const LXSURFSET *set)
   ----------------------------------------------
*//**

   \param[in]     set      Render > Surface's settings: the surface
                           (LX_SURFACE_NONE ...), probe radius (A),
                           transparency (%), All atoms, Colour by the
                           atoms and Colour
   \return                 NULL if done; else what is wrong (nothing
                           changed)

   A macro's SURFACE, PROBE, TRANSPARENCY, SURFACECOLOUR and
   SURFACEALL (commands.c): the requester's Apply (applySurface()),
   its probe radius and transparency checked as it checks them.

-  31.12.26 Original   By: CLAUDE
*/
const char *LxSurfaceSet(const LXSURFSET *set)
{
   if(set->type < LX_SURF_NONE || set->type >= LX_SURF_NTYPE)
      return("not a surface");
   if(set->probe < LX_SURF_PROBE_MIN || set->probe > LX_SURF_PROBE_MAX)
      return("the probe radius must be from 0.1 to 10 A");
   if(set->clear < 0 || set->clear > 100)
      return("the transparency must be from 0 to 100%");
   applySurface(set->type, set->probe, set->clear, set->all,
                set->byAtom, set->colour);
   return(NULL);
}
