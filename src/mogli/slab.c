/************************************************************************/
/**

   Program:    MoGLi
   \file       slab.c

   \version    V1.1.0
   \date       29.12.26
   \brief      The control panel's Slab buttons: clipping in depth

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
   The panel's Slab section, below Torsion: three buttons, - (thinner),
   O (none) and + (thicker). The slab is a depth either side of the
   display's centre (the view's z, 0 at the centre): only the atoms
   and bonds within it are drawn (OpenGL's shaders, lx_gl_slab(),
   mog_gtk.c), those it cuts showing flat faces at its front; the
   atoms outside it are not labelled or picked either (LX_UNSEEN(),
   mog.h). Render > Surface's surface is cut away in front of it, but
   not behind: so that the atoms in the slab are seen against the
   inside of the surface behind them (darker than its outside), not
   in a thin ring of it with nothing behind. It stays with
   the display as the molecule turns and moves, so that moving the
   molecule along Z (Translate's Z buttons) moves it through the slab.

   At first there is none (infinitely deep), and + is greyed out. Held,
   - makes it LX_SLAB_STEP times as deep each frame, from the depth of
   the molecule (the furthest of its atoms' spheres from the centre:
   the first step clips it), down to
   LX_SLAB_MIN A each way, where - is greyed out; + makes it deeper
   until it holds the whole molecule, where it is none again; O makes
   it none at once.

   The keywords SLAB depth (at once) and ANIMSLAB depth (frame by frame
   at the animation's speed, as - or + held would, until it is so deep)
   set it too (LxKeySlab(); keywords.c): depth 0 for none.

**************************************************************************

   Usage:
   ======
   LxSlabPanel() adds the buttons to the panel (main.c), LxSlabGadget()
   handles them; LxSlabDepth() gives the slab to the display
   (LxGLDraw(), glview.c); LxKeySlab() does SLAB and ANIMSLAB.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    29.12.26 Original   By: CLAUDE
-  V1.1.0    29.12.26 SLAB and ANIMSLAB (LxKeySlab())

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
#define LX_SLAB_NONE   0.0           /* no slab: infinitely deep       */
#define LX_SLAB_MIN    0.5           /* the thinnest (A each way)      */
#define LX_SLAB_STEP   0.9           /* -'s change a frame (+'s 1/it)  */
#define LX_SLAB_FRAMES 1000          /* ANIMSLAB's most frames         */

/************************************************************************/
/* Globals
*/
static double sSlab = LX_SLAB_NONE;  /* A each way from the centre     */
static struct Gadget sSlabMinusGadget,
                     sSlabNoneGadget,
                     sSlabPlusGadget;

/************************************************************************/
/* Prototypes
*/
static double molDepth(void);
static int    slabStep(int dir);
static void   slabHold(int dir);

/************************************************************************/
/*>static double molDepth(void)
   ----------------------------
*//**

   \return                 How far from the display's centre (A, in
                           depth) the furthest of the atoms shown
                           reaches: its depth and van der Waals
                           radius

-  29.12.26 Original   By: CLAUDE
*/
static double molDepth(void)
{
   double depth = LX_SLAB_MIN, reach;
   int    j;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      reach = fabs(LxGLDepth(j)) + LxVdwRadius(j);
      if(reach > depth) depth = reach;
   }
   return(depth);
}

/************************************************************************/
/*>static int slabStep(int dir)
   ----------------------------
*//**

   \param[in]     dir      -1: thinner; 1: deeper
   \return                 FALSE if it can go no further that way

   One step of - or +: thinner (from the molecule's depth, if there was
   no slab), no thinner than LX_SLAB_MIN; deeper, and none once it
   holds the whole molecule.

-  29.12.26 Original   By: CLAUDE
*/
static int slabStep(int dir)
{
   double whole = molDepth();

   if(dir < 0)
   {
      if(sSlab == LX_SLAB_NONE || sSlab > whole) sSlab = whole;
      sSlab *= LX_SLAB_STEP;
      if(sSlab <= LX_SLAB_MIN)
      {
         sSlab = LX_SLAB_MIN;
         return(FALSE);
      }
      return(TRUE);
   }
   if(sSlab == LX_SLAB_NONE) return(FALSE);
   sSlab /= LX_SLAB_STEP;
   if(sSlab >= whole)
   {
      sSlab = LX_SLAB_NONE;
      return(FALSE);
   }
   return(TRUE);
}

/************************************************************************/
/*>static void slabHold(int dir)
   -----------------------------
*//**

   \param[in]     dir      -1: - held; 1: + held

   A step each frame (the animation speed, as the other buttons) until
   the button is let go or the slab can go no further, the display
   drawn each time; then the buttons greyed as they now are.

-  29.12.26 Original   By: CLAUDE
*/
static void slabHold(int dir)
{
   int more;

   do
   {
      more = slabStep(dir);
      LxSlabButtons();
      Display(0);
   }  while(more && !lx_control_poll());
   EndDisplay();
}

