/************************************************************************/
/**

   Program:    MoGLi
   \file       glview.c

   \version    V1.2.0
   \date       02.01.27
   \brief      The view with OpenGL, which draws the molecule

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
   The view with OpenGL, which draws the molecule
   (README.linux).

   On the Amiga, MoG turned, moved and zoomed the molecule by changing
   every atom's coordinates (x, y, z: xrotate1() ... zrotate2(),
   translate(), rou2a.c) or scale (h: magnify(), reduce()), and drew it
   by working out each atom's pixel (MakeDispArray()) and drawing each
   bond (DrawIt()), on every frame of a turn.

   In MoGLi those routines call LxGLRotate(), LxGLTranslate() and
   LxGLZoom(), which change only the view: a rotation and translation
   (LxView, 3 x 4) and a zoom (LxZoom), all atoms alike. DrawIt() calls
   LxGLDraw(), which hands OpenGL the bonds (as cylinders), the crosses
   of unbonded atoms and the spheres of Display As, in the atoms'
   coordinates; OpenGL turns, moves, scales, projects, shades and
   depth-cues them (mog_gl.c's shaders).

   The rest of MoGLi (plots, CPK, picking, measuring, Save, Atom
   Selection, Move Group, Torsion) reads the atoms' x, y, z, h and their
   pixels (dispx, dispy) as they are seen. So when a turn, move or zoom
   ends (EndDisplay(), RefreshDisplay(), a menu, a click), LxGLBake()
   gives the atoms the view once, as MoGLi's own routines would have, and
   starts the view again from none; then their pixels (MakeDispArray()).
   While it is going on, the atom labels are put where OpenGL shows
   their atoms (LxGLProject()).

   MoGLi needs OpenGL: without it (GTK's broadway backend, say) it says
   so and stops (lx_open_display()).

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    16.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    01.01.27 LxGLAxis(), LxGLClipped(); Clip to OpenGL
                      By: CLAUDE
-  V1.2.0    02.01.27 Clip takes whole residues away (LxClipped()):
                      their atoms and bonds not drawn or picked, the
                      surface not cut straight   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

int MakeDispArray(void);
int ShowTorAngle(struct RastPort *ras_p);

static double LxView[3][4] = {{1,0,0,0}, {0,1,0,0}, {0,0,1,0}};
static double LxZoom = 1.0;  /* h is LxZoom times smaller              */
static int    LxPending = FALSE;  /* LxView or LxZoom not none         */

static LxGLVertex *Verts = NULL;
static int         NVerts = 0, Cap = 0;
/* An unbonded atom's cross: how many times its 4 pixels across
   (LxGLCrossScale(): a PNG bigger than the window; 28.12.26)
*/
static float       sCross = 1.0f;
/* OpenGL's depths: the view's z from -LX_GL_DEPTH_RANGE to it (A;
   mog_gl.c's LX_GL_DEPTH); a label just in front of its atom; no
   sphere at a click; a pixel near enough a click (30.12.26)
*/
#define LX_GL_DEPTH_RANGE 10000.0
#define LX_LABEL_LIFT     0.05
#define LX_NO_HIT         (-2.0 * LX_GL_DEPTH_RANGE)
#define LX_PICK_NEAR      6

/************************************************************************/
/* Prototypes (30.12.26)
*/
static double atomSphere(int j, float *kind);
static double frontDepth(int j);
static double sphereHit(int j, int mousex, int mousey);

/************************************************************************/
/* Prototypes
*/
static void Turn(double m[3][3]);
static void Rgb(int colour, float c[3]);
static void Vertex(int a, int b, int mid, float dx, float dy,
                   int colour);
static void ballVertices(int j, double radius, float kind);
static void bondVertices(int a, int b, int colour, double radius);
static void bondHalf(int a, int b, int trace);
static void glBonds(void);
static void glBalls(void);
static void glCueRange(void);

/************************************************************************/
/*>void LxGLStart(void)
   --------------------
*//**

   The display is open (OpenDisplay())

-  31.12.26 Original   By: CLAUDE
*/
void LxGLStart(void)
{
   lx_set_view_report(LxGLReport);
}

