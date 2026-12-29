/* MoGLi's atom selections, Render > Atom Selection (GTK build only):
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
/* While a reduced version is shown: TRUE, the whole molecule (full,
   nFull), each shown atom's index in it (map) and the turn and shift
   (rot, shift) that put it in the view the shown one has now (a full
   atom's place there: rot times its x, y, z, plus shift); else FALSE.
   For Render > Surface's all-atom surface (surface.c; 29.12.26)
*/
int  LxSelFullView(ENTRY **full, int *nFull, const int **map,
                   REAL rot[3][3], REAL shift[3]);
/* Add Render > Atom Selection to MoGLi's menus (before they are built) */
void lx_sel_menus(struct Menu *menus);
/* A menu item chosen: TRUE if it was one of Atom Selection's */
int  lx_sel_menu(void *item);

#endif
