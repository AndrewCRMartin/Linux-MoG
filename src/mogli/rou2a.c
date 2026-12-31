/************************************************************************/
/**

   Program:    MoGLi
   \file       rou2a.c

   \version    V1.7.0
   \date       31.12.26
   \brief      Scaling and display routines

   \copyright  (c) Prof. Andrew C. R. Martin, 1991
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
   Scaling and display routines.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    25.09.91 First full working version
-  V1.1.0    04.10.91 Small fix to MakeTorsionGroups() to check atoms in
                      a torsion bond are not linked by a ring structure.
-  V1.2.0    15.10.91 Added routines to switch menus off and on during
                      group movement
-  V1.3.0    22.01.92 Added NOLACE keyword
-  V1.4.0    06.03.92 Added MAXBOND keyword
-  V1.5.0    13.07.93 Compiles cleanly under SAS/C V6.3
-  V1.5.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.6.0    31.12.26 LxQueuePicks(): a command's atoms taken as clicks;
                      SetAtomColour() and SetResColour() take
                      LX_ATOMTYPE (CPK)   By: CLAUDE
-  V1.7.0    31.12.26 LxInitialViewGet(): the view as read, for File >
                      Save   By: CLAUDE

*************************************************************************/

/* C includes
*/
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/************************************************************************/
#include "includes.h"
#include "mog.h"
/* Translates menu item names to PW generated names                    */
#include "menudefs.h"

#include "AmigaSupp.h"

/************************************************************************/
/* Globals
*/
/* Linux: DoInitialScaling()'s centre and scale, for Display > Reset
   View (LxInitialView(); 29.12.26 By: CLAUDE)
*/
static REAL sInitOff[3]  = {0.0, 0.0, 0.0},
            sInitScale   = 1.0;
/* Linux: the atoms a macro's command gives for the next clicks
   (LxQueuePicks(); 31.12.26 By: CLAUDE)
*/
#define LX_PICK_QUEUE 4
static int  sPickQueue[LX_PICK_QUEUE],
            sNPicks      = 0;

/************************************************************************/
/*>int DoInitialScaling(void)
   --------------------------
*//**

   \return                 Always 0

   This routine does initial positioning and scaling of a newly opened
   structure file.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  29.12.26 Linux: the centre and scale kept, and given to the atoms, by
            LxInitialView() (Display > Reset View)   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoInitialScaling(void)
{
   REAL xwidth = xmax-xmin,
         ywidth = ymax-ymin,
         zwidth = zmax-zmin,
         xoff,
         yoff,
         zoff,
         scale,
         h,
         w;

   /* Calc offsets to centre the display                               */
   xoff = xmin + xwidth/2.0;
   yoff = ymin + ywidth/2.0;
   zoff = zmin + zwidth/2.0;

   /* Calc scale factor almost to fill the screen                      */
   h = ScrHeight * 0.9;
   w = ScrWidth  * 0.8;
   if(xwidth == 0.0) xwidth = 1.0;
   if(ywidth == 0.0) ywidth = 1.0;
   scale = min((h/ywidth),(w/xwidth));
   if(scale==0.0) scale = 1.0;
#ifdef DEBUG
   printf("Coordinate scaling:\n");
   printf("Molecule Dimensions: x %lf, y %lf, z %lf\n",xwidth,ywidth,
          zwidth);
   printf("Centre of Gravity:   x %lf, y %lf, z %lf\n",xoff,yoff,zoff);
   printf("Scale factor:          %lf\n",scale);
#endif

   /* Apply these to the initial coordinates                           */
   sInitOff[0] = xoff;
   sInitOff[1] = yoff;
   sInitOff[2] = zoff;
   sInitScale  = scale;
   LxInitialView();

   return(0);
}

/************************************************************************/
/*>void LxInitialView(void)
   ------------------------
*//**

   The atoms' view (x, y, z and h) as DoInitialScaling() first gave it:
   their true coordinates (with any change Move Group or Torsion has
   made) centred and scaled as when the molecule was read. Display >
   Reset View (LxResetView(), recentre.c).

-  29.12.26 Original (from DoInitialScaling())   By: CLAUDE
*/
void LxInitialView(void)
{
   int j;

   for(j = 0; j < NAtom; j++)
   {
      mol[j].x = mol[j].truex - sInitOff[0];
      mol[j].y = mol[j].truey - sInitOff[1];
      mol[j].z = mol[j].truez - sInitOff[2];
      mol[j].h = 1.0 / sInitScale;
   }
}

