/************************************************************************/
/**

   Program:    MoGLi
   \file       raytrace.c

   \version    V1.6.0
   \date       01.01.27
   \brief      Ray Trace > QTree: the ray-traced picture's settings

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
   Ray Trace > QTree's requester (Setup until 01.01.27; the Amiga's
   Space Fill > CPK Setup was its place): the ambient light, specular
   highlights on or off, Phong shading's shine and metallic look, the
   light's position (x, y and z), the background (if ticked, a
   gradient from its top colour to its bottom), residues highlighted
   (a comma-separated list of ranges res1-res2, or residues) in a
   colour (white), the highlight's width; the resolution, 64 to 4096;
   and the aspect ratio (1:1, 4:3, 3:2, 16:9). OK keeps them for the
   next time; Reset puts the defaults back in the requester.
   Run keeps them too, then makes the picture with qtree:

      qtree -c ctrlfile -r resol -s width resol -f png in.pdb out.png

   in.pdb holds the atoms shown (their coordinates as read, or as
   Modify has left them). ctrlfile colours them CPK (ATOM), gives the
   view's rotation (XMATRIX, the matrix Calculate > View shows, a row
   at a time) and the display's background (BACKGROUND, top and
   bottom); then the requester's settings: Background's Top and
   Bottom, if it is ticked (another BACKGROUND), AMBIENT (Ambient /
   100), SPECULAR ON or OFF, PHONG (Shine / 100, Metallic) and LIGHT
   x y z; then each residue's colour (ZONE, the residue as L24, or
   1.24 for a numeric chain: qtree cannot colour an atom alone, so a
   residue whose atoms are in their CPK colours is left CPK, and any
   other takes the colour most of its atoms have); then a HIGHLIGHT
   res1 res2 r g b for each of Highlight's ranges, and BORDERWIDTH
   (Highlight's width). resol is Resolution's; width is resol times
   Aspect Ratio's (1:1, 4:3, 3:2 or 16:9), rounded. The picture (out.png)
   is shown in the picture window. Save keeps the settings too, asks
   for a file (.png added if its name does not end so), then makes the
   picture as Run does and saves it to the file.

**************************************************************************

   Usage:
   ======
   LxRayTraceSetup() is Ray Trace > QTree.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE
-  V1.1.0    31.12.26 The size (64 to 4096), and Reset   By: CLAUDE
-  V1.2.0    31.12.26 Resolution:; the sliders lined up; Top and Bottom
                      only while Background is ticked; the highlight
                      white by default   By: CLAUDE
-  V1.3.0    31.12.26 Run: the picture made with qtree   By: CLAUDE
-  V1.4.0    31.12.26 The requester's settings in qtree's control file;
                      Highlight a comma-separated list of ranges
                      By: CLAUDE
-  V1.5.0    31.12.26 Save: the picture made with qtree saved to a file
                      By: CLAUDE
-  V1.5.1    31.12.26 qtree's -s resol resol   By: CLAUDE
-  V1.6.0    01.01.27 Ray Trace > QTree (was Setup); Aspect Ratio, for
                      -s's width   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include <glib/gstdio.h>

#include "includes.h"
#include "mog.h"
#include "protos.h"

/* BiopLib's (its pdb.h's types clash with MoG's)                      */
short blParseResSpec(char *spec, char *chain, int *resnum, char *insert);

/************************************************************************/
/* Defines and macros
*/
#define LX_RT_ZONE 256               /* Highlight's ranges' room       */
#define LX_RT_RES  16                /* a residue's (L24A, 1.24)       */
#define LX_RT_RUN  (LX_USER + 1)     /* the requester's Run            */
#define LX_RT_SAVE (LX_USER + 2)     /* ... and its Save               */
#define LX_RT_PATH 1024              /* Save's file's room             */
#define LX_RT_ASPECTS 4              /* Aspect Ratio's choices         */
#define LX_RT_PROG "qtree"           /* the ray tracer (in the PATH)   */
/* A colour (LX_RGB | 0xRRGGBB, or a pen) as qtree's "r g b", 0 to 1   */
#define RGB3(c) (double)((lx_rgb(c) >> 16) & 0xFF) / 255.0,             \
                (double)((lx_rgb(c) >> 8) & 0xFF) / 255.0,              \
                (double)(lx_rgb(c) & 0xFF) / 255.0

