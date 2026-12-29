/************************************************************************/
/**

   Program:    MoGLi
   \file       lighting.c

   \version    V1.0.1
   \date       29.12.26
   \brief      Render > Spacefill Style: how the spheres are lit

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
   OpenGL lights the spheres of Render > Display As > CPK (Spacefill)
   and Ball and Stick, the bonds' cylinders and Render > Surface
   (mog_gl.c's shaders) with an ambient light and a direct light, which
   gives a highlight. Their settings:

      Shininess      0 to 100%: none (matt) to a bright, small
                     highlight (50 at first)
      Ambient light  0 to 100%: how bright the side away from the
                     direct light is (25 at first)
      Light position the direct light's direction: degrees to the
                     right (- left) and up (- down) of the line from
                     the viewer, -90 to 90 each (-22 and 25 at first:
                     from the upper left, in front)

   Render > Spacefill Style is their requester. The commands
   SHININESS, AMBIENTLIGHT and LIGHTPOSITION (keywords.c; Lua's
   mog.shininess() and the like) set them, and File > Preferences keeps
   them (prefs.c). The PostScript and PDF plots' spheres follow them
   as their shading can (psballs.c).

**************************************************************************

   Usage:
   ======
   LxLightingApply() as the display is drawn (glview.c);
   LxSpacefillStyle() is the menu item.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    29.12.26 Original   By: CLAUDE
-  V1.0.1    29.12.26 The requester stays open on Apply   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_RADIANS(d) ((d) * PI / 180.0)

/************************************************************************/
/* Globals
*/
static int sShininess = LX_SHININESS_DEFAULT,   /* %                   */
           sAmbient   = LX_AMBIENT_DEFAULT,     /* %                   */
           sLightLR   = LX_LIGHT_LR_DEFAULT,    /* degrees right       */
           sLightUD   = LX_LIGHT_UD_DEFAULT;    /* degrees up          */

/************************************************************************/
/* Prototypes
*/
static int clampInt(double value, int low, int high);
static LxDialog *spacefillDialog(int *shine, int *ambient, int *lr,
                                 int *ud);
static void resetSpacefill(LxDialog *dialog, void *data);

/************************************************************************/
/*>static int clampInt(double value, int low, int high)
   ----------------------------------------------------
*//**

   \param[in]     value    A number
   \param[in]     low      The least it may be
   \param[in]     high     The most
   \return                 It, rounded, kept from low to high

-  29.12.26 Original   By: CLAUDE
*/
static int clampInt(double value, int low, int high)
{
   int number = (int)floor(value + 0.5);

   if(number < low)  number = low;
   if(number > high) number = high;
   return(number);
}

/************************************************************************/
/*>void LxSetLighting(double shine, double ambient, double lr,
                      double ud)
   ----------------------------------------------------------
*//**

   \param[in]     shine    Shininess (%; 0 to 100)
   \param[in]     ambient  Ambient light (%; 0 to 100)
   \param[in]     lr       The direct light: degrees right (- left)
   \param[in]     ud       And up (- down); each -90 to 90

   Sets them (each rounded and kept to its range), for the next draw.

-  29.12.26 Original   By: CLAUDE
*/
void LxSetLighting(double shine, double ambient, double lr, double ud)
{
   sShininess = clampInt(shine,   0, 100);
   sAmbient   = clampInt(ambient, 0, 100);
   sLightLR   = clampInt(lr, -LX_LIGHT_MAX, LX_LIGHT_MAX);
   sLightUD   = clampInt(ud, -LX_LIGHT_MAX, LX_LIGHT_MAX);
}

/************************************************************************/
/*>void LxGetLighting(int *shine, int *ambient, int *lr, int *ud)
   --------------------------------------------------------------
*//**

   \param[out]    shine    Shininess (%)
   \param[out]    ambient  Ambient light (%)
   \param[out]    lr       The direct light: degrees right
   \param[out]    ud       And up

-  29.12.26 Original   By: CLAUDE
*/
void LxGetLighting(int *shine, int *ambient, int *lr, int *ud)
{
   *shine   = sShininess;
   *ambient = sAmbient;
   *lr      = sLightLR;
   *ud      = sLightUD;
}

/************************************************************************/
/*>void LxLightDirection(double light[3])
   --------------------------------------
*//**

   \param[out]    light    The direct light's direction, towards it
                           (x right, y up, z towards the viewer; length
                           1)

-  29.12.26 Original   By: CLAUDE
*/
void LxLightDirection(double light[3])
{
   double lr = LX_RADIANS(sLightLR),
          ud = LX_RADIANS(sLightUD);

   light[0] = sin(lr) * cos(ud);
   light[1] = sin(ud);
   light[2] = cos(lr) * cos(ud);
}

