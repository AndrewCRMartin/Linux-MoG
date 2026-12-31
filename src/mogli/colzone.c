/************************************************************************/
/**

   Program:    MoGLi
   \file       colzone.c

   \version    V1.0.3
   \date       31.12.26
   \brief      Render > Set Colours' Zone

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
   Render > Set Colours' Zone: with chains and insertion
   codes (the GTK build only; README.linux).

   Res1 and Res2 are residue specifications, read by bioplib's
   blParseResSpec(): a number ("24", no chain), a chain and a number
   ("L24"), a numeric chain with a '.' ("1.24"), each with an optional
   insertion code ("L24B", "1.24A"). The zone is the residues from Res1
   to Res2, in order of number and then insertion code (no insertion
   code first: 24, 24A, 24B, 25), as bioplib's blInPDBZone() has it,
   in the chain given. A chain's name is as typed: upper and lower case
   are different chains ("a" is not "A"), and a chain may be a number
   ("1.24"). A residue with no chain ("24") is one with no chain, not
   one in every chain; so Res1 and Res2 must give the same chain, or
   none (31.12.26: before, a chain given in one only was the zone's,
   and no chain was every chain). Display > Set Style's Zone and Chain
   read them the same way (LxZoneForEach(), LxChainName()).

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
-  V1.0.2    31.12.26 Chains' case kept; a residue with no chain only in
                      no chain, not every chain   By: CLAUDE
-  V1.0.3    31.12.26 LxChainColour() takes LX_ATOMTYPE (CPK)
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <string.h>

#include "includes.h"
#include "mog.h"
#include "AmigaSupp.h"

/************************************************************************/
/* Globals
*/
/* bioplib (src/bioplib/ParseRes.c; BOOL is a short)                   */
short blParseResSpec(char *spec, char *chain, int *resnum, char *insert);

/************************************************************************/
/* Prototypes
*/
static int ResCompare(int j, int resnum, char insert);
static void zoneAtomColour(int j, void *colour);

/************************************************************************/
/*>static int ResCompare(int j, int resnum, char insert)
   -----------------------------------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \param[in]     resnum   A residue number
   \param[in]     insert   An insertion code (' ' for none)
   \return                 Below 0, 0 or above 0 as atom j's residue is
                           before, the same as or after the one given

   (resnum, insert) of atom j against (resnum, insert): <0, 0 or >0. A
   blank insertion code comes before any other

-  31.12.26 Original   By: CLAUDE
*/
static int ResCompare(int j, int resnum, char insert)
{
   char ins = mol[j].insert[0] ? mol[j].insert[0] : ' ';
   if(mol[j].resnum != resnum) return(mol[j].resnum < resnum ? -1 : 1);
   if(ins == insert)           return(0);
   if(ins == ' ')              return(-1);
   if(insert == ' ')           return(1);
   return(ins < insert ? -1 : 1);
}

/************************************************************************/
/*>int LxZoneForEach(char *spec1, char *spec2, void (*fn)(int j,
                     void *data), void *data)
   -------------------------------------------------------------
*//**

   \param[in]     spec1    The zone's first residue ("24", "L24",
                           "1.24A")
   \param[in]     spec2    Its last
   \param[in]     fn       Called for each atom j in the zone
   \param[in]     data     Passed to fn
   \return                 0, or 1 (fn not called) if either is not a
                           residue specification, 2 if they give
                           different chains

   The atoms of the zone spec1 to spec2, as Set Colours' Zone and Set
   Style's Zone take it: in the chain both give (its case kept), or,
   giving none, in no chain.

-  27.12.26 Original (LxZoneColour()'s search)   By: CLAUDE
-  31.12.26 No chain: atoms with no chain, not every chain; the two
            chains the same (none in one only no longer the other's)
            By: CLAUDE
*/
int LxZoneForEach(char *spec1, char *spec2,
                  void (*fn)(int j, void *data), void *data)
{
   char chain1[64], chain2[64], ins1[8], ins2[8], *chain;
   int  res1, res2, j;

   if(!blParseResSpec(spec1, chain1, &res1, ins1) ||
      !blParseResSpec(spec2, chain2, &res2, ins2))
      return(1);
   if(strcmp(chain1, chain2)) return(2);
   chain = (chain1[0] == ' ') ? "" : chain1;   /* " ": no chain        */

   for(j = 0; j < NAtom; j++)
   {
      if(strcmp(mol[j].chain, chain)) continue;   /* its case kept     */
      if(ResCompare(j, res1, ins1[0]) < 0 ||
         ResCompare(j, res2, ins2[0]) > 0)       continue;
      (*fn)(j, data);
   }
   return(0);
}

