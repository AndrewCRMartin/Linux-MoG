/************************************************************************/
/**

   Program:    MoGLi
   \file       slab.c

   \version    V2.1.0
   \date       02.01.27
   \brief      The control panel's Slab and Clip buttons: clipping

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

   The panel's Clip section (after Slab; 01.01.27) does the same across
   and up the display: X -, O and X + clip to a width either side of
   the display's centre (the view's x), Y -, O and Y + to a height (the
   view's y), each as Slab's -, O and + do (from the molecule's own
   width or height, no less than LX_SLAB_MIN, none once it holds the
   whole molecule). Clip takes whole residues away (02.01.27): once any
   atom shown of a residue (an amino acid, a water, a ligand) is
   outside its limits, none of the residue is drawn (its atoms, bonds
   and cartoon), labelled or picked (LxClipped()); Render > Surface's
   surface is cut straight (lx_gl_clip()). CLIP x y and
   ANIMCLIP x y set them (LxKeyClip()), 0 for none. The three limits
   are one array, sLimit (LX_CLIP_X, LX_CLIP_Y, LX_CLIP_Z: Slab's).

**************************************************************************

   Usage:
   ======
   LxSlabPanel() and LxClipPanel() add the buttons to the panel
   (main.c), LxSlabGadget() handles them; LxSlabDepth() and
   LxClipWidth() give the limits to the display (LxGLDraw(),
   glview.c); LxKeySlab() does SLAB and ANIMSLAB, LxKeyClip() CLIP and
   ANIMCLIP.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    29.12.26 Original   By: CLAUDE
-  V1.1.0    29.12.26 SLAB and ANIMSLAB (LxKeySlab())
-  V1.2.0    01.01.27 LxClipPanel(): Clip's buttons, greyed out
                      By: CLAUDE
-  V2.0.0    01.01.27 Clip's buttons work: Slab's clipping across (X)
                      and up (Y), each a limit as Slab's depth is; CLIP
                      and ANIMCLIP (LxKeyClip())   By: CLAUDE
-  V2.1.0    02.01.27 Clip takes whole residues away (LxClipped())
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
#define LX_SLAB_NONE   0.0           /* no limit: infinitely far       */
#define LX_SLAB_MIN    0.5           /* the least (A each way)         */
#define LX_SLAB_STEP   0.9           /* -'s change a frame (+'s 1/it)  */
#define LX_SLAB_FRAMES 1000          /* ANIMSLAB's most frames         */
#define LX_NLIMITS     3             /* X and Y (Clip), Z (Slab)       */

/************************************************************************/
/* Globals
*/
/* A each way from the display's centre, across (the view's x), up (y)
   and in depth (z)
*/
static double sLimit[LX_NLIMITS] = {LX_SLAB_NONE, LX_SLAB_NONE,
                                    LX_SLAB_NONE};
static struct Gadget sMinusGadget[LX_NLIMITS],
                     sNoneGadget[LX_NLIMITS],
                     sPlusGadget[LX_NLIMITS];

/************************************************************************/
/* Prototypes
*/
static double molExtent(int axis);
static int    limitStep(int axis, int dir);
static void   limitHold(int axis, int dir);
static void   keyLimits(const double want[LX_NLIMITS],
                        const int use[LX_NLIMITS], int animate);
static double limitWanted(double value);
static int    sameResidue(int a, int b);
static int    outsideClip(int j);

/************************************************************************/
/*>static double molExtent(int axis)
   ---------------------------------
*//**

   \param[in]     axis     LX_CLIP_X, LX_CLIP_Y or LX_CLIP_Z
   \return                 How far from the display's centre (A, along
                           the axis) the furthest of the atoms shown
                           reaches: its place and van der Waals radius

-  29.12.26 Original (molDepth())   By: CLAUDE
-  01.01.27 Any axis   By: CLAUDE
*/
static double molExtent(int axis)
{
   double extent = LX_SLAB_MIN, reach;
   int    j;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      reach = fabs(LxGLAxis(j, axis)) + LxVdwRadius(j);
      if(reach > extent) extent = reach;
   }
   return(extent);
}

