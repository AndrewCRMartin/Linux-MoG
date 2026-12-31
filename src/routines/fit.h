/************************************************************************/
/**

   Program:    MoGLi
   \file       fit.h

   \version    V1.1.1
   \date       31.12.26
   \brief      Include file for least-squares fitting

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
   Include file for least-squares fitting.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.12.92 Removed qikfit() prototype as is static
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_FIT_H
#define ROUTINES_FIT_H

typedef struct
{
   double x,y,z;
} COOR ;


/* Prototypes for functions defined in fit.c                           */
int matfit(COOR *x1,
           COOR *x2,
           double rm[3][3],
           int n,
           int iw,
           double *wt1,
           int flag,
           int column);

#endif /* ROUTINES_FIT_H                                               */
