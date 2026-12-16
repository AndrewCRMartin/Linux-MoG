/****************************************************************************

   Program:    MoG
   File:       rou2a.c
   
   Version:    V1.5
   Date:       08.02.91
   Function:   Scaling and display routines
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
*****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   V1.0  25.09.91 First full working version
   V1.1  04.10.91 Small fix to MakeTorsionGroups() to check atoms in a 
                  torsion bond are not linked by a ring structure.
   V1.2  15.10.91 Added routines to switch menus off and on during group 
                  movement
   V1.3  22.01.92 Added NOLACE keyword
   V1.4  06.03.92 Added MAXBOND keyword
   V1.5  13.07.93 Compiles cleanly under SAS/C V6.3

****************************************************************************/
/* C includes
*/
#ifdef FPU
#include <m68881.h>
#endif
#include <math.h>
#include <string.h>
#include <stdio.h>

/***************************************************************************/
#include "includes.h"
#include "mog.h"
#include "menudefs.h" /* Translates menu item names to PW generated names  */

#include "MyLib:AmigaSupp.h"

/***************************************************************************/
/*>DoInitialScaling(void)
   ----------------------
   This routine does initial positioning and scaling of a newly opened
   structure file.
   19.05.92 ANSIed and documented
*/
DoInitialScaling(void)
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
   int   j;
         
   /* Calc offsets to centre the display */
   xoff = xmin + xwidth/2.0;
   yoff = ymin + ywidth/2.0;
   zoff = zmin + zwidth/2.0;
   
   /* Calc scale factor almost to fill the screen */
   h = ScrHeight * 0.9;
   w = ScrWidth  * 0.8;
   if(xwidth == 0.0) xwidth = 1.0;
   if(ywidth == 0.0) ywidth = 1.0;
   scale = min((h/ywidth),(w/xwidth));
   if(scale==0.0) scale = 1.0;
#ifdef DEBUG
   printf("Coordinate scaling:\n");
   printf("Molecule Dimensions: x %lf, y %lf, z %lf\n",xwidth,ywidth,zwidth);
   printf("Centre of Gravity:   x %lf, y %lf, z %lf\n",xoff,yoff,zoff);
   printf("Scale factor:          %lf\n",scale);
#endif
   
   /* Apply these to the initial coordinates */
   for(j=0;j<NAtom;j++)
   {
      mol[j].x = mol[j].truex-xoff;
      mol[j].y = mol[j].truey-yoff;
      mol[j].z = mol[j].truez-zoff;
      mol[j].h = 1.0/scale;
   }
   
   return(0);
}

/***************************************************************************/
/*>Display(int init)
   -----------------
   Each call to Display() will call DrawIt() to draw the structure on 
   alternating rastports and swap the view. Unless the init flag is set
   the current image will be erased first.
   19.05.92 ANSIed and documented
*/
Display(int init)
{
#ifdef TRACE
   printf("Entered display()...\n");
#endif

   if(init) rp = rp1;

   /* Toggle the rastport for drawing  */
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

   if(!init) Erase(rp);    /* Erase the display on this rp     */
#ifdef __linux__
   /* Linux: with OpenGL, OpenGL finds the pixels as it draws (the atom
      labels' too: LxGLProject()); the atoms' own (dispx, dispy) are
      made once the turn, move or zoom ends (LxGLBake()) */
   if(!LxGL)
#endif
   MakeDispArray();        /* Create the integer display array */
   DrawIt(rp);             /* Do the actual drawing            */
#ifdef __linux__
   /* Linux: the atom labels in each frame too, so that they stay on
      while the molecule turns or moves (only EndDisplay() and
      RefreshDisplay() put them up: linux/mog/atomlabel.c) */
   LxDisplayLabels(rp);
#endif
   SwapView(MyScreen);     /* Swap the display buffers         */
   
   return(0);
}

/***************************************************************************/
/*>MakeDispArray(void)
   -------------------
   Applies scaling and offset to create integer display arrays
   19.05.92 ANSIed and documented
*/
MakeDispArray(void)
{
   int j;
   
   for(j=0; j<NAtom; j++)
   {
      mol[j].dispx = (int)(HalfScrWidth + mol[j].x / mol[j].h);
      mol[j].dispy = (int)(HalfScrHeight - Aspect * (mol[j].y / mol[j].h));
   }
   
   return(0);
}

/***************************************************************************/
/*>Erase(struct RastPort *ras_p)
   -----------------------------
   Erases the rastport by doing a RectFill()
   19.05.92 ANSIed and documented
*/
Erase(struct RastPort *ras_p)
{
#ifdef __linux__
   SetAPen(ras_p,LxBackground);   /* Colour > Background Colour */
#else
   SetAPen(ras_p,0);
#endif
   RectFill(ras_p,0,0,ScrWidth-1,ScrHeight-1);

   return(0);
}

