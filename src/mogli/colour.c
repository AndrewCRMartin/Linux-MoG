/************************************************************************/
/**

   Program:    MoGLi
   \file       colour.c

   \version    V1.0.1
   \date       31.12.26
   \brief      Colours without pens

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
   Colours without pens (the GTK build only; README.linux).

   On the Amiga every colour was one of 16 pens, each set through the
   palette (Colour > Set Palette). Here a colour is the colour itself:
   LX_RGB | 0xRRGGBB (mog_gtk.h), any of 16.7M, which the display draws
   as it is. Atoms, bonds, labels and the background have one each.

   mog.def's and colour files' colours (ATOM, TYPE, ZONE, CHAIN,
   LABELPEN, BACKCOLOUR, COLOUR) are #RRGGBB alone (28.12.26: no
   longer a pen's number 0-15; no PEN or LINK). The 16 standard colours
   remain inside MoGLi, for Groups and Torsion (LxGroupColour());
   LxColour() makes one the colour it is.

   Depth cueing no longer sets pens 7-12 to darker copies of 1-6: a
   bond or atom behind the centre is drawn LxDimming% darker (Set
   Colours' Dimming slider; at first 33%, 2/3 of its own colour, as the
   Amiga's pens 7-12 were), whatever the colour (LxCue()).

   With Set Colours' Gradual dimming ticked (gGradualDim; mog.def's
   DIMSTYLE GRADUAL), the dimming grows with depth instead: none for
   the nearest atom shown, LxDimming% for the farthest, in between in
   proportion (LxCueDepth(), the plots; the display's vertex shader,
   mog_gl.c). 27.12.26 By: CLAUDE

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    16.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"
#include "AmigaSupp.h"

/************************************************************************/
/* Globals
*/
extern int RefreshDisplay(int);

int LxBackground = LX_RGB | 0x000000;  /* black until chosen           */
int gDrawColour  = LX_RGB | 0x00FF00;  /* green (COLOUR)               */
int LxDimming    = 33;         /* depth cueing: % less (2/3 left)      */

/* Depth cueing's dimming graded by depth, not a step at the centre;
   and the depths (z) of the nearest and farthest atoms shown, for it
   (LxCueRange())
*/
int           gGradualDim = FALSE;
static double sCueNear    = 0.0,
              sCueFar     = 0.0;

/************************************************************************/
/*>int LxColour(int colour)
   ------------------------
*//**

   \param[in]     colour   A colour: a standard colour (0 to 15, the
                           Amiga's pens) or LX_RGB | 0xRRGGBB
   \return                 The colour as LX_RGB | 0xRRGGBB

   A colour as red, green and blue.

-  31.12.26 Original   By: CLAUDE
*/
int LxColour(int colour)
{
   if(colour & LX_RGB) return(colour);
   if(colour < 0)  colour = 0;
   if(colour > 15) colour = 15;
   return(LX_RGB | (int)lx_rgb(colour));
}

/************************************************************************/
/*>int LxGroupColour(int g)
   ------------------------
*//**

   \param[in]     g        The group's number
   \return                 The colour (LX_RGB | 0xRRGGBB)

   Groups and Torsion colour each group by its number, as the Amiga took
   it as a pen: standard colour number & 15. But in Torsion mode only the
   moving group (group) has a colour of its own: every other atom,
   another chain's too (MakeGroups() numbers each part that is not bonded
   to the rest), has the fixed side's (tor1's group's)

-  31.12.26 Original   By: CLAUDE
*/
int LxGroupColour(int g)
{
   if(DoTorsion && g != group) g = mol[tor1].group;
   return(LxColour(g & 15));
}

/************************************************************************/
/*>int LxCue(int colour, int behind)
   ---------------------------------
*//**

   \param[in]     colour   The colour
   \param[in]     behind   Flag: the atom is behind the centre
   \return                 The colour, darker if behind (LX_RGB |
                           0xRRGGBB)

   Depth cueing: behind, LxDimming% darker (0: as it is, 100: black)

-  31.12.26 Original   By: CLAUDE
*/
int LxCue(int colour, int behind)
{
   unsigned long v;
   unsigned      k =
      (unsigned)(100 - (LxDimming < 0   ? 0   :
                        LxDimming > 100 ? 100 : LxDimming));
   if(!DepthCueFlag || !behind) return(LxColour(colour));
   v = lx_rgb(colour);
   return(LX_RGB | (int)(((((v >> 16) & 0xFF) * k / 100) << 16) |
                         ((((v >> 8)  & 0xFF) * k / 100) << 8)  |
                          (((v)       & 0xFF) * k / 100)));
}

