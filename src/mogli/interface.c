/************************************************************************/
/**

   Program:    MoGLi
   \file       interface.c

   \version    V1.2.4
   \date       01.01.27
   \brief      The Amiga menus, gadgets and windows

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
   The Amiga menus (their items, sub-items and text), gadgets, string
   buffers and window definitions, as made for the Amiga; on Linux the
   GTK layer builds its menus and requesters from them.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    09.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 Space Fill is Ray Trace; its CPK Setup is Setup
                      (LxRayTraceSetup())   By: CLAUDE
-  V1.1.1    01.01.27 Ray Trace > Setup is QTree   By: CLAUDE
-  V1.2.0    01.01.27 Ray Trace before Render (Render last: MENU_RENDER,
                      MENU_SPACEFILL in menudefs.h)   By: CLAUDE
-  V1.2.1    01.01.27 File > Open is Open Coordinates; Export and Export
                      As are Save and Save As (in Export Coordinates)
                      By: CLAUDE
-  V1.2.2    01.01.27 Calculate: Coordinates first, then Distance,
                      Angle, Torsion and View   By: CLAUDE
-  V1.2.3    01.01.27 Display > Centre on atom: Ctrl+X   By: CLAUDE
-  V1.2.4    01.01.27 Centre on atom: Ctrl+C (was Ctrl+X)   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include "includes.h"
#include "mog.h"
#include "protos.h"

UBYTE UNDOBUFFER[80];

/* Linux: items moved between menus (28.12.26 By: CLAUDE). Display >
   Labels > Show Coordinates is Calculate > Coordinates (SubItem1),
   File > Add Fragment is at the end of Modify (MenuItem25) and Modify
   > Set View at the end of Display (MenuItem12): only their NextItem
   (and Labels' SubItem) links change. HandleEvent() knows each item
   by its address, so it is unchanged; menudefs.h has their numbers.
   File > Plot has no sub-menu (its PNG, PostScript and HPGL items,
   SubItem6-8, unused): it opens its requester, LxPlot() (plot.c).
*/
extern struct MenuItem SubItem1, MenuItem25;