/************************************************************************/
/* Globals
*/
/* The settings, as OK left them                                       */
typedef struct
{
   int  ambient,                     /* 0-100                          */
        specular,                    /* 0 off, 1 on                    */
        shine,                       /* 0-100                          */
        metallic,                    /* 0-20                           */
        light[3],                    /* x, y and z: 1-10               */
        gradient,                    /* the background a gradient      */
        top, bottom,                 /* its colours (LX_RGB | RRGGBB)  */
        highlight,                   /* the highlight's colour         */
        width,                       /* its width: 1-5                 */
        size,                        /* 64, 128, ... 4096              */
        aspect;                      /* 0-3: 1:1, 4:3, 3:2, 16:9       */
   char zone[LX_RT_ZONE];            /* the residues highlighted: ranges
                                        res1-res2 (or a residue), comma-
                                        separated
                                     */
}  LXRAYTRACE;

/* Aspect Ratio's: each choice's width, then its height                */
static const int sAspect[LX_RT_ASPECTS][2] =
{
   { 1, 1 }, { 4, 3 }, { 3, 2 }, { 16, 9 }
};

/* The defaults (Reset's), and the settings OK left                    */
static const LXRAYTRACE sDefaults =
{
   30, 0, 20, 8, { 2, 2, 5 }, FALSE,
   LX_RGB | 0x000040, LX_RGB | 0x000000, LX_RGB | 0xFFFFFF, 1, 512, 0,
   ""
};
static LXRAYTRACE sRayTrace =
{
   30, 0, 20, 8, { 2, 2, 5 }, FALSE,
   LX_RGB | 0x000040, LX_RGB | 0x000000, LX_RGB | 0xFFFFFF, 1, 512, 0,
   ""
};

/************************************************************************/
/* Prototypes
*/
static void resetFields(LxDialog *d, void *data);
static int  viewMatrix(REAL rm[3][3]);
static int  sameResidue(int one, int two);
static int  residueColour(int first, int last, int *colour);
static int  writeAtoms(const char *file);
static int  nextRange(const char **list, char *res1, char *res2);
static int  writeControl(const char *file);
static int  spawnQTree(char *ctrl, char *pdb, char *png);
static int  copyPicture(const char *png, const char *file);
static void runQTree(const char *file);
static void savePicture(void);

/************************************************************************/
/*>static void resetFields(LxDialog *d, void *data)
   ------------------------------------------------
*//**

   \param[in,out] d        Ray Trace > QTree's requester
   \param[out]    data     Its settings (LXRAYTRACE), shown in it

   Reset: the requester shows the defaults (kept if OK is pressed).

-  31.12.26 Original   By: CLAUDE
*/
static void resetFields(LxDialog *d, void *data)
{
   *(LXRAYTRACE *)data = sDefaults;
   lx_dialog_reload(d);
}

