/************************************************************************/
/**

   Program:    MoGLi
   \file       pdfplot.h

   \version    V1.1.0
   \date       31.12.26
   \brief      File > Plot > PDF and the colour PostScript plot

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
   Prototypes for pdfplot.c: File > Plot > PDF, the PDF File > Print
   prints, and File > Plot > PostScript in colour.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    16.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 LxPlotAsPicture(), LxPicturePlot()   By: CLAUDE

*************************************************************************/

#ifndef PDFPLOT_H
#define PDFPLOT_H
/* File > Plot > PDF (src/mogli/pdfplot.c)                             */
void LxPDFPlot(void);
/* The PDF itself: on white paper (File > Print) or not (28.12.26)     */
int  LxWritePDF(char *file, int paper);
/* File > Plot > PostScript > Colour and > Black & White, which
   PSPlot() (rou1.c) tells apart by gPSColour; and the colour plot
   itself, on white paper or the screen's background (pdfplot.c)
*/
extern int gPSColour;
void LxPSPlotColour(void);
void LxPSPlotBW(void);
void LxColourPlot(char *FName, int paper);
/* What only OpenGL draws (a cartoon, worms, a surface, a slab): the
   plot as a picture, drawn as on the screen (31.12.26)
*/
int  LxPlotAsPicture(void);
void LxPicturePlot(char *FName, int paper, int mono);
#endif
