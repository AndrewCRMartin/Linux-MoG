/************************************************************************/
/**

   Program:    MoGLi
   \file       main.c

   \version    V1.14.0
   \date       01.01.27
   \brief      Main definitions and control loop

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
   Main definitions and control loop.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    25.09.91 First full working version
-  V1.1.0    22.01.92 Added non-interlaced display mode
-  V1.2.0    06.03.92 Changed control window to SMART_REFRESH
                      Added keyword for MAXBOND
-  V1.3.0    06.04.92 Under V2.0 now sets colours for AmigaDOS 3D effect.
-  V1.4.0    13.07.93 Compiles cleanly under SAS/C V6.3
-  V1.4.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.5.0    31.12.26 Render > Read Colour File removed (Macros > Run
                      reads colour files)   By: CLAUDE
-  V1.6.0    31.12.26 LxMeasureAtoms(): DISTANCE, ANGLE and TORSION's
                      measurement   By: CLAUDE
-  V1.7.0    31.12.26 File > Load, Save (Ctrl+S) and Save As
                      By: CLAUDE
-  V1.7.1    31.12.26 A comment: Ray Trace (was Space Fill)   By: CLAUDE
-  V1.8.0    31.12.26 Ray Trace > Run CPK removed   By: CLAUDE
-  V1.9.0    01.01.27 The File menu: Open Coordinates, View (Load, Save,
                      Save As), Export Coordinates (Save, Save As),
                      Plot, Print, About, Preferences, Quit   By: CLAUDE
-  V1.10.0   01.01.27 Display: Minimise Window hidden; lines below Step
                      Size and Set View   By: CLAUDE
-  V1.11.0   01.01.27 Render: Style and Colours, Colour By, Display As,
                      Surface, Atom Selection, Waters, Settings
                      By: CLAUDE
-  V1.12.0   01.01.27 The title "MoGLi V2.0" (MOGLI_VERSION, mogli.h);
                      Display As > CPK is Spacefill   By: CLAUDE
-  V1.13.0   01.01.27 Open Coordinates > MoG File hidden, Ctrl+O PDB
                      File's; Ctrl+R Style and Colours; the script's
                      command   By: CLAUDE
-  V1.14.0   01.01.27 The panel: Rotate, Translate, Zoom, Slab, Clip,
                      Torsion (shown in Torsion mode alone)   By: CLAUDE

*************************************************************************/

/* This is used to define externals
*/
#define MAIN 1

/************************************************************************/
/* C includes
*/
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

/************************************************************************/
/* Amiga system includes
*/
#include "includes.h"

/************************************************************************/
/* External definitions, structures, etc.
*/
#include "mog.h"
#include "menudefs.h"
#include "mogli.h"

#include "AmigaSupp.h"

#include "protos.h"

/************************************************************************/
/* The graphics for the pretend gadgets and logo
*/
#include "logo_graphics.h"

/************************************************************************/
/* External gadget structure definitions
*/
extern struct Gadget ReduceGadget,
                     ReduceGadget,
                     MagnifyGadget,
                     MagnifyGadget,
                     ZTrans2Gadget,
                     ZTrans2Gadget,
                     ZTrans1Gadget,
                     ZTrans1Gadget,
                     YTrans2Gadget,
                     YTrans2Gadget,
                     YTrans1Gadget,
                     YTrans1Gadget,
                     XTrans2Gadget,
                     XTrans2Gadget,
                     XTrans1Gadget,
                     XTrans1Gadget,
                     ZRot2Gadget,
                     ZRot2Gadget,
                     ZRot1Gadget,
                     ZRot1Gadget,
                     YRot2Gadget,
                     YRot2Gadget,
                     YRot1Gadget,
                     YRot1Gadget,
                     XRot2Gadget,
                     XRot2Gadget,
                     XRot1Gadget,
                     XRot1Gadget;
/************************************************************************/
/* This puts borders around the control window gadgets so they can be
   seen
*/
/************************************************************************/
/* Prototypes for functions used only in demo version
*/

/************************************************************************/
/*>main(void)
   ----------
   The main program.
   1. Initialises some variables
   2. Sets up the command parser
   3. Opens libraries
   4. Reads defaults file
   5. Opens the display
   6. Checks menu items as appropriate
   7. If its the DEMO version, prompts user for structure and disables
      some menu items
   8. Starts the IDCMP event loop waiting for events from the 2 windows

   19.05.92 ANSIed and documented
   13.07.93 Changed to use library version of HandleMenu()
*/
/* GTK: what the main window's menus, buttons and display call         */
#include "atomsel.h"                     /* src/mogli                  */
#include "pdfplot.h"                     /* src/mogli                  */
void HandleEvent(APTR object);           /* interface.c                */
int OpenFile(APTR object);               /* rou1.c                     */
int Save(APTR object);
int SaveAs(APTR object);
int ImportStructure(int type);
int ExportStructure(int type, int ask);

/* GTK: File > Open, Export and Export As are sub-menus of MoG File (as
   they were), PDB File and CSSR File. The conversions are Convert's and
   UnConvert's (src/mogconvert).
*/
static struct IntuiText LxConvText[3] =
{
   {0,1,JAM1,0,0,NULL,"MoG File",NULL},
   {0,1,JAM1,0,0,NULL,"PDB File",NULL},
   {0,1,JAM1,0,0,NULL,"CSSR File",NULL}
};
#define LX_ITEM(next,text) \
   {next,0,0,0,0,ITEMTEXT+ITEMENABLED+HIGHCOMP,0, \
    (APTR)&LxConvText[text],NULL,0,NULL,MENUNULL}
#define LX_SUBMENU(name) \
   static struct MenuItem name[3] = \
   { LX_ITEM(&name[1],0), LX_ITEM(&name[2],1), LX_ITEM(NULL,2) }
LX_SUBMENU(LxOpenSub);
LX_SUBMENU(LxSaveSub);
LX_SUBMENU(LxSaveAsSub);
#undef LX_SUBMENU
#undef LX_ITEM

/* Give Open, Export and Export As their sub-menus: an item's Amiga-key
   shortcut goes to its MoG File (but Export's Ctrl+S is dropped, its
   MoG File being hidden: hideFileItems(); 28.12.26 By: CLAUDE)
*/
extern struct MenuItem MenuItem15, MenuItem16, MenuItem17, MenuItem18;
/************************************************************************/
/* Prototypes
*/
static void LxAddConvertMenus(void);
static void hideFileItems(void);
static void LxMeasPrompt(void);
static void LxMeasSet(int n);
static int measResult(int n, const int *atoms, REAL value);
static void LxMeasPick(int mousex, int mousey);
static void measCancel(void);
static void measExclusive(void *item);
static void LxMenu(void *item);
static void LxTorsion(int dir);
static void LxGadget(void *gadget);
static void LxPick(int x, int y);
static void LxRotate(int axis, double deg);
static void LxTranslate(double x, double y, double z);
static void LxDrag(int mode, double dx, double dy, int end);
static void LxQuit(void);
static void LxResized(int width, int height);
static void LxArgs(int argc, char **argv);