/************************************************************************/
/*>void LxRayTraceSetup(void)
   --------------------------
*//**

   Ray Trace > QTree: its requester, row by row as the user gave it.
   OK keeps the settings; Cancel leaves them as they were; Reset (at
   the bottom left) shows the defaults; Run keeps them, then makes the
   picture with qtree (runQTree()); Save keeps them, then asks for a
   file and saves the picture to it (savePicture()).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 The size's row, and Reset   By: CLAUDE
-  31.12.26 Resolution:; sliders lined up; Top and Bottom only while
            Background's box is ticked; the highlight white   By: CLAUDE
-  31.12.26 Run: the picture made with qtree   By: CLAUDE
-  31.12.26 Save: the picture saved to a file   By: CLAUDE
-  01.01.27 Ray Trace > QTree (was Setup); Aspect Ratio   By: CLAUDE
*/
void LxRayTraceSetup(void)
{
   static const char *const offOn[]  = { "Off", "On" };
   static const int         values[] = { 0, 1 };
   static const char *const sizes[]  = { "64", "128", "256", "512",
                                         "1024", "2048", "4096" };
   static const int         sizeValues[] = { 64, 128, 256, 512, 1024,
                                             2048, 4096 };
   static const char *const aspects[] = { "1:1", "4:3", "3:2",
                                          "16:9" };
   static const int         aspectValues[] = { 0, 1, 2, 3 };
   LXRAYTRACE set = sRayTrace;
   LxDialog  *d   = lx_dialog_new("QTree", NULL);
   int        gradient, top, bottom;

   /* Columns: each slider's name (empty for Ambient's), the slider,
      its value; so Ambient's, Shine's and x's line up, as do
      Metallic's and y's
   */
   LxDialogRow(d, "Ambient:");
   LxDialogRowText(d, "");
   LxDialogRowScale(d, &set.ambient, 0, 100, NULL);
   LxDialogRowText(d, "Specular:");
   LxDialogRowChoice(d, &set.specular, 2, offOn, values);

   LxDialogRow(d, "Phong:");
   LxDialogRowText(d, "Shine");
   LxDialogRowScale(d, &set.shine, 0, 100, NULL);
   LxDialogRowText(d, "Metallic");
   LxDialogRowScale(d, &set.metallic, 0, 20, NULL);

   LxDialogRow(d, "Light:");
   LxDialogRowText(d, "x");
   LxDialogRowScale(d, &set.light[0], 1, 10, NULL);
   LxDialogRowText(d, "y");
   LxDialogRowScale(d, &set.light[1], 1, 10, NULL);
   LxDialogRowText(d, "z");
   LxDialogRowScale(d, &set.light[2], 1, 10, NULL);

   /* Top and Bottom only while the box is ticked                      */
   LxDialogRow(d, "Background:");
   gradient = LxDialogRowToggle(d, NULL, &set.gradient);
   LxDialogRowGroup(d);
   LxDialogRowText(d, "Top");
   top = LxDialogRowColour(d, "Background Top", &set.top);
   LxDialogRowText(d, "Bottom");
   bottom = LxDialogRowColour(d, "Background Bottom", &set.bottom);
   LxDialogToggleEnables(d, gradient, top, bottom);

   LxDialogRow(d, "Highlight:");
   LxDialogRowGroup(d);
   LxDialogRowText(d, "res1-res2");
   LxDialogRowEntry(d, set.zone, LX_RT_ZONE, 20);
   LxDialogRowColour(d, "Highlight", &set.highlight);
   LxDialogRowText(d, "width");
   LxDialogRowScale(d, &set.width, 1, 5, NULL);

   LxDialogRow(d, "Resolution:");
   LxDialogRowChoice(d, &set.size, 7, sizes, sizeValues);

   LxDialogRow(d, "Aspect Ratio:");
   LxDialogRowChoice(d, &set.aspect, LX_RT_ASPECTS, aspects,
                     aspectValues);

   LxDialogFootAction(d, "Reset", resetFields, &set);
   lx_dialog_button(d, "_Run", LX_RT_RUN);
   lx_dialog_button(d, "_Save", LX_RT_SAVE);

   switch(lx_dialog_run(d, "_OK", NULL))
   {
   case LX_OK:
      sRayTrace = set;
      break;
   case LX_RT_RUN:
      sRayTrace = set;
      lx_dialog_free(d);
      runQTree(NULL);
      return;
   case LX_RT_SAVE:
      sRayTrace = set;
      lx_dialog_free(d);
      savePicture();
      return;
   }
   lx_dialog_free(d);
}

