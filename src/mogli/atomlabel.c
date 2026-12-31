/************************************************************************/
/**

   Program:    MoGLi
   \file       atomlabel.c

   \version    V1.0.1
   \date       31.12.26
   \brief      An atom's label, as a click on it shows it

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
   An atom's label, as a click on it shows it (the GTK
   build only; README.linux).

   MoGLi labels an atom with its residue name, residue number and atom
   name ("HIS  215-CA"): on the screen (DisplayLabels(), rou2a.c), in
   the PostScript, HPGL and PDF plots, and, with Coordinates on,
   in the "Atom:" message (PickAtom(), rou2a.c). When the atom has a
   chain or an insertion code (ENTRY's chain and insert), the residue
   is given as a PDB-style residue specification instead, chain then
   number then insertion code ("HIS L215A-CA"); a numeric chain is
   followed by a '.', to keep it apart from the number ("HIS 1.214A-CA").
   With neither, the label is the original one.

   Display > Labels > All residues (LxLabelResidues()) labels each
   amino acid's CA with its residue alone ("HIS L215A"): ENTRY's label
   LX_LABEL_RESIDUE, where a click or All Atoms makes it
   LX_LABEL_ATOM. 28.12.26 By: CLAUDE

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    16.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Prototypes
*/
static int sameResidue(int a, int b);                     /* 30.12.26  */

/************************************************************************/
/*>int LxHasChainOrInsert(int j)
   -----------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \return                 TRUE if it has a chain or an insertion code

   Has atom j a chain or an insertion code?

-  31.12.26 Original   By: CLAUDE
*/
int LxHasChainOrInsert(int j)
{
   return((mol[j].chain[0]  && mol[j].chain[0]  != ' ') ||
          (mol[j].insert[0] && mol[j].insert[0] != ' '));
}

/************************************************************************/
/*>void LxResidueSpec(int j, char *buf, int size)
   ----------------------------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \param[out]    buf      The residue
   \param[in]     size     The size of buf

   Atom j's residue: chain, number and insertion code ("L215A"); a
   numeric chain with a '.' after it ("1.214A")

-  31.12.26 Original   By: CLAUDE
*/
void LxResidueSpec(int j, char *buf, int size)
{
   int chain = (mol[j].chain[0] && mol[j].chain[0] != ' ');
   snprintf(buf, (size_t)size, "%s%s%d%s",
            chain ? mol[j].chain : "",
            chain && isdigit((unsigned char)mol[j].chain[0]) ? "." : "",
            mol[j].resnum,
            mol[j].insert[0] == ' ' ? "" : mol[j].insert);
}

/************************************************************************/
/*>void LxAtomLabel(int j, char *buf, int size)
   --------------------------------------------
*//**

   \param[in]     j        The atom's index in mol[]
   \param[out]    buf      The label
   \param[in]     size     The size of buf

   Atom j's label: "HIS  215-CA", or with a chain or insertion code "HIS
   L215A-CA"; a residue's label (LX_LABEL_RESIDUE) without the atom: "HIS
   215", "HIS L215A"

-  28.12.26 Original   By: CLAUDE
*/
void LxAtomLabel(int j, char *buf, int size)
{
   char res[24];
   int  atom = (mol[j].label != LX_LABEL_RESIDUE);
   if(!LxHasChainOrInsert(j))
   {
      snprintf(buf, (size_t)size, "%s%5d%s%s",
               mol[j].resnam, mol[j].resnum, atom ? "-" : "",
               atom ? mol[j].atnam : "");
      return;
   }
   LxResidueSpec(j, res, sizeof(res));
   snprintf(buf, (size_t)size, "%s %s%s%s", mol[j].resnam, res,
            atom ? "-" : "", atom ? mol[j].atnam : "");
}

