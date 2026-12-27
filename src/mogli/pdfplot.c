/*************************************************************************

   pdfplot.c: File > Plot > PDF (the GTK build only; README.linux).

   The plot is File > Plot > PostScript's (doPSPlot(), rou2b.c): the
   same picture, place and size on the page (File > Paper), line
   widths and labels, but in the colours on the screen: the background
   colour fills the picture, each bond and cross is drawn in the colour
   DrawIt() (rou2a.c) draws it in, darker if depth cueing makes it so,
   and the labels and the outline in the label colour (Colour > Set
   Colours, Background Colour, Label Colour; src/mogli/colour.c). With
   Display As > Ball and Stick or CPK, shaded spheres in those colours
   (LxPSSpheres(), psballs.c).

   It is written, as PostScript, to a temporary file, which Ghostscript
   (gs, its pdfwrite device) makes the PDF file. With EPSF set in
   File > Paper, the page is cropped to the picture (gs -dEPSCrop),
   as an EPS file would be.

*************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "includes.h"
#include "mog.h"
#include "mylib:AmigaSupp.h"
#include "mylib:ps.h"
#include "mylib:CSClip.h"
#include "mog_convert.h"
#include "pdfplot.h"

extern int ScaleForPlot(void);                   /* rou2b.c */

/* The screen's colour for an unlinked atom's cross, as DrawIt()
   chooses it (src/mogli/colour.c) */
static int cross_colour(int j)
{
   return(LxHalfColour(j, DoGroups || DoTorsion));
}

/* setrgbcolor: a colour (LX_RGB | 0xRRGGBB, or a standard colour) */
static void ps_colour(int colour)
{
   char          buf[80];
   unsigned long c = lx_rgb(colour);
   snprintf(buf, sizeof(buf), "%.4f %.4f %.4f setrgbcolor\n",
            ((c >> 16) & 0xFF) / 255.0, ((c >> 8) & 0xFF) / 255.0,
            (c & 0xFF) / 255.0);
   myputs(PSFile, buf);
}

/* The half of the bond from atom a to atom b nearer a: to 5dp, clipped
   to the picture, as doPSPlot() */
static void ps_half(int a, int b)
{
   int groups = (DoGroups || DoTorsion),
       x1i    = (int)(100000.0 * mol[a].PSx),
       y1i    = (int)(100000.0 * mol[a].PSy),
       x2i    = (int)(100000.0 * (mol[a].PSx + mol[b].PSx) / 2.0),
       y2i    = (int)(100000.0 * (mol[a].PSy + mol[b].PSy) / 2.0);
   if(CSClip(&x1i, &y1i, &x2i, &y2i, 0, 0, 100000, 100000)) return;
   PSThick((DepthCueFlag && mol[a].z < 0.0) ? 0.5 : 1.0);
   ps_colour(LxHalfColour(a, groups));
   myputs(PSFile, "newpath\n");
   PSMove(x1i / 100000.0, y1i / 100000.0);
   PSDraw(x2i / 100000.0, y2i / 100000.0);
   PSStroke();
}

/* The picture's square, (0,0) to (1,1) */
static void ps_square(void)
{
   myputs(PSFile, "newpath\n");
   PSMove(0.0, 0.0);
   PSDraw(1.0, 0.0);
   PSDraw(1.0, 1.0);
   PSDraw(0.0, 1.0);
   myputs(PSFile, "closepath\n");
}

