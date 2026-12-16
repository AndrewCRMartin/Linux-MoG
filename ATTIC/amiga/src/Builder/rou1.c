/***************************************************************************

   Program:    Build
   File:       rou1.c
   
   Version:    V0.1
   Date:       08.03.91
   Function:   Menu and gadget handler routines
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/

#include <string.h>

#include "includes.h"
#include "build.h"

/**************************************************************************/
SaveIt(APTR object)
{
   return(0);
}
/**************************************************************************/
SaveAs(APTR object)
{
   return(0);
}
/**************************************************************************/
DoC3(APTR object)
{
   PlaceGroup(1);

   return(0);
}
/**************************************************************************/
DoC2(APTR object)
{
   PlaceGroup(2);

   return(0);
}
/**************************************************************************/
DoC4(APTR object)
{
   PlaceGroup(0);
   
   return(0);
}