/************************************************************************/
/*>void LxResultLabel(int j, char *buf, int size)
   ----------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[out]    buf      Its label for a result: "PRO L15-C",
                           "Bu 1-C1"
   \param[in]     size     buf's size

   LxAtomLabel()'s label, always with the atom's name, and with no run
   of spaces (as its residue number is padded to line labels up): for
   Calculate's results (LxResult(), mog_gtk.c).

-  29.12.26 Original   By: CLAUDE
*/
void LxResultLabel(int j, char *buf, int size)
{
   int   label = mol[j].label;
   char *from, *to;

   mol[j].label = 1;                      /* with the atom's name      */
   LxAtomLabel(j, buf, size);
   mol[j].label = label;
   for(from = to = buf; *from; from++)
   {
      if(*from == ' ' && (to == buf || to[-1] == ' ')) continue;
      *to++ = *from;
   }
   if(to > buf && to[-1] == ' ') to--;
   *to = '\0';
}

/************************************************************************/
/*>void LxLabelResidues(void)
   --------------------------
*//**

   Display > Labels > All residues: as All Atoms (LabAllAtoms(),
   rou1.c), but a label on each amino acid's CA (an atom named CA in a
   residue LxIsAminoAcid() knows: not a calcium), its residue's alone.
   Other labels stay as they are.

-  28.12.26 Original   By: CLAUDE
*/
void LxLabelResidues(void)
{
   char name[8];
   int  j, k, length;

   for(j = 0; j < NAtom; j++)
   {
      for(k = length = 0; mol[j].atnam[k] &&
                          length < (int)sizeof(name) - 1; k++)
      {
         if(mol[j].atnam[k] != ' ') name[length++] = mol[j].atnam[k];
      }
      name[length] = '\0';
      if(!strcmp(name, "CA") && LxIsAminoAcid(mol[j].resnam))
      {
         mol[j].label = LX_LABEL_RESIDUE;
      }
   }
   RefreshDisplay(0);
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
/*>void LxLabelAnchor(int j)
   -------------------------
*//**

   \param[in]     j        A labelled atom (index into mol[])

   Its label, drawn next, anchored to it (LxTextAnchor()): hidden
   while the atom is hidden behind another's sphere or a bond. A
   residue's label (LX_LABEL_RESIDUE) on an atom shown as CPK is
   anchored to all its residue's atoms shown: it is hidden only while
   all of them are. With Display > Labels > Style's "Hide labels of
   hidden atoms" off (gLabelHide), it is not anchored: never hidden.

-  30.12.26 Original   By: CLAUDE
*/
void LxLabelAnchor(int j)
{
   int x, y, k, from, to;

   LxGLProject(j, &x, &y);
   LxTextAnchor(x, y, LxGLLabelDepth(j));     /* -1: never hidden      */
   if(!gLabelHide || mol[j].label != LX_LABEL_RESIDUE ||
      LxAtomStyle(j) != LX_CPK)
   {
      return;
   }
   for(from = j; from > 0 && sameResidue(from - 1, j); from--);
   for(to = j; to < NAtom - 1 && sameResidue(to + 1, j); to++);
   for(k = from; k <= to; k++)
   {
      if(k == j || LX_UNSEEN(k)) continue;
      LxGLProject(k, &x, &y);
      LxTextAnchorAdd(x, y, LxGLLabelDepth(k));
   }
}

/************************************************************************/
/*>void LxDisplayLabels(struct RastPort *r)
   ----------------------------------------
*//**

   \param[in]     r        The RastPort

   The atom labels, as DisplayLabels() (rou2a.c) puts them up on rp1, on
   the rastport r a frame is being drawn on: Display() calls it, so that
   they stay on while the molecule turns or moves. By their atoms as
   OpenGL shows them (the atoms' own pixels wait for the turn to end:
   glview.c); each gone while its atom is hidden behind another's sphere
   or a bond (LxTextAnchor())

-  30.12.26 Original   By: CLAUDE
*/
void LxDisplayLabels(struct RastPort *r)
{
   char string[20];
   int  j, x, y;
   SetAPen(r, labelpen);
   for(j = 0; j < NAtom; j++)
   {
      if(!mol[j].label || LX_UNSEEN(j)) continue; /* or slabbed        */
      LxAtomLabel(j, string, sizeof(string));
      LxGLProject(j, &x, &y);
      Move(r, x + 3, y - 3);
      LxLabelAnchor(j);                      /* gone if atom not seen  */
      Text(r, string, strlen(string));
   }
   LxTextAnchor(0, 0, -1.0);                  /* other text: no atom's */
}
