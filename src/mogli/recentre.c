/*************************************************************************

   recentre.c: Display > Recentre and Reset View (the GTK build only;
   README.linux).

   Moves the molecule so that the centre of geometry of the atoms shown
   (the mean of their coordinates) is at the centre of the display and
   of rotation, keeping the view's orientation and zoom: as Display >
   Centre on atom does for the atom clicked (CentreAtom(), rou1.c).

*************************************************************************/
#include <stdio.h>
#include <stdlib.h>

#include "includes.h"
#include "mog.h"

int MakeDispArray(void);
int RefreshDisplay(int flag);

void LxRecentre(void)
{
   REAL x = 0.0, y = 0.0, z = 0.0;
   int  j;

   if(NAtom <= 0) return;
   for(j=0; j<NAtom; j++)
   {
      x += mol[j].x;
      y += mol[j].y;
      z += mol[j].z;
   }
   x /= NAtom;
   y /= NAtom;
   z /= NAtom;
   for(j=0; j<NAtom; j++)
   {
      mol[j].x -= x;
      mol[j].y -= y;
      mol[j].z -= z;
   }
   /* For test scripts (MOG_GTK_SCRIPT): how far it moved */
   if(getenv("MOG_GTK_SCRIPT"))
   {
      printf("RECENTRE: %.3f %.3f %.3f\n", -x, -y, -z);
      fflush(stdout);
   }
   MakeDispArray();
   RefreshDisplay(1);
}

/************************************************************************/
/*>int LxResetViewKey(void)
   ------------------------
*//**

   \return                 FALSE in Move Group or Torsion mode (nothing
                           done), else TRUE

   RESETVIEW (keywords.c), and Display > Reset View: the molecule seen
   as when it was read, its orientation, zoom and position as at first
   (LxInitialView(), rou2a.c), any turn, move or zoom (OpenGL's, too)
   dropped. Display As, the colours, labels, slab and surface are as
   they were; changes Move Group and Torsion have made to the atoms
   stay.

-  29.12.26 Original   By: CLAUDE
*/
int LxResetViewKey(void)
{
   if(DoGroups || DoTorsion) return(FALSE);
   if(NAtom <= 0) return(TRUE);
   LxGLBake();                                  /* OpenGL's view: none */
   LxInitialView();
   MakeDispArray();
   RefreshDisplay(1);
   return(TRUE);
}

/************************************************************************/
/*>void LxResetView(void)
   ----------------------
*//**

   Display > Reset View (greyed in Move Group and Torsion modes:
   GroupMenusOff(), rou2b.c): LxResetViewKey().

-  29.12.26 Original   By: CLAUDE
*/
void LxResetView(void)
{
   LxResetViewKey();
}
