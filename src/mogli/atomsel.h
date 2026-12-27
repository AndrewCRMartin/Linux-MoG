/* MoGLi's atom selections, Display > Atom Selection (GTK build only):
 * src/mogli/atomsel.c. Include after mog.h.
 */
#ifndef MOG_ATOMSEL_H
#define MOG_ATOMSEL_H

/* ReadCoord() (FileIO.c) calls these at the start and end of a read */
void lx_sel_load_start(int addcoords);
void lx_sel_load_end(void);
/* Whether the next read makes the reduced views: TRUE (the default) for
   MoG and PDB files, FALSE for CSSR files */
void lx_sel_source(int variants);
/* The whole molecule, in whichever view: for WriteCoords() */
void lx_sel_full(ENTRY **m, int *n);
/* Add Display > Atom Selection to MoGLi's menus (before they are built) */
void lx_sel_menus(struct Menu *menus);
/* A menu item chosen: TRUE if it was one of Atom Selection's */
int  lx_sel_menu(void *item);

#endif
