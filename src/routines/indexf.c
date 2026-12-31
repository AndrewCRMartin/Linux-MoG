/************************************************************************/
/**

   Program:    MoGLi
   \file       indexf.c

   \version    V1.2.1
   \date       31.12.26
   \brief      Index heapsort a double array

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
   This routine uses a heapsort to index a floating point array
   such that arrin[indx[j]] is in ascending order with j.
   It is modified from the FORTRAN version in 'Numerical Recipes'
   Page 233. This version correctly sorts from array element 0
   as opposed to 1 in the FORTRAN version.

**************************************************************************

   Usage:
   ======
   indexf(n,arrin,indx)
   Input:  n      int      Number of elements in array
           arrin  *double   Array to be indexed
   Output: indx   *int     Index array

**************************************************************************

   Revision History:
   =================
-  V1.0.0    23.06.90 Original
-  V1.1.0    01.06.92 ANSIed and autodoc'd
-  V1.2.0    19.07.93 Corrected bug (said j=l+1 rather than j=l+l). Oops!
-  V1.2.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <math.h>


/************************************************************************/
/*>int indexf(int n, double *arrin, int *indx)
   -------------------------------------------
*//**

   \param[in]     n        int      Number of elements in array
   \param[in]     arrin    *double   Array to be indexed
   \param[out]    indx     *int     Index array
   \return                 Always 0

   Index an array by Heapsort.

-  03.06.90 Original   By: ACRM
-  01.06.92 ANSIed and autodoc'd
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int indexf(int     n,
           double   *arrin,
           int     *indx)
{
   int   i,j,l,ir,indxt;
   double q;

#ifdef TRACE
   printf("Entered indexf()\n");
#endif
   for(j=0; j<n; j++) indx[j]=j;

   l=n/2+1;
   ir=n;

   while(1)
   {
      if(l>1)
      {
         indxt=indx[--l - 1];
         q=arrin[indxt];
      }
      else
      {
         indxt=indx[ir-1];
         q=arrin[indxt];
         indx[ir-1]=indx[0];
         if(--ir == 1)
         {
            indx[0]=indxt;
            return(0);
         }
      }
      i=l;
      j=l+l;

      while(j<=ir)
      {
         if(j<ir)
         {
            if(arrin[indx[j-1]] < arrin[indx[j]]) j++;
         }
         if(q<arrin[indx[j-1]])
         {
            indx[i-1]=indx[j-1];
            i=j;
            j+=j;
         }
         else
         {
            j=ir+1;
         }
      }
      indx[i-1]=indxt;
   }
}

/************************************************************************/
#ifdef DEMO
#include <stdio.h>
/************************************************************************/
/*>int main(void)
   --------------
*//**

   \return                 0

   A test of the routines in this file (compiled only for that).

-  23.06.90 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int main(void)
{
   double values[10];
   int   indx[10],j;

   values[0] = 1.5;
   values[1] = 15.5;
   values[2] = 25.2;
   values[3] = 1.47;
   values[4] = 2.64;
   values[5] = 2.766;
   values[6] = 25.457;
   values[7] = 290.536;
   values[8] = 5.43;
   values[9] = 7.98;

   indexf(10,values,indx);

   for(j=0; j<10; j++)
      printf("%d %lf\n",indx[j],values[indx[j]]);
}
#endif
