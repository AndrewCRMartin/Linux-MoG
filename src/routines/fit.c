/************************************************************************/
/**

   Program:    MoGLi
   \file       fit.c

   \version    V1.2.1
   \date       31.12.26
   \brief      Least squares fitting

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
   Least squares fitting.

**************************************************************************

   Usage:
   ======
   matfit(x1,x2,rm,n,iw,wt1,flag,column)
   Input:   COOR  *x1         First array of coordinates
            COOR  *x2         Second array of coordinates
            int   n           Number of coordinates
            int   iw          1: Use weights array
                              0: Ignore weights array
            int   flag        1: Issue internal messages
                              0: Don't give internal messages
            int   column      1: Output a column-wise matrix (often used
                                 by FORTRAN)
                              0: Output a standard row-wise matrix.
   Output:  double rm[3][3]    Returned rotation matrix

   Passed two coordinate arrays both centred around the origin and,
   optionally, an array of weights, returns a rotation matrix.

**************************************************************************

   Revision History:
   =================
-  V1.1.0    01.06.92 ANSIed and static'd
-  V1.2.0    08.12.92 Changed abs() to ABS() using macros.h. Includes
                      stdio.h
-  V1.2.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <math.h>
#include <stdio.h>


#include "fit.h"
#include "macros.h"

/************************************************************************/
/* Prototypes
*/
int matfit(COOR *x1, COOR *x2, double rm[3][3], int n,
              int iw, double *wt1, int flag, int column);
static int qikfit(double umat[3][3],
                  double rm[3][3],
                  int   column);


/************************************************************************/
/*>int matfit(COOR *x1, COOR *x2, double rm[3][3], int n, int iw,
              double *wt1, int flag, int column)
   --------------------------------------------------------------
*//**

   \param[in]     x1       First coordinate array
   \param[in]     x2       Second coordinate array
   \param[out]    rm       Rotation matrix
   \param[in]     n        Number of points
   \param[in]     iw       Flag to use the weights
   \param[in]     wt1      Weight array
   \param[in]     flag     Flag for messages from here
   \param[in]     column   Flag for the matrix column-wise
   \return                 1 for success, 0 for an error

   Fit coordinate array x1 to x2 both centred around the origin and of
   length n. Optionally weighted with the wt1 array if iw flag is set. If
   flag is set, error messages will be issued internally. If column is
   set the matrix will be returned column-wise rather than row-wise.
   Returns 1 for success, 0 for error.

-  04.02.91 Original   By: ACRM
-  01.06.92 ANSIed & doc'd
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int matfit(COOR    *x1,        /* First coord array                    */
           COOR    *x2,        /* Second coord array                   */
           double   rm[3][3],   /* Rotation matrix                     */
           int     n,          /* Number of points                     */
           int     iw,         /* Flag to use weights                  */
           double   *wt1,       /* Weight array                        */
           int     flag,       /* Internal messages                    */
           int     column)     /* Column-wise output                   */
{
   int i,j;
   double umat[3][3];


   if(n<2)
   {
      if(flag)
      {
         printf("MatFit(): Number of points being fitted is less than "
                "3\n");
      }
      return(0);
   }

   if(iw)
   {
      for(i=0;i<3;i++)
      {
         for(j=0;j<3;j++) umat[i][j] = 0.0;

         for(j=0;j<n;j++)
         {
            switch(i)
            {
               case 0:
                  umat[i][0] += wt1[j] * x1[j].x * x2[j].x;
                  umat[i][1] += wt1[j] * x1[j].x * x2[j].y;
                  umat[i][2] += wt1[j] * x1[j].x * x2[j].z;
                  break;
               case 1:
                  umat[i][0] += wt1[j] * x1[j].y * x2[j].x;
                  umat[i][1] += wt1[j] * x1[j].y * x2[j].y;
                  umat[i][2] += wt1[j] * x1[j].y * x2[j].z;
                  break;
               case 2:
                  umat[i][0] += wt1[j] * x1[j].z * x2[j].x;
                  umat[i][1] += wt1[j] * x1[j].z * x2[j].y;
                  umat[i][2] += wt1[j] * x1[j].z * x2[j].z;
                  break;
            }
         }
      }
   }
   else
   {
      for(i=0;i<3;i++)
      {
         for(j=0;j<3;j++) umat[i][j] = 0.0;

         for(j=0;j<n;j++)
         {
            switch(i)
            {
               case 0:
                  umat[i][0] += x1[j].x * x2[j].x;
                  umat[i][1] += x1[j].x * x2[j].y;
                  umat[i][2] += x1[j].x * x2[j].z;
                  break;
               case 1:
                  umat[i][0] += x1[j].y * x2[j].x;
                  umat[i][1] += x1[j].y * x2[j].y;
                  umat[i][2] += x1[j].y * x2[j].z;
                  break;
               case 2:
                  umat[i][0] += x1[j].z * x2[j].x;
                  umat[i][1] += x1[j].z * x2[j].y;
                  umat[i][2] += x1[j].z * x2[j].z;
                  break;
            }
         }
      }
   }
   qikfit(umat,rm,column);

   return(1);
}

/************************************************************************/
/* Convergence cutoffs
*/
#define SMALL 1.0e-20
#define SMALSN 1.0e-10