/************************************************************************/
/*>static void LxAddConvertMenus(void)
   -----------------------------------
*//**

   The menus' Linux additions: Render > Atom Selection, the ticks of
   Calculate > Distance, Angle and Torsion, and the sub-menus (MoG, PDB
   and CSSR files) of File > Open Coordinates, and of Save and Save As
   (Export and Export As until 01.01.27; in Export Coordinates), each
   taking its item's shortcut.

-  27.12.26 Original   By: CLAUDE
-  01.01.27 File's items found by their structures (MenuOpen, MenuSave,
            MenuSaveAs), not their labels   By: CLAUDE
-  01.01.27 Ctrl+O is Open Coordinates > PDB File's   By: CLAUDE
*/
static void LxAddConvertMenus(void)
{
   struct MenuItem *it, *sub, *key;
   /* Render > Atom Selection (src/mogli/atomsel.c)                    */
   lx_sel_menus(&Menu1);
   /* Calculate > Distance, Angle and Torsion: ticks (see LxMeasSet)   */
   for(it = &MenuItem15; it && it != &MenuItem18; it = it->NextItem)
      it->Flags |= CHECKIT | MENUTOGGLE;
   for(it = Menu1.FirstItem; it; it = it->NextItem)
   {
      sub = it == &MenuOpen   ? LxOpenSub   :
            it == &MenuSave   ? LxSaveSub   :
            it == &MenuSaveAs ? LxSaveAsSub : NULL;
      if(sub)
      {
         /* The item's shortcut (Open's Ctrl+O) to PDB File (MoG File
            is hidden: hideFileItems()); Save As's to its first
         */
         if(sub != LxSaveSub)
         {
            key           = sub == LxOpenSub ? &sub[1] : &sub[0];
            key->Flags   |= it->Flags & COMMSEQ;
            key->Command  = it->Command;
         }
         it->SubItem     = sub;
         it->Flags      &= ~COMMSEQ;
         it->Command     = 0;
      }
   }
}
/* GTK: Calculate > Distance, Angle and Torsion are ticks, one at a time.
   While one is ticked, clicks in the display pick its atoms (2, 3 or 4);
   then the result is shown, and the next clicks start a new one, until
   the item is chosen again (or another of the three), or the Escape key
   cancels it (measCancel()). The molecule can be turned and moved
   meanwhile.
*/
static struct MenuItem *LxMeasItem[3] =
   {&MenuItem15,&MenuItem16,&MenuItem17};
static const char      *LxMeasName[3] = {"Distance","Angle","Torsion"};
static int LxMeasure = 0,  /* atoms a measurement takes; 0: off        */
           LxMeasN   = 0,  /* how many picked so far                   */
           LxMeasAtom[4];
/* The labels of the atoms picked so far as they were before (put back
   if the Escape key cancels the measurement: measCancel())
*/
static int sMeasLabel[4];

/************************************************************************/
/*>static void hideFileItems(void)
   -------------------------------
*//**

   Takes items off the File menu (as lx_menu_remove() does, so the
   Amiga menus' item numbers are unchanged): Export > MoG File, Export
   As > MoG File, User, Set Convert, Convert and Defaults (Read and
   Write). Their code (Save(), SaveAs(), SetConvert(), Convert(),
   ReadDef(), WriteDef()) is now unused, kept until it is purged
   (User()'s is gone, with UserSource.c); mog.def is still read at
   start-up. And Paper, now File > Plot's requester's (SetPaper()
   unused, to be purged).

-  28.12.26 Original   By: CLAUDE
-  28.12.26 Paper too
-  01.01.27 The paths LX_PATH_SAVE and LX_PATH_SAVEAS (Export
            Coordinates > Save and Save As)   By: CLAUDE
-  01.01.27 Open Coordinates > MoG File too (OPENMOG still reads one)
            By: CLAUDE
*/
static void hideFileItems(void)
{
   static const char *const path[] =
   {
      LX_PATH_OPEN "/MoG File", LX_PATH_SAVE "/MoG File",
      LX_PATH_SAVEAS "/MoG File", "File/User",
      "File/Set Convert", "File/Convert", "File/Defaults", "File/Paper"
   };
   int i;

   for(i = 0; i < (int)(sizeof(path) / sizeof(path[0])); i++)
   {
      LxMenuPathRemove(path[i]);
   }
}

/************************************************************************/
/*>static void LxMeasPrompt(void)
   ------------------------------
*//**

   The status bar's prompt while Calculate > Distance, Angle or Torsion
   waits for atoms to be clicked: how many are still to be clicked
   (nothing, the pointer as usual, when none is being measured).

-  27.12.26 Original   By: CLAUDE
*/
static void LxMeasPrompt(void)
{
   char buffer[SMALLBUFF];
   int  left = LxMeasure - LxMeasN;

   if(!LxMeasure)
   {
      ClearPointerV2(DWindow);
      return;
   }
   lx_pointer(left);
   sprintf(buffer,"%s: click on %d %satom%s (Escape or Calculate > %s "
           "again to stop)",
           LxMeasName[LxMeasure-2], left, LxMeasN ? "more " : "",
           left > 1 ? "s" : "", LxMeasName[LxMeasure-2]);
   lx_status(buffer);
}

/************************************************************************/
/*>static void LxMeasSet(int n)
   ----------------------------
*//**

   \param[in]     n        The number of atoms the measurement takes (2
                           Distance, 3 Angle, 4 Torsion), or 0 for none

   Starts (or stops) Calculate > Distance, Angle or Torsion: its tick on,
   the others off, and no atom clicked yet.

-  27.12.26 Original   By: CLAUDE
*/
static void LxMeasSet(int n)      /* n atoms: 2, 3 or 4; 0 for none    */
{
   int i;
   LxMeasure = n;
   LxMeasN   = 0;
   for(i=0; i<3; i++) lx_check(LxMeasItem[i], n == i+2);
   LxMeasPrompt();
}

/************************************************************************/
/*>static int measResult(int n, const int *atoms, REAL value)
   ----------------------------------------------------------
*//**

   \param[in]     n        Atoms measured: 2, 3 or 4
   \param[in]     atoms    They (indices into mol[])
   \param[in]     value    The distance (A) or angle (degrees)
   \return                 TRUE if it went to the results window,
                           FALSE if to the status bar

   The measurement as a result (LxResult(), mog_gtk.c): the atoms'
   labels and the value, "PRO L15-C / LEU H178-C Distance: 38.423Å".

-  29.12.26 Original (from LxMeasPick()'s requester)   By: CLAUDE
-  31.12.26 The atoms given (a macro's too)   By: CLAUDE
*/
static int measResult(int n, const int *atoms, REAL value)
{
   char text[LX_RESULT_LEN], label[SMALLBUFF];
   int  k;

   text[0] = '\0';
   for(k = 0; k < n; k++)
   {
      LxResultLabel(atoms[k], label, sizeof(label));
      snprintf(text + strlen(text), sizeof(text) - strlen(text),
               "%s%s", k ? " / " : "", label);
   }
   snprintf(text + strlen(text), sizeof(text) - strlen(text),
            " %s: %.3f%s", LxMeasName[n - 2], value,
            n == 2 ? "\xc3\x85" : "\xc2\xb0");
   return(LxResult(text));
}