/************************************************************************/
/*>void LxInitialViewGet(REAL off[3], REAL *scale)
   -----------------------------------------------
*//**

   \param[out]    off      What the true coordinates were moved by as
                           the molecule was read (its centre)
   \param[out]    scale    And their scale (pixels an Angstrom)

   The view as read (LxInitialView()): File > Save's VIEW gives the view
   from it (session.c).

-  31.12.26 Original   By: CLAUDE
*/
void LxInitialViewGet(REAL off[3], REAL *scale)
{
   off[0] = sInitOff[0];
   off[1] = sInitOff[1];
   off[2] = sInitOff[2];
   *scale = sInitScale;
}

/************************************************************************/
/*>int Display(int init)
   ---------------------
*//**

   \param[in]     init     Flag: the first display (nothing to erase)
   \return                 Always 0

   Each call to Display() will call DrawIt() to draw the structure on
   alternating rastports and swap the view. Unless the init flag is set
   the current image will be erased first.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Display(int init)
{
#ifdef TRACE
   printf("Entered display()...\n");
#endif

   if(init) rp = rp1;

   /* Toggle the rastport for drawing                                  */
   if(rp==rp1)
   {
      SetView2();
      rp = rp2;
   }
   else
   {
      SetView1();
      rp = rp1;
   }

   if(!init) Erase(rp);    /* Erase the display on this rp             */
   /* Linux: OpenGL finds the pixels as it draws (the atom labels'
      too: LxGLProject()); the atoms' own (dispx, dispy) are made once
      the turn, move or zoom ends (LxGLBake()), not here
      (MakeDispArray())
   */
   DrawIt(rp);             /* Do the actual drawing                    */
   /* Linux: the atom labels in each frame too, so that they stay on
      while the molecule turns or moves (only EndDisplay() and
      RefreshDisplay() put them up: src/mogli/atomlabel.c)
   */
   LxDisplayLabels(rp);
   SwapView(MyScreen);     /* Swap the display buffers                 */

   return(0);
}

/************************************************************************/
/*>int MakeDispArray(void)
   -----------------------
*//**

   \return                 Always 0

   Applies scaling and offset to create integer display arrays

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int MakeDispArray(void)
{
   int j;

   for(j=0; j<NAtom; j++)
   {
      mol[j].dispx = (int)(HalfScrWidth + mol[j].x / mol[j].h);
      mol[j].dispy =
         (int)(HalfScrHeight - Aspect * (mol[j].y / mol[j].h));
   }

   return(0);
}

/************************************************************************/
/*>int Erase(struct RastPort *ras_p)
   ---------------------------------
*//**

   \param[in]     ras_p    The RastPort
   \return                 Always 0

   Erases the rastport by doing a RectFill()

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Erase(struct RastPort *ras_p)
{
   SetAPen(ras_p,LxBackground);   /* Display > Background Colour       */
   RectFill(ras_p,0,0,ScrWidth-1,ScrHeight-1);

   return(0);
}

/************************************************************************/
/*>int EndDisplay(void)
   --------------------
*//**

   \return                 Always 0

   This routine ensures that any display sequence ends up on the
   Intuition-based RastPort so that menus, etc. all behave properly.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int EndDisplay(void)
{
   /* Linux: with OpenGL, the turn, move or zoom is over: the atoms are
      given the view (src/mogli/glview.c)
   */
   LxGLBake();
   /* If the current drawing is not to the Intuition rastport          */
   if(rp != rp1)
   {
      /* Swap to the Intuition rastport                                */
      SetView1();
      rp = rp1;

      Erase(rp);  /* Erase the display on this rp                      */
      /* Don't bother with updating the mol[].disp(x|y) arrays as we just
         want to repeat the last display
      */
      DrawIt(rp);  /* Do the actual drawing                            */
      SwapView(MyScreen);  /* Swap the display buffers                 */
   }

   DisplayLabels();  /* Put up any atom labels                         */

   return(0);
}
/************************************************************************/
/*>int RefreshDisplay(int flag)
   ----------------------------
*//**

   \param[in]     flag     Flag: erase the display first
   \return                 Always 0

   This routine refreshes the display on the Intuition-based RastPort
   (after menus, file requesters, modifications to the structure, etc.)
   If flag is set the current view will be erased first. This is only
   necessary when things have been removed from display by the menu
   activity (e.g. Break Bond, Kill labels, etc.)

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int RefreshDisplay(int flag)
{
#ifdef TRACE
   printf("Entered RefreshDisplay()...\n");
#endif

   LxGLBake();            /* OpenGL: the atoms given the view          */
   /* Linux: the sequence window, if open (30.12.26 By: CLAUDE)        */
   LxSequenceRefresh();
   if(flag) Erase(rp1);
   if(NAtom)
   {
      DrawIt(rp1);
      DisplayLabels();
   }

   /* Not quite sure why(!), but this seems to reactivate menu items,
      so switch them off again
   */
   if(DoGroups)   GroupMenusOff(1);
   if(DoTorsion)  GroupMenusOff(2);

   return(0);
}