/* doPSPlot()'s plot, in the screen's colours */
static void colour_plot(char *FName)
{
   int    j, linknum, offset;
   char   string[24];

   PSInit(FName, "MoG, Copyright SciTech Software, 1991", 0.0, 0.0);
   ScaleForPlot();

   /* The background */
   ps_colour(LxBackground);
   ps_square();
   myputs(PSFile, "fill\n");
   if(boxit)
   {
      PSThick(1.0);
      ps_colour(labelpen);
      ps_square();
      myputs(PSFile, "stroke\n");
   }

   /* Display As > Ball and Stick or CPK: spheres, drawn here */
   for(j = (LxPSSpheres(FALSE) ? NAtom : 0); j < NAtom; j++)
   {
      if(mol[j].unlinked)
      {
         if(LX_HIDE(j)) continue;
         PSThick((DepthCueFlag && mol[j].z < 0.0) ? 0.5 : 1.0);
         ps_colour(cross_colour(j));
         myputs(PSFile, "newpath\n");
         PSCross(mol[j].PSx, mol[j].PSy, 4.0);
         continue;
      }
      for(linknum = 0; linknum < MAXLINK && mol[j].link[linknum] != 0;
          linknum++)
      {
         offset = mol[j].link[linknum];
         if(LX_HIDE(j) || LX_HIDE(j+offset)) continue;
         /* In halves, as on the screen (LxGLDraw()): each in its
            nearer atom's colour, thinner if that atom is behind */
         ps_half(j, j+offset);
         ps_half(j+offset, j);
      }
   }

   /* The labels, as doPSPlot() writes them */
   ps_colour(labelpen);
   PSFont(labelfont, labelsize);
   for(j = 0; j < NAtom; j++)
   {
      if(mol[j].label && !LX_HIDE(j))
      {
         LxAtomLabel(j, string, sizeof(string));
         if(mol[j].PSx > 0.0 && mol[j].PSx < 1.0 &&
            mol[j].PSy > 0.0 && mol[j].PSy < 1.0)
            PSLText(mol[j].PSx, mol[j].PSy, string);
      }
   }
   PSEnd();
}

/* Ghostscript: PostScript file ps as PDF file pdf. 0: done; 1: no gs;
   2: gs failed */
static int ps_to_pdf(const char *ps, const char *pdf)
{
   char  out[SMALLBUFF + 32];
   const char *argv[10];
   int   n = 0, status;
   pid_t pid;

   snprintf(out, sizeof(out), "-sOutputFile=%s", pdf);
   argv[n++] = "gs";
   argv[n++] = "-q";
   argv[n++] = "-dSAFER";
   argv[n++] = "-dBATCH";
   argv[n++] = "-dNOPAUSE";
   argv[n++] = "-sDEVICE=pdfwrite";
   if(EPSF) argv[n++] = "-dEPSCrop";
   argv[n++] = out;
   argv[n++] = ps;
   argv[n]   = NULL;

   fflush(stdout);
   if((pid = fork()) < 0) return(2);
   if(pid == 0)
   {
      execvp("gs", (char *const *)argv);
      _exit(127);                      /* no gs */
   }
   if(waitpid(pid, &status, 0) < 0 || !WIFEXITED(status)) return(2);
   if(WEXITSTATUS(status) == 127) return(1);
   return(WEXITSTATUS(status) ? 2 : 0);
}

void LxPDFPlot(void)
{
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];
   static int  firstcall = TRUE;
   char        ps[SMALLBUFF];

   if(firstcall)
   {
      firstcall = FALSE;
      fname[0]  = '\0';
      getcd(0, fdir);
      file[0]   = '\0';
   }

   if(GetAFile(AslBase, DWindow, MyScreen, "Write PDF File",
               fname, fdir, file))
   {
      if(!mc_temp_file(ps, sizeof(ps), ".ps") ||
         (PSFile = (struct FileHandle *)Open(ps, MODE_NEWFILE)) == NULL)
      {
         ReqMessage(DWindow, "Unable to open file", 0);
      }
      else
      {
         int r;
         WaitPointer(DWindow);
         colour_plot(file);
         Close((BPTR)PSFile);
         PSFile = NULL;
         r = ps_to_pdf(ps, file);
         remove(ps);
         ClearPointerV2(DWindow);
         if(r == 1)
            ReqMessage(DWindow,
                       "PDF needs Ghostscript (gs), which is not installed",
                       0);
         else if(r)
            ReqMessage(DWindow, "Unable to write the PDF file", 0);
      }
   }

   RefreshDisplay(0);
}
