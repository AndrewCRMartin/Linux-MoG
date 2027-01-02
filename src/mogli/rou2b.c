/************************************************************************/
/**

   Program:    MoGLi
   \file       rou2b.c

   \version    V1.5.0
   \date       02.01.27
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
-  V1.2.0    15.10.91 Routines to switch menus off and on during group
                      movement.
                      Routines to support removing unlinked atoms.
                      MakeTrue() commented out as no longer needed.
-  V1.2.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.3.0    31.12.26 HPGL plot cut by the slab (lxSlabCut()), as the
                      display is   By: CLAUDE
-  V1.4.0    01.01.27 lxSlabCut(): Clip's limits too   By: CLAUDE
-  V1.5.0    02.01.27 lxSlabCut(): Clip takes whole residues away
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "includes.h"
#include "mog.h"
/* Translates menu item names to PW generated names                    */
#include "menudefs.h"

#include "AmigaSupp.h"
#include "myio.h"

/************************************************************************/
/* Prototypes
*/
static void hpglTraces(void);
static int lxSlabCut(int a, int b, REAL end[4]);

/************************************************************************/
/*>int CalcCofG(void)
   ------------------
*//**

   \return                 Always 0

   Calculate the CofG of a group. Compares the group number of each atom
   with the global group variable. The CofG is stored in the global CofG
   array.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CalcCofG(void)
{
   int j,k;

   CofG[0]  = CofG[1]  = CofG[2]  = 0.0;
   k=0;

   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         CofG[0] += mol[j].x;
         CofG[1] += mol[j].y;
         CofG[2] += mol[j].z;
         k++;
      }
   }
   CofG[0] /= k;
   CofG[1] /= k;
   CofG[2] /= k;

   return(0);
}

/************************************************************************/
/*>int Origin(void)
   ----------------
*//**

   \return                 Always 0

   Moves CofG of a group to origin. Compares the group number of each
   atom with the global group variable. The CofG is stored in the global
   CofG array.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Origin(void)
{
   int j;

   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].x -= CofG[0];
         mol[j].y -= CofG[1];
         mol[j].z -= CofG[2];
      }
   }
   return(0);
}

/************************************************************************/
/*>int DeOrigin(void)
   ------------------
*//**

   \return                 Always 0

   Moves a group back from the origin to the coordinates stored in the
   CofG array. Compares the group number of each atom with the global
   group variable.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DeOrigin(void)
{
   int j;

   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].x += CofG[0];
         mol[j].y += CofG[1];
         mol[j].z += CofG[2];
      }
   }
   return(0);
}


/************************************************************************/
/*>int MakeTrueFit(void)
   ---------------------
*//**

   \return                 Always 0

   This routine updates the true coordinate arrays from the display
   arrays. The display coordinates not in `group' are fitted to the true
   coordinates and the true coordinates in `group' are then updated from
   the fitted display coordinates. This is used after translations of
   groups. (A simple translation is difficult as it would be necessary to
   work out in what direction the translation should be applied to the
   true coordinates.)

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int MakeTrueFit(void)
{
   int   j,
         NFit = 0,
         ungrouped = 0;
   COOR  *true,
         *disp,
         *final;
   REAL cg1[3],
         cg2[3],
         rm[3][3];

   /* First count the ungrouped (actually not-in-this-group) atoms     */
   for (j=0;j<NAtom;j++) if(mol[j].group != group) ungrouped++;

   /* If all the atoms are in the same group, simply return            */
   if(ungrouped == 0) return(0);

   /* Allocate space                                                   */
   true  = (COOR *)malloc((ungrouped+1) * sizeof(COOR));
   disp  = (COOR *)malloc((ungrouped+1) * sizeof(COOR));
   final = (COOR *)malloc(NAtom * sizeof(COOR));

   if(!true || !disp || !final)
   {
      if(true)  free(true);
      if(disp)  free(disp);
      if(final) free(final);
      ReqMessage(DWindow,"Insufficient free memory.",0);
#ifdef DEBUG
      printf("NEED TO DO SOMETHING HERE!!!!\n");
#endif
      return(0);
   }

   /* Copy in the coordinates and find CofG's                          */
   cg1[0] = cg1[1] = cg1[2] = 0.0;
   cg2[0] = cg2[1] = cg2[2] = 0.0;
   for (j=0;j<NAtom;j++)
   {
      if(mol[j].group != group)
      {
         true[NFit].x = mol[j].truex;
         true[NFit].y = mol[j].truey;
         true[NFit].z = mol[j].truez;
         cg1[0]   += true[NFit].x;
         cg1[1]   += true[NFit].y;
         cg1[2]   += true[NFit].z;

         disp[NFit].x = mol[j].x;
         disp[NFit].y = mol[j].y;
         disp[NFit].z = mol[j].z;
         cg2[0]   += disp[NFit].x;
         cg2[1]   += disp[NFit].y;
         cg2[2]   += disp[NFit].z;
         NFit++;
      }
   }
   cg1[0] /= NFit;
   cg1[1] /= NFit;
   cg1[2] /= NFit;
   cg2[0] /= NFit;
   cg2[1] /= NFit;
   cg2[2] /= NFit;

   /* Move to origin                                                   */
   for(j=0;j<NFit;j++)
   {
      true[j].x -= cg1[0];
      true[j].y -= cg1[1];
      true[j].z -= cg1[2];

      disp[j].x -= cg2[0];
      disp[j].y -= cg2[1];
      disp[j].z -= cg2[2];
   }

   /* Fit                                                              */
   if(!matfit(true,disp,rm,NFit,0,NULL,0,0))
   {
      ReqMessage(DWindow,"Fewer than 2 reference points.",0);
#ifdef DEBUG
      printf("NEED TO DO SOMETHING HERE!!!!\n");
#endif
      return(0);
   }

   /* Apply the rotation matrix to the displayed coordinates           */
   for(j=0;j<NAtom;j++)
   {
      final[j].x =  (mol[j].x-cg2[0]) * rm[0][0] +
                    (mol[j].y-cg2[1]) * rm[1][0] +
                    (mol[j].z-cg2[2]) * rm[2][0];
      final[j].y =  (mol[j].x-cg2[0]) * rm[0][1] +
                    (mol[j].y-cg2[1]) * rm[1][1] +
                    (mol[j].z-cg2[2]) * rm[2][1];
      final[j].z =  (mol[j].x-cg2[0]) * rm[0][2] +
                    (mol[j].y-cg2[1]) * rm[1][2] +
                    (mol[j].z-cg2[2]) * rm[2][2];
/* Column-wise matrix:
      final[j].x =  (mol[j].x-cg2[0]) * rm[0][0] +
                    (mol[j].y-cg2[1]) * rm[0][1] +
                    (mol[j].z-cg2[2]) * rm[0][2];
      final[j].y =  (mol[j].x-cg2[0]) * rm[1][0] +
                    (mol[j].y-cg2[1]) * rm[1][1] +
                    (mol[j].z-cg2[2]) * rm[1][2];
      final[j].z =  (mol[j].x-cg2[0]) * rm[2][0] +
                    (mol[j].y-cg2[1]) * rm[2][1] +
                    (mol[j].z-cg2[2]) * rm[2][2];
*/
   }

   /* Copy the final coordinates into the true coords                  */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group) /* If it's in the moved group          */
      {
         mol[j].truex = final[j].x+cg1[0];
         mol[j].truey = final[j].y+cg1[1];
         mol[j].truez = final[j].z+cg1[2];
      }
   }

   free(true);
   free(disp);
   free(final);

   /* Update CofG's                                                    */
   CofG[0]  = mol[centreatom].x;
   CofG[1]  = mol[centreatom].y;
   CofG[2]  = mol[centreatom].z;
   TCofG[0] = mol[centreatom].truex;
   TCofG[1] = mol[centreatom].truey;
   TCofG[2] = mol[centreatom].truez;


   return(0);
}