/************************************************************************/
/*>static int limitStep(int axis, int dir)
   ---------------------------------------
*//**

   \param[in]     axis     LX_CLIP_X, LX_CLIP_Y or LX_CLIP_Z
   \param[in]     dir      -1: nearer the centre; 1: further out
   \return                 FALSE if it can go no further that way

   One step of - or +: nearer (from the molecule's extent, if there
   was no limit), no nearer than LX_SLAB_MIN; further, and none once
   it holds the whole molecule.

-  29.12.26 Original (slabStep())   By: CLAUDE
-  01.01.27 Any axis   By: CLAUDE
*/
static int limitStep(int axis, int dir)
{
   double whole = molExtent(axis),
          *limit = &sLimit[axis];

   if(dir < 0)
   {
      if(*limit == LX_SLAB_NONE || *limit > whole) *limit = whole;
      *limit *= LX_SLAB_STEP;
      if(*limit <= LX_SLAB_MIN)
      {
         *limit = LX_SLAB_MIN;
         return(FALSE);
      }
      return(TRUE);
   }
   if(*limit == LX_SLAB_NONE) return(FALSE);
   *limit /= LX_SLAB_STEP;
   if(*limit >= whole)
   {
      *limit = LX_SLAB_NONE;
      return(FALSE);
   }
   return(TRUE);
}

/************************************************************************/
/*>static void limitHold(int axis, int dir)
   ----------------------------------------
*//**

   \param[in]     axis     LX_CLIP_X, LX_CLIP_Y or LX_CLIP_Z
   \param[in]     dir      -1: - held; 1: + held

   A step each frame (the animation speed, as the other buttons) until
   the button is let go or the limit can go no further, the display
   drawn each time; then the buttons greyed as they now are.

-  29.12.26 Original (slabHold())   By: CLAUDE
-  01.01.27 Any axis   By: CLAUDE
*/
static void limitHold(int axis, int dir)
{
   int more;

   do
   {
      more = limitStep(axis, dir);
      LxSlabButtons();
      Display(0);
   }  while(more && !lx_control_poll());
   EndDisplay();
}

/************************************************************************/
/*>void LxSlabButtons(void)
   ------------------------
*//**

   Slab's and Clip's - greyed out at the least limit, + with none.

-  29.12.26 Original   By: CLAUDE
-  01.01.27 Clip's too   By: CLAUDE
*/
void LxSlabButtons(void)
{
   int axis;

   for(axis = 0; axis < LX_NLIMITS; axis++)
   {
      lx_panel_sensitive(&sMinusGadget[axis],
                         sLimit[axis] == LX_SLAB_NONE ||
                         sLimit[axis] > LX_SLAB_MIN);
      lx_panel_sensitive(&sPlusGadget[axis],
                         sLimit[axis] != LX_SLAB_NONE);
   }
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
   lx_panel_button("Slab", &sMinusGadget[LX_CLIP_Z], NULL, LX_MINUS,
                   "Clip the front and back nearer the centre (hold "
                   "to keep clipping)");
   lx_panel_button("Slab", &sNoneGadget[LX_CLIP_Z], NULL, "O",
                   "No clipping: the whole depth shown");
   lx_panel_button("Slab", &sPlusGadget[LX_CLIP_Z], NULL, "+",
                   "Clip the front and back further out (hold to "
                   "keep going)");
   LxSlabButtons();
}

/************************************************************************/
/*>void LxClipPanel(void)
   ----------------------
*//**

   The panel's Clip section, after Slab and looking like it: X -, O and
   X + in one row (clipping the left and right), Y -, O and Y + in the
   next (the top and bottom); the +s greyed out.

-  01.01.27 Original   By: CLAUDE
-  01.01.27 Working, as Slab's   By: CLAUDE
*/
void LxClipPanel(void)
{
   static const char *const labels[2][3] =
      {{"X " LX_MINUS, "O", "X +"}, {"Y " LX_MINUS, "O", "Y +"}},
                     *const minus[2] =
      {"Clip the left and right nearer the centre (hold to keep "
       "clipping)", "Clip the top and bottom nearer the centre (hold "
       "to keep clipping)"},
                     *const none[2] =
      {"No clipping: the whole width shown",
       "No clipping: the whole height shown"},
                     *const plus[2] =
      {"Clip the left and right further out (hold to keep going)",
       "Clip the top and bottom further out (hold to keep going)"};
   int axis;

   LxPanelColumns(3);
   for(axis = LX_CLIP_X; axis <= LX_CLIP_Y; axis++)
   {
      lx_panel_button("Clip", &sMinusGadget[axis], NULL,
                      labels[axis][0], minus[axis]);
      lx_panel_button("Clip", &sNoneGadget[axis], NULL,
                      labels[axis][1], none[axis]);
      lx_panel_button("Clip", &sPlusGadget[axis], NULL,
                      labels[axis][2], plus[axis]);
   }
   LxSlabButtons();
}