/************************************************************************/
/*>int xrotate1(void)
   ------------------
*//**

   \return                 Always 0

   Performs +ve x rotation of the whole structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL turns only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int xrotate1(void)
{
   LxGLRotate('x',sinxrot,cosxrot);
   return(0);
}

/************************************************************************/
/*>int xrotate2(void)
   ------------------
*//**

   \return                 Always 0

   Performs -ve x rotation of the whole structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL turns only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int xrotate2(void)
{
   LxGLRotate('x',-sinxrot,cosxrot);
   return(0);
}

/************************************************************************/
/*>int yrotate1(void)
   ------------------
*//**

   \return                 Always 0

   Performs +ve y rotation of the whole structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL turns only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int yrotate1(void)
{
   LxGLRotate('y',sinyrot,cosyrot);
   return(0);
}

/************************************************************************/
/*>int yrotate2(void)
   ------------------
*//**

   \return                 Always 0

   Performs -ve y rotation of the whole structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL turns only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int yrotate2(void)
{
   LxGLRotate('y',-sinyrot,cosyrot);
   return(0);
}


/************************************************************************/
/*>int zrotate1(void)
   ------------------
*//**

   \return                 Always 0

   Performs +ve z rotation of the whole structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL turns only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int zrotate1(void)
{
   LxGLRotate('z',sinzrot,coszrot);
   return(0);
}

/************************************************************************/
/*>int zrotate2(void)
   ------------------
*//**

   \return                 Always 0

   Performs -ve z rotation of the whole structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL turns only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int zrotate2(void)
{
   LxGLRotate('z',-sinzrot,coszrot);
   return(0);
}

/************************************************************************/
/*>int translate(int x, int y, int z)
   ----------------------------------
*//**

   \param[in]     x        1 or -1 to move along x (by transstep), else 0
   \param[in]     y        The same for y
   \param[in]     z        The same for z
   \return                 Always 0

   Perform translation along one of the three axes

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL moves only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int translate(int x,
              int y,
              int z)
{
   LxGLTranslate((REAL)x * transstep,(REAL)y * transstep,
                 (REAL)z * transstep);
   return(0);
}
/************************************************************************/
/*>int magnify(void)
   -----------------
*//**

   \return                 Always 0

   Magnify the structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL zooms only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int magnify(void)
{
   LxGLZoom(magstep);
   return(0);
}

/************************************************************************/
/*>int reduce(void)
   ----------------
*//**

   \return                 Always 0

   Reduce the structure

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: OpenGL zooms only the view (src/mogli/glview.c) (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int reduce(void)
{
   LxGLZoom(1.0/magstep);
   return(0);
}

/*>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><
>                                                                       <
>     These routines are for use with group movement                    <
>                                                                       <
><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
*/


