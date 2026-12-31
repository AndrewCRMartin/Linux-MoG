/************************************************************************/
/**

   Program:    MoGLi
   \file       chresize.c

   \version    V1.1.1
   \date       31.12.26
   \brief      Resize a character array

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
   chresize() takes an array with its old size (in bytes) and
   redimensions it to a new size.

**************************************************************************

   Usage:
   ======
   chresize(array, insize, outsize)
   I/O:     char     **array     The array to be redimensioned
   In:      int      insize      Size (in bytes) of the input array
            int      outsize     Size (in bytes) of the output array

   The routine should be called thus:
   char *array;
   array = (char *)malloc(insize * sizeof(char));
   chresize(&array, insize * sizeof(char), outsize * sizeof(char));

   The routine can also be used to resize non-character arrays:
   int *array;
   array = (int *)malloc(insize * sizeof(int));
   chresize((char **)&array, insize * sizeof(int), outsize *
   sizeof(int));

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.12.92 Includes stdlib.h
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdlib.h>

/************************************************************************/
/*>int chresize(char **array, int insize, int outsize)
   ---------------------------------------------------
*//**

   \param[in,out] array    The array (a pointer to it), replaced by the
                           new one
   \param[in]     insize   Its size
   \param[in]     outsize  The new size
   \return                 Always 0

   Makes a character array a new size, its characters copied to the new
   one.

-  08.12.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int chresize(char **array,
             int  insize,
             int  outsize)
{
   char *newarr;
   int   j;

   newarr = (char *)malloc(outsize);
   for(j=0; j<insize; j++) newarr[j] = (*array)[j];
   free(*array);

   *array = newarr;

   return(0);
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

-  08.12.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int main(void)
{
   int *seq,
       j;

   /* ** Allocate space for array and initialise it                    */
   seq = (int *)malloc(10 * sizeof(int));
   for(j=0; j<10; j++) seq[j] = j;

   /* ** Display it                                                    */
   printf("Input array:  ");
   for(j=0;j<10;j++) printf("%d ",seq[j]);
   printf("\n");

   /* ** Resize the array                                              */
   chresize((char **)&seq,10*sizeof(int),20*sizeof(int));

   /* ** Fill in the new part of the array                             */
   for(j=10; j<20; j++) seq[j] = j;

   /* ** Display it                                                    */
   printf("Output array: ");
   for(j=0;j<20;j++) printf("%d ",seq[j]);
   printf("\n");

   exit(0);
}

#endif