/************************************************************************/
/*>int LxSlabGadget(void *gadget)
   ------------------------------
*//**

   \param[in]     gadget   A panel button pressed
   \return                 TRUE if it was one of Slab's or Clip's (and
                           is done)

   The view is given to the atoms first (LxGadget(), main.c), so their
   x, y and z are where they are shown.

-  29.12.26 Original   By: CLAUDE
-  01.01.27 Clip's too   By: CLAUDE
*/
int LxSlabGadget(void *gadget)
{
   int axis;

   for(axis = 0; axis < LX_NLIMITS; axis++)
   {
      if(gadget == (void *)&sMinusGadget[axis])
      {
         limitHold(axis, -1);
         return(TRUE);
      }
      if(gadget == (void *)&sPlusGadget[axis])
      {
         limitHold(axis, 1);
         return(TRUE);
      }
      if(gadget == (void *)&sNoneGadget[axis])
      {
         sLimit[axis] = LX_SLAB_NONE;
         LxSlabButtons();
         RefreshDisplay(TRUE);
         return(TRUE);
      }
   }
   return(FALSE);
}

/************************************************************************/
/*>static double limitWanted(double value)
   ---------------------------------------
*//**

   \param[in]     value    A limit asked for (A each way; 0 or less
                           for none)
   \return                 It: none, or no less than LX_SLAB_MIN

-  01.01.27 Original (from LxKeySlab())   By: CLAUDE
*/
static double limitWanted(double value)
{
   return((value <= 0.0) ? LX_SLAB_NONE :
          (value < LX_SLAB_MIN) ? LX_SLAB_MIN : value);
}

