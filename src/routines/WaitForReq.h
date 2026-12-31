/************************************************************************/
/**

   Program:    MoGLi
   \file       WaitForReq.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Include file for WaitForReq.c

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
   The routine waits until a requester gadget with the REQCLEAR flag set
   has been clicked. It returns the address of the gadget clicked. All
   the requester's gadgets may then be examined to find out what the user
   has done.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_WAITFORREQ_H
#define ROUTINES_WAITFORREQ_H

#include <exec/types.h>

extern APTR WaitForReq();

#endif /* ROUTINES_WAITFORREQ_H                                        */
