/*************************************************************************

   atomlabel.c: an atom's label, as a click on it shows it (the GTK
   build only; README.linux).

   MoGLi labels an atom with its residue name, residue number and atom
   name ("HIS  215-CA"): on the screen (DisplayLabels(), rou2a.c), in
   the PostScript, HPGL and PDF plots, and, with Show Coordinates on,
   in the "Atom:" message (PickAtom(), rou2a.c). When the atom has a
   chain or an insertion code (ENTRY's chain and insert), the residue
   is given as a PDB-style residue specification instead, chain then
   number then insertion code ("HIS L215A-CA"); a numeric chain is
   followed by a '.', to keep it apart from the number ("HIS 1.214A-CA").
   With neither, the label is the original one.

*************************************************************************/
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"

/* Has atom j a chain or an insertion code? */
int LxHasChainOrInsert(int j)
{
   return((mol[j].chain[0]  && mol[j].chain[0]  != ' ') ||
          (mol[j].insert[0] && mol[j].insert[0] != ' '));
}

/* Atom j's residue: chain, number and insertion code ("L215A"); a
   numeric chain with a '.' after it ("1.214A") */
void LxResidueSpec(int j, char *buf, int size)
{
   int chain = (mol[j].chain[0] && mol[j].chain[0] != ' ');
   snprintf(buf, (size_t)size, "%s%s%d%s",
            chain ? mol[j].chain : "",
            chain && isdigit((unsigned char)mol[j].chain[0]) ? "." : "",
            mol[j].resnum,
            mol[j].insert[0] == ' ' ? "" : mol[j].insert);
}

/* Atom j's label: "HIS  215-CA", or with a chain or insertion code
   "HIS L215A-CA" */
void LxAtomLabel(int j, char *buf, int size)
{
   char res[24];
   if(!LxHasChainOrInsert(j))
   {
      snprintf(buf, (size_t)size, "%s%5d-%s",
               mol[j].resnam, mol[j].resnum, mol[j].atnam);
      return;
   }
   LxResidueSpec(j, res, sizeof(res));
   snprintf(buf, (size_t)size, "%s %s-%s", mol[j].resnam, res, mol[j].atnam);
}

/* The atom labels, as DisplayLabels() (rou2a.c) puts them up on rp1, on
   the rastport r a frame is being drawn on: Display() calls it, so that
   they stay on while the molecule turns or moves. With OpenGL, by their
   atoms as OpenGL shows them (the atoms' own pixels wait for the turn
   to end: glview.c) */
void LxDisplayLabels(struct RastPort *r)
{
   char string[20];
   int  j, x, y;
   SetAPen(r, labelpen);
   for(j = 0; j < NAtom; j++)
   {
      if(!mol[j].label || LX_HIDE(j)) continue;
      LxAtomLabel(j, string, sizeof(string));
      if(LxGL) LxGLProject(j, &x, &y);
      else     { x = mol[j].dispx; y = mol[j].dispy; }
      Move(r, x + 3, y - 3);
      Text(r, string, strlen(string));
   }
}