/************************************************************************/
/*>int DoBreak(int atom1, int atom2)
   ---------------------------------
*//**

   \param[in]     atom1    The first atom's index
   \param[in]     atom2    The second's
   \return                 TRUE if there was a bond to break

   Does the actual work of breaking a bond between 2 atoms.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoBreak(int atom1,
            int atom2)
{
   int   offset,
         j,
         k,
         found = FALSE;

   /* Swap them if necessary                                           */
   if(atom1 > atom2)
   {
      int temp;

      temp  = atom2;
      atom2 = atom1;
      atom1 = temp;
   }

   offset = atom2 - atom1;

   /* Find the link which describes this bond                          */
   for (j=0; j < MAXLINK && mol[atom1].link[j]; j++)
   {
      if(mol[atom1].link[j] == offset)
      {
         /* We have found the link we're looking for                   */
         found = TRUE;
         mol[atom1].link[j] = 0;    /* Remove this link                */

         /* Now move the rest of the links down in the array           */
         for(k = j+1; k < MAXLINK; k++)
            mol[atom1].link[k-1] = mol[atom1].link[k];
         mol[atom1].link[k-1] = 0;
         break;
      }
   }

   /* We didn't find the link forward, so it must be backward          */
   if(!found)
   {
      for (j=0; j < MAXLINK && mol[atom2].link[j]; j++)
      {
         if(mol[atom2].link[j] == -offset)
         {
            /* We have found the link                                  */
            found = TRUE;
            mol[atom2].link[j] = 0;  /* Remove this link               */

            /* Move the rest of the links down                         */
            for(k = j+1; k < MAXLINK; k++)
            {
               mol[atom2].link[k-1] = mol[atom2].link[k];
            }
            mol[atom2].link[k-1] = 0;
            break;
         }
      }
   }

   if(found) CheckUnlinked();

   return(found);
}

/************************************************************************/
/*>int DoMake(int atom1, int atom2)
   --------------------------------
*//**

   \param[in]     atom1    The first atom's index
   \param[in]     atom2    The second's
   \return                 1 if a bond was made; 0 if there already was
                           one, or there is no room for it

   Does the actual work of making a new bond

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoMake(int atom1,
           int atom2)
{
   int   offset,
         j;

   /* Swap them if necessary                                           */
   if(atom1 > atom2)
   {
      int temp;

      temp  = atom2;
      atom2 = atom1;
      atom1 = temp;
   }

   offset = atom2 - atom1;

   /* Set j to point to the first free space in the link array,
      Return if link already exists
   */
   for(j=0; j < MAXLINK && mol[atom1].link[j]; j++)
      if(mol[atom1].link[j] == offset) return(0);

   /* Now check this space really is free and we haven't run out of
      spaces
   */
   if (j < MAXLINK && mol[atom1].link[j] == 0)
   {
      mol[atom1].link[j]   = offset;
      /* COLOUR, Preferences                                           */
      mol[atom1].colour[j] = LxColour(gDrawColour);
   }
   else  /* That link array WAS full, so make the link the other way   */
   {
      for(j=0; j < MAXLINK && mol[atom2].link[j]; j++)
         if(mol[atom2].link[j] == -offset) return(0);
      /* Now check THIS space is really free                           */
      if (j < MAXLINK && mol[atom2].link[j] == 0)
      {
         mol[atom2].link[j]   = -offset;
         mol[atom2].colour[j] = LxColour(gDrawColour);
      }
      else
      {
         return(0);
      }
   }

   CheckUnlinked();

   return(1);
}

/************************************************************************/
/*>int MakeTorsionGroup(int atom1, int atom2)
   ------------------------------------------
*//**

   \param[in]     atom1    The first atom's index
   \param[in]     atom2    The second's
   \return                 TRUE if the 2 atoms are in different groups

   Defines the atoms in a torsion group. This is done by breaking the
   bond between the 2 atoms, making groups with MakeGroups() and remaking
   the bond. If all went OK and the 2 atoms are in diffent groups,
   returns TRUE else returns FALSE.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int MakeTorsionGroup(int atom1,
                     int atom2)
{
   int ok;
   /* Break the bond                                                   */
   DoBreak(atom1,atom2);
   /* Make groups                                                      */
   ok = MakeGroups();
   /* Remake the bond                                                  */
   DoMake(atom1,atom2);

   group = mol[atom2].group;
   tor1  = atom1;
   tor2  = atom2;

   /* V1.1: If the atoms at either end of the torsion bond are in the
      same group 'cos of some other bond (i.e. a ring structure) return
      FALSE
   */
   if(mol[atom1].group == mol[atom2].group) return(FALSE);

   return(ok);
}