/************************************************************************/
/*>int xrotate1b(void)
   -------------------
*//**

   \return                 Always 0

   Performs +ve x rotation of the currently defined group

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int xrotate1b(void)
{
   REAL tempy,tempz;
   int counter;

   Origin();
   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         tempy = (mol[counter].y * cosxrot) - (mol[counter].z * sinxrot);
         tempz = (mol[counter].y * sinxrot) + (mol[counter].z * cosxrot);
         mol[counter].y = tempy;
         mol[counter].z = tempz;
      }
   }
   DeOrigin();
   return(0);
}

/************************************************************************/
/*>int xrotate2b(void)
   -------------------
*//**

   \return                 Always 0

   Performs -ve x rotation of the currently defined group

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int xrotate2b(void)
{
   REAL tempy,tempz;
   int counter;

   Origin();
   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         tempy = (mol[counter].y * cosxrot) + (mol[counter].z * sinxrot);
         tempz = (mol[counter].z * cosxrot) - (mol[counter].y * sinxrot);
         mol[counter].y = tempy;
         mol[counter].z = tempz;
      }
   }
   DeOrigin();
   return(0);
}

/************************************************************************/
/*>int yrotate1b(void)
   -------------------
*//**

   \return                 Always 0

   Performs +ve y rotation of the currently defined group

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int yrotate1b(void)
{
   REAL tempx,tempz;
   int counter;

   Origin();
   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         tempx = (mol[counter].x * cosyrot) - (mol[counter].z * sinyrot);
         tempz = (mol[counter].x * sinyrot) + (mol[counter].z * cosyrot);
         mol[counter].x = tempx;
         mol[counter].z = tempz;
      }
   }
   DeOrigin();
   return(0);
}

/************************************************************************/
/*>int yrotate2b(void)
   -------------------
*//**

   \return                 Always 0

   Performs -ve y rotation of the currently defined group

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int yrotate2b(void)
{
   REAL tempx,tempz;
   int counter;

   Origin();
   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         tempx = (mol[counter].x * cosyrot) + (mol[counter].z * sinyrot);
         tempz = (mol[counter].z * cosyrot) - (mol[counter].x * sinyrot);
         mol[counter].x = tempx;
         mol[counter].z = tempz;
      }
   }
   DeOrigin();
   return(0);
}


/************************************************************************/
/*>int zrotate1b(void)
   -------------------
*//**

   \return                 Always 0

   Performs +ve z rotation of the currently defined group

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int zrotate1b(void)
{
   REAL tempx,tempy;
   int counter;

   Origin();
   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         tempx = (mol[counter].x * coszrot) - (mol[counter].y * sinzrot);
         tempy = (mol[counter].x * sinzrot) + (mol[counter].y * coszrot);
         mol[counter].x = tempx;
         mol[counter].y = tempy;
      }
   }
   DeOrigin();
   return(0);
}

/************************************************************************/
/*>int zrotate2b(void)
   -------------------
*//**

   \return                 Always 0

   Performs -ve z rotation of the currently defined group

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int zrotate2b(void)
{
   REAL tempx,tempy;
   int counter;

   Origin();
   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         tempx = (mol[counter].x * coszrot) + (mol[counter].y * sinzrot);
         tempy = (mol[counter].y * coszrot) - (mol[counter].x * sinzrot);
         mol[counter].x = tempx;
         mol[counter].y = tempy;
      }
   }
   DeOrigin();
   return(0);
}

/************************************************************************/
/*>int translateb(int x, int y, int z)
   -----------------------------------
*//**

   \param[in]     x        1 or -1 to move along x (by transstep), else 0
   \param[in]     y        The same for y
   \param[in]     z        The same for z
   \return                 Always 0

   Translate a group along one of the three axes

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int translateb(int x,
               int y,
               int z)
{
   int counter;

   for (counter=0; counter<NAtom; counter++)
   {
      if(mol[counter].group == group)
      {
         mol[counter].x += (REAL)x * transstep;
         mol[counter].y += (REAL)y * transstep;
         mol[counter].z += (REAL)z * transstep;
      }
   }
#ifdef CENTREGROUP
   CalcCofG();
#else
   CofG[0] += (REAL)x * transstep;
   CofG[1] += (REAL)y * transstep;
   CofG[2] += (REAL)z * transstep;
#endif

   return(0);
}

/************************************************************************/
/*>int DrawIt(struct RastPort *ras_p)
   ----------------------------------
*//**

   \param[in]     ras_p    The RastPort
   \return                 Always 0

   This routine does the hard work of drawing the molecule. If atoms are
   unlinked, a cross is drawn, otherwise bonds are drawn. If either of
   the global flags DoGroups or DoTorsions is defined, colouring is based
   on group number, else it is done on the stored colour number. The
   routine also handles depth cueing, etc.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: then the spheres of Display As > Ball and Stick
            (LxDrawBalls()) (By: CLAUDE)
-  27.12.26 Linux: OpenGL draws it all, bonds, crosses and spheres
            (LxGLDraw(), src/mogli/glview.c), and the torsion angle (By:
            CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DrawIt(struct RastPort *ras_p)
{
   LxGLDraw(ras_p);
   return(0);
}
/************************************************************************/
/*>int ApplyMatrix(REAL matrix[3][3])
   ----------------------------------
*//**

   \param[in]     matrix   The rotation matrix
   \return                 Always 0

   This routine sets the display coordinates by applying a rotation
   matrix to the original true coordinate set. It then updates the
   scaling and refreshed the display.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ApplyMatrix(REAL matrix[3][3])
{
   int j;
   REAL lxmin,lxmax,
         lymin,lymax,
         lzmin,lzmax,
         xoff,
         yoff,
         zoff;

   /* Apply the matrix to the initial coordinates                      */
   for(j=0;j<NAtom;j++)
   {
      mol[j].x =  mol[j].truex * matrix[0][0] +
                  mol[j].truey * matrix[1][0] +
                  mol[j].truez * matrix[2][0];
      mol[j].y =  mol[j].truex * matrix[0][1] +
                  mol[j].truey * matrix[1][1] +
                  mol[j].truez * matrix[2][1];
      mol[j].z =  mol[j].truex * matrix[0][2] +
                  mol[j].truey * matrix[1][2] +
                  mol[j].truez * matrix[2][2];
   }

   /* Calc. the new rotated max's & min's                              */
   lxmin = lxmax = mol[0].x;
   lymin = lymax = mol[0].y;
   lzmin = lzmax = mol[0].z;
   for(j=1;j<NAtom;j++)
   {
      lxmin = (mol[j].x < lxmin) ? mol[j].x : lxmin;
      lymin = (mol[j].y < lymin) ? mol[j].y : lymin;
      lzmin = (mol[j].z < lzmin) ? mol[j].z : lzmin;
      lxmax = (mol[j].x > lxmax) ? mol[j].x : lxmax;
      lymax = (mol[j].y > lymax) ? mol[j].y : lymax;
      lzmax = (mol[j].z > lzmax) ? mol[j].z : lzmax;
   }

   /* Calc. the offsets                                                */
   xoff = lxmin + (lxmax-lxmin)/2.0;
   yoff = lymin + (lymax-lymin)/2.0;
   zoff = lzmin + (lzmax-lzmin)/2.0;

   /* Apply these to the initial coordinates                           */
   for(j=0;j<NAtom;j++)
   {
      mol[j].x = mol[j].x-xoff;
      mol[j].y = mol[j].y-yoff;
      mol[j].z = mol[j].z-zoff;
   }

   /* Update the display                                               */
   MakeDispArray();
   RefreshDisplay(1);

   return(0);
}
/************************************************************************/
/*>int DisplayLabels(void)
   -----------------------
*//**

   \return                 Always 0

   This routine displays any labels on atoms.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  30.12.26 Linux: each anchored to its atom: hidden whole if the atom is
            not seen (LxLabelAnchor(): a CPK residue's, if none of its
            atoms is)   By: CLAUDE
-  31.12.26 Linux: then the cartoon's dots, if any   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DisplayLabels(void)
{
   int j;
   char string[20];

   SetAPen(rp,labelpen);

   for(j=0;j<NAtom;j++)
   {
      if(mol[j].label && !LX_UNSEEN(j))   /* not outside the slab      */
      {
         LxAtomLabel(j,string,sizeof(string));  /* with chain, insert  */

         Move(rp1,mol[j].dispx+3,mol[j].dispy-3);
         LxLabelAnchor(j);                   /* gone if atom not seen  */
         Text(rp1,string,strlen(string));
      }
   }
   LxTextAnchor(0,0,-1.0);                    /* other text: no atom's */
   LxCartoonDots(rp1);         /* Linux: the cartoon's dots (31.12.26) */
   return(0);
}
/************************************************************************/
/*>int PickAtom(int mousex, int mousey)
   ------------------------------------
*//**

   \param[in]     mousex   The click's x in the display (pixels)
   \param[in]     mousey   Its y
   \return                 Always 0

   This routine identifies the atom nearest to the mouse click and labels
   it. If the global showcoords flag is set, a requester is displayed
   showing the coordinates of the atom.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  29.12.26 Linux: the coordinates a result (LxResult(): the status bar
            or Display > Popout Results' window), with the atom's label
            By: CLAUDE
-  29.12.26 Linux: a click on an atom already labelled removes its label
            (the coordinates still given)   By: CLAUDE
-  30.12.26 Linux: the atom seen there, not one behind a sphere
            (LxGLPick())   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int PickAtom(int mousex,
             int mousey)
{
   int   j;
   char  buffer[LX_RESULT_LEN];

   if((j = LxGLPick(mousex,mousey)) >= 0)
   {
      {  /* We've found an atom, so display its label                  */
         mol[j].label = !mol[j].label;   /* Linux: clicked again, off  */
         RefreshDisplay(!mol[j].label);  /* erased first if it is off  */

         if(showcoords)
         {  /* Linux: the coordinates a result, with the atom's label  */
            char lxlab[SMALLBUFF];
            LxResultLabel(j,lxlab,sizeof(lxlab));
            snprintf(buffer,sizeof(buffer),
                     "%s Coordinates: %.3f, %.3f, %.3f",
                     lxlab,mol[j].truex,mol[j].truey,mol[j].truez);
            LxResult(buffer);
         }
      }
   }
   return(0);
}