/************************************************************************/
/*>static void Turn(double m[3][3])
   --------------------------------
*//**

   \param[in]     m        The rotation matrix

   m times the view: the view turned (m 3 x 3) about the centre, as
   MoGLi's coordinates were

-  31.12.26 Original   By: CLAUDE
*/
static void Turn(double m[3][3])
{
   double t[3][4];
   int    r, c, k;
   for(r = 0; r < 3; r++)
      for(c = 0; c < 4; c++)
      {
         t[r][c] = 0.0;
         for(k = 0; k < 3; k++) t[r][c] += m[r][k] * LxView[k][c];
      }
   memcpy(LxView, t, sizeof(t));
   LxPending = TRUE;
}

/************************************************************************/
/*>int LxGLRotate(int axis, REAL s, REAL c)
   ----------------------------------------
*//**

   \param[in]     axis     'x', 'y' or 'z'
   \param[in]     s        The angle's sine
   \param[in]     c        Its cosine
   \return                 Always TRUE

   xrotate1() ... zrotate2(): about axis 'x', 'y' or 'z' by the angle
   whose sine and cosine are s and c, as those turned the coordinates
   (xrotate1(): y' = c y - s z, z' = s y + c z; the 2s: -s). TRUE

-  31.12.26 Original   By: CLAUDE
*/
int LxGLRotate(int axis, REAL s, REAL c)
{
   double m[3][3] = {{1,0,0}, {0,1,0}, {0,0,1}};
   int    i, j;
   switch(axis)
   {
   case 'x': i = 1; j = 2; break;
   case 'y': i = 0; j = 2; break;
   default:  i = 0; j = 1; break;
   }
   m[i][i] = c; m[i][j] = -s;
   m[j][i] = s; m[j][j] = c;
   Turn(m);
   LxCartoonDotsOff();             /* the cartoon's dots go (31.12.26) */
   return(TRUE);
}

/************************************************************************/
/*>int LxGLTranslate(REAL x, REAL y, REAL z)
   -----------------------------------------
*//**

   \param[in]     x        The distance along x
   \param[in]     y        The distance along y
   \param[in]     z        The distance along z
   \return                 Always TRUE

   translate(): moved by x, y, z, as the coordinates were

-  31.12.26 Original   By: CLAUDE
*/
int LxGLTranslate(REAL x, REAL y, REAL z)
{
   LxView[0][3] += x;
   LxView[1][3] += y;
   LxView[2][3] += z;
   LxPending = TRUE;
   LxCartoonDotsOff();             /* the cartoon's dots go (31.12.26) */
   return(TRUE);
}

/************************************************************************/
/*>int LxGLZoom(REAL f)
   --------------------
*//**

   \param[in]     f        The factor
   \return                 Always TRUE

   magnify(), reduce(): f times larger (h divided by f)

-  31.12.26 Original   By: CLAUDE
*/
int LxGLZoom(REAL f)
{
   LxZoom *= f;
   LxPending = TRUE;
   LxCartoonDotsOff();             /* the cartoon's dots go (31.12.26) */
   return(TRUE);
}

/************************************************************************/
/*>REAL LxGLScale(void)
   --------------------
*//**

   \return                 The zoom not yet baked into the atoms

   How many times larger than the atoms' h says (1 once baked): for a
   drag, which moves by the pixel

-  31.12.26 Original   By: CLAUDE
*/
REAL LxGLScale(void)
{
   return(LxZoom);
}

/************************************************************************/
/*>void LxGLCrossScale(double scale)
   ---------------------------------
*//**

   \param[in]     scale    How many times bigger than usual unbonded
                           atoms' crosses are drawn (1 as usual)

-  28.12.26 Original   By: CLAUDE
*/
void LxGLCrossScale(double scale)
{
   sCross = (float)scale;
}

