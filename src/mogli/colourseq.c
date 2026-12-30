/************************************************************************/
/**

   Program:    MoGLi
   \file       colourseq.c

   \version    V1.0.0
   \date       31.12.26
   \brief      Render > Colour By > Sequence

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
   Render > Colour By > Sequence: each chain's amino acids coloured by
   where they are in it, on a scale from blue at the N-terminus,
   through cyan, green and yellow, to red at the C-terminus (round the
   hue circle, from 240 degrees to 0, at full saturation and
   brightness). A residue's place is its place among the chain's amino
   acids, in the order read; each of its atoms, and their bonds, is
   coloured. Other residues (waters, ligands) are left as they were.
   A chain of one residue is blue.

**************************************************************************

   Usage:
   ======
   LxColourBySequence() is the menu item.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_NCHAINID 256             /* chain ids: one character each   */

/************************************************************************/
/* Globals
*/

/************************************************************************/
/* Prototypes
*/
static int  sameResidue(int a, int b);
static int  residueEnd(int first);
static int  isAminoAcid(int j);
static int  scaleColour(double fraction);
static void colourResidue(int first, int last, int colour);

/************************************************************************/
/*>static int sameResidue(int a, int b)
   ------------------------------------
*//**

   \param[in]     a        An atom (index into mol[])
   \param[in]     b        Another
   \return                 TRUE if they are in the same residue (its
                           number, insertion code and chain)

-  31.12.26 Original   By: CLAUDE
*/
static int sameResidue(int a, int b)
{
   return(mol[a].resnum == mol[b].resnum &&
          mol[a].insert[0] == mol[b].insert[0] &&
          mol[a].chain[0] == mol[b].chain[0]);
}

/************************************************************************/
/*>static int residueEnd(int first)
   --------------------------------
*//**

   \param[in]     first    A residue's first atom (index into mol[])
   \return                 Its last atom

-  31.12.26 Original   By: CLAUDE
*/
static int residueEnd(int first)
{
   int last = first;

   while(last + 1 < NAtom && sameResidue(last + 1, first)) last++;
   return(last);
}

/************************************************************************/
/*>static int isAminoAcid(int j)
   -----------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if its residue is one of the 20 amino
                           acids

-  31.12.26 Original   By: CLAUDE
*/
static int isAminoAcid(int j)
{
   return(LxIsAminoAcid(mol[j].resnam));
}

/************************************************************************/
/*>static int scaleColour(double fraction)
   ---------------------------------------
*//**

   \param[in]     fraction How far along the chain: 0 (N-terminus) to
                           1 (C-terminus)
   \return                 Its colour (LX_RGB | 0xRRGGBB): blue at 0,
                           cyan, green at 0.5, yellow, red at 1 (hue
                           240 degrees to 0, full saturation and
                           brightness)

-  31.12.26 Original   By: CLAUDE
*/
static int scaleColour(double fraction)
{
   double hue, part;
   int    sector, rising, falling, red = 0, green = 0, blue = 0;

   if(fraction < 0.0) fraction = 0.0;
   if(fraction > 1.0) fraction = 1.0;
   hue     = (1.0 - fraction) * 4.0;  /* sixths of the circle: 4 blue  */
   sector  = (int)hue;
   if(sector > 3) sector = 3;
   part    = hue - sector;
   rising  = (int)(255.0 * part + 0.5);
   falling = 255 - rising;
   switch(sector)
   {
   case 0:                                   /* red to yellow          */
      red = 255;     green = rising;
      break;
   case 1:                                   /* yellow to green        */
      red = falling; green = 255;
      break;
   case 2:                                   /* green to cyan          */
      green = 255;   blue = rising;
      break;
   default:                                  /* cyan to blue           */
      green = falling; blue = 255;
      break;
   }
   return(LX_RGB | (red << 16) | (green << 8) | blue);
}

/************************************************************************/
/*>static void colourResidue(int first, int last, int colour)
   ----------------------------------------------------------
*//**

   \param[in]     first    A residue's first atom (index into mol[])
   \param[in]     last     Its last
   \param[in]     colour   A colour (LX_RGB | 0xRRGGBB)

   The residue's atoms, and their bonds, coloured.

-  31.12.26 Original   By: CLAUDE
*/
static void colourResidue(int first, int last, int colour)
{
   int j, k;

   for(j = first; j <= last; j++)
   {
      mol[j].atcol = colour;
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = colour;
   }
}

/************************************************************************/
/*>void LxColourBySequence(void)
   -----------------------------
*//**

   Render > Colour By > Sequence: each chain's amino acids counted,
   then each coloured by its place among them (scaleColour()), and the
   display drawn again.

-  31.12.26 Original   By: CLAUDE
*/
void LxColourBySequence(void)
{
   int count[LX_NCHAINID], done[LX_NCHAINID], first, last, id;

   memset(count, 0, sizeof(count));
   memset(done, 0, sizeof(done));
   for(first = 0; first < NAtom; first = last + 1)
   {
      last = residueEnd(first);
      if(isAminoAcid(first))
         count[(unsigned char)mol[first].chain[0]]++;
   }
   for(first = 0; first < NAtom; first = last + 1)
   {
      last = residueEnd(first);
      if(!isAminoAcid(first)) continue;
      id = (unsigned char)mol[first].chain[0];
      colourResidue(first, last,
                    scaleColour(count[id] > 1
                                ? (double)done[id] / (count[id] - 1)
                                : 0.0));
      done[id]++;
   }
   RefreshDisplay(0);
}
