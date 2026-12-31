/************************************************************************/
/**

   Program:    MoGLi
   \file       PDLib.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Prototypes for the palette and IFF routines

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
   Prototypes for the colour palette window and IFF picture writing.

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
#ifndef ROUTINES_PDLIB_H
#define ROUTINES_PDLIB_H

int DoColorWindow(struct Screen *scrn, int x, int y, int n, int flag);
int WriteIFF(struct Window *wind, struct Screen *scrn, char *file,
             int flag);

#endif /* ROUTINES_PDLIB_H                                             */
