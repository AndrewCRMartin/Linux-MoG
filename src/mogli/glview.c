/*************************************************************************

   glview.c: the view with OpenGL (the GTK build only; README.linux).

   MoGLi turned, moved and zoomed the molecule by changing every atom's
   coordinates (x, y, z: xrotate1() ... zrotate2(), translate(), rou2a.c)
   or scale (h: magnify(), reduce()), and drew it by working out each
   atom's pixel (MakeDispArray()) and drawing each bond (DrawIt()), all
   in MoGLi, on every frame of a turn.

   With an OpenGL display (lx_gl()) those routines call LxGLRotate(),
   LxGLTranslate() and LxGLZoom() instead, which change only the view: a
   rotation and translation (LxView, 3 x 4) and a zoom (LxZoom), all
   atoms alike. DrawIt() calls LxGLDraw(), which hands OpenGL the bonds
   and crosses, as DrawIt() would draw them, in the atoms' coordinates;
   OpenGL turns, moves, scales, projects and depth-cues them (mog_gl.c's
   vertex shader).

   The rest of MoGLi (plots, CPK, picking, measuring, Save, Atom
   Selection, Move Group, Torsion) reads the atoms' x, y, z, h and their
   pixels (dispx, dispy) as they are seen. So when a turn, move or zoom
   ends (EndDisplay(), RefreshDisplay(), a menu, a click), LxGLBake()
   gives the atoms the view once, as MoGLi's own routines would have, and
   starts the view again from none; then their pixels (MakeDispArray()).
   While it is going on, the atom labels are put where OpenGL shows
   their atoms (LxGLProject()).

   Without OpenGL (GTK's broadway backend, MOG_GL=0) all of this does
   nothing, and MoGLi draws as before.

*************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

int MakeDispArray(void);
int ShowTorAngle(struct RastPort *ras_p);

int LxGL = FALSE;                           /* the display is OpenGL     */

static double LxView[3][4] = {{1,0,0,0}, {0,1,0,0}, {0,0,1,0}};
static double LxZoom = 1.0;                 /* h is LxZoom times smaller */
static int    LxPending = FALSE;            /* LxView or LxZoom not none */

static LxGLVertex *Verts = NULL;
static int         NVerts = 0, Cap = 0;

/* With an OpenGL display (OpenDisplay()) */
void LxGLStart(void)
{
   LxGL = lx_gl();
   lx_set_view_report(LxGLReport);
}

/* m times the view: the view turned (m 3 x 3) about the centre, as MoGLi's
   coordinates were */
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

/* xrotate1() ... zrotate2(): about axis 'x', 'y' or 'z' by the angle
   whose sine and cosine are s and c, as those turned the coordinates
   (xrotate1(): y' = c y - s z, z' = s y + c z; the 2s: -s). TRUE if
   done (OpenGL) */
int LxGLRotate(int axis, REAL s, REAL c)
{
   double m[3][3] = {{1,0,0}, {0,1,0}, {0,0,1}};
   int    i, j;
   if(!LxGL) return(FALSE);
   switch(axis)
   {
   case 'x': i = 1; j = 2; break;
   case 'y': i = 0; j = 2; break;
   default:  i = 0; j = 1; break;
   }
   m[i][i] = c; m[i][j] = -s;
   m[j][i] = s; m[j][j] = c;
   Turn(m);
   return(TRUE);
}

/* translate(): moved by x, y, z, as the coordinates were */
int LxGLTranslate(REAL x, REAL y, REAL z)
{
   if(!LxGL) return(FALSE);
   LxView[0][3] += x;
   LxView[1][3] += y;
   LxView[2][3] += z;
   LxPending = TRUE;
   return(TRUE);
}

/* magnify(), reduce(): f times larger (h divided by f) */
int LxGLZoom(REAL f)
{
   if(!LxGL) return(FALSE);
   LxZoom *= f;
   LxPending = TRUE;
   return(TRUE);
}

/* How many times larger than the atoms' h says (1 once baked): for a
   drag, which moves by the pixel */
REAL LxGLScale(void)
{
   return(LxGL ? LxZoom : 1.0);
}

/* The view given to the atoms, as MoGLi's own routines would have, and
   started again from none; then their pixels. At the end of a turn,
   move or zoom, before a menu or click */