/************************************************************************/
/*>static int viewMatrix(REAL rm[3][3])
   ------------------------------------
*//**

   \param[out]    rm       The view's rotation matrix
   \return                 FALSE if it cannot be found (fewer than 2
                           atoms)

   As Calculate > View finds it (CalcView(), rou1.c): the atoms' true
   coordinates fitted (matfit()) to those they are shown at, each set
   about its centre of gravity; the view given to the atoms first
   (LxGLBake()).

-  31.12.26 Original   By: CLAUDE
*/
static int viewMatrix(REAL rm[3][3])
{
   COOR *from, *to;
   REAL  c1[3] = {0.0, 0.0, 0.0}, c2[3] = {0.0, 0.0, 0.0};
   int   j, i, ok;

   if(NAtom < 2) return(FALSE);
   LxGLBake();
   from = (COOR *)malloc(NAtom * sizeof(COOR));
   to   = (COOR *)malloc(NAtom * sizeof(COOR));
   if(from == NULL || to == NULL)
   {
      free(from);
      free(to);
      return(FALSE);
   }
   for(j = 0; j < NAtom; j++)
   {
      c1[0] += mol[j].truex;
      c1[1] += mol[j].truey;
      c1[2] += mol[j].truez;
      c2[0] += mol[j].x;
      c2[1] += mol[j].y;
      c2[2] += mol[j].z;
   }
   for(i = 0; i < 3; i++)
   {
      c1[i] /= NAtom;
      c2[i] /= NAtom;
   }
   for(j = 0; j < NAtom; j++)
   {
      from[j].x = mol[j].truex - c1[0];
      from[j].y = mol[j].truey - c1[1];
      from[j].z = mol[j].truez - c1[2];
      to[j].x   = mol[j].x - c2[0];
      to[j].y   = mol[j].y - c2[1];
      to[j].z   = mol[j].z - c2[2];
   }
   ok = matfit(from, to, rm, NAtom, 0, NULL, 0, 0);
   free(from);
   free(to);
   return(ok);
}

/************************************************************************/
/*>static int sameResidue(int one, int two)
   ----------------------------------------
*//**

   \param[in]     one      An atom (index into mol[])
   \param[in]     two      Another
   \return                 TRUE if they are in one residue (its number,
                           chain and insertion code)

-  31.12.26 Original   By: CLAUDE
*/
static int sameResidue(int one, int two)
{
   return(mol[one].resnum == mol[two].resnum &&
          !strcmp(mol[one].chain, mol[two].chain) &&
          !strcmp(mol[one].insert, mol[two].insert));
}

/************************************************************************/
/*>static int residueColour(int first, int last, int *colour)
   ----------------------------------------------------------
*//**

   \param[in]     first    A residue's first atom (index into mol[])
   \param[in]     last     Its last
   \param[out]    colour   The colour of most of its atoms shown
   \return                 FALSE if it needs no ZONE: none of its atoms
                           is shown, or each is in its CPK colour

   qtree colours a residue at a time (ZONE), not an atom: the colour of
   most of the residue's atoms, unless all are CPK's.

-  31.12.26 Original   By: CLAUDE
*/
static int residueColour(int first, int last, int *colour)
{
   int j, k, count, most = 0, cpk = TRUE, shown = FALSE;

   for(j = first; j <= last; j++)
   {
      if(LX_HIDE(j)) continue;
      shown = TRUE;
      if(lx_rgb(mol[j].atcol) != lx_rgb(LxAtomTypeColour(j)))
         cpk = FALSE;
      for(count = 0, k = first; k <= last; k++)
      {
         if(!LX_HIDE(k) && lx_rgb(mol[k].atcol) == lx_rgb(mol[j].atcol))
            count++;
      }
      if(count > most)
      {
         most    = count;
         *colour = mol[j].atcol;
      }
   }
   return(shown && !cpk);
}

/************************************************************************/
/*>static int writeAtoms(const char *file)
   ---------------------------------------
*//**

   \param[in]     file     The PDB file to write (qtree's in.pdb)
   \return                 FALSE if it could not be written

   The atoms shown (not hidden: Atom Selection, Hydrogens, Waters), as
   PDB ATOM records: their coordinates as read, or as Modify has left
   them (truex, truey, truez), each atom's name placed as PDB places it
   (column 14, unless it is four characters long).

-  31.12.26 Original   By: CLAUDE
*/
static int writeAtoms(const char *file)
{
   FILE *fp = fopen(file, "w");
   char  name[6];
   int   j, n = 0;

   if(fp == NULL) return(FALSE);
   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      if(strlen(mol[j].atnam) < 4)
         sprintf(name, " %-3s", mol[j].atnam);
      else
         sprintf(name, "%-4s", mol[j].atnam);
      fprintf(fp, "ATOM  %5d %4s %-3s %c%4d%c   %8.3f%8.3f%8.3f"
                  "  1.00  0.00\n",
              ++n % 100000, name, mol[j].resnam,
              mol[j].chain[0] ? mol[j].chain[0] : ' ', mol[j].resnum,
              mol[j].insert[0] ? mol[j].insert[0] : ' ',
              mol[j].truex, mol[j].truey, mol[j].truez);
   }
   fprintf(fp, "END\n");
   return(fclose(fp) == 0 && n > 0);
}