/************************************************************************/
/*>void LxGLBake(void)
   -------------------
*//**

   The view given to the atoms, as MoGLi's own routines would have, and
   started again from none; then their pixels. At the end of a turn, move
   or zoom, before a menu or click

-  31.12.26 Original   By: CLAUDE
*/
void LxGLBake(void)
{
   int j;
   if(LxPending)
   {
      for(j = 0; j < NAtom; j++)
      {
         REAL x = mol[j].x, y = mol[j].y, z = mol[j].z;
         mol[j].x = LxView[0][0]*x + LxView[0][1]*y + LxView[0][2]*z +
                    LxView[0][3];
         mol[j].y = LxView[1][0]*x + LxView[1][1]*y + LxView[1][2]*z +
                    LxView[1][3];
         mol[j].z = LxView[2][0]*x + LxView[2][1]*y + LxView[2][2]*z +
                    LxView[2][3];
         mol[j].h /= LxZoom;
      }
      memset(LxView, 0, sizeof(LxView));
      LxView[0][0] = LxView[1][1] = LxView[2][2] = 1.0;
      LxZoom = 1.0;
      LxPending = FALSE;
   }
   MakeDispArray();
}

/************************************************************************/
/*>void LxGLProject(int j, int *x, int *y)
   ---------------------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \param[out]    x        Its pixel's x in the display
   \param[out]    y        Its pixel's y

   Atom j's pixel as it is shown now (MakeDispArray()'s, in the view)

-  31.12.26 Original   By: CLAUDE
*/
void LxGLProject(int j, int *x, int *y)
{
   REAL vx = mol[j].x, vy = mol[j].y, vz = mol[j].z, h = mol[j].h;
   REAL tx = LxView[0][0]*vx + LxView[0][1]*vy + LxView[0][2]*vz +
             LxView[0][3],
        ty = LxView[1][0]*vx + LxView[1][1]*vy + LxView[1][2]*vz +
             LxView[1][3];
   vx = tx; vy = ty; h /= LxZoom;
   *x = (int)(HalfScrWidth + vx / h);
   *y = (int)(HalfScrHeight - Aspect * (vy / h));
}

/************************************************************************/
/*>void LxGLProjectPoint(const double pos[3], double h, double *x,
                         double *y, double *z)
   ---------------------------------------------------------------
*//**

   \param[in]     pos      A point, as an atom's x, y, z are
   \param[in]     h        The atoms' h
   \param[out]    x        Its pixel as it is shown now, as
                           LxGLProject()'s, not rounded
   \param[out]    y
   \param[out]    z        Its depth, as LxGLDepth()'s

   For the cartoon's points (cartoon.c): where they are on the screen.

-  31.12.26 Original   By: CLAUDE
*/
void LxGLProjectPoint(const double pos[3], double h, double *x,
                      double *y, double *z)
{
   double tx = LxView[0][0] * pos[0] + LxView[0][1] * pos[1] +
               LxView[0][2] * pos[2] + LxView[0][3],
          ty = LxView[1][0] * pos[0] + LxView[1][1] * pos[1] +
               LxView[1][2] * pos[2] + LxView[1][3];

   h /= LxZoom;
   *x = HalfScrWidth + tx / h;
   *y = HalfScrHeight - Aspect * (ty / h);
   *z = LxView[2][0] * pos[0] + LxView[2][1] * pos[1] +
        LxView[2][2] * pos[2] + LxView[2][3];
}

/************************************************************************/
/*>double LxGLDepth(int j)
   -----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 Its depth (z) as it is shown now, in the
                           view: 0 at the display's centre, more
                           nearer

   For the panel's Slab (slab.c): its z once the view is given to the
   atoms (LxGLBake()).

-  29.12.26 Original   By: CLAUDE
*/
double LxGLDepth(int j)
{
   return(LxView[2][0] * mol[j].x + LxView[2][1] * mol[j].y +
          LxView[2][2] * mol[j].z + LxView[2][3]);
}

/************************************************************************/
/*>double LxGLAxis(int j, int axis)
   --------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     axis     LX_CLIP_X (across), LX_CLIP_Y (up) or
                           LX_CLIP_Z (depth)
   \return                 Its place along the axis as it is shown now,
                           in the view: 0 at the display's centre

   For the panel's Clip and Slab (slab.c).

-  01.01.27 Original   By: CLAUDE
*/
double LxGLAxis(int j, int axis)
{
   if(axis < LX_CLIP_X || axis > LX_CLIP_Z) axis = LX_CLIP_Z;
   return(LxView[axis][0] * mol[j].x + LxView[axis][1] * mol[j].y +
          LxView[axis][2] * mol[j].z + LxView[axis][3]);
}