/************************************************************************/
/*>static void LxMeasPick(int mousex, int mousey)
   ----------------------------------------------
*//**

   \param[in]     mousex   The click's x in the display (pixels)
   \param[in]     mousey   Its y

   An atom clicked for the measurement: the one seen there (each atom
   once); when it has all its atoms, the distance, angle or torsion is
   shown in the results, and the next measurement starts.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Measured by LxMeasureAtoms()   By: CLAUDE
*/
static void LxMeasPick(int mousex, int mousey)
{
   int  j, k;

   /* the atom clicked, as PickAtom(): the one seen (30.12.26)         */
   if((j = LxGLPick(mousex, mousey)) < 0) return;
   for(k=0; k<LxMeasN; k++)        /* each atom once in a measurement  */
      if(LxMeasAtom[k] == j) return;
   sMeasLabel[LxMeasN] = mol[j].label;   /* for measCancel()           */
   mol[j].label = 1;
   RefreshDisplay(0);
   LxMeasAtom[LxMeasN++] = j;
   if(LxMeasN == LxMeasure)
   {
      LxMeasN = 0;
      lx_pointer(LxMeasure);              /* (its status overwritten)  */
      if(!measResult(LxMeasure, LxMeasAtom,  /* in the status bar: the */
                     LxMeasureAtoms(LxMeasure, LxMeasAtom, FALSE)))
         return;                          /* prompt after next click   */
   }
   LxMeasPrompt();
}

/************************************************************************/
/*>double LxMeasureAtoms(int n, const int *atoms, int report)
   ----------------------------------------------------------
*//**

   \param[in]     n        2: a distance; 3: an angle; 4: a torsion
   \param[in]     atoms    The atoms (indices into mol[]), in order
   \param[in]     report   TRUE: shown in the results, as Calculate's
                           are (measResult())
   \return                 The distance (A) or angle (degrees)

   Calculate > Distance, Angle and Torsion's measurement
   (LxMeasPick()), and a macro's DISTANCE, ANGLE and TORSION
   (commands.c), of the atoms' true coordinates.

-  31.12.26 Original (from LxMeasPick())   By: CLAUDE
*/
double LxMeasureAtoms(int n, const int *atoms, int report)
{
   ENTRY *a[4];
   REAL   value;
   int    k;

   for(k = 0; k < n && k < 4; k++) a[k] = &mol[atoms[k]];
   if(n == 2)
   {
      value =
         sqrt((a[0]->truex-a[1]->truex)*(a[0]->truex-a[1]->truex) +
              (a[0]->truey-a[1]->truey)*(a[0]->truey-a[1]->truey) +
              (a[0]->truez-a[1]->truez)*(a[0]->truez-a[1]->truez));
   }
   else if(n == 3)
   {
      value = angle(a[0]->truex,a[0]->truey,a[0]->truez,
                    a[1]->truex,a[1]->truey,a[1]->truez,
                    a[2]->truex,a[2]->truey,a[2]->truez);
      value = simpleangle(value) * 180.0 / PI;
   }
   else
   {
      value = phi(a[0]->truex,a[0]->truey,a[0]->truez,
                  a[1]->truex,a[1]->truey,a[1]->truez,
                  a[2]->truex,a[2]->truey,a[2]->truez,
                  a[3]->truex,a[3]->truey,a[3]->truez) * 180.0 / PI;
   }
   if(report) measResult(n, atoms, value);
   return(value);
}

/************************************************************************/
/*>static void measCancel(void)
   ----------------------------
*//**

   The Escape key, while Calculate > Distance, Angle or Torsion is
   ticked: the measurement is cancelled. The atoms picked for it so far
   are dropped, their labels as they were before they were picked, and
   the item is unticked, as choosing it again would.

-  27.12.26 Original   By: CLAUDE
*/
static void measCancel(void)
{
   int k;

   if(!LxMeasure) return;

   for(k = 0; k < LxMeasN; k++)
   {
      mol[LxMeasAtom[k]].label = sMeasLabel[k];
   }
   LxMeasSet(0);
   RefreshDisplay(TRUE);               /* erased: labels taken off     */
}

/************************************************************************/
/*>static void measExclusive(void *item)
   -------------------------------------
*//**

   \param[in]     item     The menu item just chosen

   Calculate > Coordinates, Distance, Angle and Torsion are ticks of
   which only one is on at a time: Coordinates ticked cancels a
   measurement (as the Escape key does: measCancel()), and Distance,
   Angle or Torsion ticked unticks Coordinates (showcoords, which
   PickAtom() goes by).

-  28.12.26 Original   By: CLAUDE
*/
static void measExclusive(void *item)
{
   if(item == (void *)&MenuShowCoords)
   {
      if(showcoords) measCancel();
   }
   else if(LxMeasure && showcoords)
   {
      showcoords = FALSE;
      Uncheck(&MenuShowCoords);
   }
}

