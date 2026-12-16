/*************************************************************************

   pdfplot.c: Project > Plot > PDF (the GTK build only; linux/README).

   The plot is Project > Plot > PostScript's (doPSPlot(), rou2b.c): the
   same picture, place and size on the page (Project > Paper), line
   widths and labels, but in the colours on the screen: the background
   (pen 0) fills the picture, each bond and cross is drawn in the pen
   DrawIt() (rou2a.c) draws it in, depth cueing's darker pens included,
   and the labels and the outline in the label pen. The colours are the
   screen's colour map as it is now (Colour > Set Colours, Depth Cue).

   It is written, as PostScript, to a temporary file, which Ghostscript
   (gs, its pdfwrite device) makes the PDF file. With EPSF set in
   Project > Paper, the page is cropped to the picture (gs -dEPSCrop),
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

/* The screen's pen for atom j's bond linknum (-1: the cross of an
   unlinked atom), as DrawIt() chooses it */
static int screen_pen(int j, int linknum)
{
   int colour, offset;
   int behind;
   if(linknum < 0)
   {
      behind = (mol[j].z < 0.0);
      /* DrawIt(): crosses are in the group's pen, unless depth cueing
         without groups, when they are in the atom's */
      colour = (DepthCueFlag && !(DoGroups || DoTorsion)) ? mol[j].atcol
                                                          : mol[j].group;
   }
   else
   {
      offset = mol[j].link[linknum];
      behind = (mol[j].z < 0.0 || mol[j+offset].z < 0.0);
      colour = (DoGroups || DoTorsion) ? mol[j].group
                                       : mol[j].colour[linknum];
   }
   if(DepthCueFlag)
   {
      if(behind) { if(colour > 0 && colour < 7) colour += 6; }
      else       { if(colour > 6) colour -= 6; }
   }
   return(colour < 0 ? 0 : colour > 15 ? 15 : colour);
}

/* setrgbcolor: the screen's pen */
static void ps_pen(int pen)
{
   char  buf[80];
   ULONG c = GetRGB4(MyScreen->ViewPort.ColorMap, pen);
   snprintf(buf, sizeof(buf), "%.4f %.4f %.4f setrgbcolor\n",
            ((c >> 8) & 0xF) / 15.0, ((c >> 4) & 0xF) / 15.0,
            (c & 0xF) / 15.0);
   myputs(PSFile, buf);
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
   int    j, linknum, offset, x1i, y1i, x2i, y2i;
   char   string[20], *p;

   PSInit(FName, "MoG, Copyright SciTech Software, 1991", 0.0, 0.0);
   ScaleForPlot();

   /* The background */
   ps_pen(0);
   ps_square();
   myputs(PSFile, "fill\n");
   if(boxit)
   {
      PSThick(1.0);
      ps_pen(labelpen);
      ps_square();
      myputs(PSFile, "stroke\n");
   }

   for(j = 0; j < NAtom; j++)
   {
      if(mol[j].unlinked)
      {
         if(LX_HIDE(j)) continue;
         PSThick((DepthCueFlag && mol[j].z < 0.0) ? 0.5 : 1.0);
         ps_pen(screen_pen(j, -1));
         myputs(PSFile, "newpath\n");
         PSCross(mol[j].PSx, mol[j].PSy, 4.0);
         continue;
      }
      for(linknum = 0; linknum < MAXLINK && mol[j].link[linknum] != 0;
          linknum++)
      {
         offset = mol[j].link[linknum];
         if(LX_HIDE(j) || LX_HIDE(j+offset)) continue;
         /* To 5dp, clipped to the picture, as doPSPlot() */
         x1i = (int)(100000.0 * mol[j].PSx);
         y1i = (int)(100000.0 * mol[j].PSy);
         x2i = (int)(100000.0 * mol[j+offset].PSx);
         y2i = (int)(100000.0 * mol[j+offset].PSy);
         if(CSClip(&x1i, &y1i, &x2i, &y2i, 0, 0, 100000, 100000))
            continue;
         PSThick((DepthCueFlag &&
                  (mol[j].z < 0.0 || mol[j+offset].z < 0.0)) ? 0.5 : 1.0);
         ps_pen(screen_pen(j, linknum));
         myputs(PSFile, "newpath\n");
         PSMove(x1i / 100000.0, y1i / 100000.0);
         PSDraw(x2i / 100000.0, y2i / 100000.0);
         PSStroke();
      }
   }

   /* The labels, as doPSPlot() writes them */
   ps_pen(labelpen);
   PSFont(labelfont, labelsize);
   for(j = 0; j < NAtom; j++)
   {
      if(mol[j].label && !LX_HIDE(j))
      {
         p = string;
         p = stpcpy(p, mol[j].resnam);
         sprintf(p, "%5d-", mol[j].resnum);
         p += 6;
         p = stpcpy(p, mol[j].atnam);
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