/************************************************************************/
/*>int SpinTor(int step)
   ---------------------
*//**

   \param[in]     step     1 or -1: the direction (by rotstep)
   \return                 Always 0

   Spins a displayed torsion angle. The torsion group is moved such that
   the first atom of the torsion would be at the origin. The group is
   then spun around the arbitrary torsion bond axis and translated back.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SpinTor(int step)
{
   int j;
   REAL s,
         x,y,z,
         n1,n2,n3,
         cosrot,sinrot,
         matrix[3][3];

   /* Move atoms in the torsion group such that tor1 would be at the
      origin. tor1 itself is not moved.
   */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].x -= mol[tor1].x;
         mol[j].y -= mol[tor1].y;
         mol[j].z -= mol[tor1].z;
      }
   }

   /* Rotate about an arbitrary axis using routine C-11 from Rogers &
      Adams, `Mathematical Elements for Computer Graphics'
   */
   x = mol[tor2].x;
   y = mol[tor2].y;
   z = mol[tor2].z;
   s = sqrt(x * x + y * y + z * z);

   n1 = x/s;
   n2 = y/s;
   n3 = z/s;

   cosrot = cos((REAL)step * PI * rotstep/180.0);
   sinrot = sin((REAL)step * PI * rotstep/180.0);

   /* Set up the transformation matrix                                 */
   matrix[0][0] = n1*n1+(1-n1*n1)*cosrot;
   matrix[0][1] = n1*n2*(1-cosrot)+n3*sinrot;
   matrix[0][2] = n1*n3*(1-cosrot)-n2*sinrot;
   matrix[1][0] = n1*n2*(1-cosrot)-n3*sinrot;
   matrix[1][1] = n2*n2+(1-n2*n2)*cosrot;
   matrix[1][2] = n2*n3*(1-cosrot)+n1*sinrot;
   matrix[2][0] = n1*n3*(1-cosrot)+n2*sinrot;
   matrix[2][1] = n2*n3*(1-cosrot)-n1*sinrot;
   matrix[2][2] = n3*n3+(1-n3*n3)*cosrot;

   /* Do the matrix multiplication                                     */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         REAL tempx,
               tempy,
               tempz;

         tempx =  mol[j].x * matrix[0][0] +
                  mol[j].y * matrix[1][0] +
                  mol[j].z * matrix[2][0];
         tempy =  mol[j].x * matrix[0][1] +
                  mol[j].y * matrix[1][1] +
                  mol[j].z * matrix[2][1];
         tempz =  mol[j].x * matrix[0][2] +
                  mol[j].y * matrix[1][2] +
                  mol[j].z * matrix[2][2];

         mol[j].x = tempx;
         mol[j].y = tempy;
         mol[j].z = tempz;
      }
   }

   /* Translate back from the origin                                   */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].x += mol[tor1].x;
         mol[j].y += mol[tor1].y;
         mol[j].z += mol[tor1].z;
      }
   }

   return(0);
}

/************************************************************************/
/*>int SpinTorTrue(int step)
   -------------------------
*//**

   \param[in]     step     1 or -1: the direction (by rotstep)
   \return                 Always 0

   Spins a true torsion angle. The torsion group is moved such that the
   first atom of the torsion would be at the origin. The group is then
   spun around the arbitrary torsion bond axis and translated back.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SpinTorTrue(int step)
{
   int j;
   REAL s,
         x,y,z,
         n1,n2,n3,
         cosrot,sinrot,
         matrix[3][3];

   /* Move atoms in the torsion group such that tor1 would be at the
      origin. tor1 itself is not moved.
   */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].truex -= mol[tor1].truex;
         mol[j].truey -= mol[tor1].truey;
         mol[j].truez -= mol[tor1].truez;
      }
   }

   /* Rotate about an arbitrary axis using routine C-11 from Rogers &
      Adams, `Mathematical Elements for Computer Graphics'
   */
   x = mol[tor2].truex;
   y = mol[tor2].truey;
   z = mol[tor2].truez;
   s = sqrt(x * x + y * y + z * z);

   n1 = x/s;
   n2 = y/s;
   n3 = z/s;

   cosrot = cos((REAL)step * PI * rotstep/180.0);
   sinrot = sin((REAL)step * PI * rotstep/180.0);

   /* Set up the transformation matrix                                 */
   matrix[0][0] = n1*n1+(1-n1*n1)*cosrot;
   matrix[0][1] = n1*n2*(1-cosrot)+n3*sinrot;
   matrix[0][2] = n1*n3*(1-cosrot)-n2*sinrot;
   matrix[1][0] = n1*n2*(1-cosrot)-n3*sinrot;
   matrix[1][1] = n2*n2+(1-n2*n2)*cosrot;
   matrix[1][2] = n2*n3*(1-cosrot)+n1*sinrot;
   matrix[2][0] = n1*n3*(1-cosrot)+n2*sinrot;
   matrix[2][1] = n2*n3*(1-cosrot)-n1*sinrot;
   matrix[2][2] = n3*n3+(1-n3*n3)*cosrot;

   /* Do the matrix multiplication                                     */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         REAL tempx,
               tempy,
               tempz;

         tempx =  mol[j].truex * matrix[0][0] +
                  mol[j].truey * matrix[1][0] +
                  mol[j].truez * matrix[2][0];
         tempy =  mol[j].truex * matrix[0][1] +
                  mol[j].truey * matrix[1][1] +
                  mol[j].truez * matrix[2][1];
         tempz =  mol[j].truex * matrix[0][2] +
                  mol[j].truey * matrix[1][2] +
                  mol[j].truez * matrix[2][2];

         mol[j].truex = tempx;
         mol[j].truey = tempy;
         mol[j].truez = tempz;
      }
   }

   /* Translate back from the origin                                   */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].truex += mol[tor1].truex;
         mol[j].truey += mol[tor1].truey;
         mol[j].truez += mol[tor1].truez;
      }
   }

   return(0);
}