/************************************************************************/
/*>void LxCueRange(void)
   ---------------------
*//**

   The depths (z) of the nearest and farthest atoms shown (not hidden
   by Atom Selection or Waters), for LxCueDepth(): before a plot.

-  27.12.26 Original   By: CLAUDE
*/
void LxCueRange(void)
{
   int j, first = TRUE;

   sCueNear = sCueFar = 0.0;
   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      if(first || mol[j].z > sCueNear) sCueNear = mol[j].z;
      if(first || mol[j].z < sCueFar)  sCueFar  = mol[j].z;
      first = FALSE;
   }
}

/************************************************************************/
/*>double LxCueFraction(double z, double zNear, double zFar)
   ---------------------------------------------------------
*//**

   \param[in]     z        A depth
   \param[in]     zNear    The nearest atom's (the greatest z)
   \param[in]     zFar     The farthest's
   \return                 How far back z is, 0 (nearest) to 1
                           (farthest); 0 if all are at one depth

-  27.12.26 Original   By: CLAUDE
*/
double LxCueFraction(double z, double zNear, double zFar)
{
   double f;

   if(zNear <= zFar) return(0.0);
   f = (zNear - z) / (zNear - zFar);
   return((f < 0.0) ? 0.0 : ((f > 1.0) ? 1.0 : f));
}

/************************************************************************/
/*>int LxCueDepth(int colour, double z)
   ------------------------------------
*//**

   \param[in]     colour   A colour
   \param[in]     z        The depth it is at (an atom's z)
   \return                 It depth-cued: as LxCue() (darker behind
                           the centre) or, with gGradualDim, darker by
                           LxDimming% times how far back z is between
                           the nearest and farthest atoms (LxCueRange())

-  27.12.26 Original   By: CLAUDE
*/
int LxCueDepth(int colour, double z)
{
   unsigned long v;
   double        k;

   if(!DepthCueFlag || !gGradualDim) return(LxCue(colour, z < 0.0));
   k = 1.0 - (LxDimming < 0 ? 0 : (LxDimming > 100 ? 100 : LxDimming)) /
             100.0 * LxCueFraction(z, sCueNear, sCueFar);
   v = lx_rgb(colour);
   return(LX_RGB |
          ((int)(((v >> 16) & 0xFF) * k + 0.5) << 16) |
          ((int)(((v >> 8)  & 0xFF) * k + 0.5) << 8)  |
           (int)(( v        & 0xFF) * k + 0.5));
}

/************************************************************************/
/*>int LxHalfColour(int atom, int groups)
   --------------------------------------
*//**

   \param[in]     atom     The atom's index in mol[]
   \param[in]     groups   Flag: colour by group (Groups and Torsion)
   \return                 The colour (LX_RGB | 0xRRGGBB)

   Bonds in halves: each half in the colour of its nearer atom (Groups
   and Torsion: its group's), darker if that atom is behind the centre
   (depth cueing; graded by depth, LxCueDepth()) 27.12.26 LxCueDepth()
   (By: CLAUDE)

-  27.12.26 Original   By: CLAUDE
*/
int LxHalfColour(int atom, int groups)
{
   return(LxCueDepth(groups ? LxGroupColour(mol[atom].group)
                            : mol[atom].atcol, mol[atom].z));
}

/************************************************************************/
/*>int LxParseColour(char *s, int *colour)
   ---------------------------------------
*//**

   \param[in]     s        The text
   \param[out]    colour   The colour (LX_RGB | 0xRRGGBB)
   \return                 TRUE if it is "#RRGGBB"

   "#RRGGBB" (any case): TRUE and *colour, or FALSE if it is not one (a
   number, a pen's, as the Amiga's MoG took, is not: 28.12.26 By: CLAUDE)

-  28.12.26 Original   By: CLAUDE
*/
int LxParseColour(char *s, int *colour)
{
   char *end;
   long  v;
   while(*s == ' ' || *s == '\t') s++;
   if(*s != '#' || !isxdigit((unsigned char)s[1])) return(FALSE);
   v = strtol(s + 1, &end, 16);
   if(end != s + 7 || (*end && *end != ' ' && *end != '\t'))
      return(FALSE);
   *colour = LX_RGB | (int)v;
   return(TRUE);
}