/************************************************************************/
/*>void LxSlabButtons(void)
   ------------------------
*//**

   - greyed out at the thinnest slab, + with none.

-  29.12.26 Original   By: CLAUDE
*/
void LxSlabButtons(void)
{
   lx_panel_sensitive(&sSlabMinusGadget, sSlab == LX_SLAB_NONE ||
                                         sSlab > LX_SLAB_MIN);
   lx_panel_sensitive(&sSlabPlusGadget, sSlab != LX_SLAB_NONE);
}

/************************************************************************/
/*>void LxSlabPanel(void)
   ----------------------
*//**

   The panel's Slab section: -, O and +, in a row, + greyed out.

-  29.12.26 Original   By: CLAUDE
*/
void LxSlabPanel(void)
{
   LxPanelColumns(3);
   lx_panel_button("Slab", &sSlabMinusGadget, NULL, LX_MINUS,
                   "Clip the front and back nearer the centre (hold "
                   "to keep clipping)");
   lx_panel_button("Slab", &sSlabNoneGadget, NULL, "O",
                   "No clipping: the whole depth shown");
   lx_panel_button("Slab", &sSlabPlusGadget, NULL, "+",
                   "Clip the front and back further out (hold to "
                   "keep going)");
   LxSlabButtons();
}

/************************************************************************/
/*>int LxSlabGadget(void *gadget)
   ------------------------------
*//**

   \param[in]     gadget   A panel button pressed
   \return                 TRUE if it was one of Slab's (and is done)

   The view is given to the atoms first (LxGadget(), main.c), so their
   z is their depth.

-  29.12.26 Original   By: CLAUDE
*/
int LxSlabGadget(void *gadget)
{
   if(gadget == (void *)&sSlabMinusGadget)
   {
      slabHold(-1);
   }
   else if(gadget == (void *)&sSlabPlusGadget)
   {
      slabHold(1);
   }
   else if(gadget == (void *)&sSlabNoneGadget)
   {
      sSlab = LX_SLAB_NONE;
      LxSlabButtons();
      RefreshDisplay(TRUE);
   }
   else
   {
      return(FALSE);
   }
   return(TRUE);
}

/************************************************************************/
/*>void LxKeySlab(double depth, int animate)
   -----------------------------------------
*//**

   \param[in]     depth    The slab wanted: A each way from the
                           display's centre (no less than
                           LX_SLAB_MIN); 0 (or less) for none
   \param[in]     animate  FALSE: at once (SLAB); TRUE: frame by frame
                           (ANIMSLAB)

   SLAB and ANIMSLAB (keywords.c). ANIMSLAB goes from the slab there is
   (the molecule's depth, if none) to the one wanted (the molecule's
   depth, then none, for none) in equal steps of depth, a frame each
   at the animation's speed (LxFrameWait()), none of them more than -
   or + makes it (LX_SLAB_STEP), drawn as it goes; Escape stops it (a
   macro's: LxMacroStopped()), where it has got to. The buttons are
   greyed as the slab then is. With no molecule, it is set at once.

-  29.12.26 Original   By: CLAUDE
*/
void LxKeySlab(double depth, int animate)
{
   double want = (depth <= 0.0) ? LX_SLAB_NONE :
                 (depth < LX_SLAB_MIN) ? LX_SLAB_MIN : depth,
          from, to, factor;
   int    frames, frame;

   if(animate && NAtom > 0)
   {
      from   = (sSlab == LX_SLAB_NONE) ? molDepth() : sSlab;
      to     = (want  == LX_SLAB_NONE) ? molDepth() : want;
      frames = (int)ceil(fabs(log(to / from)) /
                         -log(LX_SLAB_STEP) - 1.0e-9);
      if(frames > LX_SLAB_FRAMES) frames = LX_SLAB_FRAMES;
      factor = (frames > 0) ? pow(to / from, 1.0 / frames) : 1.0;
      for(frame = 1; frame <= frames; frame++)
      {
         sSlab = from * pow(factor, (double)frame);
         LxSlabButtons();
         Display(0);
         LxFrameWait();
         if(LxMacroStopped())                /* where it has got to    */
         {
            EndDisplay();
            return;
         }
      }
   }
   sSlab = want;
   LxSlabButtons();
   if(animate && NAtom > 0)
   {
      Display(0);
      EndDisplay();
   }
}

/************************************************************************/
/*>double LxSlabDepth(void)
   ------------------------
*//**

   \return                 The slab: A each way from the display's
                           centre, or 0 for none

-  29.12.26 Original   By: CLAUDE
*/
double LxSlabDepth(void)
{
   return(sSlab);
}

/************************************************************************/
/*>int LxSlabbed(int j)
   --------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is outside the slab, as it is
                           shown now (not drawn, labelled or picked)

-  29.12.26 Original   By: CLAUDE
*/
int LxSlabbed(int j)
{
   return(sSlab != LX_SLAB_NONE && fabs(LxGLDepth(j)) > sSlab);
}
