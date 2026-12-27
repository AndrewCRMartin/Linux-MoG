/*************************************************************************

   colzone.c: Colour > Set Colours' Zone: with chains and insertion
   codes (the GTK build only; README.linux).

   Res1 and Res2 are residue specifications, read by bioplib's
   blParseResSpec(): a number ("24", no chain), a chain and a number
   ("L24"), a numeric chain with a '.' ("1.24"), each with an optional
   insertion code ("L24B", "1.24A"). The zone is the residues from Res1
   to Res2, in order of number and then insertion code (no insertion
   code first: 24, 24A, 24B, 25), as bioplib's blInPDBZone() has it:
   in the chain given, or, with no chain, in every chain (as before,
   when the zone was two numbers). A chain given in one only is the
   zone's chain; two different chains are an error. Display > Set
   Style's Zone and Chain read them the same way (LxZoneForEach(),
   LxChainName()).

*************************************************************************/
#include <stdio.h>
#include <string.h>

#include "includes.h"
#include "mog.h"
#include "mylib:AmigaSupp.h"

/* bioplib (src/bioplib/ParseRes.c; BOOL is a short) */
short blParseResSpec(char *spec, char *chain, int *resnum, char *insert);

/* (resnum, insert) of atom j against (resnum, insert): <0, 0 or >0. A
   blank insertion code comes before any other */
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
/*>int LxZoneForEach(char *spec1, char *spec2,
                     void (*fn)(int j, void *data), void *data)
   ---------------------------------------------------------------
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
   Style's Zone take it.

-  27.12.26 Original (LxZoneColour()'s search)   By: CLAUDE
*/
int LxZoneForEach(char *spec1, char *spec2,
                  void (*fn)(int j, void *data), void *data)
{
   char chain1[64], chain2[64], ins1[8], ins2[8], *chain;
   int  res1, res2, j;

   if(!blParseResSpec(spec1, chain1, &res1, ins1) ||
      !blParseResSpec(spec2, chain2, &res2, ins2))
      return(1);
   if(chain1[0] != ' ' && chain2[0] != ' ' && strcmp(chain1, chain2))
      return(2);
   chain = (chain1[0] != ' ') ? chain1 : chain2;   /* " ": every chain */

   for(j = 0; j < NAtom; j++)
   {
      if(chain[0] != ' ' && strcmp(mol[j].chain, chain)) continue;
      if(ResCompare(j, res1, ins1[0]) < 0 ||
         ResCompare(j, res2, ins2[0]) > 0)       continue;
      (*fn)(j, data);
   }
   return(0);
}

/* One atom of LxZoneColour()'s zone: coloured as SetZoneColour()
   (rou2a.c) colours an atom, in *(int *)colour */
static void zoneAtomColour(int j, void *colour)
{
   int c = *(int *)colour, k;

   mol[j].atcol = (c == LX_ATOMTYPE) ? LxAtomTypeColour(j) : c;
   for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
      mol[j].colour[k] = mol[j].atcol;
}

/* Colour the zone spec1 to spec2 in colour, or with LX_ATOMTYPE each
   atom by its element (CPK colours): 0, or 1 (nothing coloured) if
   either is not a residue specification, 2 if they give different
   chains. (mog.def's and colour files' ZONE: UserSource.c)
   27.12.26 By LxZoneForEach() (By: CLAUDE)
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

/* Colour every atom of chain (as given, less spaces), and its bonds, as
   SetZoneColour() colours a zone's: the number of atoms coloured.
   (mog.def's and colour files' CHAIN: UserSource.c) */
int LxChainColour(char *chain, int colour)
{
   char name[16];
   int  j, k, n = 0;
   LxChainName(chain, name, (int)sizeof(name));
   for(j=0; j<NAtom; j++)
   {
      if(strcmp(mol[j].chain, name)) continue;
      mol[j].atcol = colour;
      for(k=0; k<MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = colour;
      n++;
   }
   return(n);
}

/* The same, from Set Colours: FALSE, and a message, if no atom is in
   the chain */
int LxSetChainColour(char *chain, int colour)
{
   if(!LxChainColour(chain, colour))
   {
      char msg[64];
      while(*chain == ' ' || *chain == '\t') chain++;
      snprintf(msg, sizeof(msg), "Chain: no atoms in chain %.40s", chain);
      ReqMessage(DWindow, msg, 0);
      return(FALSE);
   }
   return(TRUE);
}

/* The same, from Set Colours: FALSE, and a message, if not coloured */
int LxSetZoneColour(char *spec1, char *spec2, int colour)
{
   switch(LxZoneColour(spec1, spec2, colour))
   {
   case 1:
      ReqMessage(DWindow, "Zone: not a residue (24, L24, 1.24, L24B)", 0);
      return(FALSE);
   case 2:
      ReqMessage(DWindow, "Zone: Res1 and Res2 are in different chains", 0);
      return(FALSE);
   }
   return(TRUE);
}
