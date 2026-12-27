/*************************************************************************

   colour.c: colours without pens (the GTK build only; README.linux).

   On the Amiga every colour was one of 16 pens, each set through the
   palette (Colour > Set Palette). Here a colour is the colour itself:
   LX_RGB | 0xRRGGBB (mog_gtk.h), any of 16.7M, which the display draws
   as it is. Atoms, bonds, labels and the background have one each.

   Numbers 0-15, where they are still read (mog.def's and colour files'
   ATOM, TYPE, ZONE and LABELPEN, as before; no LINK), are the 16 standard
   colours: the Amiga palette's, which PEN lines set; LxColour() makes
   one the colour it is at that moment. A colour can also be given
   there as #RRGGBB.

   Depth cueing no longer sets pens 7-12 to darker copies of 1-6: a
   bond or atom behind the centre is drawn LxDimming% darker (Set
   Colours' Dimming slider; at first 33%, 2/3 of its own colour, as the
   Amiga's pens 7-12 were), whatever the colour (LxCue()).

*************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"
#include "mylib:AmigaSupp.h"

extern int RefreshDisplay(int);

int LxBackground = 0;          /* standard colour 0 until chosen */
int LxDimming    = 33;         /* depth cueing: % less (2/3 left) */

int LxColour(int colour)
{
   if(colour & LX_RGB) return(colour);
   if(colour < 0)  colour = 0;
   if(colour > 15) colour = 15;
   return(LX_RGB | (int)lx_rgb(colour));
}

/* Groups and Torsion colour each group by its number, as the Amiga
   took it as a pen: standard colour number & 15. But in Torsion mode
   only the moving group (group) has a colour of its own: every other
   atom, another chain's too (MakeGroups() numbers each part that is not
   bonded to the rest), has the fixed side's (tor1's group's) */
int LxGroupColour(int g)
{
   if(DoTorsion && g != group) g = mol[tor1].group;
   return(LxColour(g & 15));
}

/* Depth cueing: behind, LxDimming% darker (0: as it is, 100: black) */
int LxCue(int colour, int behind)
{
   unsigned long v;
   unsigned      k = (unsigned)(100 - (LxDimming < 0   ? 0   :
                                       LxDimming > 100 ? 100 : LxDimming));
   if(!DepthCueFlag || !behind) return(LxColour(colour));
   v = lx_rgb(colour);
   return(LX_RGB | (int)(((((v >> 16) & 0xFF) * k / 100) << 16) |
                         ((((v >> 8)  & 0xFF) * k / 100) << 8)  |
                          (((v)       & 0xFF) * k / 100)));
}

/* Bonds in halves: each half in the colour of its nearer atom (Groups
   and Torsion: its group's), darker if that atom is behind the centre
   (depth cueing) */
int LxHalfColour(int atom, int groups)
{
   return(LxCue(groups ? LxGroupColour(mol[atom].group) : mol[atom].atcol,
                mol[atom].z < 0.0));
}

void LxDrawBond(struct RastPort *rp, int j, int offset, int groups)
{
   int i  = j + offset,
       mx = (mol[j].dispx + mol[i].dispx) / 2,
       my = (mol[j].dispy + mol[i].dispy) / 2;
   SetAPen(rp, LxHalfColour(j, groups));
   ClipDraw(rp, mol[j].dispx, mol[j].dispy, mx, my,
            0, 0, ScrWidth-1, ScrHeight-1);
   SetAPen(rp, LxHalfColour(i, groups));
   ClipDraw(rp, mx, my, mol[i].dispx, mol[i].dispy,
            0, 0, ScrWidth-1, ScrHeight-1);
}

/* "#RRGGBB" (any case), or a number, kept to 0-15 as the Amiga's MoG
   kept it: TRUE and *colour, or FALSE if neither */
int LxParseColour(char *s, int *colour)
{
   char *end;
   long  v;
   while(*s == ' ' || *s == '\t') s++;
   if(*s == '#')
   {
      v = strtol(s + 1, &end, 16);
      if(end != s + 7 || (*end && *end != ' ' && *end != '\t'))
         return(FALSE);
      *colour = LX_RGB | (int)v;
      return(TRUE);
   }
   v = strtol(s, &end, 10);
   if(end == s || (*end && *end != ' ' && *end != '\t')) return(FALSE);
   *colour = LxColour(v < 0 ? 0 : v > 15 ? 15 : (int)v);
   return(TRUE);
}

/* Colour > Colour By > Chain: each chain (as the atoms come, the blank
   chain one too) a colour of its own, its atoms and bonds: the colour
   chooser's middle row of colours, less its two greys (GTK 3's
   palette, GNOME's: blue, green, yellow, orange, red, purple and
   brown), then round them again */
static const int ChainColours[] =
{
   LX_RGB | 0x3584E4, LX_RGB | 0x33D17A, LX_RGB | 0xF6D32D,
   LX_RGB | 0xFF7800, LX_RGB | 0xE01B24, LX_RGB | 0x9141AC,
   LX_RGB | 0x986A44
};
#define NCHAINCOLOURS (int)(sizeof(ChainColours) / sizeof(ChainColours[0]))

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

/* Colour > Colour By > Residue: each amino acid's atoms and bonds by
   its type. Other residues (waters, ligands, ...) are as they were.
   The colours are the colour chooser's (GNOME's palette) where it has
   them; magenta, pale magenta and bright green are not in it */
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
static const struct { const char *resnam; int colour; } ResColours[] =
{
   {"ALA", C_GREEN},     {"CYS", C_YELLOW},      {"ASP", C_RED},
   {"GLU", C_RED},       {"PHE", C_MAGENTA},     {"GLY", C_BRIGHTGREEN},
   {"HIS", C_LIGHTBLUE}, {"ILE", C_BROWN},       {"LYS", C_BLUE},
   {"LEU", C_BROWN},     {"MET", C_YELLOW},      {"ASN", C_ORANGE},
   {"PRO", C_LIGHTGREEN},{"GLN", C_ORANGE},      {"ARG", C_BLUE},
   {"SER", C_PURPLE},    {"THR", C_PURPLE},      {"VAL", C_BROWN},
   {"TRP", C_MAGENTA},   {"TYR", C_PALEMAGENTA}
};

void LxColourByResidue(void)
{
   char name[8];
   int  j, k, r, n;
   for(j = 0; j < NAtom; j++)
   {
      /* The residue name, less spaces, in capitals */
      for(k = n = 0; mol[j].resnam[k] && n < (int)sizeof(name) - 1; k++)
         if(mol[j].resnam[k] != ' ')
            name[n++] = (char)toupper((unsigned char)mol[j].resnam[k]);
      name[n] = '\0';
      for(r = 0; r < (int)(sizeof(ResColours) / sizeof(ResColours[0])); r++)
         if(!strcmp(name, ResColours[r].resnam)) break;
      if(r == (int)(sizeof(ResColours) / sizeof(ResColours[0]))) continue;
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

   Colour > Colour By > Atom Type: colours each atom, and its bonds, by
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

/* Colour > Background Colour */
void LxBackgroundColour(void)
{
   int c = LxBackground;
   if(lx_choose_colour("Background Colour", &c))
   {
      LxBackground = c;
      RefreshDisplay(TRUE);         /* erased in the new colour */
   }
}

/* Colour > Label Colour: atom labels, coordinates, measurements */
void LxLabelColour(void)
{
   int c = labelpen;
   if(lx_choose_colour("Label Colour", &c))
   {
      labelpen = c;
      RefreshDisplay(TRUE);
   }
}
