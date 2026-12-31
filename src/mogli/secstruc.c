/************************************************************************/
/**

   Program:    MoGLi
   \file       secstruc.c

   \version    V1.1.2
   \date       31.12.26
   \brief      Each residue's secondary structure, by BiopLib's
               Kabsch and Sander (DSSP) calculation, for the cartoon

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
   Each residue's secondary structure, as pdbsecstr gives it: BiopLib's
   blCalcSecStrucPDB() (secstr.c, Kabsch and Sander's DSSP method), run
   on each chain's amino acids in turn, from the coordinates in the
   file. Its assignments are simplified for Render > Display As >
   Cartoon (cartoon.c):

      helix   H, h (alpha) and G, g (3-10)
      strand  E, e (a ladder) and B, b (a bridge)
      coil    anything else (turns, bends, pi helices, none)

   A run of helix with no H or h in it (3-10 helix alone) stays a
   helix only with coil on either side of it (not a strand, nor the
   chain's end); else it is coil.

   Each atom has its residue's (ENTRY's ss: LX_SS_HELIX, LX_SS_STRAND
   or LX_SS_COIL); any atom not of an amino acid, coil.

   Render > Settings' "Lower case e, h, g and b as coil" (File >
   Preferences' too, and LOWERCOIL) makes BiopLib's less certain
   assignments (e, h, g and b, in lower case) coil instead of strand,
   helix, helix and strand; every residue's is then found again.

**************************************************************************

   Usage:
   ======
   LxAssignSecondary() as a molecule is read (ReadCoord(), FileIO.c);
   LxSetLowerCaseCoil() and LxLowerCaseCoil() for Render > Settings
   (lighting.c).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original (BiopLib's calculation, in place of
                      dssp.c's own)   By: CLAUDE
-  V1.1.0    31.12.26 Lower case e, h and g as coil, if chosen
                      By: CLAUDE
-  V1.1.1    31.12.26 Lower case b too   By: CLAUDE
-  V1.1.2    31.12.26 Conventional #includes   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "includes.h"
#include "mog.h"
#include "moglib_pdb.h"
#include "../bioplib/secstr.h"
#include "atomsel.h"

/************************************************************************/
/* Defines and macros
*/

/************************************************************************/
/* Globals
*/
static int sLowerCoil = FALSE;          /* e, h, g and b as coil       */

/************************************************************************/
/* Prototypes
*/
static void copyName(char *to, const char *from, int width);
static int  chainEnd(int start);
static void assignChain(int start, int stop);
static int  simplify(char secstr);
static int  residueStarts(const PDB *pdb, int n, int *start);
static void tenHelices(const PDB *pdb, const int *atom, int n);
static void assignAll(void);

/************************************************************************/
/*>static void copyName(char *to, const char *from, int width)
   -----------------------------------------------------------
*//**

   \param[out]    to       The name as BiopLib keeps it
   \param[in]     from     An atom's or residue's name (MoGLi's)
   \param[in]     width    The width to pad it to

   The name without its spaces, left justified and padded with spaces
   to width ("CA" as "CA  ").

-  31.12.26 Original   By: CLAUDE
*/
static void copyName(char *to, const char *from, int width)
{
   int length = 0;

   for(; *from && length < width; from++)
      if(*from != ' ') to[length++] = *from;
   while(length < width) to[length++] = ' ';
   to[length] = '\0';
}

/************************************************************************/
/*>static int chainEnd(int start)
   ------------------------------
*//**

   \param[in]     start    An atom (index into mol[])
   \return                 The first atom after it not in its chain
                           (NAtom at the end)

-  31.12.26 Original   By: CLAUDE
*/
static int chainEnd(int start)
{
   int j;

   for(j = start + 1; j < NAtom; j++)
      if(strcmp(mol[j].chain, mol[start].chain)) break;
   return(j);
}