/************************************************************************/
/*>int LxGLClipped(double x, double y)
   -----------------------------------
*//**

   \param[in]     x        A pixel in the display (a click's)
   \param[in]     y
   \return                 TRUE if Clip cuts it away (nothing is drawn
                           there), as the shaders do (mog_gl.c)

   Unused since Clip takes whole residues away (02.01.27): to be
   purged.

-  01.01.27 Original   By: CLAUDE
*/
int LxGLClipped(double x, double y)
{
   double h     = (NAtom > 0) ? mol[0].h / LxZoom : 1.0 / LxZoom,
          width = LxClipWidth(LX_CLIP_X),
          high  = LxClipWidth(LX_CLIP_Y);

   return((width > 0.0 && fabs((x - HalfScrWidth) * h) > width) ||
          (high > 0.0 &&
           fabs((HalfScrHeight - y) * h / Aspect) > high));
}

/* ----------------------------------------------------------------    */
/* The scene: what DrawIt() draws                                      */
/* ----------------------------------------------------------------    */
/************************************************************************/
/*>static void Rgb(int colour, float c[3])
   ---------------------------------------
*//**

   \param[in]     colour   A colour (LX_RGB | 0xRRGGBB, or a standard
                           colour)
   \param[out]    c        Its red, green and blue (0.0 to 1.0)

   A colour as OpenGL takes it.

-  31.12.26 Original   By: CLAUDE
*/
static void Rgb(int colour, float c[3])
{
   unsigned long v = lx_rgb(colour);
   c[0] = (float)((v >> 16) & 0xFF) / 255.0f;
   c[1] = (float)((v >> 8) & 0xFF) / 255.0f;
   c[2] = (float)(v & 0xFF) / 255.0f;
}

/* What Vertex() makes: a line's (LX_GL_LINE), a sphere's
   (LX_GL_SPHERE, ballVertices(): off in A) or a cylinder's
   (LX_GL_CYLINDER, bondVertices()), and the cylinder's radius (A)
*/
#define LX_GL_LINE     0.0f
#define LX_GL_SPHERE   1.0f
#define LX_GL_CYLINDER 2.0f
#define LX_GL_CAP      3.0f   /* a sphere, unless under 3 pixels       */
static float sKind   = LX_GL_LINE,
             sRadius = 0.0f;

/************************************************************************/
/*>static void Vertex(int a, int b, int mid, float dx, float dy,
                      int colour)
   -------------------------------------------------------------
*//**

   \param[in]     a        The atom's index in mol[]
   \param[in]     b        The other atom of a bond (for mid)
   \param[in]     mid      Flag: the vertex is at the middle of the bond
                           a to b
   \param[in]     dx       The vertex's offset in x (pixels)
   \param[in]     dy       Its offset in y
   \param[in]     colour   The colour

   One vertex: atom a (or the middle of a and b), off pixels away; in
   colour (darker, LxCue(), if a is behind)

-  31.12.26 Original   By: CLAUDE
*/
static void Vertex(int a, int b, int mid, float dx, float dy, int colour)
{
   LxGLVertex *v;
   if(NVerts == Cap)
   {
      Cap   = Cap ? 2 * Cap : 1024;
      Verts = realloc(Verts, (size_t)Cap * sizeof(LxGLVertex));
      if(!Verts)
      {
         Cap = NVerts = 0;
         return;
      }
   }
   v = &Verts[NVerts++];
   v->a[0] = (float)mol[a].x; v->a[1] = (float)mol[a].y;
   v->a[2] = (float)mol[a].z; v->ha   = (float)mol[a].h;
   v->b[0] = (float)mol[b].x; v->b[1] = (float)mol[b].y;
   v->b[2] = (float)mol[b].z; v->hb   = (float)mol[b].h;
   v->mid    = mid ? 1.0f : 0.0f;
   v->off[0] = dx;
   v->off[1] = dy;
   v->ball   = sKind;
   v->radius = sRadius;
   Rgb(LxCue(colour, FALSE), v->col);
   Rgb(LxCue(colour, TRUE),  v->dim);
}

