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
   zone's chain; two different chains are an error.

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

/* Colour the zone spec1 to spec2 in colour, or with LX_ATOMTYPE each
   atom by its element (CPK colours): 0, or 1 (nothing coloured) if
   either is not a residue specification, 2 if they give different
   chains.
   (mog.def's and colour files' ZONE: UserSource.c) */
int LxZoneColour(char *spec1, char *spec2, int colour)
{
   char chain1[64], chain2[64], ins1[8], ins2[8], *chain;
   int  res1, res2, j, k;

   if(!blParseResSpec(spec1, chain1, &res1, ins1) ||
      !blParseResSpec(spec2, chain2, &res2, ins2))
      return(1);
   if(chain1[0] != ' ' && chain2[0] != ' ' && strcmp(chain1, chain2))
      return(2);
   chain = (chain1[0] != ' ') ? chain1 : chain2;   /* " ": every chain */

   for(j=0; j<NAtom; j++)
   {
      if(chain[0] != ' ' && strcmp(mol[j].chain, chain)) continue;
      if(ResCompare(j, res1, ins1[0]) < 0 ||
         ResCompare(j, res2, ins2[0]) > 0)       continue;
      /* As SetZoneColour() (rou2a.c) colours an atom */
      mol[j].atcol = (colour == LX_ATOMTYPE) ? LxAtomTypeColour(j)
                                             : colour;
      k = 0;
      while(k<MAXLINK && mol[j].link[k])
      {
         mol[j].colour[k] = mol[j].atcol;
         k++;
      }
   }
   return(0);
}

/* Colour every atom of chain (as given, less spaces), and its bonds, as
   SetZoneColour() colours a zone's: the number of atoms coloured.
   (mog.def's and colour files' CHAIN: UserSource.c) */
int LxChainColour(char *chain, int colour)
{
   char name[16];
   int  j, k, n = 0;
   while(*chain == ' ' || *chain == '\t') chain++;
   strncpy(name, chain, sizeof(name) - 1);
   name[sizeof(name) - 1] = '\0';
   for(j = (int)strlen(name); j > 0 && (name[j-1] == ' ' ||
                                        name[j-1] == '\t'); j--)
      name[j-1] = '\0';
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
