/*************************************************************************

   recentre.c: Display > Recentre (the GTK build only; linux/README).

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
