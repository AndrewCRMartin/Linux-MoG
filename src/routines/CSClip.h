/************************************************************************/
/**

   Program:    MoGLi
   \file       CSClip.h

   \version    V1.1.1
   \date       31.12.26
   \brief      Include file for Cohen-Sutherland Clipping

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
   Simply defines prototypes for the CSClip() routine

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.12.92 Quadrant() and ClipEdge() static
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_CSCLIP_H
#define ROUTINES_CSCLIP_H

/* Function prototypes for CSClip.c                                    */
int   CSClip(  int *x0in,
               int *y0in,
               int *x1in,
               int *y1in,
               int left,
               int up,
               int right,
               int down);

#endif /* ROUTINES_CSCLIP_H                                            */
