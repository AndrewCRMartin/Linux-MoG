/************************************************************************/
/**

   Program:    MoGLi
   \file       sequence.c

   \version    V1.2.1
   \date       31.12.26
   \brief      Display > Window > Sequence: the protein chains shown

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
   The sequence window's rows (mog_seq.c draws them): each protein
   chain shown, its amino acids in 1-letter code in the order they are
   read (N- to C-terminus), named by its chain ("-" for none). A
   residue is in it if it is one of the 20 amino acids and any of its
   atoms is shown (not hidden by Atom Selection, Waters or Set Style);
   a new row starts where the chain changes. A residue's tooltip is
   its label ("HIS L215A"); labelling one puts its residue label (as
   Display > Labels > All residues does) on its CA, or its first atom
   shown if it has none. Colouring one colours all its atoms and their
   bonds, as Render > Set Colours' Zone does.

**************************************************************************

   Usage:
   ======
   LxSequenceWindow() is Display > Window > Sequence (ticked),
   LxSequenceClose() its unticking; LxSequenceRefresh(), from
   RefreshDisplay(), gives an open window the rows as they are now.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    30.12.26 Original   By: CLAUDE
-  V1.1.0    31.12.26 Residues coloured (Colour, and a match's own)
                      By: CLAUDE
-  V1.2.0    31.12.26 Each residue's secondary structure, for the
                      scripts (SEQSS)   By: CLAUDE
-  V1.2.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_SEQ_NAME 8              /* a chain's name, with its '\0'    */

/************************************************************************/
/* Globals
*/
/* A row as it is built: its residues' codes, numbers, insertion codes,
   the atom each is labelled on and its first and last atoms
*/
typedef struct
{
   char  name[LX_SEQ_NAME],
         chain;
   char *code, *insert, *ss;
   int  *resnum, *atom, *first, *last;
   int   nres, maxres;
}  SEQCHAIN;

static SEQCHAIN *sChains  = NULL;
static int       sNChains = 0,
                 sMaxChains = 0;

/* The 20 amino acids' 1-letter codes                                  */
static const struct
{
   const char *resnam;
   char code;
} sCodes[] =
{
   {"ALA", 'A'}, {"ARG", 'R'}, {"ASN", 'N'}, {"ASP", 'D'},
   {"CYS", 'C'}, {"GLN", 'Q'}, {"GLU", 'E'}, {"GLY", 'G'},
   {"HIS", 'H'}, {"ILE", 'I'}, {"LEU", 'L'}, {"LYS", 'K'},
   {"MET", 'M'}, {"PHE", 'F'}, {"PRO", 'P'}, {"SER", 'S'},
   {"THR", 'T'}, {"TRP", 'W'}, {"TYR", 'Y'}, {"VAL", 'V'}
};

/************************************************************************/
/* Prototypes
*/
static void      freeChains(void);
static char      oneLetter(const char *resnam);
static int       sameResidue(int a, int b);
static int       isCA(int j);
static int       residueAtom(int first, int last);
static SEQCHAIN *chainFor(int j);
static void      addResidue(SEQCHAIN *chain, char code, int first,
                            int last, int atom);
static void      buildChains(void);
static void      seqTip(int row, int res, char *text, int size);
static void      seqLabel(const int *rows, const int *residues, int n);
static void      seqColour(const int *rows, const int *residues, int n,
                           int colour);
static void      seqClosed(void);

/************************************************************************/
/*>static void freeChains(void)
   ----------------------------
*//**

   The rows (sChains) emptied.

-  30.12.26 Original   By: CLAUDE
*/
static void freeChains(void)
{
   int i;

   for(i = 0; i < sNChains; i++)
   {
      free(sChains[i].code);
      free(sChains[i].insert);
      free(sChains[i].ss);
      free(sChains[i].resnum);
      free(sChains[i].atom);
      free(sChains[i].first);
      free(sChains[i].last);
   }
   sNChains = 0;
}