/************************************************************************/
/*>static int simplify(char secstr)
   --------------------------------
*//**

   \param[in]     secstr   BiopLib's assignment for a residue
   \return                 LX_SS_HELIX, LX_SS_STRAND or LX_SS_COIL

   Alpha and 3-10 helix (H, h, G, g) helix; a ladder or bridge (E, e,
   B, b) strand; anything else coil. With Lower case e, h, g and b
   as coil chosen (sLowerCoil), e, h, g and b are coil.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 e, h and g as coil, if chosen
-  31.12.26 b too
*/
static int simplify(char secstr)
{
   if(sLowerCoil && strchr("ehgb", secstr) != NULL && secstr != '\0')
      return(LX_SS_COIL);
   switch(secstr)
   {
   case 'H': case 'h': case 'G': case 'g':
      return(LX_SS_HELIX);
   case 'E': case 'e': case 'B': case 'b':
      return(LX_SS_STRAND);
   }
   return(LX_SS_COIL);
}

/************************************************************************/
/*>static int residueStarts(const PDB *pdb, int n, int *start)
   -----------------------------------------------------------
*//**

   \param[in]     pdb      A chain's atoms (BiopLib's), in order
   \param[in]     n        How many
   \param[out]    start    Each residue's first atom (index into pdb),
                           then n (room for n + 1)
   \return                 How many residues

-  31.12.26 Original   By: CLAUDE
*/
static int residueStarts(const PDB *pdb, int n, int *start)
{
   int j, nRes = 0;

   for(j = 0; j < n; j++)
      if(j == 0 || pdb[j].resnum != pdb[j - 1].resnum ||
         pdb[j].insert[0] != pdb[j - 1].insert[0])
         start[nRes++] = j;
   start[nRes] = n;
   return(nRes);
}

/************************************************************************/
/*>static void tenHelices(const PDB *pdb, const int *atom, int n)
   --------------------------------------------------------------
*//**

   \param[in]     pdb      A chain's atoms (BiopLib's), their
                           assignments made
   \param[in]     atom     Each one's atom (index into mol[])
   \param[in]     n        How many

   A run of helix residues with no alpha helix in it (no H or h: 3-10,
   G and g, alone) is kept as a helix only if a coil residue is on
   either side of it (not a strand, nor the chain's end); else its
   atoms are made coil. So that a short 3-10 helix up against a strand
   does not make a cylinder there.

-  31.12.26 Original   By: CLAUDE
*/
static void tenHelices(const PDB *pdb, const int *atom, int n)
{
   int *start, nRes, r, e, k, j, alpha;

   if((start = (int *)malloc((size_t)(n + 1) * sizeof(int))) == NULL)
      return;
   nRes = residueStarts(pdb, n, start);
   for(r = 0; r < nRes; r = e + 1)
   {
      e = r;
      if(mol[atom[start[r]]].ss != LX_SS_HELIX) continue;
      while(e + 1 < nRes && mol[atom[start[e + 1]]].ss == LX_SS_HELIX)
         e++;
      for(k = r, alpha = FALSE; k <= e; k++)
         if(pdb[start[k]].secstr == 'H' || pdb[start[k]].secstr == 'h')
            alpha = TRUE;
      if(alpha || (r > 0 && e + 1 < nRes &&
                   mol[atom[start[r - 1]]].ss == LX_SS_COIL &&
                   mol[atom[start[e + 1]]].ss == LX_SS_COIL))
         continue;
      for(j = start[r]; j < start[e + 1]; j++)
         mol[atom[j]].ss = LX_SS_COIL;
   }
   free(start);
}