static void LxMenuItem(void *item);
/************************************************************************/
/*>static void LxMenu(void *item)
   ------------------------------
*//**

   \param[in]     item     The menu item chosen

   What a menu item does: the Linux items, or, for the others, as the
   Amiga's HandleEvent() did.

-  27.12.26 Original   By: CLAUDE
*/
static void LxMenu(void *item)
{
   int i;
   LxGLBake();               /* OpenGL: the atoms given the view first */
   for(i=0; i<3; i++)
   {
      if(item == (void *)LxMeasItem[i])
      {
         LxMeasSet((LxMeasItem[i]->Flags & CHECKED) ? i+2 : 0);
         measExclusive(item);                  /* Coordinates unticked */
         return;
      }
   }
   if(!lx_sel_menu(item)) LxMenuItem(item);
   if(item == (void *)&MenuShowCoords) measExclusive(item);
   /* anything else (a new molecule, say) starts the measurement again */
   if(LxMeasure)
   {
      LxMeasN = 0;
      LxMeasPrompt();
   }
}
/************************************************************************/
/*>static void LxMenuItem(void *item)
   ----------------------------------
*//**

   \param[in]     item     The menu item chosen

   The sub-menu items added for Linux (File > Open, Export and Export As:
   MoG, PDB and CSSR); others to HandleEvent().

-  27.12.26 Original   By: CLAUDE
*/
static void LxMenuItem(void *item)
{
   if(item == (void *)&LxOpenSub[0])
   {
      OpenFile((APTR)item);
      return;
   }
   if(item == (void *)&LxOpenSub[1])
   {
      ImportStructure(0);
      return;
   }
   if(item == (void *)&LxOpenSub[2])
   {
      ImportStructure(1);
      return;
   }
   if(item == (void *)&LxSaveSub[0])
   {
      Save((APTR)item);
      return;
   }
   if(item == (void *)&LxSaveSub[1])
   {
      ExportStructure(0,FALSE);
      return;
   }
   if(item == (void *)&LxSaveSub[2])
   {
      ExportStructure(1,FALSE);
      return;
   }
   if(item == (void *)&LxSaveAsSub[0])
   {
      SaveAs((APTR)item);
      return;
   }
   if(item == (void *)&LxSaveAsSub[1])
   {
      ExportStructure(0,TRUE);
      return;
   }
   if(item == (void *)&LxSaveAsSub[2])
   {
      ExportStructure(1,TRUE);
      return;
   }
   HandleEvent((APTR)item);
}
/* The panel's Torsion buttons: spin the torsion group about its bond,
   a step at a time while held, as the Amiga's Z buttons did in Torsion
   mode (rou3.c's DoZTrans1()); greyed out, and doing nothing, except
   in Torsion mode. Steps of LX_TOR_STEP degrees (not Set Step's
   rotation), LX_TOR_SLOW a second, then, held LX_TOR_HOLD seconds,
   LX_TOR_FAST a second (steps at 0, 0.5, ... 2 seconds, then every
   0.1), and, held LX_TOR_HOLD2 seconds, LX_TOR_BIG steps at a time
*/
#define LX_TOR_STEP  1.0
#define LX_TOR_SLOW  2
#define LX_TOR_FAST  10
#define LX_TOR_HOLD  2.0
#define LX_TOR_HOLD2 10.0
#define LX_TOR_BIG   20
static struct Gadget LxTorMinusGadget, LxTorPlusGadget;
/************************************************************************/
/*>static void LxTorsion(int dir)
   ------------------------------
*//**

   \param[in]     dir      1 or -1: the panel's Torsion + or - button

   Turns the torsion while the button is held: slowly at first, then
   faster.

-  27.12.26 Original   By: CLAUDE
*/
static void LxTorsion(int dir)
{
   int    count = 0,                   /* steps of LX_TOR_STEP, in all */
          fast  = FALSE;
   REAL   step  = rotstep;
   double start = lx_seconds(), held = 0.0;
   if(!DoTorsion) return;
   rotstep = LX_TOR_STEP;  /* SpinTor()'s and SpinTorTrue()'s          */
   lx_frame_rate(LX_TOR_SLOW);
   do                                  /* until the button is let go   */
   {
      /* the time held, as each step is taken                          */
      int n = (held >= LX_TOR_HOLD2) ? LX_TOR_BIG : 1;
      SpinTor(dir * n);
      Display(0);
      count += n;
      /* each poll waits for the next frame: LX_TOR_HOLD seconds of them
         at LX_TOR_SLOW (from the first step), then faster
      */
      if(!fast && held >= LX_TOR_HOLD)
      {
         lx_frame_rate(LX_TOR_FAST);
         fast = TRUE;
      }
      if(!lx_control_poll()) held = lx_seconds() - start;
      else break;
   } while(TRUE);
   lx_frame_rate(0);
   SpinTorTrue(dir * count);
   rotstep = step;
   EndDisplay();
}
/************************************************************************/
/*>void LxTorsionButtons(void)
   ---------------------------
*//**

   The panel's Torsion - and + buttons, greyed out and hidden unless in
   Torsion mode; out of it, the torsion angle goes from the status bar.

-  27.12.26 Original   By: CLAUDE
-  01.01.27 Hidden, as well, out of Torsion mode   By: CLAUDE
*/
void LxTorsionButtons(void)
{
   static int was = FALSE;
   lx_panel_sensitive(&LxTorMinusGadget, DoTorsion);
   lx_panel_sensitive(&LxTorPlusGadget,  DoTorsion);
   lx_panel_section_show("Torsion", DoTorsion);
   /* out of Torsion mode: its angle (rou2b.c's ShowTorAngle()) goes
      from the status bar
   */
   if(was && !DoTorsion) lx_status(NULL);
   was = DoTorsion;
}
/************************************************************************/
/*>static void LxGadget(void *gadget)
   ----------------------------------
*//**

   \param[in]     gadget   The panel button pressed

   What a panel button does: the Torsion and Slab buttons, or, for the
   others, as the Amiga's HandleGadget() did.

-  27.12.26 Original   By: CLAUDE
*/
static void LxGadget(void *gadget)
{
   LxGLBake();               /* OpenGL: the atoms given the view first */
   if(gadget == (void *)&LxTorMinusGadget)
   {
      LxTorsion(-1);
      return;
   }
   if(gadget == (void *)&LxTorPlusGadget)
   {
      LxTorsion(1);
      return;
   }
   if(LxSlabGadget(gadget)) return;        /* Slab (29.12.26)          */
   HandleGadget((APTR)gadget);
}
/************************************************************************/
/*>static void LxPick(int x, int y)
   --------------------------------
*//**

   \param[in]     x        The click's x in the display (pixels)
   \param[in]     y        Its y

   A click in the display: an atom for Calculate's measurement, or as
   PickAtom() (rou2a.c).

-  27.12.26 Original   By: CLAUDE
*/
static void LxPick(int x, int y)
{
   LxGLBake();               /* OpenGL: the atoms given the view first */
   if(LxMeasure) LxMeasPick(x,y);
   else          PickAtom(x,y);
}
/* GTK: dragging in the display turns, moves or zooms the molecule (the
   group in Move Group mode; the whole molecule in Torsion mode, whose
   panel buttons spin the torsion) as the buttons do, by as much as the
   mouse has moved: LX_DEG_PIXEL degrees, the display's own scale, or
   LX_ZOOM_PIXEL a pixel. The buttons' step sizes are kept. +z is towards
   the viewer.
*/
#define LX_DEG_PIXEL  0.5
#define LX_ZOOM_PIXEL 0.01
#define LX_ANIM_FRAMES 10000  /* LxKeyAnimate()'s most (29.12.26)      */
/************************************************************************/
/*>static void LxRotate(int axis, double deg)
   ------------------------------------------
*//**

   \param[in]     axis     'x', 'y' or 'z'
   \param[in]     deg      The angle (degrees)

   Turns the molecule (or, in Move Group mode, the group) about the axis.

-  27.12.26 Original   By: CLAUDE
*/
static void LxRotate(int axis, double deg)
{
   REAL ss = sinxrot, cs = cosxrot,
        s  = sin(deg * PI / 180.0),
        c  = cos(deg * PI / 180.0);
   switch(axis)
   {
   case 'x':
      ss = sinxrot; cs = cosxrot; sinxrot = s; cosxrot = c;
      if(DoGroups) xrotate1b(); else xrotate1();
      sinxrot = ss; cosxrot = cs;
      break;
   case 'y':
      ss = sinyrot; cs = cosyrot; sinyrot = s; cosyrot = c;
      if(DoGroups) yrotate1b(); else yrotate1();
      sinyrot = ss; cosyrot = cs;
      break;
   default:
      ss = sinzrot; cs = coszrot; sinzrot = s; coszrot = c;
      if(DoGroups) zrotate1b(); else zrotate1();
      sinzrot = ss; coszrot = cs;
      break;
   }
}
/************************************************************************/
/*>static void LxTranslate(double x, double y, double z)
   -----------------------------------------------------
*//**

   \param[in]     x        The distance along x
   \param[in]     y        The distance along y
   \param[in]     z        The distance along z

   Moves the molecule (or, in Move Group mode, the group).

-  27.12.26 Original   By: CLAUDE
*/
static void LxTranslate(double x, double y, double z)
{
   REAL ts = transstep;
   transstep = x;
   if(DoGroups) translateb(1,0,0); else translate(1,0,0);
   transstep = y;
   if(DoGroups) translateb(0,1,0); else translate(0,1,0);
   transstep = z;
   if(DoGroups) translateb(0,0,1); else translate(0,0,1);
   transstep = ts;
}
/************************************************************************/
/*>static void LxDrag(int mode, double dx, double dy, int end)
   -----------------------------------------------------------
*//**

   \param[in]     mode     What the drag does: LX_DRAG_ROTXY,
                           LX_DRAG_ROTZ, LX_DRAG_TRANSXY, LX_DRAG_TRANSZ
                           or LX_DRAG_ZOOM
   \param[in]     dx       The pointer's movement in x since the last
                           call (pixels)
   \param[in]     dy       Its movement in y
   \param[in]     end      Flag: the drag has ended

   A drag in the display (mog_gtk.c says which button and keys): turns,
   moves or zooms the molecule by the pointer's movement, and draws it;
   at its end, a group moved is fitted (MakeTrueFit()).

-  27.12.26 Original   By: CLAUDE
*/
static void LxDrag(int mode, double dx, double dy, int end)
{
   static int fit = FALSE,             /* group moved: MakeTrueFit()   */
              moved = FALSE;
   REAL       h, step;

   if(end)
   {
      if(fit) MakeTrueFit();
      if(moved) EndDisplay();
      fit = moved = FALSE;
      return;
   }
   if(!NAtom) return;
   h = mol[0].h / LxGLScale();         /* molecule units a pixel (with
                                          OpenGL, the zoom so far too)
                                       */
   switch(mode)
   {
   case LX_DRAG_ROTXY:
      if(dx != 0.0) LxRotate('y', -dx * LX_DEG_PIXEL);
      if(dy != 0.0) LxRotate('x',  dy * LX_DEG_PIXEL);
      fit = fit || DoGroups;
      break;
   case LX_DRAG_ROTZ:
      LxRotate('z', -dx * LX_DEG_PIXEL);
      fit = fit || DoGroups;
      break;
   case LX_DRAG_TRANSXY:
      LxTranslate(dx * h, -dy * h / Aspect, 0.0);
      fit = fit || DoGroups;
      break;
   case LX_DRAG_TRANSZ:
      LxTranslate(0.0, 0.0, -dy * h);
      fit = fit || DoGroups;
      break;
   case LX_DRAG_ZOOM:
      step    = magstep;
      magstep = exp(-dy * LX_ZOOM_PIXEL);
      magnify();
      magstep = step;
      break;
   }
   Display(0);
   moved = TRUE;
}

