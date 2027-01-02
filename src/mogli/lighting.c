/************************************************************************/
/**

   Program:    MoGLi
   \file       lighting.c

   \version    V1.3.3
   \date       02.01.27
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

   Render > Settings is their requester, with the ball and stick sizes
   (ballstick.c: Ball and Stick's balls; Ball and Stick's, Wireframe's
   and a CA backbone's sticks) and the cartoon's (cartoon.c: a helix's
   radius, a strand's width and thickness, a coil's radius; 31.12.26)
   and whether BiopLib's lower case e, h, g and b are coil
   (secstruc.c; LOWERCOIL),
   after the lighting. The commands SHININESS, AMBIENTLIGHT
   and LIGHTPOSITION (keywords.c; Lua's mog.shininess() and the like)
   set them, and File > Preferences keeps them (prefs.c). The
   PostScript and PDF plots' spheres follow them as their shading can
   (psballs.c).

**************************************************************************

   Usage:
   ======
   LxLightingApply() as the display is drawn (glview.c);
   LxRenderSettings() is the menu item.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    29.12.26 Original   By: CLAUDE
-  V1.0.1    29.12.26 The requester stays open on Apply   By: CLAUDE
-  V1.1.0    29.12.26 Render > Settings (was Spacefill Style): the
                      ball and stick sizes too   By: CLAUDE
-  V1.2.0    31.12.26 The cartoon's sizes   By: CLAUDE
-  V1.3.0    31.12.26 Lower case e, h and g as coil   By: CLAUDE
-  V1.3.1    31.12.26 Lower case b too   By: CLAUDE
-  V1.3.2    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.3.3    02.01.27 Render > Settings: Reset at the bottom left
                      By: CLAUDE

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
#define LX_NSETTINGS  12     /* Render > Settings' sliders             */

/************************************************************************/
/* Globals
*/
static int sShininess = LX_SHININESS_DEFAULT,   /* %                   */
           sAmbient   = LX_AMBIENT_DEFAULT,     /* %                   */
           sLightLR   = LX_LIGHT_LR_DEFAULT,    /* degrees right       */
           sLightUD   = LX_LIGHT_UD_DEFAULT;    /* degrees up          */

/* Render > Settings' sliders: the ball's and sticks' sizes in
   hundredths of an A, the lighting's, and the cartoon's sizes (a
   helix's radius, a strand's width and thickness, a coil's radius;
   hundredths of an A); and the cartoon's check box (lower case e, h,
   g and b as coil)
*/
typedef struct
{
   int ball, stick[LX_NSTICK],
       shine, ambient, lr, ud,
       helix, width, thick, coil,
       lowerCoil;
}  LXSETTINGS;

/************************************************************************/
/* Prototypes
*/
static int clampInt(double value, int low, int high);
static void getSettings(LXSETTINGS *settings);
static void setSettings(const LXSETTINGS *settings);
static void resetSettings(LxDialog *dialog, void *data);
static LxDialog *settingsDialog(LXSETTINGS *settings);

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
/*>static void getSettings(LXSETTINGS *settings)
   ---------------------------------------------
*//**

   \param[out]    settings The sizes and lighting as they are now

-  29.12.26 Original   By: CLAUDE
*/
static void getSettings(LXSETTINGS *settings)
{
   int i;

   settings->ball = LX_CENTI(gBallRadius);
   for(i = 0; i < LX_NSTICK; i++)
      settings->stick[i] = LX_CENTI(gStickRadius[i]);
   settings->shine   = sShininess;
   settings->ambient = sAmbient;
   settings->lr      = sLightLR;
   settings->ud      = sLightUD;
   settings->helix   = LX_CENTI(gHelixRadius);
   settings->width   = LX_CENTI(gStrandWidth);
   settings->thick   = LX_CENTI(gStrandThick);
   settings->coil    = LX_CENTI(gCoilRadius);
   settings->lowerCoil = LxLowerCaseCoil();
}