/************************************************************************/
/*>static char oneLetter(const char *resnam)
   -----------------------------------------
*//**

   \param[in]     resnam   A residue name ("HIS ", any case)
   \return                 Its 1-letter code; '\0' if it is not one of
                           the 20 amino acids

-  30.12.26 Original   By: CLAUDE
*/
static char oneLetter(const char *resnam)
{
   char name[8];
   int  k, length;

   for(k = length = 0; resnam[k] && length < (int)sizeof(name) - 1; k++)
   {
      if(resnam[k] != ' ')
         name[length++] = (char)toupper((unsigned char)resnam[k]);
   }
   name[length] = '\0';
   for(k = 0; k < (int)(sizeof(sCodes) / sizeof(sCodes[0])); k++)
   {
      if(!strcmp(name, sCodes[k].resnam)) return(sCodes[k].code);
   }
   return('\0');
}

/************************************************************************/
/*>static int sameResidue(int a, int b)
   ------------------------------------
*//**

   \param[in]     a        An atom (index into mol[])
   \param[in]     b        Another
   \return                 TRUE if they are in the same residue (its
                           number, insertion code and chain)

-  30.12.26 Original   By: CLAUDE
*/
static int sameResidue(int a, int b)
{
   return(mol[a].resnum == mol[b].resnum &&
          mol[a].insert[0] == mol[b].insert[0] &&
          mol[a].chain[0] == mol[b].chain[0]);
}

/************************************************************************/
/*>static int isCA(int j)
   ----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is named CA (spaces ignored)

-  30.12.26 Original   By: CLAUDE
*/
static int isCA(int j)
{
   char name[8];
   int  k, length;

   for(k = length = 0; mol[j].atnam[k] && length < 7; k++)
      if(mol[j].atnam[k] != ' ') name[length++] = mol[j].atnam[k];
   name[length] = '\0';
   return(!strcmp(name, "CA"));
}

/************************************************************************/
/*>static int residueAtom(int first, int last)
   -------------------------------------------
*//**

   \param[in]     first    A residue's first atom (index into mol[])
   \param[in]     last     Its last
   \return                 The atom it is labelled on: its CA if that
                           is shown, else its first atom shown; -1 if
                           none of its atoms is shown

-  30.12.26 Original   By: CLAUDE
*/
static int residueAtom(int first, int last)
{
   int j, shown = -1;

   for(j = first; j <= last; j++)
   {
      if(LX_HIDE(j)) continue;
      if(isCA(j)) return(j);
      if(shown < 0) shown = j;
   }
   return(shown);
}

/************************************************************************/
/*>static SEQCHAIN *chainFor(int j)
   --------------------------------
*//**

   \param[in]     j        A residue's atom (index into mol[])
   \return                 The row it goes in: the last row, if it is
                           the residue's chain's, else a new row

-  30.12.26 Original   By: CLAUDE
*/
static SEQCHAIN *chainFor(int j)
{
   SEQCHAIN *chain;
   char      id = mol[j].chain[0] ? mol[j].chain[0] : ' ';

   if(sNChains > 0 && sChains[sNChains - 1].chain == id)
      return(&sChains[sNChains - 1]);
   if(sNChains == sMaxChains)
   {
      sMaxChains = sMaxChains ? 2 * sMaxChains : 8;
      sChains    = (SEQCHAIN *)realloc(sChains, (size_t)sMaxChains *
                                       sizeof(SEQCHAIN));
   }
   chain = &sChains[sNChains++];
   memset(chain, 0, sizeof(SEQCHAIN));
   chain->chain = id;
   snprintf(chain->name, sizeof(chain->name), "%c",
            id == ' ' ? '-' : id);
   return(chain);
}