/************************************************************************/
/*>static void keyLimits(const double want[LX_NLIMITS],
                         const int use[LX_NLIMITS], int animate)
   --------------------------------------------------------------
*//**

   \param[in]     want     The limits wanted (limitWanted()'s)
   \param[in]     use      TRUE for each to be set
   \param[in]     animate  FALSE: at once; TRUE: frame by frame

   SLAB, ANIMSLAB, CLIP and ANIMCLIP. Animated, each goes from the
   limit there is (the molecule's extent, if none) to the one wanted
   (the molecule's extent, then none, for none) in equal steps, a
   frame each at the animation's speed (LxFrameWait()), none more
   than - or + makes (LX_SLAB_STEP), all together, drawn as they go;
   Escape stops them (a macro's: LxMacroStopped()), where they have
   got to. The buttons are greyed as the limits then are. With no
   molecule, they are set at once.

-  29.12.26 Original (LxKeySlab())   By: CLAUDE
-  01.01.27 Any of the limits   By: CLAUDE
*/
static void keyLimits(const double want[LX_NLIMITS],
                      const int use[LX_NLIMITS], int animate)
{
   double from[LX_NLIMITS], factor[LX_NLIMITS], to;
   int    axis, frames = 0, count, frame;

   for(axis = 0; axis < LX_NLIMITS; axis++)
   {
      from[axis] = factor[axis] = 1.0;
      if(!use[axis] || !animate || NAtom <= 0) continue;
      from[axis] = (sLimit[axis] == LX_SLAB_NONE) ? molExtent(axis)
                                                  : sLimit[axis];
      to         = (want[axis] == LX_SLAB_NONE) ? molExtent(axis)
                                                : want[axis];
      count      = (int)ceil(fabs(log(to / from[axis])) /
                             -log(LX_SLAB_STEP) - 1.0e-9);
      if(count > frames) frames = count;
      factor[axis] = to / from[axis];
   }
   if(frames > LX_SLAB_FRAMES) frames = LX_SLAB_FRAMES;
   for(axis = 0; axis < LX_NLIMITS; axis++)
      if(use[axis] && frames > 0)
         factor[axis] = pow(factor[axis], 1.0 / frames);
   for(frame = 1; frame <= frames; frame++)
   {
      for(axis = 0; axis < LX_NLIMITS; axis++)
         if(use[axis])
            sLimit[axis] = from[axis] * pow(factor[axis], (double)frame);
      LxSlabButtons();
      Display(0);
      LxFrameWait();
      if(LxMacroStopped())                   /* where it has got to    */
      {
         EndDisplay();
         return;
      }
   }
   for(axis = 0; axis < LX_NLIMITS; axis++)
      if(use[axis]) sLimit[axis] = want[axis];
   LxSlabButtons();
   if(animate && NAtom > 0)
   {
      Display(0);
      EndDisplay();
   }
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

   SLAB and ANIMSLAB (keywords.c): keyLimits().

-  29.12.26 Original   By: CLAUDE
-  01.01.27 By keyLimits()   By: CLAUDE
*/
void LxKeySlab(double depth, int animate)
{
   double want[LX_NLIMITS] = {LX_SLAB_NONE, LX_SLAB_NONE, LX_SLAB_NONE};
   int    use[LX_NLIMITS]  = {FALSE, FALSE, TRUE};

   want[LX_CLIP_Z] = limitWanted(depth);
   keyLimits(want, use, animate);
}

/************************************************************************/
/*>void LxKeyClip(double width, double height, int animate)
   --------------------------------------------------------
*//**

   \param[in]     width    The clip wanted across: A each way from the
                           display's centre; 0 (or less) for none
   \param[in]     height   The clip wanted up, as width
   \param[in]     animate  FALSE: at once (CLIP); TRUE: frame by frame
                           (ANIMCLIP)

   CLIP and ANIMCLIP (keywords.c): keyLimits().

-  01.01.27 Original   By: CLAUDE
*/
void LxKeyClip(double width, double height, int animate)
{
   double want[LX_NLIMITS] = {LX_SLAB_NONE, LX_SLAB_NONE, LX_SLAB_NONE};
   int    use[LX_NLIMITS]  = {TRUE, TRUE, FALSE};

   want[LX_CLIP_X] = limitWanted(width);
   want[LX_CLIP_Y] = limitWanted(height);
   keyLimits(want, use, animate);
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
   return(sLimit[LX_CLIP_Z]);
}

/************************************************************************/
/*>double LxClipWidth(int axis)
   ----------------------------
*//**

   \param[in]     axis     LX_CLIP_X (across) or LX_CLIP_Y (up)
   \return                 Clip's limit: A each way from the display's
                           centre, or 0 for none

-  01.01.27 Original   By: CLAUDE
*/
double LxClipWidth(int axis)
{
   return((axis == LX_CLIP_X || axis == LX_CLIP_Y) ? sLimit[axis]
                                                    : LX_SLAB_NONE);
}

/************************************************************************/
/*>int LxSlabbed(int j)
   --------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is outside the slab, or its
                           residue is taken away by Clip (LxClipped()),
                           as it is shown now (not drawn, labelled or
                           picked)

-  29.12.26 Original   By: CLAUDE
-  01.01.27 Clip's too   By: CLAUDE
-  02.01.27 Clip's by the residue   By: CLAUDE
*/
int LxSlabbed(int j)
{
   if(sLimit[LX_CLIP_Z] != LX_SLAB_NONE &&
      fabs(LxGLAxis(j, LX_CLIP_Z)) > sLimit[LX_CLIP_Z])
      return(TRUE);
   return(LxClipped(j));
}

/************************************************************************/
/*>int LxClipped(int j)
   --------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if Clip takes its residue away, as it
                           is shown now: any atom of the residue that
                           is shown (not hidden: LX_HIDE()) is outside
                           Clip's limits across or up

   A residue is the atoms next to each other in mol[] with the same
   number, insertion code and chain (an amino acid, a water, a
   ligand).

-  02.01.27 Original   By: CLAUDE
*/
int LxClipped(int j)
{
   int k;

   if(sLimit[LX_CLIP_X] == LX_SLAB_NONE &&
      sLimit[LX_CLIP_Y] == LX_SLAB_NONE)
      return(FALSE);
   for(k = j; k >= 0 && sameResidue(k, j); k--)
      if(outsideClip(k)) return(TRUE);
   for(k = j + 1; k < NAtom && sameResidue(k, j); k++)
      if(outsideClip(k)) return(TRUE);
   return(FALSE);
}

/************************************************************************/
/*>static int sameResidue(int a, int b)
   ------------------------------------
*//**

   \param[in]     a        An atom (index into mol[])
   \param[in]     b        Another
   \return                 TRUE if they are in the same residue (its
                           number, insertion code and chain)

-  02.01.27 Original   By: CLAUDE
*/
static int sameResidue(int a, int b)
{
   return(mol[a].resnum    == mol[b].resnum &&
          mol[a].insert[0] == mol[b].insert[0] &&
          mol[a].chain[0]  == mol[b].chain[0]);
}

/************************************************************************/
/*>static int outsideClip(int j)
   -----------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is shown (not hidden: LX_HIDE())
                           and outside Clip's limits across or up, as
                           it is shown now

-  02.01.27 Original   By: CLAUDE
*/
static int outsideClip(int j)
{
   int axis;

   if(LX_HIDE(j)) return(FALSE);
   for(axis = LX_CLIP_X; axis <= LX_CLIP_Y; axis++)
      if(sLimit[axis] != LX_SLAB_NONE &&
         fabs(LxGLAxis(j, axis)) > sLimit[axis])
         return(TRUE);
   return(FALSE);
}