/************************************************************************/
/*>int doPSPlot(char *FName)
   -------------------------
*//**

   \param[in]     FName    The file's name
   \return                 Always 0

   Actually plots a PostScript file. Calls ScaleForPlot().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Added support for crosses on unlinked atoms (oops!).
-  27.12.26 Linux: Display As > Ball and Stick or CPK: shaded spheres
            (and bonds) in place of the bonds and crosses (LxPSSpheres(),
            psballs.c) (By: CLAUDE)
-  27.12.26 Linux: File > Plot > PostScript > Black & White; Colour is
            LxColourPlot() (pdfplot.c) (By: CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int doPSPlot(char *FName)
{
   int   lxSpheres,
         linknum,
         offset,
         behind   = FALSE,
         first    = TRUE,
         thinit   = FALSE,
         thickit  = FALSE,
         j,
         x1i,  y1i,
         x2i,  y2i;
   REAL lastx = 99999.9,
         lasty = 99999.9,
         x1,   y1,
         x2,   y2;
   char  string[20];

   PSInit(FName,"MoG, Copyright SciTech Software, 1991",
          (REAL)0.0,(REAL)0.0);
   PSThick((REAL)1.0);
   if(boxit)
   {
      myputs(PSFile,"newpath\n");
      PSMove((REAL)0.0,(REAL)0.0);
      PSDraw((REAL)1.0,(REAL)0.0);
      PSDraw((REAL)1.0,(REAL)1.0);
      PSDraw((REAL)0.0,(REAL)1.0);
      myputs(PSFile,"closepath\nstroke\n");
   }
   myputs(PSFile,"newpath\n");
   ScaleForPlot();
   /* Linux: the spheres of Display As, if chosen, drawn here          */
   lxSpheres = LxPSSpheres(LX_PLOT_MONO);

   /* For each atom                                                    */
   for(j=0;j<NAtom && !lxSpheres;j++)
   {
      linknum = 0;

      if(mol[j].unlinked && LX_HIDE(j)) continue;
      /* If unlinked draw a cross                                      */
      if(mol[j].unlinked)
      {
         if(DepthCueFlag)
         {
            /* If depth cueing, see if coord is behind 0.0             */
            if(mol[j].z < 0.0)
            {
               /* If so, change thickness if not already behind        */
               if(!behind)
               {
                  /* Set thin line                                     */
                  if(first)   first = FALSE;
                  else        PSStroke();

                  PSThick((REAL)0.5);
                  behind  = TRUE;
                  thickit = FALSE;
               }
            }
            else
            {
               /* Coord is > 0.0, so thicken if not already in front   */
               if(behind)
               {
                  /* Set thick line                                    */
                  if(first)   first = FALSE;
                  else        PSStroke();

                  PSThick((REAL)1.0);
                  behind  = FALSE;
                  thickit = FALSE;
               }
            }
         }

         if(first)
            first = FALSE;
         else
            PSStroke();


         PSCross(mol[j].PSx,mol[j].PSy,(REAL)4.0);
         first = TRUE;
      }
      else
      {
         /* For each possible link, while there _is_ a link            */
         while((linknum<MAXLINK) && mol[j].link[linknum] != 0)
         {
            /* Get the link offset                                     */
            offset = mol[j].link[linknum];
            if(LX_HIDE(j) || LX_HIDE(j+offset))   /* hidden (H, water) */
            {
               linknum++;
               continue;
            }
            if(DepthCueFlag)
            {
               /* If we're depth cueing, see if either atom is behind 0.0
               */
               if((mol[j].z < 0.0) || (mol[j+offset].z) < 0.0)
               {
                  /* If so, are we already behind                      */
                  if(!behind)
                  {
                     behind = TRUE;
                     thinit = TRUE;
                  }
               }
               else
               {
                  /* Choose the standard thickness                     */
                  if(behind)
                  {
                     behind  = FALSE;
                     thickit = TRUE;
                  }
               }
            }

            /* We'll work to 5dp                                       */
            x1i = (int)((REAL)100000.0 * mol[j].PSx);
            y1i = (int)((REAL)100000.0 * mol[j].PSy);
            x2i = (int)((REAL)100000.0 * mol[j+offset].PSx);
            y2i = (int)((REAL)100000.0 * mol[j+offset].PSy);

            if(!CSClip(&x1i,&y1i,&x2i,&y2i, 0,0,100000,100000))
            {

               x1 = (REAL)x1i/(REAL)100000.0;
               y1 = (REAL)y1i/(REAL)100000.0;
               x2 = (REAL)x2i/(REAL)100000.0;
               y2 = (REAL)y2i/(REAL)100000.0;

               if(x1==lastx && y1==lasty)
               {
                  if(thinit)
                  {
                     thinit = FALSE;
                     PSStroke();
                     PSThick((REAL)0.5);
                     PSMove(x1,y1);
                  }
                  else if(thickit)
                  {
                     thickit = FALSE;
                     PSStroke();
                     PSThick((REAL)1.0);
                     PSMove(x1,y1);
                  }
                  PSDraw(x2,y2);
                  lastx = x2;
                  lasty = y2;
               }
               else if(x2==lastx && y2==lasty)
               {
                  if(thinit)
                  {
                     thinit = FALSE;
                     PSStroke();
                     PSThick((REAL)0.5);
                     PSMove(x2,y2);
                  }
                  else if(thickit)
                  {
                     thickit = FALSE;
                     PSStroke();
                     PSThick((REAL)1.0);
                     PSMove(x2,y2);
                  }
                  PSDraw(x1,y1);
                  lastx = x1;
                  lasty = y1;
               }
               else
               {
                  if(first)
                     first = FALSE;
                  else
                     PSStroke();

                  if(thinit)
                  {
                     thinit = FALSE;
                     PSThick((REAL)0.5);
                     PSMove(x2,y2);
                  }
                  else if(thickit)
                  {
                     thickit = FALSE;
                     PSThick((REAL)1.0);
                     PSMove(x2,y2);
                  }

                  PSMove(x1,y1);
                  PSDraw(x2,y2);
                  lastx = x2;
                  lasty = y2;
               }
            }

            /* Increment the link number                               */
            linknum++;
         }
      }
   }

   PSStroke();


   /* Do PS labels                                                     */
   PSFont(labelfont,labelsize);

   for(j=0;j<NAtom;j++)
   {
      if(mol[j].label && !LX_HIDE(j))
      {
         LxAtomLabel(j,string,sizeof(string));  /* with chain, insert  */

         if((mol[j].PSx > 0.0) && (mol[j].PSx < 1.0) &&
            (mol[j].PSy > 0.0) && (mol[j].PSy < 1.0))
            PSLText(mol[j].PSx,mol[j].PSy,string);
      }
   }

   PSEnd();
   return(0);
}

/************************************************************************/
/*>int ScaleForPlot(void)
   ----------------------
*//**

   \return                 Always 0

   This routine works out the limits which are currently displayed on the
   screen and scales the coordinates so that they will be clipped
   correctly when plotting. The output is squared up to the larger
   dimension to clip the image to the boundaries.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ScaleForPlot(void)
{
   int j;
   REAL lxmin,   lxmax,
         lymin,   lymax,
         xsquare, ysquare,
         scale;

   /* Square up our PS output to the larger dimension. This means that
      the image will be clipped to the boundaries
   */
   ysquare = (PSxpicsize > PSypicsize) ? PSxpicsize/PSypicsize : 1.0;
   xsquare = (PSxpicsize < PSypicsize) ? PSypicsize/PSxpicsize : 1.0;

   /* Calc. the displayed limits in terms of true coords.              */
   lxmin    = -(HalfScrWidth  * mol[0].h);
   lxmax    =   HalfScrWidth  * mol[0].h;
   lymin    = -(HalfScrHeight * mol[0].h / Aspect);
   lymax    =   HalfScrHeight * mol[0].h / Aspect;

   /* Scale down by the bigger dimension                               */
   scale = (lxmax-lxmin > lymax-lymin) ? lxmax-lxmin : lymax-lymin;

   /* Now scale into the mol[].PSx/y arrays                            */
   for (j=0;j<NAtom;j++)
   {
      mol[j].PSx = xsquare * (mol[j].x-lxmin)/scale;
      mol[j].PSy = ysquare * (mol[j].y-lymin)/scale;
   }

   return(0);
}

