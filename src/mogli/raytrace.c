/************************************************************************/
/**

   Program:    MoGLi
   \file       raytrace.c

   \version    V1.2.0
   \date       31.12.26
   \brief      Ray Trace > Setup: the ray-traced picture's settings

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
   Ray Trace > Setup's requester (the Amiga's Space Fill > CPK Setup
   was its place): the ambient light, specular highlights on or off,
   Phong shading's shine and metallic look, the light's position (x,
   y and z), the background (a gradient, if ticked, from its top
   colour to its bottom), and residues highlighted (res1-res2) in a
   colour (white), the highlight's width; and the resolution, 64 to
   4096. OK keeps
   them for the next time; Reset puts the defaults back in the
   requester. Nothing uses them yet.

**************************************************************************

   Usage:
   ======
   LxRayTraceSetup() is Ray Trace > Setup.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE
-  V1.1.0    31.12.26 The size (64 to 4096), and Reset   By: CLAUDE
-  V1.2.0    31.12.26 Resolution:; the sliders lined up; Top and Bottom
                      only while Background is ticked; the highlight
                      white by default   By: CLAUDE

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
#define LX_RT_ZONE 32                /* res1-res2's room               */

/************************************************************************/
/* Globals
*/
/* The settings, as OK left them                                       */
typedef struct
{
   int  ambient,                     /* 0-100                          */
        specular,                    /* 0 off, 1 on                    */
        shine,                       /* 0-100                          */
        metallic,                    /* 0-20                           */
        light[3],                    /* x, y and z: 1-10               */
        gradient,                    /* the background a gradient      */
        top, bottom,                 /* its colours (LX_RGB | RRGGBB)  */
        highlight,                   /* the highlight's colour         */
        width,                       /* its width: 1-5                 */
        size;                        /* 64, 128, ... 4096              */
   char zone[LX_RT_ZONE];            /* the residues highlighted       */
}  LXRAYTRACE;

/* The defaults (Reset's), and the settings OK left                    */
static const LXRAYTRACE sDefaults =
{
   30, 0, 20, 8, { 2, 2, 5 }, FALSE,
   LX_RGB | 0x000040, LX_RGB | 0x000000, LX_RGB | 0xFFFFFF, 1, 512, ""
};
static LXRAYTRACE sRayTrace =
{
   30, 0, 20, 8, { 2, 2, 5 }, FALSE,
   LX_RGB | 0x000040, LX_RGB | 0x000000, LX_RGB | 0xFFFFFF, 1, 512, ""
};

/************************************************************************/
/* Prototypes
*/
static void resetFields(LxDialog *d, void *data);

/************************************************************************/
/*>static void resetFields(LxDialog *d, void *data)
   ------------------------------------------------
*//**

   \param[in,out] d        Ray Trace > Setup's requester
   \param[out]    data     Its settings (LXRAYTRACE), shown in it

   Reset: the requester shows the defaults (kept if OK is pressed).

-  31.12.26 Original   By: CLAUDE
*/
static void resetFields(LxDialog *d, void *data)
{
   *(LXRAYTRACE *)data = sDefaults;
   lx_dialog_reload(d);
}

/************************************************************************/
/*>void LxRayTraceSetup(void)
   --------------------------
*//**

   Ray Trace > Setup: its requester, row by row as the user gave it.
   OK keeps the settings; Cancel leaves them as they were; Reset (at
   the bottom left) shows the defaults.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 The size's row, and Reset   By: CLAUDE
-  31.12.26 Resolution:; sliders lined up; Top and Bottom only while
            Background's box is ticked; the highlight white   By: CLAUDE
*/
void LxRayTraceSetup(void)
{
   static const char *const offOn[]  = { "Off", "On" };
   static const int         values[] = { 0, 1 };
   static const char *const sizes[]  = { "64", "128", "256", "512",
                                         "1024", "2048", "4096" };
   static const int         sizeValues[] = { 64, 128, 256, 512, 1024,
                                             2048, 4096 };
   LXRAYTRACE set = sRayTrace;
   LxDialog  *d   = lx_dialog_new("Ray Trace Setup", NULL);
   int        gradient, top, bottom;

   /* Columns: each slider's name (empty for Ambient's), the slider,
      its value; so Ambient's, Shine's and x's line up, as do
      Metallic's and y's
   */
   LxDialogRow(d, "Ambient:");
   LxDialogRowText(d, "");
   LxDialogRowScale(d, &set.ambient, 0, 100, NULL);
   LxDialogRowText(d, "Specular:");
   LxDialogRowChoice(d, &set.specular, 2, offOn, values);

   LxDialogRow(d, "Phong:");
   LxDialogRowText(d, "Shine");
   LxDialogRowScale(d, &set.shine, 0, 100, NULL);
   LxDialogRowText(d, "Metallic");
   LxDialogRowScale(d, &set.metallic, 0, 20, NULL);

   LxDialogRow(d, "Light:");
   LxDialogRowText(d, "x");
   LxDialogRowScale(d, &set.light[0], 1, 10, NULL);
   LxDialogRowText(d, "y");
   LxDialogRowScale(d, &set.light[1], 1, 10, NULL);
   LxDialogRowText(d, "z");
   LxDialogRowScale(d, &set.light[2], 1, 10, NULL);

   /* Top and Bottom only while the box is ticked                      */
   LxDialogRow(d, "Background:");
   gradient = LxDialogRowToggle(d, NULL, &set.gradient);
   LxDialogRowGroup(d);
   LxDialogRowText(d, "Top");
   top = LxDialogRowColour(d, "Background Top", &set.top);
   LxDialogRowText(d, "Bottom");
   bottom = LxDialogRowColour(d, "Background Bottom", &set.bottom);
   LxDialogToggleEnables(d, gradient, top, bottom);

   LxDialogRow(d, "Highlight:");
   LxDialogRowGroup(d);
   LxDialogRowText(d, "res1-res2");
   LxDialogRowEntry(d, set.zone, LX_RT_ZONE, 12);
   LxDialogRowColour(d, "Highlight", &set.highlight);
   LxDialogRowText(d, "width");
   LxDialogRowScale(d, &set.width, 1, 5, NULL);

   LxDialogRow(d, "Resolution:");
   LxDialogRowChoice(d, &set.size, 7, sizes, sizeValues);

   LxDialogFootAction(d, "Reset", resetFields, &set);
   if(lx_dialog_run(d, "_OK", NULL) == LX_OK) sRayTrace = set;
   lx_dialog_free(d);
}