/* Render > Colour By > Chain: each chain (as the atoms come, the blank
   chain one too) a colour of its own, its atoms and bonds: the colour
   chooser's middle row of colours, less its two greys (GTK 3's
   palette, GNOME's: blue, green, yellow, orange, red, purple and
   brown), then round them again
*/
static const int ChainColours[] =
{
   LX_RGB | 0x3584E4, LX_RGB | 0x33D17A, LX_RGB | 0xF6D32D,
   LX_RGB | 0xFF7800, LX_RGB | 0xE01B24, LX_RGB | 0x9141AC,
   LX_RGB | 0x986A44
};
#define NCHAINCOLOURS (int)(sizeof(ChainColours) / \
                            sizeof(ChainColours[0]))

/************************************************************************/
/*>void LxColourByChain(void)
   --------------------------
*//**

   Colours each chain, and its bonds, a colour of its own
   (ChainColours[], in turn, the first chain the first), and draws the
   molecule again.

-  31.12.26 Original   By: CLAUDE
*/
void LxColourByChain(void)
{
   char  (*seen)[sizeof(mol[0].chain)] = NULL;
   int   nseen = 0, j, k, c;
   if(NAtom > 0)
      seen = calloc((size_t)NAtom, sizeof(*seen));
   for(j = 0; j < NAtom && seen; j++)
   {
      for(c = 0; c < nseen; c++)
         if(!strcmp(seen[c], mol[j].chain)) break;
      if(c == nseen) strcpy(seen[nseen++], mol[j].chain);
      mol[j].atcol = ChainColours[c % NCHAINCOLOURS];
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = mol[j].atcol;
   }
   free(seen);
   RefreshDisplay(0);
}

/* Render > Colour By > Residue: each amino acid's atoms and bonds by
   its type. Other residues (waters, ligands, ...) are as they were.
   The colours are the colour chooser's (GNOME's palette) where it has
   them; magenta, pale magenta and bright green are not in it
*/
#define C_GREEN        (LX_RGB | 0x33D17A)
#define C_BRIGHTGREEN  (LX_RGB | 0x00FF00)
#define C_LIGHTGREEN   (LX_RGB | 0x8FF0A4)
#define C_YELLOW       (LX_RGB | 0xF6D32D)
#define C_RED          (LX_RGB | 0xE01B24)
#define C_MAGENTA      (LX_RGB | 0xFF00FF)
#define C_PALEMAGENTA  (LX_RGB | 0xFF99FF)
#define C_LIGHTBLUE    (LX_RGB | 0x99C1F1)
#define C_BLUE         (LX_RGB | 0x3584E4)
#define C_BROWN        (LX_RGB | 0x986A44)
#define C_ORANGE       (LX_RGB | 0xFF7800)
#define C_PURPLE       (LX_RGB | 0x9141AC)
static const struct
{
   const char *resnam;
   int colour;
} ResColours[] =
{
   {"ALA", C_GREEN},     {"CYS", C_YELLOW},      {"ASP", C_RED},
   {"GLU", C_RED},       {"PHE", C_MAGENTA},     {"GLY", C_BRIGHTGREEN},
   {"HIS", C_LIGHTBLUE}, {"ILE", C_BROWN},       {"LYS", C_BLUE},
   {"LEU", C_BROWN},     {"MET", C_YELLOW},      {"ASN", C_ORANGE},
   {"PRO", C_LIGHTGREEN},{"GLN", C_ORANGE},      {"ARG", C_BLUE},
   {"SER", C_PURPLE},    {"THR", C_PURPLE},      {"VAL", C_BROWN},
   {"TRP", C_MAGENTA},   {"TYR", C_PALEMAGENTA}
};