/************************************************************************/
/*>static void zoneAtomColour(int j, void *colour)
   -----------------------------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \param[in]     colour   The colour (an int)

   One atom of LxZoneColour()'s zone: coloured as SetZoneColour()
   (rou2a.c) colours an atom, in *(int *)colour

-  31.12.26 Original   By: CLAUDE
*/
static void zoneAtomColour(int j, void *colour)
{
   int c = *(int *)colour, k;

   mol[j].atcol = (c == LX_ATOMTYPE) ? LxAtomTypeColour(j) : c;
   for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
      mol[j].colour[k] = mol[j].atcol;
}

/************************************************************************/
/*>int LxZoneColour(char *spec1, char *spec2, int colour)
   ------------------------------------------------------
*//**

   \param[in]     spec1    The zone's first residue ("L24", "L24A")
   \param[in]     spec2    Its last residue
   \param[in]     colour   The colour, or LX_ATOMTYPE
   \return                 0 if coloured; 1 if either is not a residue
                           specification; 2 if they give different chains

   Colour the zone spec1 to spec2 in colour, or with LX_ATOMTYPE each
   atom by its element (CPK colours): 0, or 1 (nothing coloured) if
   either is not a residue specification, 2 if they give different
   chains. (mog.def's and colour files' ZONE: keywords.c) 27.12.26 By
   LxZoneForEach() (By: CLAUDE)

-  27.12.26 Original   By: CLAUDE
*/
int LxZoneColour(char *spec1, char *spec2, int colour)
{
   return(LxZoneForEach(spec1, spec2, zoneAtomColour, &colour));
}

/************************************************************************/
/*>void LxChainName(const char *chain, char *name, int size)
   ---------------------------------------------------------
*//**

   \param[in]     chain    A chain's name as typed
   \param[out]    name     It without the spaces (and tabs) around it
   \param[in]     size     The room in name

-  27.12.26 Original (LxChainColour()'s)   By: CLAUDE
*/
void LxChainName(const char *chain, char *name, int size)
{
   int j;

   while(*chain == ' ' || *chain == '\t') chain++;
   strncpy(name, chain, (size_t)size - 1);
   name[size - 1] = '\0';
   for(j = (int)strlen(name); j > 0 && (name[j-1] == ' ' ||
                                        name[j-1] == '\t'); j--)
      name[j-1] = '\0';
}

/************************************************************************/
/*>int LxChainColour(char *chain, int colour)
   ------------------------------------------
*//**

   \param[in]     chain    The chain's name
   \param[in]     colour   The colour, or LX_ATOMTYPE
   \return                 The number of atoms coloured

   Colour every atom of chain (as given, less spaces), and its bonds, as
   SetZoneColour() colours a zone's: the number of atoms coloured.
   (mog.def's and colour files' CHAIN: keywords.c) LX_ATOMTYPE (CPK)
   gives each atom its element's colour.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 LX_ATOMTYPE   By: CLAUDE
*/
int LxChainColour(char *chain, int colour)
{
   char name[16];
   int  j, k, n = 0;
   LxChainName(chain, name, (int)sizeof(name));
   for(j=0; j<NAtom; j++)
   {
      if(strcmp(mol[j].chain, name)) continue;
      mol[j].atcol = (colour == LX_ATOMTYPE) ? LxAtomTypeColour(j)
                                             : colour;
      for(k=0; k<MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = mol[j].atcol;
      n++;
   }
   return(n);
}

/************************************************************************/
/*>int LxSetChainColour(char *chain, int colour)
   ---------------------------------------------
*//**

   \param[in]     chain    The chain's name
   \param[in]     colour   The colour, or LX_ATOMTYPE
   \return                 TRUE if any atom was coloured

   The same, from Set Colours: FALSE, and a message, if no atom is in the
   chain

-  31.12.26 Original   By: CLAUDE
*/
int LxSetChainColour(char *chain, int colour)
{
   if(!LxChainColour(chain, colour))
   {
      char msg[64];
      while(*chain == ' ' || *chain == '\t') chain++;
      snprintf(msg, sizeof(msg), "Chain: no atoms in chain %.40s",
               chain);
      ReqMessage(DWindow, msg, 0);
      return(FALSE);
   }
   return(TRUE);
}

/************************************************************************/
/*>int LxSetZoneColour(char *spec1, char *spec2, int colour)
   ---------------------------------------------------------
*//**

   \param[in]     spec1    The zone's first residue ("L24", "L24A")
   \param[in]     spec2    Its last residue
   \param[in]     colour   The colour, or LX_ATOMTYPE
   \return                 TRUE if coloured

   The same, from Set Colours: FALSE, and a message, if not coloured

-  31.12.26 Original   By: CLAUDE
*/
int LxSetZoneColour(char *spec1, char *spec2, int colour)
{
   switch(LxZoneColour(spec1, spec2, colour))
   {
   case 1:
      ReqMessage(DWindow, "Zone: not a residue (24, L24, 1.24, L24B)",
                 0);
      return(FALSE);
   case 2:
      ReqMessage(DWindow, "Zone: Res1 and Res2 are in different chains",
                 0);
      return(FALSE);
   }
   return(TRUE);
}
