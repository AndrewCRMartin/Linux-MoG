/************************************************************************/
/**

   Program:    MoGLi
   \file       macros.c

   \version    V0.1.0
   \date       28.12.26
   \brief      The Macros menu: Setup and Run (placeholders)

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
   The Macros menu, before Space Fill: Macros > Setup and Macros > Run.
   For now both are placeholders: Setup's requester says what is to
   come, and Run's file requester takes a file but does nothing with
   it. Macros' own items, made as the program runs, are to follow
   them.

**************************************************************************

   Usage:
   ======
   LxMacrosMenu() adds the menu, once the display is open.

**************************************************************************

   Revision History:
   =================
-  V0.1.0    28.12.26 Original: the menu, Setup and Run as placeholders
                      By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_MACRO_PATH 256           /* a file's name and directory     */

/************************************************************************/
/* Globals
*/

/************************************************************************/
/* Prototypes
*/
static void macroSetup(void);
static void macroRun(void);

/************************************************************************/
/*>static void macroSetup(void)
   ----------------------------
*//**

   Macros > Setup: a placeholder requester, with Close alone.

-  28.12.26 Original   By: CLAUDE
*/
static void macroSetup(void)
{
   LxDialog *dialog;

   dialog = lx_dialog_new("Macro Setup",
                          "Setting up macros is still to come.");
   lx_dialog_run(dialog, NULL, NULL);
   lx_dialog_free(dialog);
}

/************************************************************************/
/*>static void macroRun(void)
   --------------------------
*//**

   Macros > Run: a file requester for the macro to run. A placeholder:
   the file chosen is not yet run.

-  28.12.26 Original   By: CLAUDE
*/
static void macroRun(void)
{
   char name[LX_MACRO_PATH] = "",
        dir[LX_MACRO_PATH]  = "",
        file[LX_MACRO_PATH] = "";

   lx_get_file("Run Macro", name, LX_MACRO_PATH, dir, LX_MACRO_PATH,
               file, LX_MACRO_PATH);
}

/************************************************************************/
/*>void LxMacrosMenu(void)
   -----------------------
*//**

   Adds the Macros menu before Space Fill, with Setup and Run.

-  28.12.26 Original   By: CLAUDE
*/
void LxMacrosMenu(void)
{
   LxMenuBarAdd("Space Fill", "Macros");
   LxMenuPathAdd("Macros", NULL, "Setup", macroSetup, NULL);
   LxMenuPathAdd("Macros", NULL, "Run", macroRun, NULL);
}
