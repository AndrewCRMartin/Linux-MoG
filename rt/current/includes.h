/***************************************************************************

   Program:    CPK
   File:       includes.h
   
   Version:    V1.0
   Date:       12.03.91
   Function:   Includes other include files
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.0     07/10/91
   First full working version

***************************************************************************/

/************* FPU include ****************/
#ifdef FPU
#include <m68881.h>
#endif

#include <proto/exec.h>
#include <proto/intuition.h>
#include <stdio.h>
#include "mylib:amihelp.h"
#include "mylib:amlib.h"
#include "mylib:biop.h"
#include "mylib:macros.h"
#include "mylib:pdb.h"
#include "protos.h"
#ifdef __linux__

/* The GTK3 version: the headers its files include after this one, then
   the GTK interface (linux/gtk/mog_gtk.h), which turns the Amiga
   requester, pointer and menu calls into GTK ones and, with LX_CPK,
   sends the drawing to its picture window
*/
#define LX_CPK
#include <proto/all.h>
#include <graphics/gfxmacros.h>
#include "mylib:myio.h"
#include "mog_gtk.h"
#endif

