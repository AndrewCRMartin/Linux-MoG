/************************************************************************/
/**

   Program:    MoGLi
   \file       atomsel.h

   \version    V1.0.1
   \date       31.12.26
   \brief      MoGLi's atom selections, Render > Atom Selection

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
   MoGLi's atom selections, Render > Atom Selection (GTK build only):
   src/mogli/atomsel.c. Include after mog.h.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    14.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

#ifndef MOG_ATOMSEL_H
#define MOG_ATOMSEL_H

/* ReadCoord() (FileIO.c) calls these at the start and end of a read   */
void lx_sel_load_start(int addcoords);
void lx_sel_load_end(void);
/* Whether the next read makes the reduced views: TRUE (the default) for
   MoG and PDB files, FALSE for CSSR files
*/
void lx_sel_source(int variants);
/* The whole molecule, in whichever view: for WriteCoords()            */
void lx_sel_full(ENTRY **m, int *n);
/* While a reduced version is shown: TRUE, the whole molecule (full,
   nFull), each shown atom's index in it (map) and the turn and shift
   (rot, shift) that put it in the view the shown one has now (a full
   atom's place there: rot times its x, y, z, plus shift); else FALSE.
   For Render > Surface's all-atom surface (surface.c; 29.12.26)
*/
int  LxSelFullView(ENTRY **full, int *nFull, const int **map,
                   REAL rot[3][3], REAL shift[3]);
/* Add Render > Atom Selection to MoGLi's menus (before they are built)
*/
void lx_sel_menus(struct Menu *menus);
/* A menu item chosen: TRUE if it was one of Atom Selection's          */
int  lx_sel_menu(void *item);

#endif