/************************************************************************/
/*>static void ballVertices(int j, double radius, float kind)
   ----------------------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     radius   Its sphere's radius (A)
   \param[in]     kind     LX_GL_SPHERE, or LX_GL_CAP: a bonds' joint,
                           not drawn under 3 pixels across

   Atom j's sphere (Display As > Ball and Stick or CPK, or a joint)
   for OpenGL: the square around it, as two triangles; the fragment
   shader keeps its circle, shaded, at the depth of the sphere's
   surface (mog_gl.c).

-  27.12.26 Original   By: CLAUDE
-  27.12.26 The radius from LxBallRadius()
-  27.12.26 A square, shaded by OpenGL, in place of a flat disc
-  27.12.26 radius and kind given: joints too
*/
static void ballVertices(int j, double radius, float kind)
{
   static const float corner[6][2] = {{-1,-1}, {1,-1}, {1,1},
                                      {-1,-1}, {1,1},  {-1,1}};
   int   k,
         colour = LxBallColour(j);
   float r      = (float)radius;

   sKind = kind;
   for(k = 0; k < 6; k++)
   {
      Vertex(j, j, 0, r * corner[k][0], r * corner[k][1], colour);
   }
   sKind = LX_GL_LINE;
}

/************************************************************************/
/*>static void bondVertices(int a, int b, int colour, double radius)
   --------------------------------------------------
*//**

   \param[in]     a        The bond's atom whose half this is
   \param[in]     b        Its other atom
   \param[in]     colour   The half's colour
   \param[in]     radius   The cylinder's radius (A)

   The half of the bond a-b nearer a for OpenGL, a cylinder: the
   rectangle from a to the bond's middle, as two triangles, as wide as
   the cylinder, but never less than a pixel
   (mog_gl.c's vertex shader), shaded and at the depth of its surface
   by the fragment shader.

-  27.12.26 Original   By: CLAUDE
-  29.12.26 The radius given
*/
static void bondVertices(int a, int b, int colour, double radius)
{
   static const float corner[6][2] = {{0,-1}, {1,-1}, {1,1},
                                      {0,-1}, {1,1},  {0,1}};
   int k;

   sKind   = LX_GL_CYLINDER;
   sRadius = (float)radius;
   for(k = 0; k < 6; k++)
   {
      Vertex(a, b, 0, corner[k][0], corner[k][1], colour);
   }
   sKind   = LX_GL_LINE;
   sRadius = 0.0f;
}

/************************************************************************/
/*>static void bondHalf(int a, int b, int trace)
   ---------------------------------------------
*//**

   \param[in]     a        The atom whose half of the bond a-b this is
   \param[in]     b        Its other atom
   \param[in]     trace    TRUE if a-b joins CAs in a CA trace

   The half of bond a-b nearer a, in a's colour (or its group's: Move
   Group, Torsion), unless a is drawn as CPK: its sphere hides it. Its
   radius is a's (LxStickRadius()), or a CA backbone's in a CA trace.

-  27.12.26 Original (from glBonds())   By: CLAUDE
-  29.12.26 The radius by the atom, or a CA trace's
*/
static void bondHalf(int a, int b, int trace)
{
   if(LxAtomStyle(a) == LX_CPK) return;
   bondVertices(a, b, (DoGroups || DoTorsion)
                         ? LxGroupColour(mol[a].group) : mol[a].atcol,
                trace ? gStickRadius[LX_STICK_TRACE]
                      : LxStickRadius(a));
}

/************************************************************************/
/*>static void glBonds(void)
   -------------------------
*//**

   The bonds (Wireframe and Ball and Stick), as cylinders, each in two
   halves, each its atom's colour (or its group's: Move Group,
   Torsion); none to a hidden atom (Atom Selection, Waters, Set
   Style), nor to one in a residue Clip takes away. A CPK atom's half
   is inside its sphere, so left out. Then Set Style's CA traces: each
   CA joined to the next, the same way.

-  27.12.26 Original (the bonds of LxGLDraw(), as lines)   By: CLAUDE
-  27.12.26 Each half by its atom's style; the CA traces
-  29.12.26 The CA traces a CA backbone's radius
-  02.01.27 None in a residue Clip takes away (LxClipped())
            By: CLAUDE
*/
static void glBonds(void)
{
   int j, k, i;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j) || LxIsCartoon(j)) continue;  /* cartoon: 31.12.26 */
      if(LxClipped(j)) continue;                  /* Clip: 02.01.27    */
      if((i = LxTraceNext(j)) >= 0 && !LxIsCartoon(i) && !LxClipped(i))
      {
         bondHalf(j, i, TRUE);
         bondHalf(i, j, TRUE);
      }
      if(mol[j].unlinked) continue;
      for(k = 0; k < MAXLINK && mol[j].link[k] != 0; k++)
      {
         i = j + mol[j].link[k];
         if(LX_HIDE(i) || LxIsCartoon(i) || LxClipped(i)) continue;
         bondHalf(j, i, FALSE);
         bondHalf(i, j, FALSE);
      }
   }
}

