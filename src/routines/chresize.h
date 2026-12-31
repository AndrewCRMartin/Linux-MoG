/************************************************************************/
/**

   Program:    MoGLi
   \file       chresize.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Prototypes for chresize.c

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
   Prototypes for chresize.c: resizing an array of strings.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    09.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_CHRESIZE_H
#define ROUTINES_CHRESIZE_H

int chresize(char **array,
             int  insize,
             int  outsize)
;
int main()
;

#endif /* ROUTINES_CHRESIZE_H                                          */