struct TextAttr TOPAZ80 = {
   (STRPTR)"topaz.font",
   TOPAZ_EIGHTY,0,0
};
struct IntuiText IText1 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Run CPK",   /* pointer to text                                     */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem2 = {
   NULL,   /* next MenuItem structure                                  */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   112,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText1,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   'F',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText2 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "QTree",   /* pointer to text (Linux: was CPK Setup, then Setup)    */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem1 = {
   &MenuItem2,   /* next MenuItem structure                            */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   112,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText2,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

extern struct Menu Menu5;           /* Linux: Render follows Ray Trace */

struct Menu Menu6 = {
   &Menu5,   /* next Menu structure (Linux: Render after Ray Trace)    */
   288,0,   /* XY origin of Menu hit box relative to screen TopLeft    */
   87,0,   /* Menu hit box width and height                            */
   MENUENABLED,   /* Menu flags                                        */
   "Ray Trace",   /* text of Menu name (Linux: was Space Fill)         */
   &MenuItem1   /* MenuItem linked list pointer                        */
};

struct IntuiText IText3 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Load Palette",   /* pointer to text                                */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem7 = {
   NULL,   /* next MenuItem structure                                  */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   168,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText3,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText4 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Save Palette",   /* pointer to text                                */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem6 = {
   &MenuItem7,   /* next MenuItem structure                            */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   168,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText4,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText5 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Set Palette",   /* pointer to text                                 */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem5 = {
   &MenuItem6,   /* next MenuItem structure                            */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   168,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText5,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText6 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Read Colour File",   /* pointer to text                            */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem4 = {
   &MenuItem5,   /* next MenuItem structure                            */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   168,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText6,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText7 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Set Colours",   /* pointer to text                                 */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem3 = {
   &MenuItem4,   /* next MenuItem structure                            */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   168,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText7,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   'C',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct Menu Menu5 = {
   NULL,   /* next Menu structure (Linux: Render last)                 */
   382,0,   /* XY origin of Menu hit box relative to screen TopLeft    */
   55,0,   /* Menu hit box width and height                            */
   MENUENABLED,   /* Menu flags                                        */
   "Render",   /* text of Menu name                                    */
   &MenuItem3   /* MenuItem linked list pointer                        */
};

struct IntuiText IText8 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Change Label",   /* pointer to text                                */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem14 = {
   &MenuItem25,   /* next MenuItem structure                           */
   0,48,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   163,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText8,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText9 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Kill Unlinked",   /* pointer to text                               */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem13 = {
   &MenuItem14,   /* next MenuItem structure                           */
   0,40,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   163,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText9,   /* Item render  (IntuiText or Image or NULL)       */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText10 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Set View",   /* pointer to text                                    */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem12 = {
   NULL,   /* next MenuItem structure                                  */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   163,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText10,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText11 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Break Bond",   /* pointer to text                                  */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem11 = {
   &MenuItem13,   /* next MenuItem structure                           */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   163,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText11,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText12 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Make Bond",   /* pointer to text                                   */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem10 = {
   &MenuItem11,   /* next MenuItem structure                           */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   163,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText12,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText13 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Move Group",   /* pointer to text                                  */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem9 = {
   &MenuItem10,   /* next MenuItem structure                           */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   163,8,   /* hit box width and height                                */
   /* No Ctrl+M (28.12.26 By: CLAUDE): it runs the default macro
      (macros.c); it was COMMSEQ with 'M'
   */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags   */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText13,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText14 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Torsion",   /* pointer to text                                     */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem8 = {
   &MenuItem9,   /* next MenuItem structure                            */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   163,8,   /* hit box width and height                                */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags   */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText14,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct Menu Menu4 = {
   &Menu6,   /* next Menu structure (Linux: Ray Trace after Modify)    */
   226,0,   /* XY origin of Menu hit box relative to screen TopLeft    */
   55,0,   /* Menu hit box width and height                            */
   MENUENABLED,   /* Menu flags                                        */
   "Modify",   /* text of Menu name                                    */
   &MenuItem8   /* MenuItem linked list pointer                        */
};

struct IntuiText IText15 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "View",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem18 = {
   NULL,   /* next MenuItem structure (Linux: View last)               */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   104,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText15,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText16 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Torsion",   /* pointer to text                                     */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem17 = {
   &MenuItem18,   /* next MenuItem structure                           */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   104,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText16,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'T',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText17 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Angle",   /* pointer to text                                       */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem16 = {
   &MenuItem17,   /* next MenuItem structure                           */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   104,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText17,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'A',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText18 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Distance",   /* pointer to text                                    */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem15 = {
   &MenuItem16,   /* next MenuItem structure                           */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   104,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText18,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'D',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

extern struct MenuItem SubItem1;                 /* Linux: Coordinates */

struct Menu Menu3 = {
   &Menu4,   /* next Menu structure                                    */
   140,0,   /* XY origin of Menu hit box relative to screen TopLeft    */
   79,0,   /* Menu hit box width and height                            */
   MENUENABLED,   /* Menu flags                                        */
   "Calculate",   /* text of Menu name                                 */
   &SubItem1   /* MenuItem linked list pointer (Linux: Coordinates
                  first)
               */
};

struct IntuiText IText19 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Centre on atom",   /* pointer to text                              */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem23 = {
   &MenuItem12,   /* next MenuItem structure                           */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   171,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags (Linux: C)   */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText19,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'C',   /* alternate command-key (Linux: Centre on atom, Ctrl+C)     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText20 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Screen To Back",   /* pointer to text                              */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem22 = {
   &MenuItem23,   /* next MenuItem structure                           */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   171,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText20,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'B',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText21 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Step Size",   /* pointer to text                                   */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem21 = {
   &MenuItem22,   /* next MenuItem structure                           */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   171,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText21,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText22 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Depth Cue",   /* pointer to text                                   */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem20 = {
   &MenuItem21,   /* next MenuItem structure                           */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   171,8,   /* hit box width and height                                */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags   */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText22,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText23 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Off",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem3 = {
   NULL,   /* next SubItem structure                                   */
   105,15,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   147,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText23,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'L',   /* alternate command-key                                     */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText24 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "All Atoms",   /* pointer to text                                   */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem2 = {
   &SubItem3,   /* next SubItem structure                              */
   105,7,   /* XY of Item hitbox relative to TopLeft of parent hitbox  */
   147,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText24,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText25 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Coordinates",   /* pointer to text                                 */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem1 = {
   &MenuItem15,   /* next (Linux: Coordinates first, then Distance)    */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   147,8,   /* hit box width and height                                */
   CHECKIT+ITEMTEXT+MENUTOGGLE+ITEMENABLED+HIGHCOMP,   /* Item flags   */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText25,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText26 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   19,0,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Labels",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem19 = {
   &MenuItem20,   /* next MenuItem structure                           */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   171,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText26,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   &SubItem2,   /* SubItem list                                        */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct Menu Menu2 = {
   &Menu3,   /* next Menu structure                                    */
   70,0,   /* XY origin of Menu hit box relative to screen TopLeft     */
   63,0,   /* Menu hit box width and height                            */
   MENUENABLED,   /* Menu flags                                        */
   "Display",   /* text of Menu name                                   */
   &MenuItem19   /* MenuItem linked list pointer                       */
};

struct IntuiText IText27 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Quit",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem35 = {
   NULL,   /* next MenuItem structure                                  */
   0,88,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText27,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'Q',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText28 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "User",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem34 = {
   &MenuItem35,   /* next MenuItem structure                           */
   0,80,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText28,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText29 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "About",   /* pointer to text                                       */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem33 = {
   &MenuItem34,   /* next MenuItem structure                           */
   0,72,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText29,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText30 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Write",   /* pointer to text                                       */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem5 = {
   NULL,   /* next SubItem structure                                   */
   121,7,   /* XY of Item hitbox relative to TopLeft of parent hitbox  */
   80,8,   /* hit box width and height                                 */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText30,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'W',   /* alternate command-key                                     */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText31 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Read",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem4 = {
   &SubItem5,   /* next SubItem structure                              */
   121,-1,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   80,8,   /* hit box width and height                                 */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText31,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'R',   /* alternate command-key                                     */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText32 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Defaults",   /* pointer to text                                    */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem32 = {
   &MenuItem33,   /* next MenuItem structure                           */
   0,64,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText32,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   &SubItem4,   /* SubItem list                                        */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText33 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Convert",   /* pointer to text                                     */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem31 = {
   &MenuItem32,   /* next MenuItem structure                           */
   0,56,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText33,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText34 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Set Convert",   /* pointer to text                                 */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem30 = {
   &MenuItem31,   /* next MenuItem structure                           */
   0,48,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText34,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText35 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Paper",   /* pointer to text                                       */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem29 = {
   &MenuItem30,   /* next MenuItem structure                           */
   0,40,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText35,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText36 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "HPGL",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem8 = {
   NULL,   /* next SubItem structure                                   */
   121,15,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   120,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText36,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'G',   /* alternate command-key                                     */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText37 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "PostScript",   /* pointer to text                                  */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem7 = {
   &SubItem8,   /* next SubItem structure                              */
   121,7,   /* XY of Item hitbox relative to TopLeft of parent hitbox  */
   120,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText37,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'P',   /* alternate command-key                                     */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText38 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "IFF",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem SubItem6 = {
   &SubItem7,   /* next SubItem structure                              */
   121,-1,   /* XY of Item hitbox relative to TopLeft of parent hitbox */
   120,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText38,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'I',   /* alternate command-key                                     */
   NULL,   /* no SubItem list for SubItems                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText39 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Plot",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem28 = {
   &MenuItem29,   /* next MenuItem structure                           */
   0,32,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText39,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list (Linux: none; was &SubItem6)                */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText40 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Save As",   /* pointer to text (Linux: was Export As; in Export
                   Coordinates, main.c)
                */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem27 = {
   &MenuItem28,   /* next MenuItem structure                           */
   0,24,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText40,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText41 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Save",   /* pointer to text (Linux: was Export; in Export
                Coordinates, main.c)
             */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem26 = {
   &MenuItem27,   /* next MenuItem structure                           */
   0,16,   /* XY of Item hitbox relative to TopLeft of parent hitbox   */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText41,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'S',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText42 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Add Fragment",   /* pointer to text                                */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem25 = {
   NULL,   /* next MenuItem structure                                  */
   0,8,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+ITEMENABLED+HIGHCOMP,   /* Item flags                      */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText42,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   NULL,   /* alternate command-key                                    */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct IntuiText IText43 = {
   3,1,COMPLEMENT, /* front and back text pens, drawmode and fill byte */
   0,0,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Open Coordinates",   /* pointer to text (Linux: was Open)          */
   NULL   /* next IntuiText structure                                  */
};

struct MenuItem MenuItem24 = {
   &MenuItem26,   /* next MenuItem structure                           */
   0,0,   /* XY of Item hitbox relative to TopLeft of parent hitbox    */
   136,8,   /* hit box width and height                                */
   ITEMTEXT+COMMSEQ+ITEMENABLED+HIGHCOMP,   /* Item flags              */
   0,   /* each bit mutually-excludes a same-level Item                */
   (APTR)&IText43,   /* Item render  (IntuiText or Image or NULL)      */
   NULL,   /* Select render                                            */
   'O',   /* alternate command-key                                     */
   NULL,   /* SubItem list                                             */
   MENUNULL   /* filled in by Intuition for drag selections            */
};

struct Menu Menu1 = {
   &Menu2,   /* next Menu structure                                    */
   0,0,   /* XY origin of Menu hit box relative to screen TopLeft      */
   63,0,   /* Menu hit box width and height                            */
   MENUENABLED,   /* Menu flags                                        */
   "File",   /* text of Menu name                                      */
   &MenuItem24   /* MenuItem linked list pointer                       */
};

#define MenuList1 Menu1


SHORT SetConvertBorderVectors1[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetConvertBorder1 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetConvertBorderVectors1,   /* pointer to XY vectors                */
   NULL   /* next border in list                                       */
};

struct IntuiText SetConvertIText44 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   6,6,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "CANCEL",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget SetConvertCANCEL = {
   NULL,   /* next gadget                                              */
   226,128,   /* origin XY of hit box relative to window TopLeft       */
   59,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&SetConvertBorder1,  /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection                          */
   &SetConvertIText44,   /* first IntuiText structure                  */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


char SetConvertSetConvertStrSIBuff[80];


char SetStepSetStepMagnifySIBuff[20];
struct StringInfo SetStepSetStepMagnifySInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetStepSetStepMagnifySIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetStepBorderVectors5[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetStepBorder5 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetStepBorderVectors5,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget SetStepMagnify = {
   NULL,   /* next gadget                                              */
   125,115,   /* origin XY of hit box relative to window TopLeft       */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags             */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetStepBorder5,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetStepSetStepMagnifySInfo,   /* SpecialInfo structure       */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetStepSetStepTranslateSIBuff[20];
struct StringInfo SetStepSetStepTranslateSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetStepSetStepTranslateSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetStepBorderVectors6[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetStepBorder6 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetStepBorderVectors6,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget SetStepTranslate = {
   &SetStepMagnify,   /* next gadget                                   */
   125,95,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags             */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetStepBorder6,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetStepSetStepTranslateSInfo,   /* SpecialInfo structure     */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetStepSetStepRotateSIBuff[20];
struct StringInfo SetStepSetStepRotateSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetStepSetStepRotateSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetStepBorderVectors7[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetStepBorder7 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetStepBorderVectors7,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget SetStepRotate = {
   &SetStepTranslate,   /* next gadget                                 */
   125,75,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET+STRINGCENTER,   /* activation flags             */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetStepBorder7,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetStepSetStepRotateSInfo,   /* SpecialInfo structure        */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT SetStepBorderVectors8[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetStepBorder8 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetStepBorderVectors8,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct IntuiText SetStepIText56 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   6,6,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "CANCEL",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget SetStepCANCEL = {
   &SetStepRotate,   /* next gadget                                    */
   230,162,   /* origin XY of hit box relative to window TopLeft       */
   59,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&SetStepBorder8,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   &SetStepIText56,   /* first IntuiText structure                     */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


char SetViewSetView3_3SIBuff[20];
struct StringInfo SetViewSetView3_3SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView3_3SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors10[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder10 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors10,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView3_3 = {
   NULL,   /* next gadget                                              */
   195,115,   /* origin XY of hit box relative to window TopLeft       */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder10,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView3_3SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView3_2SIBuff[20];
struct StringInfo SetViewSetView3_2SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView3_2SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors11[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder11 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors11,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView3_2 = {
   &SetView3_3,   /* next gadget                                       */
   195,95,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder11,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView3_2SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView3_1SIBuff[20];
struct StringInfo SetViewSetView3_1SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView3_1SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors12[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder12 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors12,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView3_1 = {
   &SetView3_2,   /* next gadget                                       */
   195,75,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder12,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView3_1SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView2_3SIBuff[20];
struct StringInfo SetViewSetView2_3SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView2_3SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors13[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder13 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors13,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView2_3 = {
   &SetView3_1,   /* next gadget                                       */
   125,115,   /* origin XY of hit box relative to window TopLeft       */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder13,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView2_3SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView2_2SIBuff[20];
struct StringInfo SetViewSetView2_2SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView2_2SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors14[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder14 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors14,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView2_2 = {
   &SetView2_3,   /* next gadget                                       */
   125,95,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder14,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView2_2SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView2_1SIBuff[20];
struct StringInfo SetViewSetView2_1SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView2_1SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors15[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder15 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors15,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView2_1 = {
   &SetView2_2,   /* next gadget                                       */
   125,75,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder15,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView2_1SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView1_3SIBuff[20];
struct StringInfo SetViewSetView1_3SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView1_3SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors16[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder16 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors16,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView1_3 = {
   &SetView2_1,   /* next gadget                                       */
   55,115,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder16,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView1_3SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView1_2SIBuff[20];
struct StringInfo SetViewSetView1_2SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView1_2SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors17[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder17 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors17,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView1_2 = {
   &SetView1_3,   /* next gadget                                       */
   55,95,   /* origin XY of hit box relative to window TopLeft         */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder17,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView1_2SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char SetViewSetView1_1SIBuff[20];
struct StringInfo SetViewSetView1_1SInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)SetViewSetView1_1SIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT SetViewBorderVectors18[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border SetViewBorder18 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors18,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct Gadget SetView1_1 = {
   &SetView1_2,   /* next gadget                                       */
   55,75,   /* origin XY of hit box relative to window TopLeft         */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&SetViewBorder18,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&SetViewSetView1_1SInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT SetViewBorderVectors19[] = {
   0,0,
   60,0,
   60,21,
   0,21,
   0,0
};
struct Border SetViewBorder19 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   SetViewBorderVectors19,   /* pointer to XY vectors                  */
   NULL   /* next border in list                                       */
};

struct IntuiText SetViewIText66 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   5,6,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "CANCEL",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget SetViewCANCEL = {
   &SetView1_1,   /* next gadget                                       */
   221,157,   /* origin XY of hit box relative to window TopLeft       */
   59,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&SetViewBorder19,   /* gadget border or image to be rendered  */
   NULL,   /* alternate imagery for selection                          */
   &SetViewIText66,   /* first IntuiText structure                     */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


SHORT PaperBorderVectors21[] = {
   0,0,
   61,0,
   61,22,
   0,22,
   0,0
};
struct Border PaperBorder21 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   1,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   PaperBorderVectors21,   /* pointer to XY vectors                    */
   NULL   /* next border in list                                       */
};

struct IntuiText PaperIText71 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   2,7,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Outline",   /* pointer to text                                     */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget PaperOutline = {
   NULL,   /* next gadget                                              */
   69,140,   /* origin XY of hit box relative to window TopLeft        */
   60,21,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+TOGGLESELECT,   /* activation flags                       */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&PaperBorder21,   /* gadget border or image to be rendered    */
   NULL,   /* alternate imagery for selection                          */
   &PaperIText71,   /* first IntuiText structure                       */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char PaperPaperYOffsetSIBuff[20];
struct StringInfo PaperPaperYOffsetSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)PaperPaperYOffsetSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT PaperBorderVectors22[] = {
   0,0,
   57,0,
   57,9,
   0,9,
   0,0
};
struct Border PaperBorder22 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   PaperBorderVectors22,   /* pointer to XY vectors                    */
   NULL   /* next border in list                                       */
};

struct Gadget PaperYOffset = {
   &PaperOutline,   /* next gadget                                     */
   125,91,   /* origin XY of hit box relative to window TopLeft        */
   56,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&PaperBorder22,   /* gadget border or image to be rendered    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&PaperPaperYOffsetSInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char PaperPaperXOffsetSIBuff[20];
struct StringInfo PaperPaperXOffsetSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)PaperPaperXOffsetSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   20,   /* maximum number of characters to allow                      */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT PaperBorderVectors23[] = {
   0,0,
   57,0,
   57,9,
   0,9,
   0,0
};
struct Border PaperBorder23 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   PaperBorderVectors23,   /* pointer to XY vectors                    */
   NULL   /* next border in list                                       */
};

struct Gadget PaperXOffset = {
   &PaperYOffset,   /* next gadget                                     */
   35,91,   /* origin XY of hit box relative to window TopLeft         */
   56,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&PaperBorder23,   /* gadget border or image to be rendered    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&PaperPaperXOffsetSInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT PaperBorderVectors24[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border PaperBorder24 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   PaperBorderVectors24,   /* pointer to XY vectors                    */
   NULL   /* next border in list                                       */
};

struct IntuiText PaperIText72 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   7,6,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "CANCEL",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget PaperCANCEL = {
   &PaperXOffset,   /* next gadget                                     */
   120,170,   /* origin XY of hit box relative to window TopLeft       */
   60,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&PaperBorder24,   /* gadget border or image to be rendered    */
   NULL,   /* alternate imagery for selection                          */
   &PaperIText72,   /* first IntuiText structure                       */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


char PaperPaperYSizeSIBuff[20];


char PaperPaperXSizeSIBuff[20];


char ColourColourAtm2SIBuff[8];


char ColourColourAtm1SIBuff[8];


char ColourColourRes1SIBuff[8];


char ColourColourRes2SIBuff[8];


char ColourColourResTypeSIBuff[8];


char ColourColourAtTypeSIBuff[8];


char ColourColourLiColSIBuff[4];


char ColourColourZoColSIBuff[4];


char ColourColourTyColSIBuff[4];


char ColourColourAtColSIBuff[4];


SHORT CPKBorderVectors41[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder41 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors41,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText99 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   12,1,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "1/8",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKEighth = {
   NULL,   /* next gadget                                              */
   240,87,   /* origin XY of hit box relative to window TopLeft        */
   48,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder41,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText99,   /* first IntuiText structure                         */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors42[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder42 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors42,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText100 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   12,1,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "1/4",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKQuarter = {
   &CPKEighth,   /* next gadget                                        */
   240,73,   /* origin XY of hit box relative to window TopLeft        */
   48,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder42,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText100,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors43[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder43 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors43,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText101 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   12,1,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "1/2",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKHalf = {
   &CPKQuarter,   /* next gadget                                       */
   240,59,   /* origin XY of hit box relative to window TopLeft        */
   48,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder43,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText101,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors44[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder44 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors44,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText102 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   8,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Full",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKFull = {
   &CPKHalf,   /* next gadget                                          */
   240,45,   /* origin XY of hit box relative to window TopLeft        */
   48,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder44,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText102,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKYOffSIBuff[8];
struct StringInfo CPKCPKYOffSInfo = {
   (UBYTE *)CPKCPKYOffSIBuff,   /* buffer where text will be edited    */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors45[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder45 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors45,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKYOff = {
   &CPKFull,   /* next gadget                                          */
   204,156,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder45,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKYOffSInfo,   /* SpecialInfo structure                  */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKAmbBSIBuff[8];
struct StringInfo CPKCPKAmbBSInfo = {
   (UBYTE *)CPKCPKAmbBSIBuff,   /* buffer where text will be edited    */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors46[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder46 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors46,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKAmbB = {
   &CPKYOff,   /* next gadget                                          */
   244,129,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder46,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKAmbBSInfo,   /* SpecialInfo structure                  */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKBackBSIBuff[8];
struct StringInfo CPKCPKBackBSInfo = {
   (UBYTE *)CPKCPKBackBSIBuff,   /* buffer where text will be edited   */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors47[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder47 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors47,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKBackB = {
   &CPKAmbB,   /* next gadget                                          */
   244,114,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder47,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKBackBSInfo,   /* SpecialInfo structure                 */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKAmbGSIBuff[8];
struct StringInfo CPKCPKAmbGSInfo = {
   (UBYTE *)CPKCPKAmbGSIBuff,   /* buffer where text will be edited    */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors48[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder48 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors48,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKAmbG = {
   &CPKBackB,   /* next gadget                                         */
   204,129,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder48,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKAmbGSInfo,   /* SpecialInfo structure                  */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKBackGSIBuff[8];
struct StringInfo CPKCPKBackGSInfo = {
   (UBYTE *)CPKCPKBackGSIBuff,   /* buffer where text will be edited   */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors49[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder49 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors49,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKBackG = {
   &CPKAmbG,   /* next gadget                                          */
   204,114,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder49,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKBackGSInfo,   /* SpecialInfo structure                 */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKAmbRSIBuff[8];
struct StringInfo CPKCPKAmbRSInfo = {
   (UBYTE *)CPKCPKAmbRSIBuff,   /* buffer where text will be edited    */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors50[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder50 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors50,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKAmbR = {
   &CPKBackG,   /* next gadget                                         */
   164,129,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder50,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKAmbRSInfo,   /* SpecialInfo structure                  */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char CPKCPKBackRSIBuff[8];
struct StringInfo CPKCPKBackRSInfo = {
   (UBYTE *)CPKCPKBackRSIBuff,   /* buffer where text will be edited   */
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT CPKBorderVectors51[] = {
   0,0,
   33,0,
   33,9,
   0,9,
   0,0
};
struct Border CPKBorder51 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors51,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct Gadget CPKBackR = {
   &CPKAmbR,   /* next gadget                                          */
   164,114,   /* origin XY of hit box relative to window TopLeft       */
   32,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&CPKBorder51,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&CPKCPKBackRSInfo,   /* SpecialInfo structure                 */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors52[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder52 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors52,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText103 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   9,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Matt",   /* pointer to text                                        */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKMatt = {
   &CPKBackR,   /* next gadget                                         */
   168,65,   /* origin XY of hit box relative to window TopLeft        */
   48,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder52,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText103,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors53[] = {
   0,0,
   49,0,
   49,11,
   0,11,
   0,0
};
struct Border CPKBorder53 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors53,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText104 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   4,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Shiny",   /* pointer to text                                       */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKShiny = {
   &CPKMatt,   /* next gadget                                          */
   168,45,   /* origin XY of hit box relative to window TopLeft        */
   48,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder53,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText104,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors54[] = {
   0,0,
   33,0,
   33,11,
   0,11,
   0,0
};
struct Border CPKBorder54 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors54,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText105 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   4,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "EHB",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKEHB = {
   &CPKShiny,   /* next gadget                                         */
   110,65,   /* origin XY of hit box relative to window TopLeft        */
   32,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder54,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText105,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors55[] = {
   0,0,
   33,0,
   33,11,
   0,11,
   0,0
};
struct Border CPKBorder55 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors55,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText106 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   4,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "HAM",   /* pointer to text                                         */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKHAM = {
   &CPKEHB,   /* next gadget                                           */
   110,45,   /* origin XY of hit box relative to window TopLeft        */
   32,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder55,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText106,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors56[] = {
   0,0,
   73,0,
   73,11,
   0,11,
   0,0
};
struct Border CPKBorder56 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors56,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText107 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   0,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Ray Trace",   /* pointer to text                                   */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKRayT = {
   &CPKHAM,   /* next gadget                                           */
   15,85,   /* origin XY of hit box relative to window TopLeft         */
   72,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder56,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText107,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors57[] = {
   0,0,
   73,0,
   73,11,
   0,11,
   0,0
};
struct Border CPKBorder57 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors57,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText108 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   16,1,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Shade",   /* pointer to text                                       */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKShade = {
   &CPKRayT,   /* next gadget                                          */
   15,65,   /* origin XY of hit box relative to window TopLeft         */
   72,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder57,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText108,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors58[] = {
   0,0,
   73,0,
   73,11,
   0,11,
   0,0
};
struct Border CPKBorder58 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors58,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText109 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   8,1,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "Preview",   /* pointer to text                                     */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKPreview = {
   &CPKShade,   /* next gadget                                         */
   15,45,   /* origin XY of hit box relative to window TopLeft         */
   72,10,   /* hit box width and height                                */
   GADGHBOX,   /* gadget flags                                         */
   RELVERIFY,   /* activation flags                                    */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder58,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText109,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors59[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border CPKBorder59 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors59,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText110 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   21,7,   /* XY origin relative to container TopLeft                  */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "OK",   /* pointer to text                                          */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKOK = {
   &CPKPreview,   /* next gadget                                       */
   15,170,   /* origin XY of hit box relative to window TopLeft        */
   60,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder59,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText110,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT CPKBorderVectors60[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border CPKBorder60 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   CPKBorderVectors60,   /* pointer to XY vectors                      */
   NULL   /* next border in list                                       */
};

struct IntuiText CPKIText111 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   7,7,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "CANCEL",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget CPKCANCEL = {
   &CPKOK,   /* next gadget                                            */
   220,170,   /* origin XY of hit box relative to window TopLeft       */
   60,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&CPKBorder60,   /* gadget border or image to be rendered      */
   NULL,   /* alternate imagery for selection                          */
   &CPKIText111,   /* first IntuiText structure                        */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

#define CPKGadgetList8 CPKCANCEL


char ChangeChangeChainSIBuff[6];
struct StringInfo ChangeChangeChainSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)ChangeChangeChainSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   6,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT ChangeBorderVectors61[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder61 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   ChangeBorderVectors61,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget ChangeChain = {
   NULL,   /* next gadget                                              */
   180,100,   /* origin XY of hit box relative to window TopLeft       */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&ChangeBorder61,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&ChangeChangeChainSInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char ChangeChangeResNumSIBuff[8];
struct StringInfo ChangeChangeResNumSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)ChangeChangeResNumSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   8,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT ChangeBorderVectors62[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder62 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   ChangeBorderVectors62,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget ChangeResNum = {
   &ChangeChain,   /* next gadget                                      */
   180,80,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER+LONGINT,   /* activation flags               */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&ChangeBorder62,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&ChangeChangeResNumSInfo,   /* SpecialInfo structure          */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char ChangeChangeResNamSIBuff[6];
struct StringInfo ChangeChangeResNamSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)ChangeChangeResNamSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   6,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT ChangeBorderVectors63[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder63 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   ChangeBorderVectors63,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget ChangeResNam = {
   &ChangeResNum,   /* next gadget                                     */
   180,60,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&ChangeBorder63,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&ChangeChangeResNamSInfo,   /* SpecialInfo structure          */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

char ChangeChangeAtNamSIBuff[6];
struct StringInfo ChangeChangeAtNamSInfo = {
   /* buffer where text will be edited                                 */
   (UBYTE *)ChangeChangeAtNamSIBuff,
   UNDOBUFFER,   /* optional undo buffer                               */
   0,   /* character position in buffer                                */
   6,   /* maximum number of characters to allow                       */
   0,   /* first displayed character buffer position                   */
   0,0,0,0,0,   /* Intuition initialized and maintained variables      */
   0,   /* Rastport of gadget                                          */
   0,   /* initial value for integer gadgets                           */
   NULL   /* alternate keymap (fill in if you set the flag)            */
};

SHORT ChangeBorderVectors64[] = {
   0,0,
   49,0,
   49,9,
   0,9,
   0,0
};
struct Border ChangeBorder64 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   ChangeBorderVectors64,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct Gadget ChangeAtNam = {
   &ChangeResNam,   /* next gadget                                     */
   180,40,   /* origin XY of hit box relative to window TopLeft        */
   48,8,   /* hit box width and height                                 */
   NULL,   /* gadget flags                                             */
   RELVERIFY+STRINGCENTER,   /* activation flags                       */
   STRGADGET+REQGADGET,   /* gadget type flags                         */
   (APTR)&ChangeBorder64,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   (APTR)&ChangeChangeAtNamSInfo,   /* SpecialInfo structure           */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

SHORT ChangeBorderVectors65[] = {
   0,0,
   61,0,
   61,21,
   0,21,
   0,0
};
struct Border ChangeBorder65 = {
   -1,-1,   /* XY origin relative to container TopLeft                 */
   3,0,JAM1,   /* front pen, back pen and drawmode                     */
   5,   /* number of XY vectors                                        */
   ChangeBorderVectors65,   /* pointer to XY vectors                   */
   NULL   /* next border in list                                       */
};

struct IntuiText ChangeIText124 = {
   1,0,JAM1,   /* front and back text pens, drawmode and fill byte     */
   6,7,   /* XY origin relative to container TopLeft                   */
   &TOPAZ80,   /* font pointer or NULL for default                     */
   "CANCEL",   /* pointer to text                                      */
   NULL   /* next IntuiText structure                                  */
};

struct Gadget ChangeCANCEL = {
   &ChangeAtNam,   /* next gadget                                      */
   200,130,   /* origin XY of hit box relative to window TopLeft       */
   60,20,   /* hit box width and height                                */
   NULL,   /* gadget flags                                             */
   RELVERIFY+ENDGADGET,   /* activation flags                          */
   BOOLGADGET+REQGADGET,   /* gadget type flags                        */
   (APTR)&ChangeBorder65,   /* gadget border or image to be rendered   */
   NULL,   /* alternate imagery for selection                          */
   &ChangeIText124,   /* first IntuiText structure                     */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


/************************************************************************/
/*>void HandleEvent(APTR object)
   -----------------------------
*//**

   \param[in]     object   The menu item chosen

   Handles menu events

-  09.12.26 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
-  31.12.26 Ray Trace > Setup (was Space Fill > CPK Setup) opens
            LxRayTraceSetup()'s requester   By: CLAUDE
-  01.01.27 Ray Trace > QTree (was Setup)   By: CLAUDE
*/
void HandleEvent(APTR object)
{
   if (object == (APTR)&MenuItem24)
   {
      OpenFile(object);
      return;
   }
   if (object == (APTR)&MenuItem25)
   {
      AddFile(object);
      return;
   }
   if (object == (APTR)&MenuItem26)
   {
      Save(object);
      return;
   }
   if (object == (APTR)&MenuItem27)
   {
      SaveAs(object);
      return;
   }
   if (object == (APTR)&MenuItem28)
   {
      LxPlot();
      return;
   }
   if (object == (APTR)&SubItem6)
   {
      IFFPlot(object);
      return;
   }
   if (object == (APTR)&SubItem7)
   {
      PSPlot(object);
      return;
   }
   if (object == (APTR)&SubItem8)
   {
      HPGLPlot(object);
      return;
   }
   if (object == (APTR)&MenuItem29)
   {
      SetPaper(object);
      return;
   }
   if (object == (APTR)&MenuItem30)
   {
      SetConvert(object);
      return;
   }
   if (object == (APTR)&MenuItem31)
   {
      Convert(object);
      return;
   }
   if (object == (APTR)&SubItem4)
   {
      ReadDef(object);
      return;
   }
   if (object == (APTR)&SubItem5)
   {
      WriteDef(object);
      return;
   }
   if (object == (APTR)&MenuItem33)
   {
      About(object);
      return;
   }
   /* MenuItem34 (File > User, hidden): User() is no more, with
      UserSource.c (28.12.26 By: CLAUDE)
   */
   if (object == (APTR)&MenuItem35)
   {
      QuitProgram(object);
      return;
   }
   if (object == (APTR)&SubItem1)
   {
      ToggleShowCoords(object);
      return;
   }
   if (object == (APTR)&SubItem2)
   {
      LabAllAtoms(object);
      return;
   }
   if (object == (APTR)&SubItem3)
   {
      LabelsOff(object);
      return;
   }
   if (object == (APTR)&MenuItem20)
   {
      DepthCue(object);
      return;
   }
   if (object == (APTR)&MenuItem21)
   {
      SetStepSize(object);
      return;
   }
   if (object == (APTR)&MenuItem22)
   {
      ToBackScreen(object);
      return;
   }
   if (object == (APTR)&MenuItem23)
   {
      CentreAtom(object);
      return;
   }
   if (object == (APTR)&MenuItem15)
   {
      CalcDist(object);
      return;
   }
   if (object == (APTR)&MenuItem16)
   {
      CalcAngle(object);
      return;
   }
   if (object == (APTR)&MenuItem17)
   {
      CalcTorsion(object);
      return;
   }
   if (object == (APTR)&MenuItem18)
   {
      CalcView(object);
      return;
   }
   if (object == (APTR)&MenuItem8)
   {
      SetTor(object);
      return;
   }
   if (object == (APTR)&MenuItem9)
   {
      MoveAtoms(object);
      return;
   }
   if (object == (APTR)&MenuItem10)
   {
      BondMake(object);
      return;
   }
   if (object == (APTR)&MenuItem11)
   {
      BondBreak(object);
      return;
   }
   if (object == (APTR)&MenuItem12)
   {
      SetView(object);
      return;
   }
   if (object == (APTR)&MenuItem13)
   {
      KillUnlinked(object);
      return;
   }
   if (object == (APTR)&MenuItem14)
   {
      ChangeLabel(object);
      return;
   }
   if (object == (APTR)&MenuItem3)
   {
      SetColours(object);
      return;
   }
   if (object == (APTR)&MenuItem4)
   {
      ReadCol(object);
      return;
   }
   if (object == (APTR)&MenuItem5)
   {
      SetPalette(object);
      return;
   }
   if (object == (APTR)&MenuItem6)
   {
      SavePalette(object);
      return;
   }
   if (object == (APTR)&MenuItem7)
   {
      LoadPalette(object);
      return;
   }
   if (object == (APTR)&MenuItem1)
   {
      LxRayTraceSetup();                   /* Linux: Ray Trace > QTree */
      return;
   }
   if (object == (APTR)&MenuItem2)
   {
      RunCPK(object);
      return;
   }
}
#define HANDLEEVENT HandleEvent

/* end of PowerWindows source generation                               */