/************************************************************************/
/*>static int nextRange(const char **list, char *res1, char *res2)
   ---------------------------------------------------------------
*//**

   \param[in,out] list     Highlight's ranges: from this one, then
                           moved past it and its comma
   \param[out]    res1     The range's first residue (LX_RT_RES bytes);
                           for an error, the range as given
   \param[out]    res2     Its last (res1 for a residue alone)
   \return                 1 for a range; 0 at the list's end; -1 if
                           it is not a residue (L24, L24A, 1.24) or
                           residues res1-res2

   The next of the comma-separated ranges (spaces around each part
   ignored; an empty one skipped).

-  31.12.26 Original   By: CLAUDE
*/
static int nextRange(const char **list, char *res1, char *res2)
{
   char  item[LX_RT_ZONE], chain[8], insert[8], *dash, *part[2];
   int   len, i, resnum;

   while(**list == ',' || **list == ' ') (*list)++;
   if(!**list) return(0);
   len = (int)strcspn(*list, ",");
   snprintf(item, sizeof(item), "%.*s", len, *list);
   *list += len;
   g_strstrip(item);
   snprintf(res1, LX_RT_RES, "%s", item);
   dash = strchr(item + 1, '-');           /* not a leading minus      */
   if(dash) *dash++ = '\0';
   part[0] = g_strstrip(item);
   part[1] = dash ? g_strstrip(dash) : item;
   for(i = 0; i < 2; i++)
   {
      if(!*part[i] || strlen(part[i]) >= LX_RT_RES ||
         strchr(part[i], ' ') ||
         !blParseResSpec(part[i], chain, &resnum, insert))
         return(-1);
   }
   snprintf(res1, LX_RT_RES, "%s", part[0]);
   snprintf(res2, LX_RT_RES, "%s", part[1]);
   return(1);
}

/************************************************************************/
/*>static int writeControl(const char *file)
   -----------------------------------------
*//**

   \param[in]     file     qtree's control file to write
   \return                 FALSE if it could not be written

   The colours CPK (ATOM), the view's rotation (XMATRIX: the matrix
   Calculate > View shows, a row at a time), the background
   (BACKGROUND: the display's, at the top and the bottom; then, if
   Background is ticked, its Top and Bottom), the requester's lighting
   (AMBIENT 0-1, SPECULAR ON or OFF, PHONG shine 0-1 and metallic,
   LIGHT x y z), then each residue's colour (ZONE res res r g b;
   residueColour()), each residue as LxResidueSpec() gives it (L24,
   L24A; 1.24 for a numeric chain), a HIGHLIGHT for each of
   Highlight's ranges, in its colour, and BORDERWIDTH (its width).
   qtree takes its commands in order, the later over the earlier.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Residues by LxResidueSpec(): the chain, and a '.' after a
            numeric one   By: CLAUDE
-  31.12.26 The requester's settings   By: CLAUDE
*/
static int writeControl(const char *file)
{
   FILE *fp = fopen(file, "w");
   REAL  rm[3][3];
   char  spec[16], res1[LX_RT_RES], res2[LX_RT_RES];
   const char *list = sRayTrace.zone;
   int   first, last, colour = 0, i;

   if(fp == NULL) return(FALSE);
   fprintf(fp, "ATOM C* 1.0 1.0 1.0\n"
               "ATOM N* 0.0 0.0 1.0\n"
               "ATOM O* 1.0 0.0 0.0\n"
               "ATOM H* 0.7 0.7 0.7\n");
   if(viewMatrix(rm))
   {
      fprintf(fp, "XMATRIX");
      for(i = 0; i < 9; i++) fprintf(fp, " %.6f", rm[i / 3][i % 3]);
      fprintf(fp, "\n");
   }
   fprintf(fp, "BACKGROUND %.3f %.3f %.3f %.3f %.3f %.3f\n",
           RGB3(LxBackground), RGB3(LxBackground));
   if(sRayTrace.gradient)
   {
      fprintf(fp, "BACKGROUND %.3f %.3f %.3f %.3f %.3f %.3f\n",
              RGB3(sRayTrace.top), RGB3(sRayTrace.bottom));
   }
   fprintf(fp, "AMBIENT %.2f\n", sRayTrace.ambient / 100.0);
   fprintf(fp, "SPECULAR %s\n", sRayTrace.specular ? "ON" : "OFF");
   fprintf(fp, "PHONG %.2f %d\n", sRayTrace.shine / 100.0,
           sRayTrace.metallic);
   fprintf(fp, "LIGHT %d %d %d\n", sRayTrace.light[0],
           sRayTrace.light[1], sRayTrace.light[2]);
   for(first = 0; first < NAtom; first = last + 1)
   {
      for(last = first;
          last + 1 < NAtom && sameResidue(last + 1, first); last++);
      if(!residueColour(first, last, &colour)) continue;
      LxResidueSpec(first, spec, sizeof(spec));
      fprintf(fp, "ZONE %s %s %.3f %.3f %.3f\n", spec, spec,
              RGB3(colour));
   }
   while(nextRange(&list, res1, res2) > 0)
   {
      fprintf(fp, "HIGHLIGHT %s %s %.3f %.3f %.3f\n", res1, res2,
              RGB3(sRayTrace.highlight));
   }
   fprintf(fp, "BORDERWIDTH %d\n", sRayTrace.width);
   return(fclose(fp) == 0);
}