/************************************************************************/
/*>static void addResidue(SEQCHAIN *chain, char code, int first,
                           int last, int atom)
   -------------------------------------------------------------
*//**

   \param[in,out] chain    A row
   \param[in]     code     The residue's 1-letter code
   \param[in]     first    Its first atom (index into mol[])
   \param[in]     last     Its last
   \param[in]     atom     The atom it is labelled on

   The residue at the end of the row (its code, number, insertion
   code and atoms; the row's letters kept a string).

-  30.12.26 Original   By: CLAUDE
-  31.12.26 Its first and last atoms
*/
static void addResidue(SEQCHAIN *chain, char code, int first, int last,
                       int atom)
{
   int j = first;

   if(chain->nres + 1 >= chain->maxres)
   {
      size_t size;

      chain->maxres = chain->maxres ? 2 * chain->maxres : 64;
      size          = (size_t)chain->maxres;
      chain->code   = (char *)realloc(chain->code, size);
      chain->insert = (char *)realloc(chain->insert, size);
      chain->ss     = (char *)realloc(chain->ss, size);
      chain->resnum = (int *)realloc(chain->resnum, size * sizeof(int));
      chain->atom   = (int *)realloc(chain->atom, size * sizeof(int));
      chain->first  = (int *)realloc(chain->first, size * sizeof(int));
      chain->last   = (int *)realloc(chain->last, size * sizeof(int));
   }
   chain->first[chain->nres]  = first;
   chain->last[chain->nres]   = last;
   chain->code[chain->nres]   = code;
   chain->insert[chain->nres] = (mol[j].insert[0] && mol[j].insert[0]
                                 != ' ') ? mol[j].insert[0] : ' ';
   chain->resnum[chain->nres] = mol[j].resnum;
   chain->ss[chain->nres]     = (mol[atom].ss == LX_SS_HELIX)  ? 'H' :
                                (mol[atom].ss == LX_SS_STRAND) ? 'E' :
                                                                 '-';
   chain->atom[chain->nres++] = atom;
   chain->code[chain->nres]   = '\0';
   chain->insert[chain->nres] = '\0';
   chain->ss[chain->nres]     = '\0';
}

/************************************************************************/
/*>static void buildChains(void)
   -----------------------------
*//**

   The rows from the atoms as they are now: each amino acid with an
   atom shown, in the order read, a new row where the chain changes.

-  30.12.26 Original   By: CLAUDE
*/
static void buildChains(void)
{
   int  first, last, atom;
   char code;

   freeChains();
   for(first = 0; first < NAtom; first = last + 1)
   {
      for(last = first; last + 1 < NAtom && sameResidue(last + 1, first);
          last++);
      if((code = oneLetter(mol[first].resnam)) == '\0') continue;
      if((atom = residueAtom(first, last)) < 0) continue;
      addResidue(chainFor(first), code, first, last, atom);
   }
}

/************************************************************************/
/*>static void seqTip(int row, int res, char *text, int size)
   ----------------------------------------------------------
*//**

   \param[in]     row      A row (index into sChains)
   \param[in]     res      A residue in it
   \param[out]    text     Its label: "HIS L215A", "ALA 3"
   \param[in]     size     text's size

-  30.12.26 Original   By: CLAUDE
*/
static void seqTip(int row, int res, char *text, int size)
{
   char spec[24], name[8];
   int  j, k, length;

   text[0] = '\0';
   if(row < 0 || row >= sNChains || res < 0 || res >= sChains[row].nres)
      return;
   j = sChains[row].atom[res];
   for(k = length = 0; mol[j].resnam[k] && length < 7; k++)
      if(mol[j].resnam[k] != ' ') name[length++] = mol[j].resnam[k];
   name[length] = '\0';
   LxResidueSpec(j, spec, sizeof(spec));
   snprintf(text, (size_t)size, "%s %s", name, spec);
}