/************************************************************************/
/*>static int qikfit(double umat[3][3], double rm[3][3], int column)
   -----------------------------------------------------------------
*//**

   \param[in,out] umat     The correlation matrix (changed)
   \param[out]    rm       The rotation matrix
   \param[in]     column   Flag for the matrix column-wise
   \return                 Always 0

   Does the actual fitting for matfit().

-  04.02.91 Original   By: ACRM
-  01.06.92 ANSIed & doc'd
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
static int qikfit(double umat[3][3],
                  double rm[3][3],
                  int   column)
{

   double rot[3][3],
         turmat[3][3],
         c[3][3],
         coup[3],
         dir[3],
         step[3],
         v[3],
         rtsum,rtsump,
         stp,stcoup,
         ud,tr,ta,cs,sn,ac,
         delta,
         gfac,
         cle,clep = 1.0;
   int   i,j,k,l,m,
         jmax,
         ncyc,
         nsteep,
         nrem;

   /* Rotate repeatedly to reduce couple about initial direction to zero.
      Clear the rotation matrix
   */
   for(l=0;l<3;l++)
   {
      for(m=0;m<3;m++)
         rot[l][m] = 0.0;
      rot[l][l] = 1.0;
   }
   for(i=0;i<3;i++) step[i]=0.0;    /* Linux: as the first cycle's     */

   /* Copy vmat[][] (sp) into umat[][] (dp)                            */
   jmax = 30;
   rtsum = umat[0][0] + umat[1][1] + umat[2][2];
   delta = 0.0;

   for(ncyc=0;ncyc<jmax;ncyc++)
   {
      /* Modified CG. For first and every NSTEEP cycles, set previous
         step as zero and do an SD step
      */
      nsteep = 3;
      nrem = ncyc-nsteep*(int)(ncyc/nsteep);

      if(!nrem)
      {
         for(i=0;i<3;i++) step[i]=0.0;
         clep = 1.0;
      }

      /* Couple                                                        */
      coup[0] = umat[1][2]-umat[2][1];
      coup[1] = umat[2][0]-umat[0][2];
      coup[2] = umat[0][1]-umat[1][0];
      cle     =
         sqrt(coup[0]*coup[0] + coup[1]*coup[1] + coup[2]*coup[2]);

      /* Gradient vector is now -coup                                  */
      gfac = (cle/clep)*(cle/clep);

      /* Value of rtsum from previous step                             */
      rtsump = rtsum;
      /* deltap = delta; (unused)                                      */
      clep   = cle;
      if(cle < SMALL) break;

      /* Step vector conjugate to  previous                            */
      stp = 0.0;
      for(i=0;i<3;i++)
      {
         step[i]=coup[i]+step[i]*gfac;
         stp   += (step[i] * step[i]);
      }
      stp = 1.0/sqrt(stp);

      /* Normalised step                                               */
      for(i=0;i<3;i++) dir[i] = stp*step[i];

      /* Couple resolved along step direction                          */
      stcoup = coup[0]*dir[0] + coup[1]*dir[1] + coup[2]*dir[2];

      /* Component of UMAT along direction                             */
      ud = 0.0;
      for(l=0;l<3;l++)
         for(m=0;m<3;m++)
            ud += umat[l][m]*dir[l]*dir[m];


      tr = umat[0][0]+umat[1][1]+umat[2][2]-ud;
      ta = sqrt(tr*tr + stcoup*stcoup);
      cs=tr/ta;
      sn=stcoup/ta;

      /* If cs<0 then posiiton is unstable, so don't stop              */
      if((cs>0.0) && (ABS(sn)<SMALSN)) break;

      /* Turn matrix for correcting rotation:

         Symmetric part
      */
      ac = 1.0-cs;
      for(l=0;l<3;l++)
      {
         v[l] = ac*dir[l];
         for(m=0;m<3;m++)
            turmat[l][m] = v[l]*dir[m];
         turmat[l][l] += cs;
         v[l]=dir[l]*sn;
      }

      /* Asymmetric part                                               */
      turmat[0][1] -= v[2];
      turmat[1][2] -= v[0];
      turmat[2][0] -= v[1];
      turmat[1][0] += v[2];
      turmat[2][1] += v[0];
      turmat[0][2] += v[1];

      /* Update total rotation matrix                                  */
      for(l=0;l<3;l++)
      {
         for(m=0;m<3;m++)
         {
            c[l][m] = 0.0;
            for(k=0;k<3;k++)
               c[l][m] += turmat[l][k]*rot[k][m];
         }
      }

      for(l=0;l<3;l++)
         for(m=0;m<3;m++)
            rot[l][m] = c[l][m];

      /* Update umat tensor                                            */
      for(l=0;l<3;l++)
         for(m=0;m<3;m++)
         {
            c[l][m] = 0.0;
            for(k=0;k<3;k++)
               c[l][m] += turmat[l][k]*umat[k][m];
         }

      for(l=0;l<3;l++)
         for(m=0;m<3;m++)
            umat[l][m] = c[l][m];

      rtsum = umat[0][0] + umat[1][1] + umat[2][2];
      delta = rtsum - rtsump;

      /* If no improvement in this cycle then stop                     */
      if(ABS(delta)<SMALL) break;

      /* Next cycle                                                    */
   }

   /* rsum = rtsum; (unused)                                           */

   /* Copy rotation matrix for output                                  */
   if(column)
   {
      for(i=0;i<3;i++)
         for(j=0;j<3;j++)
            rm[j][i] = rot[i][j];
   }
   else
   {
      for(i=0;i<3;i++)
         for(j=0;j<3;j++)
            rm[i][j] = rot[i][j];
   }

   return(0);
}