/************************************************************************/
/*>int LxIsAminoAcid(const char *resnam)
   -------------------------------------
*//**

   \param[in]     resnam   A residue name
   \return                 TRUE if it is one of the 20 amino acids
                           (ResColours'), in any case, spaces ignored

-  28.12.26 Original   By: CLAUDE
*/
int LxIsAminoAcid(const char *resnam)
{
   char name[8];
   int  k, length, r;

   for(k = length = 0; resnam[k] && length < (int)sizeof(name) - 1; k++)
   {
      if(resnam[k] != ' ')
      {
         name[length++] = (char)toupper((unsigned char)resnam[k]);
      }
   }
   name[length] = '\0';
   for(r = 0; r < (int)(sizeof(ResColours) / sizeof(ResColours[0])); r++)
   {
      if(!strcmp(name, ResColours[r].resnam)) return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>void LxColourByResidue(void)
   ----------------------------
*//**

   Colours the atoms of each kind of amino acid, and their bonds, by
   ResColours[] (others are left as they are), and draws the molecule
   again.

-  31.12.26 Original   By: CLAUDE
*/
void LxColourByResidue(void)
{
   char name[8];
   int  j, k, r, n;
   for(j = 0; j < NAtom; j++)
   {
      /* The residue name, less spaces, in capitals                    */
      for(k = n = 0; mol[j].resnam[k] && n < (int)sizeof(name) - 1; k++)
         if(mol[j].resnam[k] != ' ')
            name[n++] = (char)toupper((unsigned char)mol[j].resnam[k]);
      name[n] = '\0';
      for(r = 0; r < (int)(sizeof(ResColours) /
                           sizeof(ResColours[0])); r++)
         if(!strcmp(name, ResColours[r].resnam)) break;
      if(r == (int)(sizeof(ResColours) / sizeof(ResColours[0])))
         continue;
      mol[j].atcol = ResColours[r].colour;
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = mol[j].atcol;
   }
   RefreshDisplay(0);
}

/************************************************************************/
/*>int LxAtomTypeColour(int j)
   ----------------------------
*//**

   \param[in]     j        Atom number (index into mol[])
   \return                 The atom's colour (LX_RGB | 0xRRGGBB) by its
                           element (CPK colours)

   Gives atom j's colour by its element, taken from the first letter
   of its name after any digits (1HB is a hydrogen), as Run CPK takes
   it for the radius: carbon white on a dark background and black on
   a light one (the background as it is now), nitrogen blue, oxygen
   red, sulphur yellow, phosphorus magenta and anything else green.

-  27.12.26 Original   By: CLAUDE
*/
int LxAtomTypeColour(int j)
{
   unsigned long back = lx_rgb(LxBackground);
   int           dark;
   char          *p;

   dark = (299 * ((back >> 16) & 0xFF) +
           587 * ((back >> 8)  & 0xFF) +
           114 * (back & 0xFF)) < 128 * 1000;

   for(p = mol[j].atnam; *p == ' ' || isdigit((unsigned char)*p); p++);

   switch(toupper((unsigned char)*p))
   {
   case 'C':
      return(dark ? (LX_RGB | 0xFFFFFF) : (LX_RGB | 0x000000));
   case 'N':
      return(C_BLUE);
   case 'O':
      return(C_RED);
   case 'S':
      return(C_YELLOW);
   case 'P':
      return(C_MAGENTA);
   default:
      return(C_GREEN);
   }
}

/************************************************************************/
/*>void LxColourByAtomType(void)
   -----------------------------
*//**

   Render > Colour By > Atom Type: colours each atom, and its bonds, by
   its element (LxAtomTypeColour()). A later change of background does
   not change them.

-  16.12.26 Original   By: CLAUDE
-  27.12.26 Takes the colour from LxAtomTypeColour()
*/
void LxColourByAtomType(void)
{
   int j,
       k;

   for(j = 0; j < NAtom; j++)
   {
      mol[j].atcol = LxAtomTypeColour(j);
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
      {
         mol[j].colour[k] = mol[j].atcol;
      }
   }
   RefreshDisplay(0);
}

/************************************************************************/
/*>void LxBackgroundColour(void)
   -----------------------------
*//**

   Display > Background Colour

-  31.12.26 Original   By: CLAUDE
*/
void LxBackgroundColour(void)
{
   int c = LxBackground;
   if(lx_choose_colour("Background Colour", &c))
   {
      LxBackground = c;
      RefreshDisplay(TRUE);         /* erased in the new colour        */
   }
}

/* (Display > Labels > Colour, LxLabelColour(), is now Display > Labels
   > Style: LxLabelStyle(), labelstyle.c; 28.12.26 By: CLAUDE)
*/