/************************************************************************/
/*>void LxKeyRotate(int axis, double degrees)
   ------------------------------------------
*//**

   \param[in]     axis     'x', 'y' or 'z'
   \param[in]     degrees  How far (+ as the axis's + button turns)

   ROTATE (keywords.c): the molecule (the group, in Move Group mode)
   turned at once, as a drag turns it.

-  28.12.26 Original   By: CLAUDE
*/
void LxKeyRotate(int axis, double degrees)
{
   if(!NAtom) return;
   if(DoGroups) LxGLBake();
   LxRotate(axis, degrees);
   if(DoGroups) MakeTrueFit();
}

/************************************************************************/
/*>void LxKeyTranslate(int axis, double step)
   ------------------------------------------
*//**

   \param[in]     axis     'x', 'y' or 'z'
   \param[in]     step     How far (Angstroms; + as the axis's +
                           button moves)

   TRANSLATE (keywords.c): the molecule (or group) moved at once.

-  28.12.26 Original   By: CLAUDE
*/
void LxKeyTranslate(int axis, double step)
{
   if(!NAtom) return;
   if(DoGroups) LxGLBake();
   LxTranslate(axis == 'x' ? step : 0.0, axis == 'y' ? step : 0.0,
               axis == 'z' ? step : 0.0);
   if(DoGroups) MakeTrueFit();
}

/************************************************************************/
/*>void LxKeyZoom(double factor)
   -----------------------------
*//**

   \param[in]     factor   How much bigger (0.9: smaller)

   ZOOM (keywords.c): the molecule zoomed at once.

-  28.12.26 Original   By: CLAUDE
*/
void LxKeyZoom(double factor)
{
   REAL step = magstep;

   if(!NAtom || factor <= 0.0) return;
   magstep = factor;
   magnify();
   magstep = step;
}

/************************************************************************/
/*>void LxKeyAnimate(int kind, int axis, double amount)
   ----------------------------------------------------
*//**

   \param[in]     kind     'r' (ANIMROTATE), 't' (ANIMTRANSLATE) or
                           'z' (ANIMZOOM)
   \param[in]     axis     'x', 'y' or 'z' (not for 'z')
   \param[in]     amount   How far: degrees ('r'; + as the axis's +
                           button turns), Angstroms ('t'), or how many
                           times bigger at the end ('z'; 0.5: half
                           the size)

   ANIMROTATE and the like (keywords.c): the molecule (the group, in
   Move Group mode) turned, moved or zoomed so far, a step a frame at
   the animation's speed (LxFrameWait()), drawn as it goes: equal
   steps, as many as it takes for none to be larger than the panel's
   (rotstep, transstep, magstep), at most LX_ANIM_FRAMES. Escape stops
   it (a macro's: LxMacroStopped()), where it has got to.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 How far (amount), not how long: frame by frame at the
            animation's speed, not by holding a panel button
-  29.12.26 Escape stops it
*/
void LxKeyAnimate(int kind, int axis, double amount)
{
   double total = amount, size, step;
   int    frames, frame;

   if(!NAtom || (kind == 'z' ? amount <= 0.0 : amount == 0.0)) return;
   if(kind == 'z')
   {
      total = log(amount);
      size  = fabs(log(magstep));
   }
   else
   {
      size  = (kind == 'r') ? rotstep : transstep;
   }
   if(size <= 1.0e-6) size = 1.0e-6;
   frames = (int)ceil(fabs(total) / size - 1.0e-9);
   if(frames < 1)              frames = 1;
   if(frames > LX_ANIM_FRAMES) frames = LX_ANIM_FRAMES;
   step = total / frames;
   for(frame = 0; frame < frames && !LxMacroStopped(); frame++)
   {
      if(kind == 'r')      LxKeyRotate(axis, step);
      else if(kind == 't') LxKeyTranslate(axis, step);
      else                 LxKeyZoom(exp(step));
      Display(0);
      LxFrameWait();
   }
   EndDisplay();
}

/************************************************************************/
/*>static void LxQuit(void)
   ------------------------
*//**

   The window's close button: as File > Quit, but asking first.

-  27.12.26 Original   By: CLAUDE
*/
static void LxQuit(void)
{
   QuitProgram((APTR)1);
}
/************************************************************************/
/*>static void LxResized(int width, int height)
   --------------------------------------------
*//**

   \param[in]     width    The display's new width (pixels)
   \param[in]     height   Its new height

   The display has been resized: draw the molecule again, centred

-  27.12.26 Original   By: CLAUDE
*/
static void LxResized(int width, int height)
{
   ScrWidth      = width;
   ScreenWidth   = ScrWidth + 100;
   HalfScrWidth  = ScrWidth/2.0;
   ScrHeight     = height;
   HalfScrHeight = ScrHeight/2.0;
   MakeDispArray();
   SetView1();
   rp = rp1;
   RefreshDisplay(1);
   SwapView(MyScreen);
}

/* GTK: mog [FILE]: FILE (.mog, .pdb, .ent or .cssr) is read at the start
*/
int LxLoadFile(char *file);
static char *LxStartFile = NULL;
/* The display's size by default: what makes the whole window 800 x 600
   on this screen (OpenDisplay(); File > Preferences' Reset)
*/
int gDefaultDisplayWidth  = 800,
    gDefaultDisplayHeight = 600;
