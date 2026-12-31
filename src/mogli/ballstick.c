/************************************************************************/
/**

   Program:    MoGLi
   \file       ballstick.c

   \version    V1.10.1
   \date       31.12.26
   \brief      Render > Display As: Wireframe, Ball and Stick, CPK or
               Cartoon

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
   Render > Display As > Ball and Stick draws a small sphere (a disc,
   radius LX_BALL_RADIUS, 0.2A) at each atom shown, over the bonds;
   Render > Display As > CPK draws a sphere of the atom's van der Waals
   radius instead (LxBallRadius()); Render > Display As > Wireframe
   goes back to the bonds alone (as MoGLi starts) (gDisplayAs), for the
   whole molecule: Render > Set Style gives atoms styles of their own
   (LxAtomStyle(), setstyle.c), and Display As takes them away. Each
   sphere is its atom's colour (or its group's: Move Group, Torsion),
   darker if behind (depth cueing), as the bonds are, and shaded;
   OpenGL draws them (LxGLDraw(), glview.c; mog_gl.c's shaders), the
   nearer over the further.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    27.12.26 Original
-  V1.1.0    27.12.26 Display As > CPK
-  V1.2.0    27.12.26 Shaded, by OpenGL alone: no LxDrawBalls() or
                      LxBallOrder()
-  V1.3.0    27.12.26 The bonds' cylinders: gBondRadius, LxBondRadius()
-  V1.4.0    27.12.26 gBallRadius (0.3A at first); both set by File >
                      Preferences and mog.def (LxSetBallRadius(),
                      LxSetBondRadius(), LxSizesChanged())
-  V1.5.0    27.12.26 Each atom's own style (Render > Set Style:
                      LxAtomStyle()); Display As sets every atom's
                      (LxClearStyles())
-  V1.6.0    29.12.26 LxVdwRadius(), for Render > Surface too
-  V1.7.0    29.12.26 LxNameRadius(), by an atom's name alone
-  V1.8.0    29.12.26 Three stick radii (gStickRadius[]: Ball and
                      Stick's, Wireframe's and a CA backbone's;
                      LxStickRadius(), LxSetStickRadius()), not
                      gBondRadius   By: CLAUDE
-  V1.9.0    31.12.26 Display As > Cartoon (LxCartoon(); cartoon.c)
                      By: CLAUDE
-  V1.10.0   31.12.26 Display As > Worms (LxWorms())   By: CLAUDE
-  V1.10.1   31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
/* Display As > CPK: van der Waals radii (A), by element               */
#define LX_CPK_RADIUS_C     1.80
#define LX_CPK_RADIUS_N     1.65
#define LX_CPK_RADIUS_O     1.40
#define LX_CPK_RADIUS_OTHER 1.50

/************************************************************************/
/* Globals
*/
/* Display As: LX_WIREFRAME, LX_BALLSTICK, LX_CPK, LX_CARTOON or
   LX_WORMS
*/
int gDisplayAs = LX_WIREFRAME;

/* The radius (A) of the bonds' cylinders: Ball and Stick's,
   Wireframe's and a CA backbone's; 0, as thin as can be seen (a
   pixel), as the lines were
*/
double gStickRadius[LX_NSTICK] = {LX_BOND_RADIUS, LX_BOND_RADIUS,
                                  LX_BOND_RADIUS};

/* Ball and Stick's spheres' radius (A)                                */
double gBallRadius = LX_BALL_RADIUS;

/************************************************************************/
/* Prototypes
*/
int RefreshDisplay(int flag);

/************************************************************************/
/*>int LxBallColour(int j)
   -----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The colour of its sphere

   Atom j's colour, or its group's in Move Group and Torsion, as its
   bonds are coloured (DrawIt()).

-  27.12.26 Original   By: CLAUDE
*/
int LxBallColour(int j)
{
   if(DoGroups || DoTorsion) return(LxGroupColour(mol[j].group));
   return(mol[j].atcol);
}

/************************************************************************/
/*>double LxStickRadius(int j)
   ----------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The radius of its half of its bonds'
                           cylinders (A)

   A CA backbone's (gStickRadius[LX_STICK_TRACE]) while Atom Selection
   shows CA, N CA C or N CA C O atoms alone, or Set Style's Atoms
   give atom j one of those; else Wireframe's if it is drawn so (its
   own style, LxAtomStyle()), else Ball and Stick's. Never less than
   0: the display draws a cylinder at least a pixel across however
   small it is (mog_gl.c).

-  27.12.26 Original (LxBondRadius())   By: CLAUDE
-  29.12.26 By the atom: three radii
*/
double LxStickRadius(int j)
{
   double radius;
   int    sel = mol[j].sel;

   if(LxAtomSelReduced() || sel == LX_SEL_CA || sel == LX_SEL_NCAC ||
      sel == LX_SEL_NCACO)
      radius = gStickRadius[LX_STICK_TRACE];
   else if(LxAtomStyle(j) == LX_WIREFRAME)
      radius = gStickRadius[LX_STICK_WIRE];
   else
      radius = gStickRadius[LX_STICK_BALL];
   return((radius > 0.0) ? radius : 0.0);
}

/************************************************************************/
/*>double LxVdwRadius(int j)
   -------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 Its van der Waals radius (A)

   The atom's van der Waals radius by its element, taken from the
   first letter of its name after any digits, as LxAtomTypeColour()
   takes it: carbon 1.8A, nitrogen 1.65A, oxygen 1.4A and anything
   else 1.5A. CPK's spheres and Render > Surface (surface.c) use it.

-  29.12.26 Original (from LxBallRadius())   By: CLAUDE
-  29.12.26 LxNameRadius()'s
*/
double LxVdwRadius(int j)
{
   return(LxNameRadius(mol[j].atnam));
}