/************************************************************************/
/*>static void setSettings(const LXSETTINGS *settings)
   ---------------------------------------------------
*//**

   \param[in]     settings Sizes and lighting

   Sets them (each kept to its range) and draws the display again.

-  29.12.26 Original   By: CLAUDE
-  31.12.26 Lower case e, h and g as coil
*/
static void setSettings(const LXSETTINGS *settings)
{
   int i;

   LxSetBallRadius(LX_UNCENTI(settings->ball));
   for(i = 0; i < LX_NSTICK; i++)
      LxSetStickRadius(i, LX_UNCENTI(settings->stick[i]));
   LxSetLighting(settings->shine, settings->ambient, settings->lr,
                 settings->ud);
   LxSetCartoonSizes(LX_UNCENTI(settings->helix),
                     LX_UNCENTI(settings->width),
                     LX_UNCENTI(settings->thick),
                     LX_UNCENTI(settings->coil));
   LxSetLowerCaseCoil(settings->lowerCoil);
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>static void resetSettings(LxDialog *dialog, void *data)
   -------------------------------------------------------
*//**

   \param[in,out] dialog   Render > Settings' requester
   \param[in]     data     Unused

   Its Reset button: the sliders at the hard-coded defaults (balls
   0.30A, every stick 0, a pixel across; 50%, 25%, the light 22
   degrees left and 25 up; the cartoon's 1.5A, 3A, 0.5A and 0.4A, and
   lower case e, h, g and b not coil), to be used with OK or Apply.

-  29.12.26 Original (resetSpacefill())   By: CLAUDE
-  29.12.26 The sizes too
-  31.12.26 The cartoon's sizes
-  31.12.26 Lower case e, h and g as coil off
-  31.12.26 b too
*/
static void resetSettings(LxDialog *dialog, void *data)
{
   const int values[LX_NSETTINGS] =
      {LX_CENTI_CONST(LX_BALL_RADIUS), LX_CENTI_CONST(LX_BOND_RADIUS),
       LX_CENTI_CONST(LX_BOND_RADIUS), LX_CENTI_CONST(LX_BOND_RADIUS),
       LX_SHININESS_DEFAULT, LX_AMBIENT_DEFAULT, LX_LIGHT_LR_DEFAULT,
       LX_LIGHT_UD_DEFAULT, LX_CENTI_CONST(LX_HELIX_RADIUS),
       LX_CENTI_CONST(LX_STRAND_WIDTH), LX_CENTI_CONST(LX_STRAND_THICK),
       LX_CENTI_CONST(LX_COIL_RADIUS)};
   char text[16];
   int  i;

   (void)data;
   for(i = 0; i < LX_NSETTINGS; i++)
   {
      sprintf(text, "%d", values[i]);
      LxDialogSet(dialog, i, text);
   }
   LxDialogSetToggle(dialog, 0, FALSE);
}

/************************************************************************/
/*>static LxDialog *settingsDialog(LXSETTINGS *settings)
   -----------------------------------------------------
*//**

   \param[in,out] settings The sizes and lighting it shows
   \return                 The requester, to be run (and freed)

   Sliders 0 Ball size, 1-3 Stick size (Ball and Stick, Wireframe and
   a CA backbone; hundredths of an A), 4 Shininess, 5 Ambient light,
   6-7 the direct light's Right and Up, 8-11 the cartoon's Helix
   radius, Strand width and thickness and Coil radius (hundredths of
   an A); check box 0, lower case e, h, g and b as coil; a Reset
   button
   (resetSettings()) under them.

-  29.12.26 Original (spacefillDialog())   By: CLAUDE
-  29.12.26 Reset
-  29.12.26 Made, not run: it stays open on Apply
-  29.12.26 The ball and stick sizes
-  31.12.26 The cartoon's sizes
-  31.12.26 Lower case e, h and g as coil
-  31.12.26 b too
-  02.01.27 Reset at the bottom left (LxDialogFootAction())
            By: CLAUDE
*/
static LxDialog *settingsDialog(LXSETTINGS *settings)
{
   static const char *const stick[LX_NSTICK] =
      {"Stick (ball and stick):", "Stick (wireframe):",
       "Stick (CA backbone):"};
   LxDialog *dialog;
   int       i;

   dialog = lx_dialog_new("Render Settings",
                          "The spheres', bonds' and cartoon's sizes, "
                          "and how they and the surface are lit");
   lx_dialog_heading(dialog, "Sizes");
   LxDialogScalePlaces(dialog, "Ball:", &settings->ball,
                       LX_CENTI(LX_BALL_RADIUS_MIN),
                       LX_CENTI(LX_BALL_RADIUS_MAX), 2, "\xc3\x85");
   for(i = 0; i < LX_NSTICK; i++)
      LxDialogScalePlaces(dialog, stick[i], &settings->stick[i], 0,
                          LX_CENTI(LX_BOND_RADIUS_MAX), 2,
                          "\xc3\x85");
   lx_dialog_heading(dialog, "Lighting");
   lx_dialog_scale(dialog, "Shininess:", &settings->shine, 0, 100,
                   "%");
   lx_dialog_scale(dialog, "Ambient light:", &settings->ambient, 0,
                   100, "%");
   lx_dialog_heading(dialog, "Direct light");
   lx_dialog_scale(dialog, "Right (- left):", &settings->lr,
                   -LX_LIGHT_MAX, LX_LIGHT_MAX, "\xc2\xb0");
   lx_dialog_scale(dialog, "Up (- down):", &settings->ud,
                   -LX_LIGHT_MAX, LX_LIGHT_MAX, "\xc2\xb0");
   lx_dialog_heading(dialog, "Cartoon");
   LxDialogScalePlaces(dialog, "Helix radius:", &settings->helix,
                       LX_CENTI(LX_HELIX_RADIUS_MIN),
                       LX_CENTI(LX_HELIX_RADIUS_MAX), 2, "\xc3\x85");
   LxDialogScalePlaces(dialog, "Strand width:", &settings->width,
                       LX_CENTI(LX_STRAND_WIDTH_MIN),
                       LX_CENTI(LX_STRAND_WIDTH_MAX), 2, "\xc3\x85");
   LxDialogScalePlaces(dialog, "Strand thickness:", &settings->thick,
                       LX_CENTI(LX_STRAND_THICK_MIN),
                       LX_CENTI(LX_STRAND_THICK_MAX), 2, "\xc3\x85");
   LxDialogScalePlaces(dialog, "Coil radius:", &settings->coil,
                       LX_CENTI(LX_COIL_RADIUS_MIN),
                       LX_CENTI(LX_COIL_RADIUS_MAX), 2, "\xc3\x85");
   lx_dialog_toggle(dialog, "Lower case e, h, g and b as coil",
                    &settings->lowerCoil, -1, -1);
   LxDialogFootAction(dialog, "Reset", resetSettings, NULL);
   return(dialog);
}

/************************************************************************/
/*>void LxRenderSettings(void)
   ---------------------------
*//**

   Render > Settings: the requester; OK or Apply sets the sizes and
   lighting and draws the display again (Apply keeps the requester
   open). Cancel puts them back as they were before the requester was
   opened, though Apply has been pressed.

-  29.12.26 Original (LxSpacefillStyle())   By: CLAUDE
-  29.12.26 Cancel undoes Apply
-  29.12.26 The requester stays open on Apply
-  29.12.26 Render > Settings: the ball and stick sizes too
*/
void LxRenderSettings(void)
{
   LXSETTINGS settings, old;
   LxDialog  *dialog;
   int        applied = FALSE,
              ret;

   getSettings(&settings);
   old    = settings;                         /* for Cancel            */
   dialog = settingsDialog(&settings);
   do
   {
      ret = lx_dialog_run(dialog, "_OK", "_Apply");
      if(ret == LX_OK || ret == LX_APPLY)
      {
         setSettings(&settings);
         applied = TRUE;
      }
   }  while(ret == LX_APPLY);
   lx_dialog_free(dialog);
   if(ret != LX_OK && applied)             /* Cancel: as it was before */
      setSettings(&old);
}