/************************************************************************/
/*>int WaitAndFindAtom(REAL *x, REAL *y, REAL *z)
   ----------------------------------------------
*//**

   \param[out]    x        The atom's x
   \param[out]    y        Its y
   \param[out]    z        Its z
   \return                 The atom's index in mol[] (NAtom if none)

   This routine waits for a mouse click & outputs the coordinates of a
   picked atom. Also returns the index in the mol[] array to the found
   atom.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  27.12.26 Linux: -1, and *x, *y, *z unset, if the Escape key cancels it
            (By: CLAUDE)
-  30.12.26 Linux: the atom seen there (LxGLPick())   By: CLAUDE
-  31.12.26 Modify after, as LxModifyMenus() says   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Linux: a macro command's atom (LxQueuePicks()), without a
            click or label   By: CLAUDE
*/
int WaitAndFindAtom(REAL *x,
                    REAL *y,
                    REAL *z)
{
   int      j=NAtom,
            mousex,
            mousey;

   if(sNPicks > 0)                 /* Linux: a macro command's atom    */
   {
      j = sPickQueue[0];
      memmove(sPickQueue, sPickQueue + 1,
              (size_t)--sNPicks * sizeof(int));
      *x = mol[j].truex;
      *y = mol[j].truey;
      *z = mol[j].truez;
      return(j);
   }

   OffMenu(DWindow,MenuNumProject);
   OffMenu(DWindow,MenuNumDisplay);
   OffMenu(DWindow,MenuNumCalculate);
   OffMenu(DWindow,MenuNumModify);
   OffMenu(DWindow,MenuNumRender);
   OffMenu(DWindow,MenuNumSpaceFill);

   /* GTK: wait for clicks in the display until one is on an atom      */
   do
   {
      j = NAtom;
      if(!lx_wait_click(&mousex, &mousey))
      {
         j = -1;                             /* Escape: cancelled      */
         break;
      }
      if((j = LxGLPick(mousex,mousey)) >= 0)
      {                    /* We've found an atom, so set the coords   */
         mol[j].label = 1;
         DisplayLabels();

         *x = mol[j].truex;
         *y = mol[j].truey;
         *z = mol[j].truez;
      }
      else j = NAtom;                      /* none: wait for another   */
   } while(j == NAtom);

   OnMenu(DWindow,MenuNumProject);
   OnMenu(DWindow,MenuNumDisplay);
   OnMenu(DWindow,MenuNumCalculate);
   OnMenu(DWindow,MenuNumModify);
   OnMenu(DWindow,MenuNumRender);
   OnMenu(DWindow,MenuNumSpaceFill);
   LxModifyMenus();     /* Modify: greyed with CPK, Cartoon (31.12.26) */

   return(j);
}