/************************************************************************/
/*>static int lxSlabCut(int a, int b, REAL end[4])
   -----------------------------------------------
*//**

   \param[in]     a        An atom (index into mol[])
   \param[in]     b        Another, the line's other end
   \param[out]    end      The part of the line a-b inside the slab, in
                           the plot (PSx, PSy of its ends: a's end
                           first)
   \return                 FALSE if none of it is (it is not drawn)

   Linux: the panel's slab (slab.c) cuts the plot's lines as the display
   cuts them: each at the depths LxSlabDepth() in front of and behind
   the display's centre (LxGLDepth()), its depth changing along it as
   its ends' do; the whole line with no slab. None if Clip takes
   either end's residue away (LxClipped(); 02.01.27), as the display
   leaves it out.

-  31.12.26 Original   By: CLAUDE
-  01.01.27 Clip's limits too   By: CLAUDE
-  02.01.27 Clip by the residue, not cutting   By: CLAUDE
*/
static int lxSlabCut(int a, int b, REAL end[4])
{
   double limit = LxSlabDepth(),
          za    = LxGLAxis(a, LX_CLIP_Z),
          zb    = LxGLAxis(b, LX_CLIP_Z),
          from  = 0.0,
          to    = 1.0,
          t1, t2, swap;

   if(LxClipped(a) || LxClipped(b)) return(FALSE);
   if(limit > 0.0 && za == zb)
   {
      if(fabs(za) > limit) return(FALSE);
   }
   else if(limit > 0.0)
   {
      t1 = ( limit - za) / (zb - za);
      t2 = (-limit - za) / (zb - za);
      if(t1 > t2)
      {
         swap = t1;
         t1   = t2;
         t2   = swap;
      }
      if(t1 > from) from = t1;
      if(t2 < to)   to   = t2;
      if(from > to) return(FALSE);
   }
   end[0] = mol[a].PSx + from * (mol[b].PSx - mol[a].PSx);
   end[1] = mol[a].PSy + from * (mol[b].PSy - mol[a].PSy);
   end[2] = mol[a].PSx + to   * (mol[b].PSx - mol[a].PSx);
   end[3] = mol[a].PSy + to   * (mol[b].PSy - mol[a].PSy);
   return(TRUE);
}

/************************************************************************/
/*>static void hpglTraces(void)
   ----------------------------
*//**

   Display > Set Style's CA traces in the HPGL plot: each CA shown
   joined to the next (LxTraceNext()), clipped to the picture and the
   slab as the bonds are, with the thinner pen if either is behind
   (depth cueing).

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Cut by the slab (lxSlabCut())   By: CLAUDE
*/
static void hpglTraces(void)
{
   int  j, i, x1, y1, x2, y2;
   REAL end[4];

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j) || (i = LxTraceNext(j)) < 0) continue;
      if(!lxSlabCut(j, i, end)) continue;
      x1 = (int)(100000.0 * end[0]);
      y1 = (int)(100000.0 * end[1]);
      x2 = (int)(100000.0 * end[2]);
      y2 = (int)(100000.0 * end[3]);
      if(CSClip(&x1, &y1, &x2, &y2, 0, 0, 100000, 100000)) continue;
      HPGLPen((DepthCueFlag && (mol[j].z < 0.0 || mol[i].z < 0.0))
              ? 2 : 1);
      HPGLMove(x1 / 100000.0, y1 / 100000.0);
      HPGLDraw(x2 / 100000.0, y2 / 100000.0);
   }
}

/************************************************************************/
/*>int doHPGLPlot(void)
   --------------------
*//**

   \return                 Always 0

   Actually plots an HPGL file. Calls ScaleForPlot().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Added support for crosses on unlinked atoms (oops!).
-  27.12.26 Linux: Set Style's CA traces (hpglTraces()) (By: CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Linux: the slab cuts the bonds (lxSlabCut()); no cross or
            label outside it   By: CLAUDE
*/
int doHPGLPlot(void)
{
   int   linknum,
         offset,
         behind   = FALSE,
         thinit   = FALSE,
         thickit  = FALSE,
         j,
         x1i,  y1i,
         x2i,  y2i;
   REAL lastx = 99999.9,
         lasty = 99999.9,
         x1,   y1,
         x2,   y2,
         lxend[4];   /* Linux: a bond's part inside the slab           */
   char  string[20];

   HPGLInit();
   HPGLPen(1);
   if(boxit)
   {
      HPGLMove((REAL)0.0,(REAL)0.0);
      HPGLDraw((REAL)1.0,(REAL)0.0);
      HPGLDraw((REAL)1.0,(REAL)1.0);
      HPGLDraw((REAL)0.0,(REAL)1.0);
      HPGLDraw((REAL)0.0,(REAL)0.0);
   }
   ScaleForPlot();

   /* For each atom                                                    */
   for(j=0;j<NAtom;j++)
   {
      linknum = 0;


      if(mol[j].unlinked && LX_HIDE(j)) continue;
      /* Linux: no cross outside the slab                              */
      if(mol[j].unlinked && LxSlabbed(j)) continue;
      /* If unlinked draw a cross                                      */
      if(mol[j].unlinked)
      {
         if(DepthCueFlag)
         {
            /* If depth cueing, see if coord is behind 0.0             */
            if(mol[j].z < 0.0)
            {
               /* If so, change thickness if not already behind        */
               if(!behind)
               {
                  /* Set thin line                                     */
                  HPGLPen(2);
                  behind  = TRUE;
                  thickit = FALSE;
               }
            }
            else
            {
               /* Coord is > 0.0, so thicken if not already in front   */
               if(behind)
               {
                  /* Set thick line                                    */
                  HPGLPen(1);
                  behind  = FALSE;
                  thickit = FALSE;
               }
            }
         }

         HPGLCross(mol[j].PSx,mol[j].PSy,(REAL)4.0);
      }
      else
      {
         /* For each possible link, while there _is_ a link            */
         while((linknum<MAXLINK) && mol[j].link[linknum] != 0)
         {
            /* Get the link offset                                     */
            offset = mol[j].link[linknum];
            if(LX_HIDE(j) || LX_HIDE(j+offset))   /* hidden (H, water) */
            {
               linknum++;
               continue;
            }
            if(DepthCueFlag)
            {
               /* If we're depth cueing, see if either atom is behind 0.0
               */
               if((mol[j].z < 0.0) || (mol[j+offset].z) < 0.0)
               {
                  /* If so, are we already behind                      */
                  if(!behind)
                  {
                     behind = TRUE;
                     thinit = TRUE;
                  }
               }
               else
               {
                  /* Choose the standard thickness                     */
                  if(behind)
                  {
                     behind  = FALSE;
                     thickit = TRUE;
                  }
               }
            }

            /* Linux: the part of the bond inside the slab             */
            if(!lxSlabCut(j, j+offset, lxend))
            {
               linknum++;
               continue;
            }

            /* We'll work to 5dp                                       */
            x1i = (int)((REAL)100000.0 * lxend[0]);
            y1i = (int)((REAL)100000.0 * lxend[1]);
            x2i = (int)((REAL)100000.0 * lxend[2]);
            y2i = (int)((REAL)100000.0 * lxend[3]);

            if(!CSClip(&x1i,&y1i,&x2i,&y2i, 0,0,100000,100000))
            {

               x1 = (REAL)x1i/(REAL)100000.0;
               y1 = (REAL)y1i/(REAL)100000.0;
               x2 = (REAL)x2i/(REAL)100000.0;
               y2 = (REAL)y2i/(REAL)100000.0;

               if(x1==lastx && y1==lasty)
               {
                  if(thinit)
                  {
                     thinit = FALSE;
                     HPGLPen(2);
                     HPGLMove(x1,y1);
                  }
                  else if(thickit)
                  {
                     thickit = FALSE;
                     HPGLPen(1);
                     HPGLMove(x1,y1);
                  }
                  HPGLDraw(x2,y2);
                  lastx = x2;
                  lasty = y2;
               }
               else if(x2==lastx && y2==lasty)
               {
                  if(thinit)
                  {
                     thinit = FALSE;
                     HPGLPen(2);
                     HPGLMove(x2,y2);
                  }
                  else if(thickit)
                  {
                     thickit = FALSE;
                     HPGLPen(1);
                     HPGLMove(x2,y2);
                  }
                  HPGLDraw(x1,y1);
                  lastx = x1;
                  lasty = y1;
               }
               else
               {
                  if(thinit)
                  {
                     thinit = FALSE;
                     HPGLPen(2);
                     HPGLMove(x2,y2);
                  }
                  else if(thickit)
                  {
                     thickit = FALSE;
                     HPGLPen(1);
                     HPGLMove(x2,y2);
                  }

                  HPGLMove(x1,y1);
                  HPGLDraw(x2,y2);
                  lastx = x2;
                  lasty = y2;
               }
            }

            /* Increment the link number                               */
            linknum++;
         }
      }
   }
   /* Linux: Display > Set Style's CA traces                           */
   hpglTraces();


   /* Do HPGL labels                                                   */
   HPGLFont(0,labelsize);
   HPGLPen(2);

   for(j=0;j<NAtom;j++)
   {
      /* Linux: none outside the slab                                  */
      if(mol[j].label && !LX_HIDE(j) && !LxSlabbed(j))
      {
         LxAtomLabel(j,string,sizeof(string));  /* with chain, insert  */

         if((mol[j].PSx > 0.0) && (mol[j].PSx < 1.0) &&
            (mol[j].PSy > 0.0) && (mol[j].PSy < 1.0))
            HPGLLText(mol[j].PSx,mol[j].PSy,string);
      }
   }

   return(0);
}