/************************************************************************/
/*>static void glBalls(void)
   -------------------------
*//**

   The spheres of the atoms shown (not hidden by Atom Selection,
   Waters or Set Style, nor in a residue Clip takes away) that are
   Ball and Stick or CPK, after the
   bonds (OpenGL's depth buffer puts the nearer over the further).
   Where the bonds are thicker than that (or Wireframe has no
   spheres), each bonded atom gets a joint: a sphere of the bonds'
   radius, rounding off where they meet (none if too small to see).

-  27.12.26 Original   By: CLAUDE
-  27.12.26 CPK too
-  27.12.26 Not sorted: the depth buffer does it
-  27.12.26 Joints, for thick bonds
-  27.12.26 By each atom's style (Set Style)
-  29.12.26 The joint by the atom's bonds' radius
-  02.01.27 None in a residue Clip takes away   By: CLAUDE
*/
static void glBalls(void)
{
   int    j;
   float  kind;
   double radius;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j) || LxIsCartoon(j)) continue;  /* cartoon: 31.12.26 */
      if(LxClipped(j)) continue;                  /* Clip: 02.01.27    */
      if((radius = atomSphere(j, &kind)) > 0.0)
         ballVertices(j, radius, kind);
   }
}

/************************************************************************/
/*>static double atomSphere(int j, float *kind)
   --------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[out]    kind     Its sphere's kind: LX_GL_SPHERE (Ball and
                           Stick, CPK) or LX_GL_CAP (a joint)
   \return                 The radius (A) of the sphere glBalls()
                           draws for it; 0 if none

   Its ball (none in Wireframe), unless its bonds are thicker: then
   they meet in a joint of their radius.

-  30.12.26 Original (from glBalls())   By: CLAUDE
*/
static double atomSphere(int j, float *kind)
{
   double ball, stick;

   stick = LxStickRadius(j);
   ball  = (LxAtomStyle(j) == LX_WIREFRAME) ? 0.0 : LxBallRadius(j);
   *kind = LX_GL_SPHERE;
   if(ball > 0.0 && ball >= stick) return(ball);
   if(stick > 0.0 && !mol[j].unlinked)
   {
      *kind = LX_GL_CAP;
      return(stick);
   }
   return(ball > 0.0 ? ball : 0.0);
}

/************************************************************************/
/*>double LxGLAtomRadius(int j)
   ----------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The radius (A) of its sphere as drawn (or
                           its joint's); 0 if it has none, or is hidden

-  30.12.26 Original   By: CLAUDE
*/
double LxGLAtomRadius(int j)
{
   float kind;

   return(LX_HIDE(j) ? 0.0 : atomSphere(j, &kind));
}

/************************************************************************/
/*>static double frontDepth(int j)
   -------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The depth (z in the view, A, more nearer)
                           of the front of its sphere, or of its bonds
                           (if thicker), as drawn; no nearer than the
                           slab's front, if there is one

-  30.12.26 Original   By: CLAUDE
*/
static double frontDepth(int j)
{
   double radius = LxGLAtomRadius(j),
          stick  = LX_HIDE(j) ? 0.0 : LxStickRadius(j),
          front,
          slab   = LxSlabDepth();

   front = LxGLDepth(j) + (radius > stick ? radius : stick) +
           LxCartoonExtent(j);            /* on the cartoon (31.12.26) */
   if(slab > 0.0 && front > slab) front = slab;
   return(front);
}

