/************************************************************************/
/**

   Program:    MoGLi
   \file       myio.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Buffered line input from AmigaDOS files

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
   Buffered line input and output for AmigaDOS files (myio.c):
   mygets(), mygetsbuff() and myputs().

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
#ifndef ROUTINES_MYIO_H
#define ROUTINES_MYIO_H

#define MYIO_MAXBUFF 80
#include <dos/dos.h>


typedef struct
{
   int   firstcall,
         ngot,
         bufptr;
   char  buffer[MYIO_MAXBUFF];
}  IOBUFF;

/* Prototypes
*/
int mygets(struct FileHandle *file,
           char              *string,
           int               maxl)
;
int mygetsbuff(struct   FileHandle *file,
               char                *string,
               int                 maxl,
               IOBUFF              *iobuff)
;
int myputs(struct FileHandle *file,
           char              *string)
;

#endif /* ROUTINES_MYIO_H                                              */