/************************************************************************/
/*>int doWriteDef(struct FileHandle *fh)
   -------------------------------------
*//**

   \param[in]     fh       The file
   \return                 Always 0

   Actually write an AmigaDOS defaults file

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  27.12.26 Linux: BALLRADIUS and STICKRADIUS (By: CLAUDE)
-  27.12.26 Linux: DIMSTYLE (By: CLAUDE)
-  28.12.26 Linux: no PEN lines (no PEN command now) (By: CLAUDE)
-  29.12.26 Linux: WIRERADIUS and BACKBONERADIUS (By: CLAUDE)
-  31.12.26 Linux: buffer long enough for CONVERT's command (By: CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int doWriteDef(struct FileHandle *fh)
{
   char     buffer[LARGEBUFF];   /* CONVERT's: up to SMALLBUFF chars   */

   /* SIZE x y                                                         */
   sprintf(buffer,"SIZE %6.3f %6.3f\n",PSxpicsize,PSypicsize);
   myputs(fh,buffer);

   /* OFFSET x y                                                       */
   sprintf(buffer,"OFFSET %6.3f %6.3f\n",PSxoffset,PSyoffset);
   myputs(fh,buffer);

   /* EPSF                                                             */
   if(EPSF) myputs(fh,"EPSF\n");

   /* OUTLINE or NOOUTLINE                                             */
   if(boxit) myputs(fh,"OUTLINE\n");
   else      myputs(fh,"NOOUTLINE\n");

   /* CONVERT command                                                  */
   sprintf(buffer,"CONVERT %s\n",ConvertCommand);
   myputs(fh,buffer);

   /* ASPECT ratio                                                     */
   sprintf(buffer,"ASPECT %6.3f\n",Aspect);
   myputs(fh,buffer);

   /* SHOWCOORDS                                                       */
   if(showcoords) myputs(fh,"SHOWCOORDS\n");

   /* DEPTHCUE                                                         */
   if(DepthCueFlag) myputs(fh,"DEPTHCUE\n");
   else             myputs(fh,"NODEPTHCUE\n");

   /* ROTSTEP step                                                     */
   sprintf(buffer,"ROTSTEP %f\n",rotstep);
   myputs(fh,buffer);

   /* TRANSSTEP step                                                   */
   sprintf(buffer,"TRANSSTEP %f\n",transstep);
   myputs(fh,buffer);

   /* MAGSTEP step                                                     */
   sprintf(buffer,"MAGSTEP %f\n",magstep);
   myputs(fh,buffer);

   /* LABELSIZE size                                                   */
   sprintf(buffer,"LABELSIZE %d\n",labelsize);
   myputs(fh,buffer);

   /* LABELFONT font                                                   */
   sprintf(buffer,"LABELFONT %s\n",labelfont);
   myputs(fh,buffer);

   /* DISPLAY x y                                                      */
   sprintf(buffer,"DISPLAY %d %d\n",ScreenWidth,ScrHeight);
   myputs(fh,buffer);


   /* LABELPEN colour                                                  */
   /* Linux: colours as #RRGGBB; and the display's background          */
   sprintf(buffer,"LABELPEN #%06lX\n",lx_rgb(labelpen));
   myputs(fh,buffer);
   sprintf(buffer,"BACKCOLOUR #%06lX\n",lx_rgb(LxBackground));
   myputs(fh,buffer);
   /* and depth cueing's dimming (Set Colours' Dimming:)               */
   sprintf(buffer,"DIMMING %d\nDIMSTYLE %s\n",LxDimming,
           gGradualDim ? "GRADUAL" : "STEP");
   myputs(fh,buffer);
   /* and the ball and stick sizes (Render > Settings)                 */
   sprintf(buffer,"BALLRADIUS %.2f\nSTICKRADIUS %.2f\n",gBallRadius,
           gStickRadius[LX_STICK_BALL]);
   myputs(fh,buffer);
   sprintf(buffer,"WIRERADIUS %.2f\nBACKBONERADIUS %.2f\n",
           gStickRadius[LX_STICK_WIRE],gStickRadius[LX_STICK_TRACE]);
   myputs(fh,buffer);

   /* CPK display mode                                                 */
   switch(CPKMode)
   {
      case 1: myputs(fh,"PREVIEW\n");
              break;
      case 2: myputs(fh,"SHADE\n");
              break;
      case 3: myputs(fh,"RAYTRACE\n");
              break;
   }

   /* CPK screen type                                                  */
   switch(CPKDisplay)
   {
      case 1: myputs(fh,"HAM\n");
              break;
      case 2: myputs(fh,"EHB\n");
              break;
   }

   /* CPK surface type                                                 */
   switch(CPKSurface)
   {
      case 1: myputs(fh,"SHINY\n");
              break;
      case 2: myputs(fh,"MATT\n");
              break;
   }

   /* CPK rendering size                                               */
   switch(CPKSize)
   {
      case 1: myputs(fh,"CPKSIZE FULL\n");
              break;
      case 2: myputs(fh,"CPKSIZE HALF\n");
              break;
      case 4: myputs(fh,"CPKSIZE QUARTER\n");
              break;
      case 8: myputs(fh,"CPKSIZE EIGHTH\n");
              break;
   }

   /* BACKGROUND r g b                                                 */
   sprintf(buffer,"BACKGROUND %5.3f %5.3f %5.3f\n",CPKBack[0],
                                                      CPKBack[1],
                                                      CPKBack[2]);
   myputs(fh,buffer);

   /* AMBIENT r g b                                                    */
   sprintf(buffer,"AMBIENT %5.3f %5.3f %5.3f\n",CPKAmb[0],
                                                   CPKAmb[1],
                                                   CPKAmb[2]);
   myputs(fh,buffer);

   /* YOFFSET n                                                        */
   if(CPKYoff)
   {
      sprintf(buffer,"YOFFSET %d\n",CPKYoff);
      myputs(fh,buffer);
   }

   /* DISPOSE                                                          */
   if(CPKDispose) myputs(fh,"DISPOSE\n");

   return(0);
}