/************************************************************************/
/*>double LxGLLabelDepth(int j)
   ----------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The depth, as OpenGL's (0 the nearest, 1
                           the farthest: mog_gl.c's shaders'), that
                           its label is anchored at; -1 (no anchor:
                           never hidden) if Display > Labels > Style
                           says not to hide them (gLabelHide)

   Just in front of its sphere (or its bonds): its label is shown
   whole if nothing drawn at the atom's pixel is nearer (its own
   sphere is not), and not at all if something is: a sphere or bond
   in front of it (LxTextAnchor()).

-  30.12.26 Original   By: CLAUDE
*/
double LxGLLabelDepth(int j)
{
   if(!gLabelHide) return(-1.0);
   return(0.5 - (frontDepth(j) + LX_LABEL_LIFT) /
                (2.0 * LX_GL_DEPTH_RANGE));
}

/************************************************************************/
/*>static double sphereHit(int j, int mousex, int mousey)
   ------------------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[]), shown
   \param[in]     mousex   A click's pixel
   \param[in]     mousey
   \return                 The depth (z in the view, A, more nearer)
                           of its sphere's surface at the click; less
                           than -LX_GL_DEPTH_RANGE if the click is not
                           on its sphere (or it has none)

   The sphere as the vertex shader draws it (mog_gl.c): around the
   middle of the atom's pixel, aspect times as tall as wide.

-  30.12.26 Original   By: CLAUDE
*/
static double sphereHit(int j, int mousex, int mousey)
{
   double radius = LxGLAtomRadius(j), across, up, scale, r2,
          front, slab = LxSlabDepth();
   int    x, y;

   if(radius <= 0.0) return(LX_NO_HIT);
   LxGLProject(j, &x, &y);
   scale  = radius * LxZoom / mol[j].h;        /* pixels               */
   across = (mousex - x) / scale;
   up     = (mousey - y) / (scale * Aspect);
   if((r2 = across * across + up * up) > 1.0) return(LX_NO_HIT);
   front = LxGLDepth(j) + radius * sqrt(1.0 - r2);
   if(slab > 0.0 && front > slab) front = slab;
   return(front);
}

/************************************************************************/
/*>int LxGLPick(int mousex, int mousey)
   ------------------------------------
*//**

   \param[in]     mousex   A click's pixel in the display
   \param[in]     mousey
   \return                 The atom clicked (index into mol[]); -1 if
                           none

   The atom seen at the click: of the atoms shown (not hidden, nor
   outside the slab) whose sphere the click is on, or whose pixel is
   within 5 pixels of it, the nearest (the front of its sphere, or its
   surface at the click); so that an atom behind another's sphere
   cannot be clicked. If the click is on no sphere, the atom within 5
   pixels whose pixel is nearest the click (of two as near, the first,
   as PickAtom() found it), so that a click on one of the cartoon's
   dots (cartoon.c) picks its CA however close another is.

-  30.12.26 Original   By: CLAUDE
-  31.12.26 With no sphere clicked, the nearest pixel's atom, not the
            first within 5 pixels
-  01.01.27 None where Clip cuts the display away   By: CLAUDE
-  02.01.27 Clip takes residues away (LX_UNSEEN()), not the display
            where it cuts   By: CLAUDE
*/
int LxGLPick(int mousex, int mousey)
{
   int    j, x, y, best = -1, near = -1, onSphere = FALSE, distance,
          nearDistance = 0;
   double depth, bestDepth = LX_NO_HIT;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_UNSEEN(j)) continue;                 /* hidden, or slabbed */
      LxGLProject(j, &x, &y);
      if((depth = sphereHit(j, mousex, mousey)) > LX_NO_HIT)
      {
         onSphere = TRUE;
      }
      else if(abs(x - mousex) < LX_PICK_NEAR &&
              abs(y - mousey) < LX_PICK_NEAR)
      {
         depth    = frontDepth(j);
         distance = (x - mousex) * (x - mousex) +
                    (y - mousey) * (y - mousey);
         if(near < 0 || distance < nearDistance)
         {
            near         = j;
            nearDistance = distance;
         }
      }
      else continue;
      if(best < 0 || depth > bestDepth)
      {
         best      = j;
         bestDepth = depth;
      }
   }
   return(onSphere ? best : near);
}

