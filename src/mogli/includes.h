/************************************************************************/
/**

   Program:    MoGLi
   \file       includes.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Includes other include files

   \copyright  (c) Prof. Andrew C. R. Martin, 1991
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
   Includes other include files.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
   13.07.93 Includes <proto/all.h>
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE

*************************************************************************/

#include <proto/all.h>
#include "AmiHelp.h"
#include "AMLib.h"
#include "biop.h"
#include "macros.h"
#include "fit.h"
#include "HPGL.h"

/* The GTK3 version: the library headers MoGLi's files include after this
   one, then the GTK interface (src/gtk/mog_gtk.h), which turns the
   Amiga user-interface calls declared in them into GTK ones
*/
#include "AmigaSupp.h"
#include "myio.h"
#include "chresize.h"
#include "PDLib.h"
#include <intuition/intuitionbase.h>
#include <graphics/display.h>
#include "mog_gtk.h"