/************************************************************************/
/*>static int spawnQTree(char *ctrl, char *pdb, char *png)
   -------------------------------------------------------
*//**

   \param[in]     ctrl     qtree's control file
   \param[in]     pdb      The atoms (in.pdb)
   \param[in]     png      The picture to make (out.png)
   \return                 TRUE if qtree ran and made the picture

   qtree -c ctrl -r resol -s width resol -f png pdb png (resol
   Resolution's, the screen's height too; width resol times Aspect
   Ratio's, rounded); a message if it cannot be run, or fails (what it
   said, if anything).

-  31.12.26 Original (from runQTree())   By: CLAUDE
-  31.12.26 -s resol resol   By: CLAUDE
-  01.01.27 -s width resol: Aspect Ratio's width   By: CLAUDE
*/
static int spawnQTree(char *ctrl, char *pdb, char *png)
{
   char   *err = NULL, resol[16], width[16], *argv[13];
   int     status = 0, ok = FALSE,
           *aspect = (int *)sAspect[sRayTrace.aspect];
   GError *error = NULL;

   snprintf(resol, sizeof(resol), "%d", sRayTrace.size);
   snprintf(width, sizeof(width), "%d",
            (sRayTrace.size * aspect[0] + aspect[1] / 2) / aspect[1]);
   argv[0]  = LX_RT_PROG;  argv[1]  = "-c";  argv[2]  = ctrl;
   argv[3]  = "-r";        argv[4]  = resol; argv[5]  = "-s";
   argv[6]  = width;       argv[7]  = resol; argv[8]  = "-f";
   argv[9]  = "png";       argv[10] = pdb;   argv[11] = png;
   argv[12] = NULL;
   if(!g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH |
                    G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL,
                    &err, &status, &error))
   {
      lx_message(0, "Unable to run qtree:", error->message, NULL,
                 NULL);
      g_error_free(error);
   }
   else if(!g_spawn_check_wait_status(status, NULL) ||
           !g_file_test(png, G_FILE_TEST_IS_REGULAR))
   {
      lx_message(0, "qtree did not make the picture",
                 err && *err ? g_strstrip(err) : NULL, NULL, NULL);
   }
   else
   {
      ok = TRUE;
   }
   g_free(err);
   return(ok);
}