/************************************************************************/
/*>int CheckUnlinked(void)
   -----------------------
*//**

   \return                 Always 0

   Check through the structure to mark unlinked atoms

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CheckUnlinked(void)
{
   int j,
       k,
       offset;

   /* Start off assuming all atoms are unlinked                        */
   for(j=0; j<NAtom; j++)
      mol[j].unlinked = TRUE;

   /* Now mark all atoms which have links specified as being linked    */
   for(j=0; j<NAtom; j++)
   {
      if(mol[j].link[0])
      {
         /* Set this one                                               */
         mol[j].unlinked = FALSE;
         /* Now set all linked atoms                                   */
         for(k=0; k<MAXLINK; k++)
         {
            /* Break if we've run out of links                         */
            offset = mol[j].link[k];
            if(!offset) break;
            /* Set the linked atom                                     */
            mol[j+offset].unlinked = FALSE;
         }
      }
   }

   return(0);
}

/************************************************************************/
/*>int ShowTorAngle(struct RastPort *ras_p)
   ----------------------------------------
*//**

   \param[in]     ras_p    The RastPort
   \return                 Always 0

   Calc the torsion angle being rotated and display it on the screen.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ShowTorAngle(struct RastPort *ras_p)
{
   REAL tor;
   char  string[32];

   tor = phi(mol[tor3].x,mol[tor3].y,mol[tor3].z,
             mol[tor1].x,mol[tor1].y,mol[tor1].z,
             mol[tor2].x,mol[tor2].y,mol[tor2].z,
             mol[tor4].x,mol[tor4].y,mol[tor4].z);
   tor *= 180.0;
   tor /= PI;
   sprintf(string,"Tor: %7.2f",tor);
   /* Linux: in the status bar too, as it changes                      */
   {
      char status[64];
      sprintf(status,"Torsion angle: %.2f\xc2\xb0",(double)tor);
      lx_status(status);
   }

   SetAPen(ras_p,labelpen);

   Move(ras_p,10,20);
   Text(ras_p,string,strlen(string));

   return(0);
}

/************************************************************************/
/*>int GroupMenusOff(int flag)
   ---------------------------
*//**

   \param[in]     flag     1 for Move, 2 for Torsion
   \return                 Always 0

   Switch off menus for group movement. If flag is 1, this is for Move.
   If flag is 2, this is for Torsion.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Add Fragment greyed too (now in Modify)   By: CLAUDE
-  29.12.26 Display > Reset View too   By: CLAUDE
-  31.12.26 Display > Orientate too   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int GroupMenusOff(int flag)
{
   /* Whole Menus                                                      */
   OffMenu(DWindow,MenuNumProject);
   OffMenu(DWindow,MenuNumRender);
   OffMenu(DWindow,MenuNumSpaceFill);
   /* Items in Modify menu                                             */
   OffMenu(DWindow,MenuNumMakeBond);
   OffMenu(DWindow,MenuNumBreakBond);
   OffMenu(DWindow,MenuNumKillUnlink);
   /* Linux: Set View (in Display) and Add Fragment (in Modify; greyed
      with File before 28.12.26 By: CLAUDE)
   */
   OffMenu(DWindow,MenuNumSetView);
   OffMenu(DWindow,MenuNumAddFrag);
   LxMenuPathSensitive("Display/Reset View", FALSE);       /* 29.12.26 */
   LxMenuPathSensitive("Display/Orientate", FALSE);        /* 31.12.26 */

   /* Items depending on flag                                          */
   switch(flag)
   {
   case 1:
      OffMenu(DWindow,MenuNumTorsion);
      break;
   case 2:
      OffMenu(DWindow,MenuNumMoveGroup);
      break;
   default:
      break;
   }

   return(0);
}

/************************************************************************/
/*>int GroupMenusOn(int flag)
   --------------------------
*//**

   \param[in]     flag     1 after Move, 2 after Torsion
   \return                 Always 0

   Switch on menus which have been switched off for group movement. If
   flag is 1, this is after Move. If flag is 2, this is after Torsion.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Add Fragment too (now in Modify)   By: CLAUDE
-  29.12.26 Display > Reset View too   By: CLAUDE
-  31.12.26 Display > Orientate too   By: CLAUDE
-  31.12.26 Move Group and Torsion as LxModifyMenus() says   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int GroupMenusOn(int flag)
{
   /* Whole Menus                                                      */
   OnMenu(DWindow,MenuNumProject);
   OnMenu(DWindow,MenuNumRender);
   OnMenu(DWindow,MenuNumSpaceFill);
   /* Items in Modify menu                                             */
   OnMenu(DWindow,MenuNumMakeBond);
   OnMenu(DWindow,MenuNumBreakBond);
   OnMenu(DWindow,MenuNumKillUnlink);
   /* Linux: Set View (in Display) and Add Fragment (in Modify; greyed
      with File before 28.12.26 By: CLAUDE)
   */
   OnMenu(DWindow,MenuNumSetView);
   OnMenu(DWindow,MenuNumAddFrag);
   LxMenuPathSensitive("Display/Reset View", TRUE);        /* 29.12.26 */
   LxMenuPathSensitive("Display/Orientate", TRUE);         /* 31.12.26 */

   /* Items depending on flag                                          */
   switch(flag)
   {
   case 1:
      OnMenu(DWindow,MenuNumTorsion);
      break;
   case 2:
      OnMenu(DWindow,MenuNumMoveGroup);
      break;
   default:
      break;
   }


   /* Linux: greyed if any atom shown is CPK or Cartoon (31.12.26
      By: CLAUDE)
   */
   LxModifyMenus();

   return(0);
}