/************************************************************************/
/*>static void LxArgs(int argc, char **argv)
   -----------------------------------------
*//**

   \param[in]     argc     The number of arguments
   \param[in,out] argv     The arguments: -h or --help, and the file to
                           read

   The command line: -h or --help prints the usage and exits; any other
   option is an error.

-  27.12.26 Original   By: CLAUDE
*/
static void LxArgs(int argc, char **argv)
{
   char *me = strrchr(argv[0],'/') ? strrchr(argv[0],'/') + 1 : argv[0];
   int  i;
   for(i = 1; i < argc; i++)
   {
      if(!strcmp(argv[i],"-h") || !strcmp(argv[i],"--help"))
      {
         printf("Usage: %s [FILE]\n"
                "MoGLi, molecular graphics. FILE, if given, is read at "
                "the "
                "start:\n"
                "a MoG (.mog), PDB (.pdb or .ent) or CSSR (.cssr) file, "
                "as its\nextension says.\n", me);
         exit(0);
      }
      if(argv[i][0] == '-' && argv[i][1])
      {
         fprintf(stderr,"%s: unknown option %s (%s --help for help)\n",
                 me,argv[i],me);
         exit(1);
      }
      if(LxStartFile)
      {
         fprintf(stderr,"%s: one file only (%s --help for help)\n",
                 me,me);
         exit(1);
      }
      LxStartFile = argv[i];
   }
}
/************************************************************************/
/*>int main(int argc, char **argv)
   -------------------------------
*//**

   \param[in]     argc     The number of arguments
   \param[in]     argv     The arguments
   \return                 Always 0

   Sets up MoGLi (its defaults, preferences and mog.def, the window and
   its menus and panel), reads the file named on the command line, and
   runs the window until it quits.

-  25.09.91 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 File > Load, Save and Save As   By: CLAUDE
*/
int main(int argc, char **argv)
{

   /* Variables for IDCMP handling                                     */

   /* Set up variables                                                 */
   strcpy(ConvertCommand,"mog:convert");
   rotstep = 15.0;
   sinxrot = sinyrot = sinzrot = sin(rotstep * PI / 180.0);
   cosxrot = cosyrot = coszrot = cos(rotstep * PI / 180.0);
   magstep = 1.1;
   transstep = 1.0;
   /* Linux: Courier, as the screen's labels (Display > Labels > Style;
      Times-Roman before 28.12.26 By: CLAUDE)
   */
   strcpy(labelfont,"Courier");
   labelsize = 8;

   LxArgs(argc,argv);
   lx_init();
   lx_set_handlers(LxMenu, LxGadget, LxPick, LxResized, LxQuit);
   LxOnEscape(measCancel);      /* Escape cancels a measurement        */
   /* A right click: the cartoon's dots (31.12.26)                     */
   LxOnRightClick(LxCartoonRightClick);
   lx_set_drag(LxDrag);

   /* Setup the command parser                                         */
   SetupParser();

   /* Open libraries                                                   */

   /* Read the defaults file                                           */
   ReadDefaults();
   LxLabelFontApply();               /* mog.def's LABELFONT, LABELSIZE */

   /* Set up display                                                   */
   OpenDisplay();

   /* Check any menu items set by the command file                     */
   if(showcoords)    Check(&MenuShowCoords);
   if(DepthCueFlag)
   {
      Check(&MenuDepthCue);
      SetDCColours(MyScreen);
   }

   if(!PSOverride)
   {
      /* Set default PS paper size to same aspect ratio as screen      */
      PSxpicsize = 6.0;
      PSypicsize = 6.0 * ScrHeight / ScrWidth;
   }


   /* Linux: no UserInit() (28.12.26 By: CLAUDE): UserSource.c, for
      code of the user's own linked into MoG, is no more
   */


   /* The file given on the command line. Busy, as a menu's Open is:
      reading it lets GTK run (the busy pointer), and a resize then must
      not redraw while Render > Atom Selection's versions are half read
   */
   if(LxStartFile)
   {
      lx_busy(TRUE);
      LxLoadFile(LxStartFile);
      lx_busy(FALSE);
   }

   /* GTK runs the window: menus, buttons and clicks call LxMenu() etc.
   */
   lx_main();
   return(0);
}



/************************************************************************/
/* Default palette array
   Linux: the 16 standard colours (Groups' and Torsion's, and colour
   files' numbers 0-15), as S:mog.def's PEN lines made them, which is
   no longer read (File > Preferences' file in its place). Black, green,
   blue, red, yellow, magenta, cyan, purple, orange, grey, tan, light
   grey, teal, white, slate blue, sky blue. Before 28.12.26: 0x0000,
   0x0F90, 0x00F0, 0x000F, 0x0F00, 0x0F0F, 0x00FF, 0x0CCC, 0x0FF0,
   0x00BA, 0x0B22, 0x00F7, 0x0D36, 0x03DF, 0x0999, 0x0FFF (By: CLAUDE)
*/
USHORT Palette[] = {
        0x0000,             /* color #0                                */
        0x00F0,             /* color #1                                */
        0x000F,             /* color #2                                */
        0x0F00,             /* color #3                                */
        0x0FF0,             /* color #4                                */
        0x0F0F,             /* color #5                                */
        0x00FF,             /* color #6                                */
        0x0909,             /* color #7                                */
        0x0F90,             /* color #8                                */
        0x0777,             /* color #9                                */
        0x0C95,             /* color #10                               */
        0x0CCC,             /* color #11                               */
        0x00AA,             /* color #12                               */
        0x0FFF,             /* color #13                               */
        0x044F,             /* color #14                               */
        0x08BF              /* color #15                               */
};

#include <intuition/intuitionbase.h>
#include <graphics/display.h>