/************************************************************************/
/*>static int copyPicture(const char *png, const char *file)
   ---------------------------------------------------------
*//**

   \param[in]     png      qtree's picture (out.png)
   \param[in]     file     The file to save it to
   \return                 TRUE if it was saved

   Save's picture: qtree's copied to the file chosen; a message if it
   cannot be.

-  31.12.26 Original   By: CLAUDE
*/
static int copyPicture(const char *png, const char *file)
{
   gchar  *bytes = NULL;
   gsize   size  = 0;
   GError *error = NULL;
   int     ok;

   ok = g_file_get_contents(png, &bytes, &size, &error) &&
        g_file_set_contents(file, bytes, (gssize)size, &error);
   if(!ok)
   {
      lx_message(0, "Unable to save the picture", file,
                 error ? error->message : NULL, NULL);
      g_clear_error(&error);
   }
   g_free(bytes);
   return(ok);
}

/************************************************************************/
/*>static void runQTree(const char *file)
   --------------------------------------
*//**

   \param[in]     file     Save's file for the picture; NULL (Run) to
                           show it

   Run and Save: the picture made with qtree (spawnQTree()), in a
   directory of its own (made, then removed): its control file
   (writeControl()) and the atoms shown (writeAtoms()), the picture at
   Resolution's size, then shown in the picture window (Run) or saved
   to the file (Save). A message if qtree cannot be run or fails, or if
   one of Highlight's ranges is not residues (nothing is run).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Highlight's ranges checked first   By: CLAUDE
-  31.12.26 Save's file; qtree run by spawnQTree()   By: CLAUDE
*/
static void runQTree(const char *file)
{
   char       *dir, *ctrl, *pdb, *png, res1[LX_RT_RES], res2[LX_RT_RES];
   const char *list = sRayTrace.zone;
   int         got;

   if(!NAtom)
   {
      lx_message(0, "No structure to ray trace.", NULL, NULL, NULL);
      return;
   }
   while((got = nextRange(&list, res1, res2)) != 0)
   {
      if(got < 0)
      {
         lx_message(0, "Highlight: not a residue or residues res1-res2:",
                    res1, NULL, NULL);
         return;
      }
   }
   if((dir = g_dir_make_tmp("mogli-qtree-XXXXXX", NULL)) == NULL)
   {
      lx_message(0, "Unable to make a temporary directory", NULL, NULL,
                 NULL);
      return;
   }
   ctrl = g_build_filename(dir, "ctrlfile", NULL);
   pdb  = g_build_filename(dir, "in.pdb", NULL);
   png  = g_build_filename(dir, "out.png", NULL);
   if(!writeControl(ctrl) || !writeAtoms(pdb))
      lx_message(0, "Unable to write qtree's files", NULL, NULL, NULL);
   else if(spawnQTree(ctrl, pdb, png))
   {
      if(file != NULL)
         copyPicture(png, file);
      else if(!lx_image_png("Ray Trace", png))
         lx_message(0, "Unable to read qtree's picture", NULL, NULL,
                    NULL);
   }
   g_remove(ctrl);
   g_remove(pdb);
   g_remove(png);
   g_rmdir(dir);
   g_free(ctrl);
   g_free(pdb);
   g_free(png);
   g_free(dir);
}

/************************************************************************/
/*>static void savePicture(void)
   -----------------------------
*//**

   Save: a file asked for (a PNG file; .png added to a name that does
   not end with it), then the picture made with qtree saved to it
   (runQTree()). The folder and name are kept for the next time.

-  31.12.26 Original   By: CLAUDE
*/
static void savePicture(void)
{
   static char name[LX_RT_PATH] = "", dir[LX_RT_PATH] = "";
   char        file[LX_RT_PATH] = "";
   char       *lower;

   if(!NAtom)
   {
      lx_message(0, "No structure to ray trace.", NULL, NULL, NULL);
      return;
   }
   if(!lx_get_file("Save Ray Trace PNG", name, LX_RT_PATH, dir,
                   LX_RT_PATH, file, LX_RT_PATH))
      return;
   lower = g_ascii_strdown(file, -1);
   if(!g_str_has_suffix(lower, ".png") &&
      strlen(file) + 5 <= sizeof(file))
      strcat(file, ".png");
   g_free(lower);
   runQTree(file);
}
