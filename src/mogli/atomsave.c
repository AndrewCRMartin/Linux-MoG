/************************************************************************/
/**

   Program:    MoGLi
   \file       atomsave.c

   \version    V1.0.1
   \date       31.12.26
   \brief      The atoms' colours or styles kept, for a requester's
               Cancel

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
   A requester with Apply (Render > Style and Colours) changes the
   atoms before it is closed; its Cancel puts them back as they were
   when it was opened. LxAtomsSave() keeps a copy of the atoms then;
   LxAtomsRestore() gives them back their colours (each atom's and
   its bonds'), their styles (Style and Colours' style, Atoms and the
   atoms it hides) or both, and frees the copy.

**************************************************************************

   Usage:
   ======
   saved = LxAtomsSave(); ... LxAtomsRestore(saved, LX_SAVE_COLOURS)
   on Cancel, else LxAtomsFree(saved).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE
-  V1.0.1    31.12.26 Colours and styles at once   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdlib.h>
#include <string.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/

/************************************************************************/
/* Globals
*/

/************************************************************************/
/* Prototypes
*/

/************************************************************************/
/*>ENTRY *LxAtomsSave(void)
   ------------------------
*//**

   \return                 A copy of the atoms (NULL if there are
                           none, or no memory): for LxAtomsRestore()
                           or LxAtomsFree()

-  31.12.26 Original   By: CLAUDE
*/
ENTRY *LxAtomsSave(void)
{
   ENTRY *saved;

   if(NAtom <= 0 || mol == NULL) return(NULL);
   if((saved = (ENTRY *)malloc((size_t)NAtom * sizeof(ENTRY))) != NULL)
      memcpy(saved, mol, (size_t)NAtom * sizeof(ENTRY));
   return(saved);
}

/************************************************************************/
/*>void LxAtomsRestore(ENTRY *saved, int what)
   -------------------------------------------
*//**

   \param[in]     saved    LxAtomsSave()'s copy (freed; NULL: nothing
                           is done)
   \param[in]     what     LX_SAVE_COLOURS: each atom's colour and its
                           bonds'; LX_SAVE_STYLES: its style, Atoms
                           choice and whether that hides it; or both
                           (LX_SAVE_COLOURS | LX_SAVE_STYLES)

   The atoms given back what they had when the copy was made (the
   atoms are the same: a requester is open meanwhile).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 Both at once
*/
void LxAtomsRestore(ENTRY *saved, int what)
{
   int j, k;

   if(saved == NULL) return;
   for(j = 0; j < NAtom; j++)
   {
      if(what & LX_SAVE_COLOURS)
      {
         mol[j].atcol = saved[j].atcol;
         for(k = 0; k < MAXLINK; k++)
            mol[j].colour[k] = saved[j].colour[k];
      }
      if(what & LX_SAVE_STYLES)
      {
         mol[j].style  = saved[j].style;
         mol[j].sel    = saved[j].sel;
         mol[j].hidden = saved[j].hidden;
      }
   }
   LxAtomsFree(saved);
}

/************************************************************************/
/*>void LxAtomsFree(ENTRY *saved)
   ------------------------------
*//**

   \param[in]     saved    LxAtomsSave()'s copy (or NULL), not needed

-  31.12.26 Original   By: CLAUDE
*/
void LxAtomsFree(ENTRY *saved)
{
   free(saved);
}