/************************************************************************/
/*>int OpenDisplay(void)
   ---------------------
*//**

   \return                 Always 0

   GTK: opens the main window, with the menus, the display (mog.def's
   DISPLAY size, else what makes the whole window 800 x 600; less if the
   whole window would not fit on the screen) and a panel of buttons in
   place of the control window. Hold a button down to keep rotating,
   moving or zooming.

-  25.09.91 Original   By: ACRM
-  29.12.26 The Slab buttons, below Torsion (slab.c; LX_MINUS now in
            mog.h)   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Ray Trace > Run CPK removed   By: CLAUDE
-  01.01.27 The File menu: View and Export Coordinates   By: CLAUDE
-  01.01.27 Display: Minimise Window hidden; lines below Step Size and
            Set View   By: CLAUDE
-  01.01.27 Render: Style and Colours first, Settings last   By: CLAUDE
-  01.01.27 The title "MoGLi V2.0" (MOGLI_VERSION, mogli.h); Display As
            > CPK is Spacefill   By: CLAUDE
-  01.01.27 Ctrl+R for Style and Colours (was Ctrl+C); the script's
            "command"   By: CLAUDE
-  01.01.27 The panel: Rotate, Translate, Zoom, Slab, Clip, Torsion
            By: CLAUDE
*/
int OpenDisplay(void)
{
   if(!DispOverride)
   {
      ScrWidth      = 800;
      ScreenWidth   = ScrWidth + 100;
      HalfScrWidth  = ScrWidth/2.0;
      ScrHeight     = 600;
      HalfScrHeight = ScrHeight/2.0;
   }

   MyScreen = lx_screen();
   DWindow  = lx_window();
   CWindow  = lx_window();
   LoadRGB4(&MyScreen->ViewPort,Palette,16);
   /* BUGFIX 16.12.26: Pen[] holds the pens' colours (Run CPK colours
      its spheres from it, Write Defaults and Save Palette write it, and
      depth cueing restores from it), but was only set by Set Palette,
      Depth Cue and PEN commands: until then, every pen was black. Set
      it from the palette now
   */
   {
      int j;
      for(j=0; j<16; j++)
         Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);
   }

   LxAddConvertMenus();
   lx_open_display("MoGLi " MOGLI_VERSION, ScrWidth, ScrHeight, &Menu1);
   LxGLStart();              /* OpenGL, if the display is (glview.c)   */
   rp1 = lx_rastport(1);
   rp2 = lx_rastport(2);
   DWindow->RPort = rp1;

   lx_panel_button("Rotate", &XRot2Gadget, NULL, "X " LX_MINUS,
                   "Rotate about X (hold to keep turning)");
   lx_panel_button("Rotate", &XRot1Gadget, NULL, "X +",
                   "Rotate about X (hold to keep turning)");
   lx_panel_button("Rotate", &YRot2Gadget, NULL, "Y " LX_MINUS,
                   "Rotate about Y (hold to keep turning)");
   lx_panel_button("Rotate", &YRot1Gadget, NULL, "Y +",
                   "Rotate about Y (hold to keep turning)");
   lx_panel_button("Rotate", &ZRot2Gadget, NULL, "Z " LX_MINUS,
                   "Rotate about Z (hold to keep turning)");
   lx_panel_button("Rotate", &ZRot1Gadget, NULL, "Z +",
                   "Rotate about Z (hold to keep turning)");
   lx_panel_button("Translate", &XTrans1Gadget, "go-previous", "X",
                   "Move left (hold to keep moving)");
   lx_panel_button("Translate", &XTrans2Gadget, "go-next", "X",
                   "Move right (hold to keep moving)");
   lx_panel_button("Translate", &YTrans2Gadget, "go-down", "Y",
                   "Move down (hold to keep moving)");
   lx_panel_button("Translate", &YTrans1Gadget, "go-up", "Y",
                   "Move up (hold to keep moving)");
   lx_panel_button("Translate", &ZTrans2Gadget, NULL, "Z " LX_MINUS,
                   "Move back (hold to keep moving)");
   lx_panel_button("Translate", &ZTrans1Gadget, NULL, "Z +",
                   "Move forward (hold to keep moving)");
   lx_panel_button("Zoom", &ReduceGadget, "zoom-out", NULL,
                   "Reduce (hold to keep zooming)");
   lx_panel_button("Zoom", &MagnifyGadget, "zoom-in", NULL,
                   "Magnify (hold to keep zooming)");
   /* Slab, Clip, then Torsion (shown in Torsion mode alone): 01.01.27
      By: CLAUDE
   */
   LxSlabPanel();            /* Slab: -, O, + (slab.c; 29.12.26)       */
   LxClipPanel();            /* Clip: greyed out for now (slab.c)      */
   lx_panel_button("Torsion", &LxTorMinusGadget, NULL, LX_MINUS,
                   "Spin the torsion group (Modify > Torsion; hold to "
                   "keep turning)");
   lx_panel_button("Torsion", &LxTorPlusGadget, NULL, "+",
                   "Spin the torsion group (Modify > Torsion; hold to "
                   "keep turning)");
   LxTorsionButtons();
   lx_panel_logo(&logo_iff_data[0][0][0], logo_iff_width,
                 logo_iff_height, logo_iff_num_planes);

   /* Without DISPLAY in mog.def the whole window (the panel too) is
      800 x 600; either way, no bigger than the screen has room for.
      The default's size is kept for File > Preferences (28.12.26)
   */
   lx_window_size(800,600,&gDefaultDisplayWidth,&gDefaultDisplayHeight);
   if(DispOverride) lx_fit_display(&ScrWidth,&ScrHeight);
   else
   {
      ScrWidth  = gDefaultDisplayWidth;
      ScrHeight = gDefaultDisplayHeight;
   }
   ScreenWidth   = ScrWidth + 100;
   HalfScrWidth  = ScrWidth/2.0;
   HalfScrHeight = ScrHeight/2.0;
   /* File > Preferences, before Quit (prefs.c; 28.12.26 By: CLAUDE)   */
   lx_menu_add(MENU_FILE,"Quit","Preferences",LxPreferences);
   /* The script's "command" (tests): a line run as a macro's
      (macros.c; 01.01.27 By: CLAUDE)
   */
   lx_set_script_command(LxScriptCommand);
   /* The File menu (01.01.27 By: CLAUDE): Open Coordinates (the
      Amiga's Open); View, a session (the structure with its view,
      colours and styles: session.c, 31.12.26): Load, Save (Ctrl+S, the
      Amiga's Save's) and Save As; Export Coordinates, the Amiga's Save
      and Save As (Export and Export As until 01.01.27) moved in; Plot,
      Print, About, Preferences, Quit. Paths: LX_PATH_... (menudefs.h)
   */
   LxMenuPathAdd("File","Save","View",NULL,NULL);
   LxMenuPathAdd(LX_PATH_VIEW,NULL,"Load",LxSessionLoad,NULL);
   LxMenuPathAdd(LX_PATH_VIEW,NULL,"Save",LxSessionSave,"s");
   LxMenuPathAdd(LX_PATH_VIEW,NULL,"Save As",LxSessionSaveAs,NULL);
   LxMenuPathAdd("File","Save","Export Coordinates",NULL,NULL);
   LxMenuPathMove("File/Save",LX_PATH_EXPORT,NULL);
   LxMenuPathMove("File/Save As",LX_PATH_EXPORT,NULL);
   /* File: MoG exports, User, Convert and Defaults hidden (28.12.26)  */
   hideFileItems();
   /* File > Plot is a requester (plot.c: PNG, PDF, PostScript and
      HPGL, the paper and pixels), not a sub-menu; File > Print (Ctrl+P)
      after it (28.12.26 By: CLAUDE)
   */
   LxMenuPathAdd("File","Paper","Print",LxPrintPlot,"p");
   /* The Macros menu, before Render (macros.c; 28.12.26 By: CLAUDE)
   */
   LxMacrosMenu();
   /* Ray Trace > Run CPK gone: its picture is made by Setup's Run and
      Save (qtree; raytrace.c). RunCPK() (rou1.c) is unused, to be
      purged (31.12.26 By: CLAUDE)
   */
   LxMenuPathRemove("Ray Trace/Run CPK");
   /* Colour: no pens, so no palette (Set, Save and Load Palette); the
      background's and labels' colours instead (src/mogli/colour.c)
   */
   lx_menu_remove(MENU_RENDER,"Set Palette");
   lx_menu_remove(MENU_RENDER,"Save Palette");
   lx_menu_remove(MENU_RENDER,"Load Palette");
   /* Render > Colour By > Chain: each chain a colour of its own; >
      Residue: each amino acid by its type; > Atom Type: by element; >
      Sequence: each chain blue to red, N- to C-terminus (colourseq.c;
      31.12.26 By: CLAUDE)
   */
   lx_menu_add(MENU_RENDER,"Read Colour File","Colour By",NULL);
   lx_submenu_add(MENU_RENDER,"Colour By",NULL,"Chain",
                  LxColourByChain);
   lx_submenu_add(MENU_RENDER,"Colour By",NULL,"Residue",
                  LxColourByResidue);
   lx_submenu_add(MENU_RENDER,"Colour By",NULL,"Atom Type",
                  LxColourByAtomType);
   lx_submenu_add(MENU_RENDER,"Colour By",NULL,"Sequence",
                  LxColourBySequence);
   /* Render > Read Colour File: none; Macros > Run reads a colour file
      (.col) as it did (ReadCol(), rou1.c, unused; 31.12.26 By: CLAUDE)
   */
   lx_menu_remove(MENU_RENDER,"Read Colour File");
   /* Display > Background Colour (Render's, and Set Colours'
      Background:, before 28.12.26 By: CLAUDE)
   */
   lx_menu_add(MENU_DISPLAY,"Depth Cue","Background Colour",
               LxBackgroundColour);
   /* Display > Labels > All residues: each amino acid's CA labelled
      with its residue (atomlabel.c; 28.12.26 By: CLAUDE)
   */
   lx_submenu_add(MENU_DISPLAY,"Labels","Off","All residues",
                  LxLabelResidues);
   /* Display > Labels > Style: the labels' colour, font and size
      (labelstyle.c; Render > Label Colour, then Display > Labels >
      Colour, before 28.12.26 By: CLAUDE)
   */
   lx_submenu_add(MENU_DISPLAY,"Labels",NULL,"Style",LxLabelStyle);
   /* Display > Recentre: on the centre of geometry, after Centre on
      atom (src/mogli/recentre.c)
   */
   lx_menu_add(MENU_DISPLAY,"Set View","Recentre",LxRecentre);
   /* Display > Reset View: the view as when the molecule was read,
      after Recentre (recentre.c; 29.12.26 By: CLAUDE)
   */
   lx_menu_add(MENU_DISPLAY,"Set View","Reset View",LxResetView);
   /* Display > Orientate: the CAs' longest principal axis along Y, the
      N-terminus at the top, the next along X (orientate.c; 31.12.26
      By: CLAUDE)
   */
   lx_menu_add(MENU_DISPLAY,"Set View","Orientate",LxOrientate);
   /* Display > Window > Results (Display > Popout Results before
      30.12.26): Calculate's results in a window of their own
      (mog_gtk.c's LxResult(); 29.12.26 By: CLAUDE); Display > Window >
      Sequence: the protein chains' sequences (sequence.c; 30.12.26
      By: CLAUDE). Each ticked while its window is open
   */
   lx_menu_add(MENU_DISPLAY,NULL,"Window",NULL);
   LxSubmenuAddTick(MENU_DISPLAY,"Window",NULL,"Results",
                    LxPopoutResults,LxResultsClose);
   LxSubmenuAddTick(MENU_DISPLAY,"Window",NULL,"Sequence",
                    LxSequenceWindow,LxSequenceClose);
   /* Display > Minimise Window (the Amiga's Screen To Back) hidden:
      ToBackScreen() (rou1.c) unused, to be purged; lines below Step
      Size and Set View (01.01.27 By: CLAUDE)
   */
   LxMenuPathRemove("Display/Minimise Window");
   LxMenuPathLine("Display","Step Size");
   LxMenuPathLine("Display","Set View");
   /* Render > Display As: Ball and Stick (a small sphere on each
      atom), CPK (van der Waals spheres) or Wireframe (bonds only),
      before Atom Selection (ballstick.c; Display before 28.12.26
      By: CLAUDE); Cartoon (the secondary structure: cartoon.c;
      31.12.26 By: CLAUDE)
   */
   lx_menu_add(MENU_RENDER,"Atom Selection","Display As",NULL);
   lx_submenu_add(MENU_RENDER,"Display As",NULL,"Ball and Stick",
                  LxBallAndStick);
   lx_submenu_add(MENU_RENDER,"Display As",NULL,"Spacefill",LxCPK);
   lx_submenu_add(MENU_RENDER,"Display As",NULL,"Wireframe",
                  LxWireframe);
   lx_submenu_add(MENU_RENDER,"Display As",NULL,"Cartoon",LxCartoon);
   /* Display As > Worms: the cartoon's coil alone (31.12.26
      By: CLAUDE)
   */
   lx_submenu_add(MENU_RENDER,"Display As",NULL,"Worms",LxWorms);
   /* Render > Style and Colours: a style, atoms shown and colour for
      chains, zones, residue types and atom types, first (after Display
      As until 01.01.27) (setstyle.c; Set Style 27.12.26, in Render
      28.12.26; Style and Colours 31.12.26, in place of Set Colours,
      hidden, and with its Ctrl+C, Ctrl+R since 01.01.27 By: CLAUDE)
   */
   LxMenuPathRemove("Render/Set Colours");
   LxMenuPathAdd("Render","Colour By","Style and Colours",
                 LxSetStyle,"r");
   /* Render > Surface: van der Waals, solvent accessible or Connolly,
      after Display As (surface.c; 29.12.26 By: CLAUDE)
   */
   lx_menu_add(MENU_RENDER,"Atom Selection","Surface",LxSurface);
   /* Render > Settings: the ball and stick sizes and the lighting,
      last, after Waters (after Surface until 01.01.27) (lighting.c;
      29.12.26 By: CLAUDE; was Spacefill Style)
   */
   lx_menu_add(MENU_RENDER,NULL,"Settings",LxRenderSettings);
   lx_show();
   return(0);
}