/************************************************************************/
/*>void LxLightingApply(void)
   --------------------------
*//**

   The lighting to OpenGL (lx_gl_lighting()), for the next draw: the
   ambient light's share; the highlight's strength (0.8 at 100%
   shininess) and sharpness (its exponent, 40 at 50%, doubling with
   each 25% more); and the direct light's direction. At first as the
   shaders' were before 29.12.26 (0.25, 0.4 and 40).

-  29.12.26 Original   By: CLAUDE
*/
void LxLightingApply(void)
{
   double light[3];

   LxLightDirection(light);
   lx_gl_lighting(sAmbient / 100.0, 0.8 * sShininess / 100.0,
                  40.0 * pow(2.0, (sShininess - 50) / 25.0), light);
}

/************************************************************************/
/*>static void resetSpacefill(LxDialog *dialog, void *data)
   --------------------------------------------------------
*//**

   \param[in,out] dialog   Render > Spacefill Style's requester
   \param[in]     data     Unused

   Its Reset button: the sliders at the hard-coded defaults (50%, 25%,
   22 degrees left and 25 up), to be used with OK or Apply.

-  29.12.26 Original   By: CLAUDE
*/
static void resetSpacefill(LxDialog *dialog, void *data)
{
   static const int values[4] = {LX_SHININESS_DEFAULT,
                                 LX_AMBIENT_DEFAULT,
                                 LX_LIGHT_LR_DEFAULT,
                                 LX_LIGHT_UD_DEFAULT};
   char text[16];
   int  i;

   (void)data;
   for(i = 0; i < 4; i++)
   {
      sprintf(text, "%d", values[i]);
      LxDialogSet(dialog, i, text);
   }
}

/************************************************************************/
/*>static LxDialog *spacefillDialog(int *shine, int *ambient, int *lr,
                                    int *ud)
   -------------------------------------------------------------------
*//**

   \param[in,out] shine    Shininess (%), slider 0
   \param[in,out] ambient  Ambient light (%), slider 1
   \param[in,out] lr       The direct light: degrees right, slider 2
   \param[in,out] ud       And up, slider 3
   \return                 The requester, to be run (and freed)

   With a Reset button (resetSpacefill()) under the sliders.

-  29.12.26 Original   By: CLAUDE
-  29.12.26 Reset
-  29.12.26 Made, not run: it stays open on Apply
*/
static LxDialog *spacefillDialog(int *shine, int *ambient, int *lr,
                                 int *ud)
{
   LxDialog *dialog;

   dialog = lx_dialog_new("Spacefill Style",
                          "How the spheres (Display As CPK and Ball "
                          "and Stick), bonds and surface are lit");
   lx_dialog_scale(dialog, "Shininess:", shine, 0, 100, "%");
   lx_dialog_scale(dialog, "Ambient light:", ambient, 0, 100, "%");
   lx_dialog_heading(dialog, "Direct light");
   lx_dialog_scale(dialog, "Right (- left):", lr, -LX_LIGHT_MAX,
                   LX_LIGHT_MAX, "\xc2\xb0");
   lx_dialog_scale(dialog, "Up (- down):", ud, -LX_LIGHT_MAX,
                   LX_LIGHT_MAX, "\xc2\xb0");
   LxDialogAction(dialog, "Reset", resetSpacefill, NULL);
   return(dialog);
}

/************************************************************************/
/*>void LxSpacefillStyle(void)
   ---------------------------
*//**

   Render > Spacefill Style: the requester; OK or Apply sets the
   lighting and draws the display again (Apply keeps the requester
   open). Cancel puts back the lighting as it was before the requester
   was opened, though Apply has been pressed.

-  29.12.26 Original   By: CLAUDE
-  29.12.26 Cancel undoes Apply
-  29.12.26 The requester stays open on Apply
*/
void LxSpacefillStyle(void)
{
   int shine   = sShininess,
       ambient = sAmbient,
       lr      = sLightLR,
       ud      = sLightUD,
       applied = FALSE,
       ret;
   const int oldShine   = sShininess,         /* for Cancel            */
             oldAmbient = sAmbient,
             oldLR      = sLightLR,
             oldUD      = sLightUD;
   LxDialog *dialog = spacefillDialog(&shine, &ambient, &lr, &ud);

   do
   {
      ret = lx_dialog_run(dialog, "_OK", "_Apply");
      if(ret == LX_OK || ret == LX_APPLY)
      {
         LxSetLighting(shine, ambient, lr, ud);
         RefreshDisplay(TRUE);
         applied = TRUE;
      }
   }  while(ret == LX_APPLY);
   lx_dialog_free(dialog);
   if(ret != LX_OK && applied)             /* Cancel: as it was before */
   {
      LxSetLighting(oldShine, oldAmbient, oldLR, oldUD);
      RefreshDisplay(TRUE);
   }
}
