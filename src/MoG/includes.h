/***************************************************************************

   Program:    MoG
   File:       includes.h
   
   Version:    V1.0
   Date:       08.02.91
   Function:   Includes other include files
   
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
   13.07.93 Includes <proto/all.h>

***************************************************************************/

#include <proto/all.h>
#include "mylib:amihelp.h"
#include "mylib:amlib.h"
#include "mylib:biop.h"
#include "mylib:macros.h"
#include "mylib:fit.h"
#include "mylib:hpgl.h"
#ifdef __linux__

/* The GTK3 version: the library headers MoG's files include after this
   one, then the GTK interface (linux/gtk/mog_gtk.h), which turns the
   Amiga user-interface calls declared in them into GTK ones
*/
#include "mylib:AmigaSupp.h"
#include "mylib:MyIO.h"
#include "mylib:chresize.h"
#include "mylib:PDLib.h"
#include <intuition/intuitionbase.h>
#include <graphics/display.h>
#include "mog_gtk.h"
#endif