void LxGLBake(void)
{
   int j;
   if(!LxGL) return;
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

/* Atom j's pixel as it is shown now (MakeDispArray()'s, in the view) */
void LxGLProject(int j, int *x, int *y)
{
   REAL vx = mol[j].x, vy = mol[j].y, vz = mol[j].z, h = mol[j].h;
   if(LxGL)
   {
      REAL tx = LxView[0][0]*vx + LxView[0][1]*vy + LxView[0][2]*vz +
                LxView[0][3],
           ty = LxView[1][0]*vx + LxView[1][1]*vy + LxView[1][2]*vz +
                LxView[1][3];
      vx = tx; vy = ty; h /= LxZoom;
   }
   *x = (int)(HalfScrWidth + vx / h);
   *y = (int)(HalfScrHeight - Aspect * (vy / h));
}

/* ---------------------------------------------------------------- */
/* The scene: what DrawIt() draws                                   */
/* ---------------------------------------------------------------- */
static void Rgb(int colour, float c[3])
{
   unsigned long v = lx_rgb(colour);
   c[0] = (float)((v >> 16) & 0xFF) / 255.0f;
   c[1] = (float)((v >> 8) & 0xFF) / 255.0f;
   c[2] = (float)(v & 0xFF) / 255.0f;
}

/* Vertex() makes a sphere's vertices (ballVertices()): off in A */
static int sBall = FALSE;

/* One vertex: atom a (or the middle of a and b), off pixels away; in
   colour (darker, LxCue(), if a is behind) */
static void Vertex(int a, int b, int mid, float dx, float dy, int colour)
{
   LxGLVertex *v;
   if(NVerts == Cap)
   {
      Cap   = Cap ? 2 * Cap : 1024;
      Verts = realloc(Verts, (size_t)Cap * sizeof(LxGLVertex));
      if(!Verts) { Cap = NVerts = 0; return; }
   }
   v = &Verts[NVerts++];
   v->a[0] = (float)mol[a].x; v->a[1] = (float)mol[a].y;
   v->a[2] = (float)mol[a].z; v->ha   = (float)mol[a].h;
   v->b[0] = (float)mol[b].x; v->b[1] = (float)mol[b].y;
   v->b[2] = (float)mol[b].z; v->hb   = (float)mol[b].h;
   v->mid    = mid ? 1.0f : 0.0f;
   v->off[0] = dx;
   v->off[1] = dy;
   v->ball   = sBall ? 1.0f : 0.0f;
   Rgb(LxCue(colour, FALSE), v->col);
   Rgb(LxCue(colour, TRUE),  v->dim);
}

/************************************************************************/
/*>static void ballVertices(int j)
   -------------------------------
*//**

   \param[in]     j        An atom (index into mol[])

   Atom j's sphere (Display As > Ball and Stick) for OpenGL: a disc of
   radius LX_BALL_RADIUS (A), as LX_BALL_SIDES triangles from its
   centre; OpenGL scales it as the atom is (mog_gl.c).

-  27.12.26 Original   By: CLAUDE
*/
#define LX_BALL_SIDES 16
static void ballVertices(int j)
{
   int    k,
          e,
          colour = LxBallColour(j);
   double step   = 2.0 * 3.14159265358979 / LX_BALL_SIDES;

   sBall = TRUE;
   for(k = 0; k < LX_BALL_SIDES; k++)
   {
      Vertex(j, j, 0, 0.0f, 0.0f, colour);
      for(e = k; e <= k + 1; e++)
      {
         Vertex(j, j, 0, (float)(LX_BALL_RADIUS * cos(e * step)),
                         (float)(LX_BALL_RADIUS * sin(e * step)),
                colour);
      }
   }
   sBall = FALSE;
}

/************************************************************************/
/*>static void glBalls(void)
   -------------------------
*//**

   With Display As > Ball and Stick chosen, the spheres of the atoms
   shown, back to front (LxBallOrder()), after the bonds.

-  27.12.26 Original   By: CLAUDE
*/
static void glBalls(void)
{
   int *order,
       n,
       i;

   if(!gBallStick) return;

   n = LxBallOrder(&order);
   for(i = 0; i < n; i++)
   {
      ballVertices(order[i]);
   }
   free(order);
}

/* DrawIt() with OpenGL: the bonds in halves, each its atom's colour (or
   its group's: Move Group, Torsion), and a cross for each unbonded
   atom, as DrawIt() draws them; hidden atoms (Atom Selection) left
   out. TRUE if done (OpenGL) */
int LxGLDraw(struct RastPort *ras_p)
{
   int groups = DoGroups || DoTorsion, j, k, i, c, lines;
   if(!LxGL) return(FALSE);
   NVerts = 0;
   for(j = 0; j < NAtom; j++)
   {
      c = groups ? LxGroupColour(mol[j].group) : mol[j].atcol;
      if(mol[j].unlinked)
      {
         if(LX_HIDE(j)) continue;
         Vertex(j, j, 0, -2.0f, -2.0f, c);
         Vertex(j, j, 0,  2.0f,  2.0f, c);
         Vertex(j, j, 0, -2.0f,  2.0f, c);
         Vertex(j, j, 0,  2.0f, -2.0f, c);
         continue;
      }
      for(k = 0; k < MAXLINK && mol[j].link[k] != 0; k++)
      {
         i = j + mol[j].link[k];
         if(LX_HIDE(j) || LX_HIDE(i)) continue;
         Vertex(j, i, 0, 0.0f, 0.0f, c);
         Vertex(j, i, 1, 0.0f, 0.0f, c);
         c = groups ? LxGroupColour(mol[i].group) : mol[i].atcol;
         Vertex(i, j, 1, 0.0f, 0.0f, c);
         Vertex(i, j, 0, 0.0f, 0.0f, c);
         c = groups ? LxGroupColour(mol[j].group) : mol[j].atcol;
      }
   }
   lines = NVerts;
   glBalls();                    /* Display As > Ball and Stick */
   lx_gl_scene(Verts, NVerts, lines, lx_rgb(LxBackground));
   lx_gl_view((const double (*)[4])LxView, LxZoom, HalfScrWidth,
              HalfScrHeight, Aspect);
   if(DoTorsion) ShowTorAngle(ras_p);
   return(TRUE);
}

/* For test scripts (MOG_GTK_SCRIPT's "view"): each atom as seen, its
   coordinates, h and pixel (the view given to the atoms first) */
void LxGLReport(void)
{
   int j;
   LxGLBake();
   if(!LxGL) MakeDispArray();
   printf("VIEW: %s, %d atoms\n", LxGL ? "OpenGL" : "software", NAtom);
   for(j = 0; j < NAtom; j++)
      printf("VIEW: %d %.4f %.4f %.4f %.6f %d %d\n", j, mol[j].x, mol[j].y,
             mol[j].z, mol[j].h, mol[j].dispx, mol[j].dispy);
   fflush(stdout);
}