/************************************************************************/
/*>int Die(char *string)
   ---------------------
*//**

   \param[in]     string   The message
   \return                 Always 0

   Displays a failure message and calls QuitProgram() to exit.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Die(char *string)
{
   ReqMessage2(NULL,"Program initialisation fails.",string,0);

   QuitProgram(0);

   return(0);
}


/************************************************************************/
/*>int QuitProgram(APTR object)
   ----------------------------
*//**

   \param[in]     object   (APTR)1 from the window's close button (asks
                           first); else anything
   \return                 Always 0

   Frees memory and closes the display and libraries. If object is not
   NULL (i.e. this has come from the menu), displays an `Are You Sure?'
   requester.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int QuitProgram(APTR object)
{
   /* Linux: only the window's close button asks (object (APTR)1, from
      LxQuit()); File > Quit, or Ctrl-Q, quits at once
   */
   if(object == (APTR)1)
   {
      if(!ReqMessage(DWindow,"Quit-Are you sure?",1))
      {
         RefreshDisplay(0);
         return(0);
      }
   }

   /* Linux: no UserCleanup() (UserSource.c is no more)                */


   if(mol)           free(mol);
   if(fit_true)      free(fit_true);
   if(fit_disp)      free(fit_disp);

   exit(0);
   return(0);
}



/************************************************************************/
/*>int ReadDefaults(void)
   ----------------------
*//**

   \return                 Always 0

   This routine attempts to open a defaults file from the current
   directory. If not found, looks in S: and then gives up. (Linux: not
   S:, the preferences file first) If a file is opened, it calls the
   interpreter with the setup flag set and closes the file again.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  28.12.26 Linux: the preferences file first (File > Preferences;
            prefs.c), which mog.def can override (By: CLAUDE)
-  28.12.26 Linux: not S:mog.def: the preferences file is in its place
            (By: CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ReadDefaults(void)
{
   struct FileHandle *fh = NULL;

   LxReadPreferences();
   if((fh=(struct FileHandle *)Open("mog.def",MODE_OLDFILE)))
   {  /* Try this directory                                            */
      Interpret(fh,1);
   }

   if(fh) Close((BPTR)fh);

   return(0);
}

/************************************************************************
 ************************************************************************
 **                                                                    **
 **      Routines used only by the Demo version of the software        **
 **                                                                    **
 ************************************************************************
 ************************************************************************
*/
