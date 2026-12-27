#ifndef PDFPLOT_H
#define PDFPLOT_H
/* File > Plot > PDF (src/mogli/pdfplot.c) */
void LxPDFPlot(void);
/* File > Plot > PostScript > Colour and > Black & White, which
   PSPlot() (rou1.c) tells apart by gPSColour; and the colour plot
   itself, on white paper or the screen's background (pdfplot.c)
*/
extern int gPSColour;
void LxPSPlotColour(void);
void LxPSPlotBW(void);
void LxColourPlot(char *FName, int paper);
#endif
