/************************************************************************/
/**

   Program:    MoGLi
   \file       ps.h

   \version    V1.9.1
   \date       31.12.26
   \brief      Include file for PostScript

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
   Include file for using with PSRoutines.c
   Variables are defined only from the main program. Otherwise they
   are referenced as external.

**************************************************************************

   Usage:
   ======
   Expects MAIN to be defined in the main program file
   Expects PSMAIN to be defined in PSRoutines.c

**************************************************************************

   Revision History:
   =================
-  V1.7AMIGA 25.02.91 Fixed prototypes and definition of PSFile.
-  V1.9.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_PS_H
#define ROUTINES_PS_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <dos/dosextens.h>

#ifdef PSMAIN
   double  PSxpicsize = 5.0,
          PSypicsize = 5.0,
          PSxoffset  = 1.0,
          PSyoffset  = 2.0;
   int    EPSF       = 0;
   struct FileHandle *PSFile;
   /* Linux: the page's size (points), given in the PostScript (not an
      EPSF's) when not 0 (MoGLi's File > Plot; 28.12.26 By: CLAUDE)
   */
   double gPSPageWidth  = 0.0,
          gPSPageHeight = 0.0;

#else /* Not PSMAIN                                                    */
   extern double   PSxpicsize,
                  PSypicsize,
                  PSxoffset,
                  PSyoffset;
   extern int     EPSF;
   extern struct  FileHandle *PSFile;
   extern double  gPSPageWidth,
                  gPSPageHeight;
#endif /* !PSMAIN                                                      */

/* Prototypes for functions defined in psroutines.c                    */

int PSInit(char *FName,
           char *creator,
           double EPSFxoff,
           double EPSFyoff);
int PSCross(double X,
            double Y,
            double size);
int PSBox(double X,
          double Y,
          double size);
int PSFillBox(double X,
              double Y,
              double size);
int PSCircle(double X,
             double Y,
             double size);
int PSFillCircle(double X,
                 double Y,
                 double size);
int PSDiamond(double X,
              double Y,
              double size);
int PSFillDiamond(double X,
                  double Y,
                  double size);
int PSMove(double X,
           double Y);
int PSDraw(double X,
           double Y);
int PSDrawRel(double X,
              double Y);
int PSStroke(void);
int PSEnd(void);
int PSRText(double X,
            double Y,
            char *label);
int PSRTText(double X,
             double Y,
             char *label);
int PSLText(double X,
            double Y,
            char *label);
int PSLTText(double X,
             double Y,
             char *label);
int PSRText2(double X1,
             double X,
             double Y1,
             double Y,
             char *scale,
             char *label);
int PSRTText2(double X1,
              double X,
              double Y1,
              double Y,
              char *scale,
              char *label);
int PSLText2(double X1,
             double X,
             double Y1,
             double Y,
             char *scale,
             char *label);
int PSLTText2(double X1,
              double X,
              double Y1,
              double Y,
              char *scale,
              char *label);
int PSCTText(double X,
             double Y,
             double Offset,
             char *label);
int PSCBText(double X,
             double Y,
             double Offset,
             char *label);
char *correctcase(char *font);
int PSFont(char *fontname,
           int size);
int PSSetDash(char *linepatt);
int PSClearDash(void);
int PSThick(double thickness);

#endif /* ROUTINES_PS_H                                                */