/************************************************************************/
/*>static void seqLabel(const int *rows, const int *residues, int n)
   -----------------------------------------------------------------
*//**

   \param[in]     rows     Rows (indices into sChains)
   \param[in]     residues A residue in each
   \param[in]     n        How many

   Each residue labelled in the display, with its residue's label (as
   Display > Labels > All residues labels a CA), then drawn again.

-  30.12.26 Original   By: CLAUDE
*/
static void seqLabel(const int *rows, const int *residues, int n)
{
   int i, labelled = FALSE;

   for(i = 0; i < n; i++)
   {
      if(rows[i] < 0 || rows[i] >= sNChains || residues[i] < 0 ||
         residues[i] >= sChains[rows[i]].nres)
         continue;
      mol[sChains[rows[i]].atom[residues[i]]].label = LX_LABEL_RESIDUE;
      labelled = TRUE;
   }
   if(labelled) RefreshDisplay(0);
}

/************************************************************************/
/*>static void seqColour(const int *rows, const int *residues, int n,
                         int colour)
   ------------------------------------------------------------------
*//**

   \param[in]     rows     Rows (indices into sChains)
   \param[in]     residues A residue in each
   \param[in]     n        How many
   \param[in]     colour   A colour (LX_RGB | 0xRRGGBB)

   Each residue's atoms, and their bonds, coloured (as Render > Set
   Colours' Zone colours them), then drawn again.

-  31.12.26 Original   By: CLAUDE
*/
static void seqColour(const int *rows, const int *residues, int n,
                      int colour)
{
   int i, j, k, coloured = FALSE;

   for(i = 0; i < n; i++)
   {
      const SEQCHAIN *chain;

      if(rows[i] < 0 || rows[i] >= sNChains || residues[i] < 0 ||
         residues[i] >= sChains[rows[i]].nres)
         continue;
      chain = &sChains[rows[i]];
      for(j = chain->first[residues[i]]; j <= chain->last[residues[i]];
          j++)
      {
         mol[j].atcol = colour;
         for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
            mol[j].colour[k] = colour;
      }
      coloured = TRUE;
   }
   if(coloured) RefreshDisplay(0);
}

/************************************************************************/
/*>static void seqClosed(void)
   ---------------------------
*//**

   The window's close button: Display > Window > Sequence unticked.

-  30.12.26 Original   By: CLAUDE
*/
static void seqClosed(void)
{
   freeChains();
   LxMenuTickFor(LxSequenceWindow, FALSE);
}

/************************************************************************/
/*>void LxSequenceWindow(void)
   ---------------------------
*//**

   Display > Window > Sequence: the window opened (or brought to the
   front), with the protein chains shown, and the item ticked.

-  30.12.26 Original   By: CLAUDE
-  31.12.26 Residues coloured (seqColour())
*/
void LxSequenceWindow(void)
{
   static const LXSEQCALLS sCalls = {seqTip, seqLabel, seqColour,
                                     seqClosed};

   LxMenuTickFor(LxSequenceWindow, TRUE);
   LxSeqOpen(&sCalls);
   LxSequenceRefresh();
}

/************************************************************************/
/*>void LxSequenceClose(void)
   --------------------------
*//**

   Display > Window > Sequence unticked: the window closed.

-  30.12.26 Original   By: CLAUDE
*/
void LxSequenceClose(void)
{
   LxSeqClose();
   freeChains();
}

/************************************************************************/
/*>void LxSequenceRefresh(void)
   ----------------------------
*//**

   The window's rows as the atoms are now (a new molecule, Atom
   Selection, Set Style), if it is open.

-  30.12.26 Original   By: CLAUDE
*/
void LxSequenceRefresh(void)
{
   LXSEQROW *rows;
   int       i;

   if(!LxSeqIsOpen()) return;
   buildChains();
   rows = (LXSEQROW *)calloc((size_t)(sNChains > 0 ? sNChains : 1),
                             sizeof(LXSEQROW));
   if(!rows) return;
   for(i = 0; i < sNChains; i++)
   {
      rows[i].name   = sChains[i].name;
      rows[i].nres   = sChains[i].nres;
      rows[i].code   = sChains[i].code;
      rows[i].resnum = sChains[i].resnum;
      rows[i].insert = sChains[i].insert;
      rows[i].ss     = sChains[i].ss;
   }
   LxSeqSet(rows, sNChains);
   free(rows);
}
