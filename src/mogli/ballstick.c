/************************************************************************/
/**

   Program:    MoGLi
   \file       ballstick.c

   \version    V1.0.0
   \date       27.12.26
   \brief      Display > Display As: Ball and Stick or Wireframe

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
   Display > Display As > Ball and Stick draws a small sphere (a disc,
   radius LX_BALL_RADIUS, 0.2A) at each atom shown, over the bonds;
   Display > Display As > Wireframe goes back to the bonds alone (as
   MoGLi starts). The spheres are drawn back to front, so nearer ones
   cover those behind them, each in its atom's colour (or its group's:
   Move Group, Torsion), darker if behind (depth cueing), as the bonds
   are. DrawIt() draws them with LxDrawBalls(); with OpenGL, LxGLDraw()
   hands them to OpenGL (glview.c), in the order LxBallOrder() gives.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    27.12.26 Original

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/

/************************************************************************/
/* Globals
*/
int gBallStick = FALSE;        /* Display As > Ball and Stick chosen */

/************************************************************************/
/* Prototypes
*/
int RefreshDisplay(int flag);

/************************************************************************/
/*>static int compareDepth(const void *p, const void *q)
   -----------------------------------------------------
*//**

   \param[in]     p        An atom's index into mol[]
   \param[in]     q        Another's
   \return                 <0 if p's atom is further back than q's, >0
                           if nearer, 0 if level (by index then)

   For qsort(): orders atoms back to front, by z.

-  27.12.26 Original   By: CLAUDE
*/
static int compareDepth(const void *p, const void *q)
{
   int a = *(const int *)p,
       b = *(const int *)q;

   if(mol[a].z < mol[b].z) return(-1);
   if(mol[a].z > mol[b].z) return(1);
   return(a - b);
}

/************************************************************************/
/*>int LxBallOrder(int **order)
   ----------------------------
*//**

   \param[out]    order    The atoms to draw spheres for, back to
                           front (indices into mol[]; NULL if none):
                           malloc()ed, for the caller to free()
   \return                 How many there are

   The atoms shown (not hidden by Atom Selection or Waters), furthest
   back first, so that nearer spheres are drawn over those behind.

-  27.12.26 Original   By: CLAUDE
*/
int LxBallOrder(int **order)
{
   int j,
       n = 0;

   *order = NULL;
   if(NAtom <= 0) return(0);
   if((*order = (int *)malloc((size_t)NAtom * sizeof(int))) == NULL)
      return(0);

   for(j = 0; j < NAtom; j++)
   {
      if(!LX_HIDE(j)) (*order)[n++] = j;
   }
   qsort(*order, (size_t)n, sizeof(int), compareDepth);
   return(n);
}

/************************************************************************/
/*>int LxBallColour(int j)
   -----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The colour of its sphere

   Atom j's colour, or its group's in Move Group and Torsion, as its
   bonds are coloured (DrawIt()).

-  27.12.26 Original   By: CLAUDE
*/
int LxBallColour(int j)
{
   if(DoGroups || DoTorsion) return(LxGroupColour(mol[j].group));
   return(mol[j].atcol);
}

/************************************************************************/
/*>static void drawBall(struct RastPort *rp, int j)
   ------------------------------------------------
*//**

   \param[in]     rp       Where to draw
   \param[in]     j        The atom (index into mol[])

   Draws atom j's sphere, a filled disc LX_BALL_RADIUS across at its
   pixel (dispx, dispy) and at least a pixel, row by row.

-  27.12.26 Original   By: CLAUDE
*/
static void drawBall(struct RastPort *rp, int j)
{
   double rx = LX_BALL_RADIUS / mol[j].h,
          ry,
          f;
   int    dy,
          rows,
          half;

   if(rx < 1.0) rx = 1.0;
   ry   = rx * Aspect;
   rows = (int)ry;

   SetAPen(rp, LxCue(LxBallColour(j), mol[j].z < 0.0));
   for(dy = -rows; dy <= rows; dy++)
   {
      /* (to the rows' edges, so no lone pixel at top and bottom) */
      f    = 1.0 - ((double)dy * dy) / ((ry + 0.5) * (ry + 0.5));
      half = (int)(rx * sqrt(f) + 0.5);
      RectFill(rp, mol[j].dispx - half, mol[j].dispy + dy,
                   mol[j].dispx + half, mol[j].dispy + dy);
   }
}

/************************************************************************/
/*>void LxDrawBalls(struct RastPort *rp)
   -------------------------------------
*//**

   \param[in]     rp       Where to draw

   With Display As > Ball and Stick chosen, draws a sphere on each atom
   shown, back to front (DrawIt(), after the bonds).

-  27.12.26 Original   By: CLAUDE
*/
void LxDrawBalls(struct RastPort *rp)
{
   int *order,
       n,
       i;

   if(!gBallStick) return;

   n = LxBallOrder(&order);
   for(i = 0; i < n; i++)
   {
      drawBall(rp, order[i]);
   }
   free(order);
}

/************************************************************************/
/*>void LxBallAndStick(void)
   -------------------------
*//**

   Display > Display As > Ball and Stick: a sphere on each atom from now
   on.

-  27.12.26 Original   By: CLAUDE
*/
void LxBallAndStick(void)
{
   gBallStick = TRUE;
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxWireframe(void)
   ----------------------
*//**

   Display > Display As > Wireframe: the bonds alone again, the view as
   it is.

-  27.12.26 Original   By: CLAUDE
*/
void LxWireframe(void)
{
   gBallStick = FALSE;
   RefreshDisplay(TRUE);
}