/************************************************************************/
/*>void LxQueuePicks(int n, const int *atoms)
   ------------------------------------------
*//**

   \param[in]     n        How many atoms (0 to 4; 0: none left)
   \param[in]     atoms    The atoms (indices into mol[]), in order

   For a macro's command (keywords.c): the next n atoms
   WaitAndFindAtom() is to find are these, as if clicked, but not
   labelled; then it waits for clicks again.

-  31.12.26 Original   By: CLAUDE
*/
void LxQueuePicks(int n, const int *atoms)
{
   int i;

   if(n > LX_PICK_QUEUE) n = LX_PICK_QUEUE;
   for(i = 0; i < n; i++) sPickQueue[i] = atoms[i];
   sNPicks = n < 0 ? 0 : n;
}

/************************************************************************/
/*>int LxPickAtoms(int n, int *atoms)
   ----------------------------------
*//**

   \param[in]     n        How many atoms to pick (1 to 4)
   \param[out]    atoms    The atoms picked, in order (indices into
                           mol[]): n of them
   \return                 TRUE if all n were picked, FALSE if the
                           Escape key cancelled it

   Waits for n clicks on atoms (WaitAndFindAtom()), the pointer
   counting down the atoms left. Each atom picked is labelled, as
   WaitAndFindAtom() does. If Escape cancels it, the atoms' labels are
   as they were before, and the display shows them so.

-  27.12.26 Original   By: CLAUDE
*/
int LxPickAtoms(int n, int *atoms)
{
   int  *labels,
        i,
        picked = TRUE;
   REAL x, y, z;

   /* The labels as they are, to put back if cancelled                 */
   labels = (int *)malloc((size_t)(NAtom > 0 ? NAtom : 1) *
                          sizeof(int));
   for(i = 0; labels && i < NAtom; i++)
   {
      labels[i] = mol[i].label;
   }

   for(i = 0; i < n; i++)
   {
      lx_pointer(n - i);
      if((atoms[i] = WaitAndFindAtom(&x, &y, &z)) < 0)
      {
         picked = FALSE;
         break;
      }
   }
   lx_pointer(0);

   if(!picked)
   {
      for(i = 0; labels && i < NAtom; i++)
      {
         mol[i].label = labels[i];
      }
      RefreshDisplay(TRUE);            /* erased: labels taken off     */
   }
   free(labels);
   return(picked);
}