/************************************************************************/
/*>static void glCueRange(void)
   ----------------------------
*//**

   For Gradual dimming: the depths, in the view as it is now, of the
   nearest and farthest atoms shown, to OpenGL (lx_gl_depth_cue()).

-  27.12.26 Original   By: CLAUDE
*/
static void glCueRange(void)
{
   int    j, first = TRUE;
   double z, zNear = 0.0, zFar = 0.0;

   for(j = 0; j < NAtom && gGradualDim; j++)
   {
      if(LX_HIDE(j)) continue;
      z = LxView[2][0] * mol[j].x + LxView[2][1] * mol[j].y +
          LxView[2][2] * mol[j].z + LxView[2][3];
      if(first || z > zNear) zNear = z;
      if(first || z < zFar)  zFar  = z;
      first = FALSE;
   }
   lx_gl_depth_cue(gGradualDim && DepthCueFlag, zNear, zFar);
}

/************************************************************************/
/*>int LxGLDraw(struct RastPort *ras_p)
   ------------------------------------
*//**

   \param[in]     ras_p    The RastPort (unused: the GL area is drawn)
   \return                 Always TRUE

   DrawIt(): a cross (lines) for each unbonded atom, the bonds as
   cylinders (glBonds()) and the spheres of Display As (glBalls());
   hidden atoms (Atom Selection) and residues Clip takes away left
   out; Render > Surface's triangles
   (LxSurfaceScene()). TRUE 27.12.26 The bonds cylinders, not lines (By:
   CLAUDE) 29.12.26 Render > Surface (By: CLAUDE)

-  27.12.26 Original   By: CLAUDE
-  02.01.27 None of a residue Clip takes away; the surface not cut
            straight (lx_gl_clip() unused)   By: CLAUDE
*/
int LxGLDraw(struct RastPort *ras_p)
{
   int groups = DoGroups || DoTorsion, j, c, lines;
   NVerts = 0;
   for(j = 0; j < NAtom; j++)
   {
      c = groups ? LxGroupColour(mol[j].group) : mol[j].atcol;
      if(mol[j].unlinked)
      {
         if(LX_HIDE(j) || LxIsCartoon(j) || LxClipped(j)) continue;
         Vertex(j, j, 0, -2.0f * sCross, -2.0f * sCross, c);
         Vertex(j, j, 0,  2.0f * sCross,  2.0f * sCross, c);
         Vertex(j, j, 0, -2.0f * sCross,  2.0f * sCross, c);
         Vertex(j, j, 0,  2.0f * sCross, -2.0f * sCross, c);
      }
   }
   lines = NVerts;
   glBonds();                    /* cylinders                          */
   glBalls();                    /* Display As's spheres; joints       */
   glCueRange();                 /* Gradual dimming                    */
   LxCartoonScene();             /* Display As > Cartoon (31.12.26)    */
   LxSurfaceScene();             /* Render > Surface (29.12.26)        */
   lx_gl_slab(LxSlabDepth());    /* the panel's Slab (29.12.26)        */
   LxLightingApply();            /* Spacefill Style (29.12.26)         */
   lx_gl_scene(Verts, NVerts, lines, lx_rgb(LxBackground));
   LxModifyMenus();              /* Move Group, Torsion (31.12.26)     */
   lx_gl_view((const double (*)[4])LxView, LxZoom, HalfScrWidth,
              HalfScrHeight, Aspect);
   if(DoTorsion) ShowTorAngle(ras_p);
   return(TRUE);
}

/************************************************************************/
/*>void LxGLReport(void)
   ---------------------
*//**

   For test scripts (MOG_GTK_SCRIPT's "view"): each atom as seen, its
   coordinates, h and pixel (the view given to the atoms first)

-  31.12.26 Original   By: CLAUDE
*/
void LxGLReport(void)
{
   int j;
   LxGLBake();
   printf("VIEW: OpenGL, %d atoms\n", NAtom);
   for(j = 0; j < NAtom; j++)
      printf("VIEW: %d %.4f %.4f %.4f %.6f %d %d\n", j, mol[j].x,
             mol[j].y, mol[j].z, mol[j].h, mol[j].dispx, mol[j].dispy);
   fflush(stdout);
}