/************************************************************************/
/*>static void assignChain(int start, int stop)
   --------------------------------------------
*//**

   \param[in]     start    A chain's first atom (index into mol[])
   \param[in]     stop     The first atom after it

   Its amino acids' atoms as a BiopLib PDB list (their coordinates
   from the file), blCalcSecStrucPDB() on it, and each atom's
   assignment, simplified, back in mol[]; 3-10 helices alone kept only
   between coil (tenHelices()).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 tenHelices()
*/
static void assignChain(int start, int stop)
{
   PDB *pdb, *p;
   int *atom, j, n = 0;

   if((pdb  = (PDB *)calloc((size_t)(stop - start), sizeof(PDB)))
      == NULL) return;
   if((atom = (int *)malloc((size_t)(stop - start) * sizeof(int)))
      == NULL)
   {
      free(pdb);
      return;
   }
   for(j = start; j < stop; j++)
   {
      if(!LxIsAminoAcid(mol[j].resnam)) continue;
      p = &pdb[n];
      CLEAR_PDB(p);
      strcpy(p->record_type, "ATOM  ");
      copyName(p->atnam,  mol[j].atnam,  4);
      copyName(p->resnam, mol[j].resnam, 4);
      strcpy(p->atnam_raw, p->atnam);
      p->resnum   = mol[j].resnum;
      p->insert[0] = mol[j].insert[0] ? mol[j].insert[0] : ' ';
      p->insert[1] = '\0';
      p->chain[0] = mol[j].chain[0] ? mol[j].chain[0] : ' ';
      p->chain[1] = '\0';
      p->x        = mol[j].truex;
      p->y        = mol[j].truey;
      p->z        = mol[j].truez;
      if(n > 0) pdb[n-1].next = p;
      atom[n++] = j;
   }
   if(n > 0 && blCalcSecStrucPDB(pdb, NULL, FALSE) == SECSTR_ERR_NOERR)
   {
      for(j = 0; j < n; j++)
         mol[atom[j]].ss = simplify(pdb[j].secstr);
      tenHelices(pdb, atom, n);
   }
   free(atom);
   free(pdb);
}

/************************************************************************/
/*>void LxAssignSecondary(void)
   ----------------------------
*//**

   Every atom's secondary structure (ENTRY's ss): its residue's, by
   BiopLib's calculation chain by chain, as pdbsecstr does; coil for
   any atom not of an amino acid.

-  31.12.26 Original   By: CLAUDE
*/
void LxAssignSecondary(void)
{
   int start, stop, j;

   for(j = 0; j < NAtom; j++) mol[j].ss = LX_SS_COIL;
   for(start = 0; start < NAtom; start = stop)
   {
      stop = chainEnd(start);
      assignChain(start, stop);
   }
}

/************************************************************************/
/*>static void assignAll(void)
   ---------------------------
*//**

   Every atom's secondary structure found again (LxAssignSecondary()):
   from the whole molecule's atoms if Render > Atom Selection shows
   fewer of them (LxSelFullView()), each shown atom then taking its
   full atom's.

-  31.12.26 Original   By: CLAUDE
*/
static void assignAll(void)
{
   ENTRY     *full, *shown;
   const int *map;
   REAL       rot[3][3], shift[3];
   int        nFull, nShown, j;

   if(!LxSelFullView(&full, &nFull, &map, rot, shift))
   {
      LxAssignSecondary();
      return;
   }
   shown  = mol;                         /* the whole molecule's atoms */
   nShown = NAtom;
   mol    = full;
   NAtom  = nFull;
   LxAssignSecondary();
   mol    = shown;
   NAtom  = nShown;
   for(j = 0; j < NAtom; j++)
      mol[j].ss = full[map[j]].ss;
}

/************************************************************************/
/*>void LxSetLowerCaseCoil(int on)
   -------------------------------
*//**

   \param[in]     on       TRUE for BiopLib's lower case e, h, g and b
                           as coil; FALSE for strand, helix, helix and
                           strand

   If that changes, every residue's secondary structure is found
   again (assignAll()), and the cartoon and Sequence window follow
   it.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 b too
*/
void LxSetLowerCaseCoil(int on)
{
   on = (on != 0);
   if(on == sLowerCoil) return;
   sLowerCoil = on;
   if(mol == NULL || NAtom == 0) return;
   assignAll();
   LxCartoonRemake();
   LxSequenceRefresh();
}

/************************************************************************/
/*>int LxLowerCaseCoil(void)
   -------------------------
*//**

   \return                 TRUE if lower case e, h, g and b are coil

-  31.12.26 Original   By: CLAUDE
*/
int LxLowerCaseCoil(void)
{
   return(sLowerCoil);
}