/************************************************************************/
/*>int CopyItem(ENTRY *molout, ENTRY molin)
   ----------------------------------------
*//**

   \param[in,out] molout   The item copied to
   \param[in]     molin    The item copied
   \return                 Always 0

   Copy an item in the mol atom array. This is used by KillUnlink() to
   shift all the atoms after a deleted atom back down the array.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CopyItem(ENTRY *molout,
             ENTRY molin)
{
   int j;

   molout->truex  = molin.truex;
   molout->truey  = molin.truey;
   molout->truez  = molin.truez;
   molout->x      = molin.x;
   molout->y      = molin.y;
   molout->z      = molin.z;
   molout->PSx    = molin.PSx;
   molout->PSy    = molin.PSy;
   molout->dispx  = molin.dispx;
   molout->dispy  = molin.dispy;
   for(j=0; j<MAXLINK; j++)
   {
      molout->link[j]   = molin.link[j];
      molout->colour[j] = molin.colour[j];
   }
   molout->resnum = molin.resnum;
   molout->group  = molin.group;
   molout->label  = molin.label;
   molout->atcol  = molin.atcol;
   molout->unlinked = molin.unlinked;
   strcpy(molout->atnam,  molin.atnam);
   strcpy(molout->resnam, molin.resnam);
   strcpy(molout->chain,  molin.chain);
   strcpy(molout->insert, molin.insert);

   return(0);
}

/************************************************************************/
/*>int BlankItem(ENTRY *molout)
   ----------------------------
*//**

   \param[in,out] molout   The item blanked
   \return                 Always 0

   Blank an item in the mol array.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int BlankItem(ENTRY *molout)
{
   int j;

   molout->truex  = 0.0;
   molout->truey  = 0.0;
   molout->truez  = 0.0;
   molout->x      = 0.0;
   molout->y      = 0.0;
   molout->z      = 0.0;
   molout->PSx    = 0.0;
   molout->PSy    = 0.0;
   molout->dispx  = 0;
   molout->dispy  = 0;
   for(j=0; j<MAXLINK; j++)
   {
      molout->link[j]   = 0;
      molout->colour[j] = 0;
   }
   molout->resnum = 0;
   molout->group  = 0;
   molout->label  = 0;
   molout->atcol  = 0;
   molout->unlinked  = 0;
   molout->atnam[0]  = '\0';
   molout->resnam[0] = '\0';
   molout->chain[0]  = '\0';
   molout->insert[0] = '\0';

   return(0);
}

/* MakeTrue(): unused (V1.1 replaced it with MakeTrueFit()), kept      */
/* as it was                                                           */
#if 0
/************************************************************************/
/*>MakeTrue(int x, int y, int z)
   -----------------------------
*//**

   \param[in]     x        1 or -1 for the rotation about x just done,
                           else 0
   \param[in]     y        The same for y
   \param[in]     z        The same for z
   \return                 Always 0

   This routine applies the rotations just done to a group on screen to
   the same group in the true coordinates. Just one rotation is
   performed, but this means calculating appropriate sin's & cos's

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
MakeTrue(int x,
         int y,
         int z)
{
   int   j;
   REAL ang,
         sinang,cosang,
         tempx,tempy,tempz;

   /* Move group to origin                                             */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].truex -= TCofG[0];
         mol[j].truey -= TCofG[1];
         mol[j].truez -= TCofG[2];
      }
   }

   if(x)
   {
      ang = abs(x) * (PI*rotstep/180.0);
      sinang = sin(ang);
      cosang = cos(ang);
      if(x > 0)
      {
         for (j=0; j<NAtom; j++)
         {
            if(mol[j].group == group)
            {
               tempy = (mol[j].truey * cosang) - (mol[j].truez * sinang);
               tempz = (mol[j].truey * sinang) + (mol[j].truez * cosang);
               mol[j].truey = tempy;
               mol[j].truez = tempz;
            }
         }
      }
      else
      {
         for (j=0; j<NAtom; j++)
         {
            if(mol[j].group == group)
            {
               tempy = (mol[j].truey * cosang) + (mol[j].truez * sinang);
               tempz = (mol[j].truez * cosang) - (mol[j].truey * sinang);
               mol[j].truey = tempy;
               mol[j].truez = tempz;
            }
         }
      }
   }
   else if(y)
   {
      ang = abs(y) * (PI*rotstep/180.0);
      sinang = sin(ang);
      cosang = cos(ang);
      if(y > 0)
      {
         for (j=0; j<NAtom; j++)
         {
            if(mol[j].group == group)
            {
               tempx = (mol[j].truex * cosang) - (mol[j].truez * sinang);
               tempz = (mol[j].truex * sinang) + (mol[j].truez * cosang);
               mol[j].truex = tempx;
               mol[j].truez = tempz;
            }
         }
      }
      else
      {
         for (j=0; j<NAtom; j++)
         {
            if(mol[j].group == group)
            {
               tempx = (mol[j].truex * cosang) + (mol[j].truez * sinang);
               tempz = (mol[j].truez * cosang) - (mol[j].truex * sinang);
               mol[j].truex = tempx;
               mol[j].truez = tempz;
            }
         }
      }
   }
   else if(z)
   {
      ang = abs(z) * (PI*rotstep/180.0);
      sinang = sin(ang);
      cosang = cos(ang);
      if(z > 0)
      {
         for (j=0; j<NAtom; j++)
         {
            if(mol[j].group == group)
            {
               tempx = (mol[j].truex * cosang) - (mol[j].truey * sinang);
               tempy = (mol[j].truex * sinang) + (mol[j].truey * cosang);
               mol[j].truex = tempx;
               mol[j].truey = tempy;
            }
         }
      }
      else
      {
         for (j=0; j<NAtom; j++)
         {
            if(mol[j].group == group)
            {
               tempx = (mol[j].truex * cosang) + (mol[j].truey * sinang);
               tempy = (mol[j].truey * cosang) - (mol[j].truex * sinang);
               mol[j].truex = tempx;
               mol[j].truey = tempy;
            }
         }
      }
   }

   /* Move group back from origin                                      */
   for(j=0;j<NAtom;j++)
   {
      if(mol[j].group == group)
      {
         mol[j].truex += TCofG[0];
         mol[j].truey += TCofG[1];
         mol[j].truez += TCofG[2];
      }
   }

   return(0);
}
#endif
