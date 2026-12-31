/************************************************************************/
/**

   Program:    MoGLi
   \file       HPGL.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Include file for HPGL support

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
   Include file for HPGL support.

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
#ifndef ROUTINES_HPGL_H
#define ROUTINES_HPGL_H

int HPGLInit(void);
int HPGLPen(int num);
int HPGLMove(double x,
             double y);
int HPGLDraw(double x,
             double y);
int HPGLLText(double x,
              double y,
              char *string);
int HPGLFont(int font,
             int size);
int HPGLCross(double x,
              double y,
              double size);
/************************************************************************/
#ifdef HPGL_MAIN
struct FileHandle *HPGLFile;

/************************************************************************/
#else
extern struct FileHandle *HPGLFile;

#endif

#endif /* ROUTINES_HPGL_H                                              */
