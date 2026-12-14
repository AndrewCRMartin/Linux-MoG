/***************************************************************************

   Program:    Convert
   File:       includes.h
   
   Version:    V0.1
   Date:       05.09.91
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

***************************************************************************/

#include <stdio.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include "mylib:amihelp.h"
#include "mylib:amlib.h"
#include "mylib:biop.h"
#include "mylib:macros.h"
#include "protos.h"
#include "unconvert.h"
#ifdef __linux__

/* The GTK3 version: the headers its files include after this one, then
   the GTK interface (linux/gtk/mog_gtk.h), which turns the Amiga
   requester and pointer calls into GTK ones
*/
#include <proto/all.h>
#include <intuition/intuitionbase.h>
#include "mog_gtk.h"
#endif