/************************************************************************/
/*>int SetDCColours(struct Screen *Scrn)
   -------------------------------------
*//**

   \param[in]     Scrn     Unused
   \return                 Always 0

   This routine sets colours 7-12 to 2/3 brightness versions of 1-6 13,
   14 & 15 are kept for text. The previous colour map is saved first in
   the global Pen[] array.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetDCColours(struct Screen *Scrn)
{

   /* Linux: no pens; DrawIt() darkens each colour itself (LxCue())    */
   return(0);
}


/************************************************************************/
/*>int ResetDCColours(struct Screen *Scrn)
   ---------------------------------------
*//**

   \param[in]     Scrn     Unused
   \return                 Always 0

   This routine resets colours 7-12 from the global Pen[] array to turn
   off depth cueing.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ResetDCColours(struct Screen *Scrn)
{

   /* Linux: no pens (SetDCColours() changed none)                     */
   return(0);
}


/************************************************************************/
/*>int SetAtomColour(char *atnam, int colour)
   ------------------------------------------
*//**

   \param[in,out] atnam    The atom name (upper-cased here); a trailing *
                           matches any
   \param[in]     colour   The colour
   \return                 Always 0

   Sets bonds to atom type `atnam' to given colour. A trailing wildcard
   (*) may be used. Linux: LX_ATOMTYPE (a macro's CPK) gives each atom
   its element's colour (LxAtomTypeColour()).

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Linux: LX_ATOMTYPE   By: CLAUDE
*/
int SetAtomColour(char *atnam,
                  int  colour)
{
   int   j,
         k,
         offset,
         star_pos;
   char  temp[SMALLBUFF];

   StringToUpper(atnam,temp);
   strcpy(atnam,temp);

   /* Search for a *                                                   */
   star_pos = index(atnam,'*');

   /* If it wasn't found, we compare all 4 characters                  */
   if(star_pos == -1) star_pos = 4;
   /* If it was the first character, just return                       */
   if(star_pos == 0)  return(0);
   /* Otherwise we will compare a number of characters equal to the
      position of the *, i.e. all characters upto (not including)
      the * itself.
   */

   for(j=0;j<NAtom;j++)
   {
      /* Check this atom                                               */
      if(!strncmp(mol[j].atnam,atnam,star_pos))
      {
         /* Linux: LX_ATOMTYPE, each its element's colour              */
         mol[j].atcol = (colour == LX_ATOMTYPE) ? LxAtomTypeColour(j)
                                                : colour;
         k=0;

         while(mol[j].link[k] && k<MAXLINK)
         {
            mol[j].colour[k]=mol[j].atcol;
            k++;
         }
      }
      /* Check connected atoms                                         */
      k=0;
      while((offset=mol[j].link[k]) && k<MAXLINK)
      {
         if(!strncmp(mol[j+offset].atnam,atnam,star_pos))
         {
            mol[j].colour[k] = (colour == LX_ATOMTYPE)     /* Linux    */
                               ? LxAtomTypeColour(j+offset) : colour;
         }
         k++;
      }
   }

   return(0);
}
/************************************************************************/
/*>int SetResColour(char *resnam, int colour)
   ------------------------------------------
*//**

   \param[in]     resnam   The residue name
   \param[in]     colour   The colour
   \return                 Always 0

   Sets residue type `resnam' to a specified colour. Linux:
   LX_ATOMTYPE (a macro's CPK) gives each atom its element's colour.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Linux: LX_ATOMTYPE   By: CLAUDE
*/
int SetResColour(char *resnam,
                 int  colour)
{
   int   j,
         k;
   char  temp[SMALLBUFF];

   StringToUpper(resnam,temp);
   strcpy(resnam,temp);

   for(j=0; j<NAtom; j++)
   {
      if(!strncmp(mol[j].resnam,resnam,3))
      {
         /* Linux: LX_ATOMTYPE, each its element's colour              */
         mol[j].atcol = (colour == LX_ATOMTYPE) ? LxAtomTypeColour(j)
                                                : colour;
         k=0;

         while(mol[j].link[k] && k<MAXLINK)
         {
            mol[j].colour[k]=mol[j].atcol;
            k++;
         }
      }
   }

   return(0);
}
/************************************************************************/
/*>int MakeGroups(void)
   --------------------
*//**

   \return                 1 for success; 0 if there are too many groups

   Examines the link arrays and defines groups based on unlinked atoms.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int MakeGroups(void)
{
   int   j,
         k,
         l,
         offset,
         groupnum = 0,
         oldgroup,
         merge[MAXGROUPS+1];

   /* First zero the current groups and initialise the merge array     */
   for(j=0;j<NAtom;j++)       mol[j].group   = 0;
   for(j=0;j<=MAXGROUPS;j++)  merge[j]       = j;

   for(j=0;j<NAtom;j++)
   {
      /* See if it's start of new group                                */
      if(mol[j].group == 0) mol[j].group = ++groupnum;
      if (groupnum > MAXGROUPS)
      {
         ReqMessage(DWindow,"Too many groups",0);
         DoGroups = 0;
         Uncheck(&MenuGroup);
         return(0);
      }

      /* Set atoms linked to this group                                */
      for(k=0;mol[j].link[k] && k<MAXLINK;k++)
      {
         offset = mol[j].link[k];
         if(offset > 0)
         {
            if((mol[j+offset].group != 0) &&
               (mol[j+offset].group != mol[j].group))
            {
               /* Merging groups                                       */
               if(mol[j+offset].group > mol[j].group)
               {
                  oldgroup = merge[mol[j+offset].group];
                  for(l=0; l<MAXGROUPS; l++)
                  {
                     if(merge[l] == oldgroup)
                        merge[l] = merge[mol[j].group];
                  }
               }
               else
               {
                  oldgroup = merge[mol[j].group] ;
                  for(l=0; l<MAXGROUPS; l++)
                  {
                     if(merge[l] == oldgroup)
                        merge[l] = merge[mol[j+offset].group];
                  }
               }
            }
            else
            {
               mol[j+offset].group = mol[j].group;
            }
         }
         else
         {
            /* This is a backward link, we must check whether groups
               are being merged.
            */
            if((mol[j+offset].group != 0) &&
               (mol[j+offset].group != mol[j].group))
            {
               /* This is a merge, so set the merge array to replace this
                  group with the groupnum of the earlier atom
               */
               oldgroup = merge[mol[j].group];
               for(l=0; l<MAXGROUPS; l++)
               {
                  if(merge[l] == oldgroup)
                     merge[l] = merge[mol[j+offset].group];
               }
            }
            else
            {
               /* It's not a merge, so proceed as normal               */
               mol[j+offset].group = mol[j].group;
            }
         }
      }
   }

   /* Now go through the atoms again and update any merges             */
   for(j=0;j<NAtom;j++)
   {
      mol[j].group = merge[mol[j].group];
   }

   return(1);
}