/************************************************************************/
/*>double LxNameRadius(const char *atnam)
   --------------------------------------
*//**

   \param[in]     atnam    An atom's name

eturn                 Its van der Waals radius (A)

   LxVdwRadius()'s radius from the atom's name alone, for an atom not
   in mol[] (Render > Surface's, of the whole molecule while a reduced
   Atom Selection is shown).

-  29.12.26 Original (from LxVdwRadius())   By: CLAUDE
*/
double LxNameRadius(const char *atnam)
{
   const char *p;

   for(p = atnam; *p == ' ' || isdigit((unsigned char)*p); p++);
   switch(toupper((unsigned char)*p))
   {
   case 'C':
      return(LX_CPK_RADIUS_C);
   case 'N':
      return(LX_CPK_RADIUS_N);
   case 'O':
      return(LX_CPK_RADIUS_O);
   default:
      return(LX_CPK_RADIUS_OTHER);
   }
}

/************************************************************************/
/*>double LxBallRadius(int j)
   --------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The radius of its sphere (A)

   With Ball and Stick (or Wireframe), gBallRadius. With CPK (the
   atom's style, LxAtomStyle()), its van der Waals radius
   (LxVdwRadius()).

-  27.12.26 Original   By: CLAUDE
-  27.12.26 gBallRadius, not LX_BALL_RADIUS
-  27.12.26 By the atom's own style (Set Style)
-  29.12.26 The radius from LxVdwRadius()
*/
double LxBallRadius(int j)
{
   if(LxAtomStyle(j) != LX_CPK) return(gBallRadius);
   return(LxVdwRadius(j));
}

/************************************************************************/
/*>void LxBallAndStick(void)
   -------------------------
*//**

   Render > Display As > Ball and Stick: a sphere on each atom from now
   on.

-  27.12.26 Original   By: CLAUDE
-  27.12.26 Sets gDisplayAs
-  27.12.26 For every atom: none keeps a Set Style style
*/
void LxBallAndStick(void)
{
   gDisplayAs = LX_BALLSTICK;
   LxClearStyles();                 /* the whole molecule              */
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxCPK(void)
   ----------------
*//**

   Render > Display As > CPK: a sphere of its van der Waals radius on
   each atom from now on (LxBallRadius()).

-  27.12.26 Original   By: CLAUDE
-  27.12.26 For every atom: none keeps a Set Style style
*/
void LxCPK(void)
{
   gDisplayAs = LX_CPK;
   LxClearStyles();                 /* the whole molecule              */
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxWireframe(void)
   ----------------------
*//**

   Render > Display As > Wireframe: the bonds alone again, the view as
   it is.

-  27.12.26 Original   By: CLAUDE
-  27.12.26 Sets gDisplayAs
-  27.12.26 For every atom: none keeps a Set Style style
*/
void LxWireframe(void)
{
   gDisplayAs = LX_WIREFRAME;
   LxClearStyles();                 /* the whole molecule              */
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxCartoon(void)
   --------------------
*//**

   Render > Display As > Cartoon: the amino acids as a cartoon of
   their secondary structure (cartoon.c), anything else as Wireframe,
   from now on.

-  31.12.26 Original   By: CLAUDE
*/
void LxCartoon(void)
{
   gDisplayAs = LX_CARTOON;
   LxClearStyles();                 /* the whole molecule              */
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxWorms(void)
   ------------------
*//**

   Render > Display As > Worms: the amino acids as the cartoon's coil
   tube through every CA, whatever their secondary structure
   (cartoon.c), anything else as Wireframe, from now on.

-  31.12.26 Original   By: CLAUDE
*/
void LxWorms(void)
{
   gDisplayAs = LX_WORMS;
   LxClearStyles();                 /* the whole molecule              */
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxSetBallRadius(double r)
   ------------------------------
*//**

   \param[in]     r        Ball and Stick's spheres' radius (A)

   Sets gBallRadius, within LX_BALL_RADIUS_MIN to LX_BALL_RADIUS_MAX
   (mog.def's BALLRADIUS).

-  27.12.26 Original   By: CLAUDE
*/
void LxSetBallRadius(double r)
{
   if(r < LX_BALL_RADIUS_MIN) r = LX_BALL_RADIUS_MIN;
   if(r > LX_BALL_RADIUS_MAX) r = LX_BALL_RADIUS_MAX;
   gBallRadius = r;
}

/************************************************************************/
/*>void LxSetStickRadius(int kind, double r)
   ------------------------------------------
*//**

   \param[in]     kind     LX_STICK_BALL, LX_STICK_WIRE or
                           LX_STICK_TRACE
   \param[in]     r        Those bonds' cylinders' radius (A)

   Sets gStickRadius[kind], within 0 (a pixel across) to
   LX_BOND_RADIUS_MAX (mog.def's STICKRADIUS, WIRERADIUS and
   BACKBONERADIUS).

-  27.12.26 Original (LxSetBondRadius())   By: CLAUDE
-  29.12.26 One of three
*/
void LxSetStickRadius(int kind, double r)
{
   if(kind < 0 || kind >= LX_NSTICK) return;
   if(r < 0.0)                r = 0.0;
   if(r > LX_BOND_RADIUS_MAX) r = LX_BOND_RADIUS_MAX;
   gStickRadius[kind] = r;
}

/************************************************************************/
/*>void LxSizesChanged(void)
   -------------------------
*//**

   The ball or stick size has changed (File > Preferences, mog.def read
   by File > Defaults > Read): the display redrawn.

-  27.12.26 Original   By: CLAUDE
*/
void LxSizesChanged(void)
{
   RefreshDisplay(TRUE);
}