/***************************************************************************/
/*>EndDisplay(void)
   ----------------
   This routine ensures that any display sequence ends up on the
   Intuition-based RastPort so that menus, etc. all behave properly.
   19.05.92 ANSIed and documented
*/
EndDisplay(void)
{
#ifdef __linux__
   /* Linux: with OpenGL, the turn, move or zoom is over: the atoms are
      given the view (linux/mog/glview.c) */
   LxGLBake();
#endif
   if(rp != rp1)  /* If the current drawing is not to the Intuition rastport */
   {
      /* Swap to the Intuition rastport */
      SetView1();
      rp = rp1;

      Erase(rp);              /* Erase the display on this rp              */
      /* Don't bother with updating the mol[].disp(x|y) arrays as we just
         want to repeat the last display
      */
      DrawIt(rp);             /* Do the actual drawing                     */
      SwapView(MyScreen);     /* Swap the display buffers                  */
   }
   
   DisplayLabels();           /* Put up any atom labels                    */
   
   return(0);
}
/***************************************************************************/
/*>RefreshDisplay(int flag)
   ------------------------
   This routine refreshes the display on the Intuition-based RastPort
   (after menus, file requesters, modifications to the structure, etc.)
   If flag is set the current view will be erased first. This is only
   necessary when things have been removed from display by the menu
   activity (e.g. Break Bond, Kill labels, etc.)
   19.05.92 ANSIed and documented
*/
RefreshDisplay(int flag)
{
#ifdef TRACE
   printf("Entered RefreshDisplay()...\n");
#endif

#ifdef __linux__
   LxGLBake();            /* OpenGL: the atoms given the view */
#endif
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

/***************************************************************************/
/*>xrotate1(void)
   --------------
   Performs +ve x rotation of the whole structure
   19.05.92 ANSIed and documented
*/
xrotate1(void)
{
   REAL tempy,tempz;
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view turns (linux/mog/glview.c) */
   if(LxGLRotate('x',sinxrot,cosxrot)) return(0);
#endif

   for (counter=0; counter<NAtom; counter++)
   {
      tempy = (mol[counter].y * cosxrot) - (mol[counter].z * sinxrot);
      tempz = (mol[counter].y * sinxrot) + (mol[counter].z * cosxrot);
      mol[counter].y = tempy;
      mol[counter].z = tempz;
   }
   return(0);
}

/***************************************************************************/
/*>xrotate2(void)
   --------------
   Performs -ve x rotation of the whole structure
   19.05.92 ANSIed and documented
*/
xrotate2(void)
{
   REAL tempy,tempz;
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view turns (linux/mog/glview.c) */
   if(LxGLRotate('x',-sinxrot,cosxrot)) return(0);
#endif

   for (counter=0; counter<NAtom; counter++)
   {
      tempy = (mol[counter].y * cosxrot) + (mol[counter].z * sinxrot);
      tempz = (mol[counter].z * cosxrot) - (mol[counter].y * sinxrot);
      mol[counter].y = tempy;
      mol[counter].z = tempz;
   }
   return(0);
}

/***************************************************************************/
/*>yrotate1(void)
   --------------
   Performs +ve y rotation of the whole structure
   19.05.92 ANSIed and documented
*/
yrotate1(void)
{
   REAL tempx,tempz;
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view turns (linux/mog/glview.c) */
   if(LxGLRotate('y',sinyrot,cosyrot)) return(0);
#endif


   for (counter=0; counter<NAtom; counter++)
   {
      tempx = (mol[counter].x * cosyrot) - (mol[counter].z * sinyrot);
      tempz = (mol[counter].x * sinyrot) + (mol[counter].z * cosyrot);
      mol[counter].x = tempx;
      mol[counter].z = tempz;
   }
   return(0);
}

/***************************************************************************/
/*>yrotate2(void)
   --------------
   Performs -ve y rotation of the whole structure
   19.05.92 ANSIed and documented
*/
yrotate2(void)
{
   REAL tempx,tempz;
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view turns (linux/mog/glview.c) */
   if(LxGLRotate('y',-sinyrot,cosyrot)) return(0);
#endif


   for (counter=0; counter<NAtom; counter++)
   {
      tempx = (mol[counter].x * cosyrot) + (mol[counter].z * sinyrot);
      tempz = (mol[counter].z * cosyrot) - (mol[counter].x * sinyrot);
      mol[counter].x = tempx;
      mol[counter].z = tempz;
   }
   return(0);
}


/***************************************************************************/
/*>zrotate1(void)
   --------------
   Performs +ve z rotation of the whole structure
   19.05.92 ANSIed and documented
*/
zrotate1(void)
{
   REAL tempx,tempy;
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view turns (linux/mog/glview.c) */
   if(LxGLRotate('z',sinzrot,coszrot)) return(0);
#endif

   for (counter=0; counter<NAtom; counter++)
   {
      tempx = (mol[counter].x * coszrot) - (mol[counter].y * sinzrot);
      tempy = (mol[counter].x * sinzrot) + (mol[counter].y * coszrot);
      mol[counter].x = tempx;
      mol[counter].y = tempy;
   }
   return(0);
}

/***************************************************************************/
/*>zrotate2(void)
   --------------
   Performs -ve z rotation of the whole structure
   19.05.92 ANSIed and documented
*/
zrotate2(void)
{
   REAL tempx,tempy;
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view turns (linux/mog/glview.c) */
   if(LxGLRotate('z',-sinzrot,coszrot)) return(0);
#endif

   for (counter=0; counter<NAtom; counter++)
   {
      tempx = (mol[counter].x * coszrot) + (mol[counter].y * sinzrot);
      tempy = (mol[counter].y * coszrot) - (mol[counter].x * sinzrot);
      mol[counter].x = tempx;
      mol[counter].y = tempy;
   }
   return(0);
}

/***************************************************************************/
/*>translate(int x, int y, int z)
   ------------------------------
   Perform translation along one of the three axes
   19.05.92 ANSIed and documented
*/
translate(int x,
          int y,
          int z)
{
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view moves (linux/mog/glview.c) */
   if(LxGLTranslate((REAL)x * transstep,(REAL)y * transstep,
                    (REAL)z * transstep)) return(0);
#endif
   
   for (counter=0; counter<NAtom; counter++)
   {
      mol[counter].x += (REAL)x * transstep;
      mol[counter].y += (REAL)y * transstep;
      mol[counter].z += (REAL)z * transstep;
   }
   return(0);
}   
/***************************************************************************/
/*>magnify(void)
   -------------
   Magnify the structure
   19.05.92 ANSIed and documented
*/
magnify(void)
{
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view is zoomed (linux/mog/glview.c) */
   if(LxGLZoom(magstep)) return(0);
#endif
   
   for (counter=0; counter<NAtom; counter++)
   {
      mol[counter].h /= magstep;
   }
   return(0);
}   

/***************************************************************************/
/*>reduce(void)
   ------------
   Reduce the structure
   19.05.92 ANSIed and documented
*/
reduce(void)
{
   int counter;
#ifdef __linux__
   /* Linux: with OpenGL, only the view is zoomed (linux/mog/glview.c) */
   if(LxGLZoom(1.0/magstep)) return(0);
#endif
   
   for (counter=0; counter<NAtom; counter++)
   {
      mol[counter].h *= magstep;
   }
   return(0);
}   

/*>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><
>                                                                           <
>     These routines are for use with group movement                        <
>                                                                           <
><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<*/


/***************************************************************************/
/*>xrotate1b(void)
   ---------------
   Performs +ve x rotation of the currently defined group
   19.05.92 ANSIed and documented
*/
xrotate1b(void)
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

/***************************************************************************/
/*>xrotate2b(void)
   ---------------
   Performs -ve x rotation of the currently defined group
   19.05.92 ANSIed and documented
*/
xrotate2b(void)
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

/***************************************************************************/
/*>yrotate1b(void)
   ---------------
   Performs +ve y rotation of the currently defined group
   19.05.92 ANSIed and documented
*/
yrotate1b(void)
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

/***************************************************************************/
/*>yrotate2b(void)
   ---------------
   Performs -ve y rotation of the currently defined group
   19.05.92 ANSIed and documented
*/
yrotate2b(void)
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


/***************************************************************************/
/*>zrotate1b(void)
   ---------------
   Performs +ve z rotation of the currently defined group
   19.05.92 ANSIed and documented
*/
zrotate1b(void)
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

/***************************************************************************/
/*>zrotate2b(void)
   ---------------
   Performs -ve z rotation of the currently defined group
   19.05.92 ANSIed and documented
*/
zrotate2b(void)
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

/***************************************************************************/
/*>translateb(int x, int y, int z)
   -------------------------------
   Translate a group along one of the three axes
   19.05.92 ANSIed and documented
*/
translateb(int x,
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

/***************************************************************************/
/*>DrawIt(struct RastPort *ras_p)
   ------------------------------
   This routine does the hard work of drawing the molecule. If atoms are
   unlinked, a cross is drawn, otherwise bonds are drawn. If either of the
   global flags DoGroups or DoTorsions is defined, colouring is based on 
   group number, else it is done on the stored colour number. The routine
   also handles depth cueing, etc.
   19.05.92 ANSIed and documented
*/
DrawIt(struct RastPort *ras_p)
{
   int   linknum,
         colour,
         offset,
         j;
#ifdef __linux__
   /* Linux: with OpenGL, the bonds and crosses are handed to OpenGL,
      which draws them in the view (linux/mog/glview.c) */
   if(LxGLDraw(ras_p)) return(0);
#endif

   if(DoGroups||DoTorsion) /* We do colouring based on group number */
   {
      /* For each atom */
      for(j=0;j<NAtom;j++)
      {
         linknum = 0;
         
#ifdef __linux__
         if(mol[j].unlinked && LX_HIDE(j)) continue;
#endif
         /* If unlinked draw a cross */
         if(mol[j].unlinked)
         {
#ifdef __linux__
            /* Linux: the group's colour, darker if behind (LxCue()) */
            SetAPen(ras_p,LxCue(LxGroupColour(mol[j].group),
                                mol[j].z < 0.0));
#else
            if(DepthCueFlag)
            {
               /* If depth cueing, see if coord is behind 0.0 */
               if(mol[j].z < 0.0)
               {
                  /* If so use colour 6 higher */
                  colour = mol[j].group;
                  if((colour > 0) && (colour < 7)) colour += 6;
                  SetAPen(ras_p,colour);
               }
               else
               {
                  /* Choose the standard colour */
                  colour = mol[j].group;
                  if(colour > 6) colour -= 6;
                  SetAPen(ras_p,colour);
               }
            }
            else  /* Not depth cueing */
            {
               SetAPen(ras_p,mol[j].group);
            }
#endif

            /* Actually draw it */
            ClipDraw(ras_p,mol[j].dispx-2,mol[j].dispy-2,
                           mol[j].dispx+2,mol[j].dispy+2,
                           0,0,ScrWidth-1,ScrHeight-1);
            ClipDraw(ras_p,mol[j].dispx-2,mol[j].dispy+2,
                           mol[j].dispx+2,mol[j].dispy-2,
                           0,0,ScrWidth-1,ScrHeight-1);
         }
         else
         {
            /* For each possible link, while there *is* a link */
            while((linknum<MAXLINK) && mol[j].link[linknum] != 0)
            {
               /* Get the link offset */
               offset = mol[j].link[linknum];
#ifdef __linux__
               if(LX_HIDE(j) || LX_HIDE(j+offset))   /* hidden (H, water) */
               {
                  linknum++;
                  continue;
               }
#endif
#ifdef __linux__
               /* Linux: in halves, each its atom's group's colour, darker
                  if that atom is behind (linux/mog/colour.c) */
               LxDrawBond(ras_p,j,offset,TRUE);
               linknum++;
               continue;
#else
               if(DepthCueFlag)
               {
                  /* If we're depth cueing, see if either atom is behind 0.0 */
                  if((mol[j].z < 0.0) || (mol[j+offset].z) < 0.0)
                  {
                     /* If so, choose a colour 6 higher */
                     colour = mol[j].group;
                     if((colour > 0) && (colour < 7)) colour += 6;
                     SetAPen(ras_p,colour);
                  }
                  else
                  {
                     /* Choose the standard colour */
                     colour = mol[j].group;
                     if(colour > 6) colour -= 6;
                     SetAPen(ras_p,colour);
                  }
               }
               else  /* Not depth cueing */
               {
                  SetAPen(ras_p,mol[j].group);
               }
#endif
            
               /* Actually draw it */
               ClipDraw(ras_p,mol[j].dispx,mol[j].dispy,
                              mol[j+offset].dispx,mol[j+offset].dispy,
                              0,0,ScrWidth-1,ScrHeight-1);

               /* Increment the link number */
               linknum++;
            }
         }
      }
      if(DoTorsion) ShowTorAngle(ras_p);
   }
   else
   {
      /* For each atom */
      for(j=0;j<NAtom;j++)
      {
         linknum = 0;
         
#ifdef __linux__
         if(mol[j].unlinked && LX_HIDE(j)) continue;
#endif
         /* If unlinked draw a cross */
         if(mol[j].unlinked)
         {
#ifdef __linux__
            /* Linux: the atom's colour (the Amiga's took the group number
               as a pen when not depth cueing), darker if behind */
            SetAPen(ras_p,LxCue(mol[j].atcol,mol[j].z < 0.0));
#else
            if(DepthCueFlag)
            {
               /* If depth cueing, see if coord is behind 0.0 */
               if(mol[j].z < 0.0)
               {
                  /* If so use colour 6 higher */
                  colour = mol[j].atcol;
                  if((colour > 0) && (colour < 7)) colour += 6;
                  SetAPen(ras_p,colour);
               }
               else
               {
                  /* Choose the standard colour */
                  colour = mol[j].atcol;
                  if(colour > 6) colour -= 6;
                  SetAPen(ras_p,colour);
               }
            }
            else  /* Not depth cueing */
            {
               SetAPen(ras_p,mol[j].group);
            }
#endif

            /* Actually draw it */
            ClipDraw(ras_p,mol[j].dispx-2,mol[j].dispy-2,
                           mol[j].dispx+2,mol[j].dispy+2,
                           0,0,ScrWidth-1,ScrHeight-1);
            ClipDraw(ras_p,mol[j].dispx-2,mol[j].dispy+2,
                           mol[j].dispx+2,mol[j].dispy-2,
                           0,0,ScrWidth-1,ScrHeight-1);
         }
         else
         {
            /* For each possible link, while there _is_ a link */
            while((linknum<MAXLINK) && mol[j].link[linknum] != 0)
            {
               /* Get the link offset */
               offset = mol[j].link[linknum];
#ifdef __linux__
               if(LX_HIDE(j) || LX_HIDE(j+offset))   /* hidden (H, water) */
               {
                  linknum++;
                  continue;
               }
#endif
#ifdef __linux__
               /* Linux: in halves, each the colour of its nearer atom,
                  darker if that atom is behind (linux/mog/colour.c) */
               LxDrawBond(ras_p,j,offset,FALSE);
               linknum++;
               continue;
#else
               if(DepthCueFlag)
               {
                  /* If we're depth cueing, see if either atom is behind 0.0 */
                  if((mol[j].z < 0.0) || (mol[j+offset].z) < 0.0)
                  {
                     /* If so, choose a colour 6 higher */
                     colour = mol[j].colour[linknum];
                     if((colour > 0) && (colour < 7)) colour += 6;
                     SetAPen(ras_p,colour);
                  }
                  else
                  {
                     /* Choose the standard colour */
                     colour = mol[j].colour[linknum];
                     if(colour > 6) colour -= 6;
                     SetAPen(ras_p,colour);
                  }
               }
               else  /* Not depth cueing */
               {
                  SetAPen(ras_p,mol[j].colour[linknum]);
               }
#endif
            
               /* Actually draw it */
               ClipDraw(ras_p,mol[j].dispx,mol[j].dispy,
                              mol[j+offset].dispx,mol[j+offset].dispy,
                              0,0,ScrWidth-1,ScrHeight-1);

               /* Increment the link number */
               linknum++;
            }
         }
      }
   }
   
   return(0);
}
/***************************************************************************/
/*>ApplyMatrix(REAL matrix[3][3])
   -------------------------------
   This routine sets the display coordinates by applying a rotation matrix 
   to the original true coordinate set. It then updates the scaling and
   refreshed the display.
   19.05.92 ANSIed and documented
*/
ApplyMatrix(REAL matrix[3][3])
{
   int j;
   REAL lxmin,lxmax,
         lymin,lymax,
         lzmin,lzmax,
         xoff,
         yoff,
         zoff;
   
   /* Apply the matrix to the initial coordinates */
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

   /* Calc. the new rotated max's & min's */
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
   
   /* Calc. the offsets */
   xoff = lxmin + (lxmax-lxmin)/2.0;
   yoff = lymin + (lymax-lymin)/2.0;
   zoff = lzmin + (lzmax-lzmin)/2.0;

   /* Apply these to the initial coordinates */
   for(j=0;j<NAtom;j++)
   {
      mol[j].x = mol[j].x-xoff;
      mol[j].y = mol[j].y-yoff;
      mol[j].z = mol[j].z-zoff;
   }

   /* Update the display */
   MakeDispArray();
   RefreshDisplay(1);

   return(0);
}
/***************************************************************************/
/*>DisplayLabels(void)
   -------------------
   This routine displays any labels on atoms.
   19.05.92 ANSIed and documented
*/
DisplayLabels(void)
{
   int j;
   char string[20],
        *p;

   SetAPen(rp,labelpen);
   
   for(j=0;j<NAtom;j++)
   {
#ifdef __linux__
      if(mol[j].label && !LX_HIDE(j))
#else
      if(mol[j].label)
#endif
      {
#ifdef __linux__
         LxAtomLabel(j,string,sizeof(string));  /* with chain, insert */
#else
         p=string;
         p=stpcpy(p,mol[j].resnam);
         sprintf(p,"%5d-",mol[j].resnum);
         p+=6;
         p=stpcpy(p,mol[j].atnam);
#endif
         
         Move(rp1,mol[j].dispx+3,mol[j].dispy-3);
         Text(rp1,string,strlen(string));
      }
   }
   return(0);
}
/***************************************************************************/
/*>PickAtom(int mousex, int mousey)
   --------------------------------
   This routine identifies the atom nearest to the mouse click and labels
   it. If the global showcoords flag is set, a requester is displayed 
   showing the coordinates of the atom.
   19.05.92 ANSIed and documented
*/
PickAtom(int mousex,
         int mousey)
{
   int   j;
   char  buffer[SMALLBUFF];
   
   for(j=0;j<NAtom;j++)
   {
#ifdef __linux__
      if(LX_HIDE(j)) continue;            /* hidden (H, water) */
#endif
      if((mol[j].dispx > mousex-6) &&
         (mol[j].dispx < mousex+6) &&
         (mol[j].dispy > mousey-6) &&
         (mol[j].dispy < mousey+6))
      {  /* We've found an atom, so display its label */
         mol[j].label = 1;
         RefreshDisplay(0);

         if(showcoords)
         {  /* Show coords in requester */
#ifdef __linux__
            /* With the chain and insertion code, if it has either */
            if(LxHasChainOrInsert(j))
            {
               char lxres[24];
               LxResidueSpec(j,lxres,sizeof(lxres));
               sprintf(buffer,"Atom:%7.3lf %7.3lf %7.3lf %4s %4s %s",
                       mol[j].truex,
                       mol[j].truey,
                       mol[j].truez,
                       mol[j].atnam,
                       mol[j].resnam,
                       lxres);
            }
            else
#endif
            sprintf(buffer,"Atom:%7.3lf %7.3lf %7.3lf %4s %4s%5d",
                    mol[j].truex,
                    mol[j].truey,
                    mol[j].truez,
                    mol[j].atnam,
                    mol[j].resnam,
                    mol[j].resnum);
            ReqMessage(DWindow,buffer,0);
            RefreshDisplay(0);
         }
         break;
      }
   }
   return(0);
}

/***************************************************************************/
/*>WaitAndFindAtom(REAL *x, REAL *y, REAL *z)
   ---------------------------------------------
   This routine waits for a mouse click & outputs the coordinates of a
   picked atom. Also returns the index in the mol[] array to the found atom.
   19.05.92 ANSIed and documented
*/
WaitAndFindAtom(REAL *x,
                REAL *y,
                REAL *z)
{
   int      j=NAtom,
            mousex,
            mousey;
   ULONG    Signals,
            MIClass;
   USHORT   MICode;
   struct   IntuiMessage *message;


   OffMenu(DWindow,MenuNumProject);
   OffMenu(DWindow,MenuNumDisplay);
   OffMenu(DWindow,MenuNumCalculate);
   OffMenu(DWindow,MenuNumModify);
   OffMenu(DWindow,MenuNumColour);
   OffMenu(DWindow,MenuNumSpaceFill);

#ifdef __linux__
   /* GTK: wait for clicks in the display until one is on an atom */
   do
   {
      j = NAtom;
      lx_wait_click(&mousex, &mousey);
      for(j=0;j<NAtom;j++)
      {
#ifdef __linux__
         if(LX_HIDE(j)) continue;            /* hidden (H, water) */
#endif
         if((mol[j].dispx > mousex-6) &&
            (mol[j].dispx < mousex+6) &&
            (mol[j].dispy > mousey-6) &&
            (mol[j].dispy < mousey+6))
         {  /* We've found an atom, so set the coords */
            mol[j].label = 1;
            DisplayLabels();
   
            *x = mol[j].truex;
            *y = mol[j].truey;
            *z = mol[j].truez;
            break;                  /* Break out of loop */
         }
      }
   } while(j == NAtom);
#else
   do
   {
      j = NAtom; /* This is so that the routine will repeat if the
                    menu button is chosen */
   
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
      while(message=(struct IntuiMessage *)GetMsg(DWindow->UserPort))
      {
         MIClass = message->Class;
         MICode  = message->Code;
         mousex  = message->MouseX;
         mousey  = message->MouseY;
         ReplyMsg((struct Message *)message);
   
         if((MIClass == MOUSEBUTTONS) && (MICode == SELECTDOWN))
         {
            for(j=0;j<NAtom;j++)
            {
               if((mol[j].dispx > mousex-6) &&
                  (mol[j].dispx < mousex+6) &&
                  (mol[j].dispy > mousey-6) &&
                  (mol[j].dispy < mousey+6))
               {  /* We've found an atom, so set the coords */
                  mol[j].label = 1;
                  DisplayLabels();
         
                  *x = mol[j].truex;
                  *y = mol[j].truey;
                  *z = mol[j].truez;
                  break;                  /* Break out of loop */
               }
            }
         }
      }
      
      if((MIClass == MOUSEBUTTONS) && (MICode == SELECTDOWN))
      {
         /* Eat messages from the SELECTUP */
      
         Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
         while(message=(struct IntuiMessage *)GetMsg(DWindow->UserPort))
            ReplyMsg((struct Message *)message);
      }

   } while(j == NAtom);
#endif

   OnMenu(DWindow,MenuNumProject);
   OnMenu(DWindow,MenuNumDisplay);
   OnMenu(DWindow,MenuNumCalculate);
   OnMenu(DWindow,MenuNumModify);
   OnMenu(DWindow,MenuNumColour);
   OnMenu(DWindow,MenuNumSpaceFill);

   return(j);
}



/***************************************************************************/
/*>SetDCColours(struct Screen *Scrn)
   ---------------------------------
   This routine sets colours 7-12 to 2/3 brightness versions of 1-6
   13, 14 & 15 are kept for text. The previous colour map is saved first
   in the global Pen[] array.
   19.05.92 ANSIed and documented
*/
SetDCColours(struct Screen *Scrn)
{
   USHORT R,G,B;
   UWORD  colour;
   int j;
   struct ViewPort *VPort;

#ifdef __linux__
   /* Linux: no pens; DrawIt() darkens each colour itself (LxCue()) */
   return(0);
#endif
   VPort = &Scrn->ViewPort;

   /* Save the current colour map */
   for(j=0; j<16; j++) Pen[j] = GetRGB4(VPort->ColorMap,j);

   /* Reset colours for depth cueing */
   for(j=1; j<7; j++)
   {
      colour = GetRGB4(VPort->ColorMap,j);
      R = (USHORT)(((colour >> 8) & 0xF)*2)/3;
      G = (USHORT)(((colour >> 4) & 0xF)*2)/3;
      B = (USHORT)(((colour >> 0) & 0xF)*2)/3;
      SetRGB4(VPort,j+6,R,G,B);
   }
   return(0);
}


/***************************************************************************/
/*>ResetDCColours(struct Screen *Scrn)
   -----------------------------------
   This routine resets colours 7-12 from the global Pen[] array to turn off
   depth cueing.
   19.05.92 ANSIed and documented
*/
ResetDCColours(struct Screen *Scrn)
{
   USHORT R,G,B;
   int j;
   struct ViewPort *VPort;

#ifdef __linux__
   /* Linux: no pens (SetDCColours() changed none) */
   return(0);
#endif
   VPort = &Scrn->ViewPort;

   /* Reset colours from the Pen array */
   for(j=0; j<16; j++)
   {
      R = (USHORT)((Pen[j] >> 8) & 0xF);
      G = (USHORT)((Pen[j] >> 4) & 0xF);
      B = (USHORT)((Pen[j] >> 0) & 0xF);

      SetRGB4(VPort,j,R,G,B);
   }
   return(0);
}



/***************************************************************************/
/*>SetAtomColour(char *atnam, int  colour)
   ---------------------------------------
   Sets bonds to atom type `atnam' to given colour. A trailing wildcard (*)
   may be used.
   19.05.92 ANSIed and documented
*/
SetAtomColour(char *atnam,
              int  colour)
{
   int   j,
         k,
         offset,
         star_pos;
   char  temp[SMALLBUFF];
   
   StringToUpper(atnam,temp);
   strcpy(atnam,temp);
   
   /* Search for a * */
   star_pos = index(atnam,'*');
   
   /* If it wasn't found, we compare all 4 characters */
   if(star_pos == -1) star_pos = 4;
   /* If it was the first character, just return      */
   if(star_pos == 0)  return(0);
   /* Otherwise we will compare a number of characters equal to the
      position of the *, i.e. all characters upto (not including)
      the * itself.
   */

   for(j=0;j<NAtom;j++)
   {
      /* Check this atom */
      if(!strncmp(mol[j].atnam,atnam,star_pos))
      {
         mol[j].atcol = colour;
         k=0;

         while(mol[j].link[k] && k<MAXLINK)
         {
            mol[j].colour[k]=colour;
            k++;
         }
      }
      /* Check connected atoms */
      k=0;
      while((offset=mol[j].link[k]) && k<MAXLINK)
      {
         if(!strncmp(mol[j+offset].atnam,atnam,star_pos))
         {
            mol[j].colour[k]=colour;
         }
         k++;
      }
   }

   return(0);
}
/***************************************************************************/
/*>SetResColour(char *resnam, int colour)
   --------------------------------------
   Sets residue type `resnam' to a specified colour
   19.05.92 ANSIed and documented
*/
SetResColour(char *resnam,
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
         mol[j].atcol = colour;
         k=0;

         while(mol[j].link[k] && k<MAXLINK)
         {
            mol[j].colour[k]=colour;
            k++;
         }
      }
   }

   return(0);
}
/***************************************************************************/
/*>SetZoneColour(int resnum1, int resnum2, int colour)
   ---------------------------------------------------
   Sets colours of atoms within residue range resnum1--resnum2 to specified
   colour
   19.05.92 ANSIed and documented
*/
SetZoneColour(int resnum1,
              int resnum2,
              int colour)
{
   int   j,
         k;
       
   for(j=0; j<NAtom; j++)
   {
      if((mol[j].resnum >= resnum1) && (mol[j].resnum <= resnum2))
      {
         mol[j].atcol = colour;
         k=0;
         while(mol[j].link[k] && k<MAXLINK)
         {
            mol[j].colour[k]=colour;
            k++;
         }
      }
   }
   
   return(0);
}
/***************************************************************************/
/*>SetLinkColour(char *atnam1, char *atnam2, int colour)
   -----------------------------------------------------
   Sets colours of links between atom type `atnam1' and `atnam2' to 
   specified colour.
   19.05.92 ANSIed and documented
*/
SetLinkColour(char *atnam1,
              char *atnam2,
              int  colour)
{
   int   j,
         k,
         offset;
   char  temp[SMALLBUFF];
   
   StringToUpper(atnam1,temp);
   strcpy(atnam1,temp);   
   StringToUpper(atnam2,temp);
   strcpy(atnam2,temp);   

   for(j=0; j<NAtom; j++)
   {
      /* Check links in the direction specified */
      if(!strncmp(mol[j].atnam,atnam1,3))
      {
         k=0;
         while((offset=mol[j].link[k]) && k<MAXLINK)
         {
            if(!strncmp(mol[j+offset].atnam,atnam2,3))
            {
               mol[j].atcol        = colour;
               mol[j+offset].atcol = colour;
               mol[j].colour[k]    = colour;
            }
            k++;
         }
      }
      /* Check links in the opposite direction */
      if(!strncmp(mol[j].atnam,atnam2,3))
      {
         k=0;
         while((offset=mol[j].link[k]) && k<MAXLINK)
         {
            if(!strncmp(mol[j+offset].atnam,atnam1,3))
            {
               mol[j].atcol        = colour;
               mol[j+offset].atcol = colour;
               mol[j].colour[k]    = colour;
            }
            k++;
         }
      }
   }
   return(0);
}
/***************************************************************************/
/*>MakeGroups(void)
   ----------------
   Examines the link arrays and defines groups based on unlinked atoms.
   19.05.92 ANSIed and documented
*/
MakeGroups(void)
{
   int   j,
         k,
         l,
         offset,
         groupnum = 0,
         oldgroup,
         merge[MAXGROUPS+1];
   
   /* First zero the current groups and initialise the merge array */
   for(j=0;j<NAtom;j++)       mol[j].group   = 0;
   for(j=0;j<=MAXGROUPS;j++)  merge[j]       = j;
   
   for(j=0;j<NAtom;j++)
   {
      /* See if it's start of new group */
      if(mol[j].group == 0) mol[j].group = ++groupnum;
      if (groupnum > MAXGROUPS)
      {
         ReqMessage(DWindow,"Too many groups",0);
         DoGroups = 0;
         Uncheck(&MenuGroup);
         return(0);
      }

      /* Set atoms linked to this group */
      for(k=0;mol[j].link[k] && k<MAXLINK;k++)
      {
         offset = mol[j].link[k];
         if(offset > 0)
         {
            if((mol[j+offset].group != 0) && (mol[j+offset].group != mol[j].group))
            {
               /* Merging groups */
               if(mol[j+offset].group > mol[j].group)
               {
                  oldgroup = merge[mol[j+offset].group];
                  for(l=0; l<MAXGROUPS; l++)
                  {
                     if(merge[l] == oldgroup) merge[l] = merge[mol[j].group];
                  }
               }
               else
               {
                  oldgroup = merge[mol[j].group] ;
                  for(l=0; l<MAXGROUPS; l++)
                  {
                     if(merge[l] == oldgroup) merge[l] = merge[mol[j+offset].group];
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
               are being merged. */
            if((mol[j+offset].group != 0) && (mol[j+offset].group != mol[j].group))
            {
               /* This is a merge, so set the merge array to replace this
                  group with the groupnum of the earlier atom */
               oldgroup = merge[mol[j].group];
               for(l=0; l<MAXGROUPS; l++)
               {
                  if(merge[l] == oldgroup) merge[l] = merge[mol[j+offset].group];
               }
            }
            else
            {
               /* It's not a merge, so proceed as normal */
               mol[j+offset].group = mol[j].group;
            }
         }
      }
   }
   
   /* Now go through the atoms again and update any merges */
   for(j=0;j<NAtom;j++)
   {
      mol[j].group = merge[mol[j].group];
   }
   
   return(1);
}
