/****************************************************************************

   Program:    MoG
   File:       main.c
   
   Version:    V1.4
   Date:       08.02.91
   Function:   Main definitions and control loop
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
*****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   V1.0  25.09.91 First full working version
   V1.1  22.01.92 Added non-interlaced display mode
   V1.2  06.03.92 Changed control window to SMART_REFRESH
                  Added keyword for MAXBOND
   V1.3  06.04.92 Under V2.0 now sets colours for AmigaDOS 3D effect.
   V1.4  13.07.93 Compiles cleanly under SAS/C V6.3

****************************************************************************/
/* This is used to define externals
*/
#define MAIN 1

/***************************************************************************/
/* C includes
*/
#ifdef FPU
#include <m68881.h>
#endif
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

/***************************************************************************/
/* Amiga system includes
*/
#include "includes.h"

/***************************************************************************/
/* External definitions, structures, etc.
*/
#include "mog.h"
#include "menudefs.h"

#include "MyLib:AmigaSupp.h"

#include "protos.h"

/***************************************************************************/
/* The graphics for the pretend gadgets and logo
*/
#include "gadget_graphics.h"
#include "logo_graphics.h"

/***************************************************************************/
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
/***************************************************************************/
/* This puts borders around the control window gadgets so they can be seen
*/
#ifdef DEBUG
extern SHORT SpinBorderVectors1[];
#endif

/***************************************************************************/
/* The version string for use with the AmigaDOS VERSION command
*/
#ifdef DEMO_VERSION
   UBYTE *vers = "\0$VER: MoG 1.08Demo  SciTech Software 1991-1993";
#else
#ifdef FPU
   UBYTE *vers = "\0$VER: MoG 1.08CoPro  SciTech Software 1991-1993";
#else
   UBYTE *vers = "\0$VER: MoG 1.08  SciTech Software 1991-1993";
#endif
#endif

/***************************************************************************/
/* Prototypes for functions used only in demo version
*/
#ifdef DEMO_VERSION
int Choose(void);
int LoadDemoStruc(char *filename, int atoms, REAL firstx, REAL firsty,
                  REAL firstz, REAL thrntx, REAL thrnty, REAL thrntz);
#endif

/***************************************************************************/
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
#ifdef __linux__
/* GTK: what the main window's menus, buttons and display call */
#include "atomsel.h"                     /* linux/mog */
#include "pdfplot.h"                     /* linux/mog */
void HandleEvent(APTR object);           /* interface.c */
int OpenFile(APTR object);               /* rou1.c */
int Save(APTR object);
int SaveAs(APTR object);
int ImportStructure(int type);
int ExportStructure(int type, int ask);

/* GTK: Project > Open, Save and Save As are sub-menus of MoG File (as
   they were), PDB File and CSSR File. The conversions are Convert's and
   UnConvert's (linux/convert).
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

/* Give Open, Save and Save As their sub-menus: an item's Amiga-key
   shortcut goes to its MoG File */
extern struct MenuItem MenuItem15, MenuItem16, MenuItem17, MenuItem18;
static void LxAddConvertMenus(void)
{
   struct MenuItem *it, *sub;
   /* Display > Atom Selection (linux/mog/atomsel.c) */
   lx_sel_menus(&Menu1);
   /* Calculate > Distance, Angle and Torsion: ticks (see LxMeasSet) */
   for(it = &MenuItem15; it && it != &MenuItem18; it = it->NextItem)
      it->Flags |= CHECKIT | MENUTOGGLE;
   for(it = Menu1.FirstItem; it; it = it->NextItem)
   {
      char *text = ((it->Flags & ITEMTEXT) && it->ItemFill)
                   ? ((struct IntuiText *)it->ItemFill)->IText : "";
      sub = !strcmp(text,"Open")    ? LxOpenSub   :
            !strcmp(text,"Save")    ? LxSaveSub   :
            !strcmp(text,"Save As") ? LxSaveAsSub : NULL;
      if(sub)
      {
         sub[0].Flags   |= it->Flags & COMMSEQ;
         sub[0].Command  = it->Command;
         it->SubItem     = sub;
         it->Flags      &= ~COMMSEQ;
         it->Command     = 0;
      }
   }
}
/* GTK: Calculate > Distance, Angle and Torsion are ticks, one at a time.
   While one is ticked, clicks in the display pick its atoms (2, 3 or 4);
   then the result is shown, and the next clicks start a new one, until
   the item is chosen again (or another of the three). The molecule can
   be turned and moved meanwhile. */
static struct MenuItem *LxMeasItem[3] = {&MenuItem15,&MenuItem16,&MenuItem17};
static const char      *LxMeasName[3] = {"Distance","Angle","Torsion"};
static int LxMeasure = 0,        /* atoms a measurement takes; 0: off    */
           LxMeasN   = 0,        /* how many picked so far               */
           LxMeasAtom[4];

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
   sprintf(buffer,"%s: click on %d %satom%s (Calculate > %s again to stop)",
           LxMeasName[LxMeasure-2], left, LxMeasN ? "more " : "",
           left > 1 ? "s" : "", LxMeasName[LxMeasure-2]);
   lx_status(buffer);
}

static void LxMeasSet(int n)      /* n atoms: 2, 3 or 4; 0 for none   */
{
   int i;
   LxMeasure = n;
   LxMeasN   = 0;
   for(i=0; i<3; i++) lx_check(LxMeasItem[i], n == i+2);
   LxMeasPrompt();
}

static void LxMeasPick(int mousex, int mousey)
{
   char buffer[SMALLBUFF];
   REAL value;
   ENTRY *a[4];
   int  j, k;

   for(j=0; j<NAtom; j++)          /* the atom clicked, as PickAtom()  */
      if(!LX_HIDE(j) &&(mol[j].dispx > mousex-6) && (mol[j].dispx < mousex+6) &&
         (mol[j].dispy > mousey-6) && (mol[j].dispy < mousey+6))
         break;
   if(j == NAtom) return;
   for(k=0; k<LxMeasN; k++)        /* each atom once in a measurement  */
      if(LxMeasAtom[k] == j) return;
   mol[j].label = 1;
   RefreshDisplay(0);
   LxMeasAtom[LxMeasN++] = j;
   if(LxMeasN == LxMeasure)
   {
      for(k=0; k<LxMeasure; k++) a[k] = &mol[LxMeasAtom[k]];
      if(LxMeasure == 2)
      {
         value = sqrt((a[0]->truex-a[1]->truex)*(a[0]->truex-a[1]->truex) +
                      (a[0]->truey-a[1]->truey)*(a[0]->truey-a[1]->truey) +
                      (a[0]->truez-a[1]->truez)*(a[0]->truez-a[1]->truez));
      }
      else if(LxMeasure == 3)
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
      LxMeasN = 0;
      sprintf(buffer,"%s = %7.3lf",LxMeasName[LxMeasure-2],value);
      ReqMessage(DWindow,buffer,0);
      RefreshDisplay(0);
   }
   LxMeasPrompt();
}

static void LxMenuItem(void *item);
static void LxMenu(void *item)
{
   int i;
   LxGLBake();               /* OpenGL: the atoms given the view first */
   for(i=0; i<3; i++)
   {
      if(item == (void *)LxMeasItem[i])
      {
         LxMeasSet((LxMeasItem[i]->Flags & CHECKED) ? i+2 : 0);
         return;
      }
   }
   if(!lx_sel_menu(item)) LxMenuItem(item);
   /* anything else (a new molecule, say) starts the measurement again */
   if(LxMeasure)
   {
      LxMeasN = 0;
      LxMeasPrompt();
   }
}
static void LxMenuItem(void *item)
{
   if(item == (void *)&LxOpenSub[0])   { OpenFile((APTR)item);    return; }
   if(item == (void *)&LxOpenSub[1])   { ImportStructure(0);      return; }
   if(item == (void *)&LxOpenSub[2])   { ImportStructure(1);      return; }
   if(item == (void *)&LxSaveSub[0])   { Save((APTR)item);        return; }
   if(item == (void *)&LxSaveSub[1])   { ExportStructure(0,FALSE); return; }
   if(item == (void *)&LxSaveSub[2])   { ExportStructure(1,FALSE); return; }
   if(item == (void *)&LxSaveAsSub[0]) { SaveAs((APTR)item);      return; }
   if(item == (void *)&LxSaveAsSub[1]) { ExportStructure(0,TRUE);  return; }
   if(item == (void *)&LxSaveAsSub[2]) { ExportStructure(1,TRUE);  return; }
   HandleEvent((APTR)item);
}
/* The panel's Torsion buttons: spin the torsion group about its bond,
   a step at a time while held, as the Amiga's Z buttons did in Torsion
   mode (rou3.c's DoZTrans1()); greyed out, and doing nothing, except
   in Torsion mode. Steps of LX_TOR_STEP degrees (not Set Step's
   rotation), LX_TOR_SLOW a second, then, held LX_TOR_HOLD seconds,
   LX_TOR_FAST a second (steps at 0, 0.5, ... 2 seconds, then every
   0.1), and, held LX_TOR_HOLD2 seconds, LX_TOR_BIG steps at a time */
#define LX_TOR_STEP  1.0
#define LX_TOR_SLOW  2
#define LX_TOR_FAST  10
#define LX_TOR_HOLD  2.0
#define LX_TOR_HOLD2 10.0
#define LX_TOR_BIG   20
static struct Gadget LxTorMinusGadget, LxTorPlusGadget;
static void LxTorsion(int dir)
{
   int    count = 0,                   /* steps of LX_TOR_STEP, in all */
          fast  = FALSE;
   REAL   step  = rotstep;
   double start = lx_seconds(), held = 0.0;
   if(!DoTorsion) return;
   rotstep = LX_TOR_STEP;              /* SpinTor()'s and SpinTorTrue()'s */
   lx_frame_rate(LX_TOR_SLOW);
   do                                  /* until the button is let go */
   {
      /* the time held, as each step is taken */
      int n = (held >= LX_TOR_HOLD2) ? LX_TOR_BIG : 1;
      SpinTor(dir * n);
      Display(0);
      count += n;
      /* each poll waits for the next frame: LX_TOR_HOLD seconds of them
         at LX_TOR_SLOW (from the first step), then faster */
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
void LxTorsionButtons(void)
{
   static int was = FALSE;
   lx_panel_sensitive(&LxTorMinusGadget, DoTorsion);
   lx_panel_sensitive(&LxTorPlusGadget,  DoTorsion);
   /* out of Torsion mode: its angle (rou2b.c's ShowTorAngle()) goes
      from the status bar */
   if(was && !DoTorsion) lx_status(NULL);
   was = DoTorsion;
}
static void LxGadget(void *gadget)
{
   LxGLBake();               /* OpenGL: the atoms given the view first */
   if(gadget == (void *)&LxTorMinusGadget) { LxTorsion(-1); return; }
   if(gadget == (void *)&LxTorPlusGadget)  { LxTorsion(1);  return; }
   HandleGadget((APTR)gadget);
}
static void LxPick(int x, int y)
{
   LxGLBake();               /* OpenGL: the atoms given the view first */
   if(LxMeasure) LxMeasPick(x,y);
   else          PickAtom(x,y);
}
/* GTK: dragging in the display turns, moves or zooms the molecule (the
   group in Move Group mode; the whole molecule in Torsion mode, whose
   panel buttons spin the torsion) as the buttons do, by as much as the mouse has moved:
   LX_DEG_PIXEL degrees, the display's own scale, or LX_ZOOM_PIXEL a
   pixel. The buttons' step sizes are kept. +z is towards the viewer. */
#define LX_DEG_PIXEL  0.5
#define LX_ZOOM_PIXEL 0.01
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
                                          OpenGL, the zoom so far too) */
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

static void LxQuit(void)
{
   QuitProgram((APTR)1);
}
/* The display has been resized: draw the molecule again, centred */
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

#endif
#ifdef __linux__
/* GTK: mog [FILE]: FILE (.mog, .pdb, .ent or .cssr) is read at the start */
int LxLoadFile(char *file);
static char *LxStartFile = NULL;
static void LxArgs(int argc, char **argv)
{
   char *me = strrchr(argv[0],'/') ? strrchr(argv[0],'/') + 1 : argv[0];
   int  i;
   for(i = 1; i < argc; i++)
   {
      if(!strcmp(argv[i],"-h") || !strcmp(argv[i],"--help"))
      {
         printf("Usage: %s [FILE]\n"
                "MoG, molecular graphics. FILE, if given, is read at the "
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
main(int argc, char **argv)
#else
main(void)
#endif
{
   int mousex,
       mousey;

   /* Variables for IDCMP handling */
   struct   IntuiMessage *message;
   ULONG    Signals;
   ULONG    MIClass;
   USHORT   MICode;
   APTR     MIAddress;

   /* Set up variables */
   strcpy(ConvertCommand,"mog:convert");
   rotstep = 15.0;
   sinxrot = sinyrot = sinzrot = sin(rotstep * PI / 180.0);
   cosxrot = cosyrot = coszrot = cos(rotstep * PI / 180.0);
   magstep = 1.1;
   transstep = 1.0;
   strcpy(labelfont,"Times-Roman");
   labelsize = 8;
#ifdef __linux__

   LxArgs(argc,argv);
   lx_init();
   lx_set_handlers(LxMenu, LxGadget, LxPick, LxResized, LxQuit);
   lx_set_drag(LxDrag);
#endif

   /* Setup the command parser */
   SetupParser();

   /* Open libraries */
   OpenLibraries();
   
   /* Read the defaults file */
   ReadDefaults();
   
   /* Set up display */
   OpenDisplay();

   /* Check any menu items set by the command file */
   if(showcoords)    Check(&MenuShowCoords);
   if(DepthCueFlag)
   {
      Check(&MenuDepthCue);
      SetDCColours(MyScreen);
   }

   if(!PSOverride)
   {
      /* Set default PS paper size to same aspect ratio as screen */
      PSxpicsize = 6.0;
      PSypicsize = 6.0 * ScrHeight / ScrWidth;
   }


#ifdef DEMO_VERSION
   
   /* Load up one of the two demo structures at random */
   if(Choose())
   {
      LoadDemoStruc("mogdemo:demostruc1.mog", 45, (REAL)0.492,
                                                  (REAL)-0.161,
                                                  (REAL)-0.561,
                                                  (REAL)2.216,
                                                  (REAL)1.079,
                                                  (REAL)2.846);
   }
   else
   {
      LoadDemoStruc("mogdemo:demostruc2.mog",103, (REAL)8.881,
                                                  (REAL)3.075,
                                                  (REAL)14.358,
                                                  (REAL)3.995,
                                                  (REAL)2.354,
                                                  (REAL)13.478);
   }

   /* Disable certain menuitems */
   OffMenu(DWindow,MenuNumOpen);
   OffMenu(DWindow,MenuNumAddFrag);
   OffMenu(DWindow,MenuNumSave);
   OffMenu(DWindow,MenuNumSaveAs);
   OffMenu(DWindow,MenuNumSetConvert);
   OffMenu(DWindow,MenuNumConvert);
   OffMenu(DWindow,MenuNumRunCPK);

#endif
   
   /* Call a routine to perform any user specific initialisation */
   UserInit();


#ifdef __linux__
   /* The file given on the command line. Busy, as a menu's Open is:
      reading it lets GTK run (the busy pointer), and a resize then must
      not redraw while Display > Atom Selection's versions are half read
   */
   if(LxStartFile)
   {
      lx_busy(TRUE);
      LxLoadFile(LxStartFile);
      lx_busy(FALSE);
   }

   /* GTK runs the window: menus, buttons and clicks call LxMenu() etc. */
   lx_main();
#else
   /* Main program event loop */
   for(;;)
   {
      /* Wait for messages from either window */
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit|1<<CWindow->UserPort->mp_SigBit);
      /* Handle messages from the display window */
      while (message = (struct IntuiMessage *)
         GetMsg(DWindow->UserPort))
      {
         MIClass   = message->Class;
         MICode    = message->Code;
         MIAddress = message->IAddress;
         mousex    = message->MouseX;
         mousey    = message->MouseY;
         

         ReplyMsg((struct Message *)message);

         switch (MIClass)
         {
            case MENUPICK:
               if ((MICode) != MENUNULL)
               {
                  HandleMenu(MICode, &Menu1);
               }
               break;

            case GADGETDOWN:
               break;

            case GADGETUP:
               break;

            case MOUSEBUTTONS:
               if(MICode == SELECTDOWN) PickAtom(mousex,mousey);
               break;

            default:
               break;
         }
      }
      /* Handle messages from the control window */
      while (message = (struct IntuiMessage *)
         GetMsg(CWindow->UserPort))
      {
         MIClass   = message->Class;
         MICode    = message->Code;
         MIAddress = message->IAddress;
         mousex    = message->MouseX;
         mousey    = message->MouseY;
         

         ReplyMsg((struct Message *)message);

         switch (MIClass)
         {
            case GADGETDOWN:
               HandleGadget(MIAddress);
               break;

            case GADGETUP:
#ifdef DEBUG
               printf("Unexpected GADGETUP message in Control window!\n");
#endif
               break;

            case ACTIVEWINDOW:
               /* We're interested in getting these as they indicate the user
                  has clicked in this window, but we don't need to do anything
                  other than the done-anyway action of making the other window
                  active again.
               */
               break;

            default:
#ifdef DEBUG
               printf("Unhandled IDCMP Message\n");
#endif
               break;
         }
         ActivateWindow(DWindow);         
      }
   }
#endif
}



/**************************************************************************/
/* Default palette array
*/
USHORT Palette[] = {
	0x0000,	            /* color #0    */
	0x0F90,	            /* color #1    */
	0x00F0,	            /* color #2    */
	0x000F,	            /* color #3    */
	0x0F00,	            /* color #4    */
	0x0F0F,	            /* color #5    */
	0x00FF,	            /* color #6    */
	0x0CCC,	            /* color #7    */
	0x0FF0,	            /* color #8    */
	0x00BA,	            /* color #9    */
	0x0B22,	            /* color #10   */
	0x00F7,	            /* color #11   */
	0x0D36,	            /* color #12   */
	0x03DF,	            /* color #13   */
	0x0999,	            /* color #14   */
	0x0FFF	            /* color #15   */
};

#include <intuition/intuitionbase.h>
#include <graphics/display.h>

#ifdef __linux__
/**************************************************************************/
/*>OpenDisplay(void)
   -----------------
   GTK: opens the main window, with the menus, the display (mog.def's
   DISPLAY size, else what makes the whole window 800 x 600; less if
   the whole window would not fit on the screen) and a panel
   of buttons in place of the control window. Hold a button down to keep
   rotating, moving or zooming.
*/
#define LX_MINUS "\xe2\x88\x92"
OpenDisplay(void)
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
      for(j=0; j<16; j++) Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);
   }

   LxAddConvertMenus();
   lx_open_display("MoG", ScrWidth, ScrHeight, &Menu1);
   LxGLStart();              /* OpenGL, if the display is (glview.c) */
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
   lx_panel_button("Torsion", &LxTorMinusGadget, NULL, LX_MINUS,
                   "Spin the torsion group (Modify > Torsion; hold to "
                   "keep turning)");
   lx_panel_button("Torsion", &LxTorPlusGadget, NULL, "+",
                   "Spin the torsion group (Modify > Torsion; hold to "
                   "keep turning)");
   LxTorsionButtons();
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
   lx_panel_logo(&logo_iff_data[0][0][0], logo_iff_width, logo_iff_height,
                 logo_iff_num_planes);

   /* Without DISPLAY in mog.def the whole window (the panel too) is
      800 x 600; either way, no bigger than the screen has room for */
   if(DispOverride) lx_fit_display(&ScrWidth,&ScrHeight);
   else             lx_window_size(800,600,&ScrWidth,&ScrHeight);
   ScreenWidth   = ScrWidth + 100;
   HalfScrWidth  = ScrWidth/2.0;
   HalfScrHeight = ScrHeight/2.0;
   /* Project > Preferences, before Quit */
   lx_menu_add(0,"Quit","Preferences",lx_preferences);
   /* Project > Plot > PDF, after PostScript (linux/mog/pdfplot.c) */
   lx_submenu_add(0,"Plot","HPGL","PDF",LxPDFPlot);
   /* Colour: no pens, so no palette (Set, Save and Load Palette); the
      background's and labels' colours instead (linux/mog/colour.c) */
   lx_menu_remove(4,"Set Palette");
   lx_menu_remove(4,"Save Palette");
   lx_menu_remove(4,"Load Palette");
   /* Colour > Colour By > Chain: each chain a colour of its own; >
      Residue: each amino acid by its type; > Atom Type: by element */
   lx_menu_add(4,"Read Colour File","Colour By",NULL);
   lx_submenu_add(4,"Colour By",NULL,"Chain",LxColourByChain);
   lx_submenu_add(4,"Colour By",NULL,"Residue",LxColourByResidue);
   lx_submenu_add(4,"Colour By",NULL,"Atom Type",LxColourByAtomType);
   lx_menu_add(4,NULL,"Background Colour",LxBackgroundColour);
   lx_menu_add(4,NULL,"Label Colour",LxLabelColour);
   /* Display > Recentre: on the centre of geometry, after Centre on
      atom (linux/mog/recentre.c) */
   lx_menu_add(1,"Atom Selection","Recentre",LxRecentre);
   lx_show();
   return(0);
}
#else
/**************************************************************************/
/*>OpenDisplay(void)
   -----------------
   Opens the Amiga screen and the 2 windows. Calls routines to initialise 
   the double buffered display.
   19.05.92 ANSIed and documented
*/
OpenDisplay(void)
{

   struct   NewWindow   NewWindowStructure1;
   struct   NewWindow   NewWindowStructure3;
   
   /************* Screen *************/
   struct NewScreen NewScreenStructure = {
   	0,0,	         /* screen XY origin relative to View      */
   	0,0,	         /* screen width and height                */
   	4,	            /* screen depth (number of bitplanes)     */
   	0,1,	         /* detail and block pens                  */
   	HIRES,         /* display modes for this screen          */
   	CUSTOMSCREEN,	/* screen type                            */
   	NULL,	         /* pointer to default screen font         */
   	NULL,	         /* screen title                           */
   	NULL,	         /* first in list of custom screen gadgets */
   	NULL	         /* pointer to custom BitMap structure     */
   };

   /* Added V1.1 */
   if(Lace) NewScreenStructure.ViewModes = INTERLACE | HIRES;


   /* Note with a full-overscan window this c. halves rotation speed! */

   if(!DispOverride) GetScreenSizes();

   NewScreenStructure.Width  = ScreenWidth;
   NewScreenStructure.Height = ScrHeight;

   /* Open as a public screen if this is V2.0 or above */
   if(IntuitionBase->LibNode.lib_Version >= 36)
   {
      UWORD PenArray[] = {0,  /* DETAILPEN                              */
                          14, /* BLOCKPEN                               */
                          1,  /* TEXTPEN           Text on background   */
                          15, /* SHINEPEN          Top-left             */
                          14, /* SHADOWPEN         Bottom-right         */
                          1,  /* FILLPEN           Active window/gadget */
                          13, /* FILLTEXTPEN       Text over FILLPEN    */
                          0,  /* BACKGROUNDPEN     Always 0             */
                          13, /* HIGHLIGHTTEXTPEN  For colour-text      */
                          (USHORT)~0};

      if((MyScreen = (struct Screen *)OpenScreenTags(&NewScreenStructure,
                                                     SA_PubName,"MoGScreen",
                                                     SA_Pens,PenArray,
                                                     TAG_DONE))==NULL)
      {
         /* Try to open the screen as private */
         if((MyScreen = (struct Screen *)OpenScreen(&NewScreenStructure))==NULL)
         {
            Die("Unable to open screen");
         }
      }
      else
      {
         /* We managed to open a public type screen, so make it public */
         PubScreenStatus(MyScreen, 0L);
      }
   }
   else
   {
      if((MyScreen = (struct Screen *)OpenScreen(&NewScreenStructure))==NULL)
      {
         Die("Unable to open screen");
      }
   }
   
   LoadRGB4(&MyScreen->ViewPort,Palette,16);
   /* BUGFIX 16.12.26: Pen[] holds the pens' colours (Run CPK colours
      its spheres from it, Write Defaults and Save Palette write it, and
      depth cueing restores from it), but was only set by Set Palette,
      Depth Cue and PEN commands: until then, every pen was black. Set
      it from the palette now
   */
   {
      int j;
      for(j=0; j<16; j++) Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);
   }

   ShowTitle(MyScreen,FALSE);

   /************* Display Window *************/
   NewWindowStructure1.LeftEdge     = 0;
   NewWindowStructure1.TopEdge      = 0;
   NewWindowStructure1.Width        = ScrWidth;
   NewWindowStructure1.Height       = ScrHeight;
   NewWindowStructure1.DetailPen    = 0;
   NewWindowStructure1.BlockPen     = 1;
   NewWindowStructure1.Title        = NULL;
   NewWindowStructure1.IDCMPFlags   = MOUSEBUTTONS | MENUPICK | REQCLEAR | 
                                      GADGETUP     | GADGETDOWN;
   NewWindowStructure1.Flags        = SIMPLE_REFRESH | ACTIVATE | NOCAREREFRESH | 
                                      BORDERLESS+BACKDROP;
   NewWindowStructure1.FirstGadget  = NULL;
   NewWindowStructure1.CheckMark    = NULL;
   NewWindowStructure1.Screen       = MyScreen;
   NewWindowStructure1.BitMap       = NULL;
   NewWindowStructure1.MinWidth     = 5;
   NewWindowStructure1.MinHeight    = 5;
   NewWindowStructure1.MaxWidth     = (USHORT)-1;
   NewWindowStructure1.MaxHeight    = (USHORT)-1;
   NewWindowStructure1.Type         = CUSTOMSCREEN;
   
   /************* Control (gadgets) Window ***************/
   NewWindowStructure3.LeftEdge     = ScrWidth;
   NewWindowStructure3.TopEdge      = 0;
   NewWindowStructure3.Width        = ScreenWidth-ScrWidth;
   NewWindowStructure3.Height       = ScrHeight;
   NewWindowStructure3.DetailPen    = 0;
   NewWindowStructure3.BlockPen     = 1;
   NewWindowStructure3.Title        = NULL;
   NewWindowStructure3.IDCMPFlags   = ACTIVEWINDOW | GADGETUP | GADGETDOWN;
   NewWindowStructure3.Flags        = SMART_REFRESH | NOCAREREFRESH | 
                                      BORDERLESS | BACKDROP;
   NewWindowStructure3.FirstGadget  = &XRot1Gadget;
   NewWindowStructure3.CheckMark    = NULL;
   NewWindowStructure3.Screen       = MyScreen;
   NewWindowStructure3.BitMap       = NULL;
   NewWindowStructure3.MinWidth     = 5;
   NewWindowStructure3.MinHeight    = 5;
   NewWindowStructure3.MaxWidth     = (USHORT)-1;
   NewWindowStructure3.MaxHeight    = (USHORT)-1;
   NewWindowStructure3.Type         = CUSTOMSCREEN;

   if(!Lace)
   {
      /* Modify the gadget positions and sizes for non-interlaced version */
      ReduceGadget.TopEdge  = 172;
      ReduceGadget.Height   = 15;
      MagnifyGadget.TopEdge = 172;
      MagnifyGadget.Height  = 15;
      
      ZTrans2Gadget.TopEdge = 143;
      ZTrans2Gadget.Height  = 15;
      ZTrans1Gadget.TopEdge = 143;
      ZTrans1Gadget.Height  = 15;
      
      YTrans2Gadget.TopEdge = 121;
      YTrans2Gadget.Height  = 15;
      YTrans1Gadget.TopEdge = 121;
      YTrans1Gadget.Height  = 15;
      
      XTrans2Gadget.TopEdge = 99;
      XTrans2Gadget.Height  = 15;
      XTrans1Gadget.TopEdge = 99;
      XTrans1Gadget.Height  = 15;
      
      ZRot2Gadget.TopEdge   = 69;
      ZRot2Gadget.Height    = 15;
      ZRot1Gadget.TopEdge   = 69;
      ZRot1Gadget.Height    = 15;
      
      YRot2Gadget.TopEdge   = 46;
      YRot2Gadget.Height    = 15;
      YRot1Gadget.TopEdge   = 46;
      YRot1Gadget.Height    = 15;
      
      XRot2Gadget.TopEdge   = 24;
      XRot2Gadget.Height    = 15;
      XRot1Gadget.TopEdge   = 24;
      XRot1Gadget.Height    = 15;
      
#ifdef DEBUG
      SpinBorderVectors1[5] = SpinBorderVectors1[7] = 15;
#endif
   }


   if((DWindow = (struct Window *)OpenWindow(&NewWindowStructure1))==NULL)
   {
      Die("Unable to open display window");
   }
   if((CWindow = (struct Window *)OpenWindow(&NewWindowStructure3))==NULL)
   {
      Die("Unable to open control window");
   }
   
   
   rp1 = DWindow->RPort;
   rp2 = (struct RastPort *)InitDBuff(GfxBase,MyScreen,4,DWindow);
   if(!rp2)
   {
      ReqMessage(DWindow,"Unable to allocate double buffered screen",0);
      QuitProgram(0);
   }

   SetMenuStrip(DWindow, &Menu1);
   SetDrMd(rp1, JAM1);
   SetDrMd(rp2, JAM1);

   RemakeDisplay();

   DisplayGadgets();
   if(ScrHeight > 300) DisplayLogo();  /* Size check added V1.1 */

   RefreshGadgets(&XRot1Gadget,CWindow,NULL);
   
   /* Use our V2.0 style pointer in both windows */
   ClearPointerV2(DWindow);
   ClearPointerV2(CWindow);

   return(0);
}
#endif /* __linux__ */

/**************************************************************************/
/*>Die(char *string)
   -----------------
   Displays a failure message and calls QuitProgram() to exit.
   19.05.92 ANSIed and documented
*/
Die(char *string)
{
   ReqMessage2(NULL,"Program initialisation fails.",string,0);

   QuitProgram(0);

   return(0);
}


/**************************************************************************/
/*>QuitProgram(APTR object)
   ------------------------
   Frees memory and closes the display and libraries. If object is not
   NULL (i.e. this has come from the menu), displays an `Are You Sure?'
   requester.
   19.05.92 ANSIed and documented
*/
QuitProgram(APTR object)
{
#ifdef __linux__
   /* Linux: only the window's close button asks (object (APTR)1, from
      LxQuit()); Project > Quit, or Ctrl-Q, quits at once
   */
   if(object == (APTR)1)
#else
   if(object)
#endif
   {
      if(!ReqMessage(DWindow,"Quit-Are you sure?",1))
      {
         RefreshDisplay(0);
         return(0);
      }
   }

   UserCleanup();

#ifndef __linux__
   if(rp2) FreeDBuff(MyScreen,4,rp2);
   if(DWindow) 
   {
      ClearMenuStrip(DWindow);
      CloseWindow(DWindow);
   }
   if(CWindow)       CloseWindow(CWindow);

   if(MyScreen)      CloseScreen(MyScreen);

   if(IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
   if(GfxBase)       CloseLibrary((struct Library *)GfxBase);
   if(AslBase)       CloseLibrary((struct Library *)AslBase);
#endif

   if(mol)           free(mol);
   if(fit_true)      free(fit_true);
   if(fit_disp)      free(fit_disp);

   exit(0);
   return(0);
}


#ifndef __linux__
/**************************************************************************/
/*>DisplayGadgets(void)
   --------------------
   This routine displays the `gadgets' by creating a bitmap from the
   graphics data, then blitting this into both of the display bitmaps.
   19.05.92 ANSIed and documented
*/
DisplayGadgets(void)
{
   struct   BitMap gadgets_iff_bit;
   struct   BitMap *display_bitmap;
   int      i;

   if(Lace)
   {
/*** Set up the gadgets for interlaced modes ***/
      /* Set up our personal BitMap, allocate memory for it and fill it */
      InitBitMap(&gadgets_iff_bit,
                 (long)gadgets_iff_num_planes,
                 (long)gadgets_iff_width,
                 (long)gadgets_iff_height);

      for (i=0; i<gadgets_iff_num_planes; i++)
      {
         if (!(gadgets_iff_bit.Planes[i] = AllocRaster(gadgets_iff_width,
                                           gadgets_iff_height)))
            Die("in allocating raster for gadgets\n");
         
         movewords(&gadgets_iff_data[i][0][0],gadgets_iff_bit.Planes[i],
                   (long)gadgets_iff_words_per_plane);
      }

      /* Print our `gadgets' into the two rastport bitmaps by blitting it
         from our own bitmap
      */

      SetView1();
      display_bitmap = rp1->BitMap;
      BltBitMap(&gadgets_iff_bit,0L,0L,
                display_bitmap,(long)ScrWidth,(long)15,
                (long)gadgets_iff_width,(long)gadgets_iff_height,
                204L,255L,0L);

      SetView2();
      display_bitmap = rp2->BitMap;
      BltBitMap(&gadgets_iff_bit,0L,0L,
                display_bitmap,(long)ScrWidth,(long)15,
                (long)gadgets_iff_width,(long)gadgets_iff_height,
                204L,255L,0L);

      SwapView(MyScreen);     /* Swap the display buffers         */
      SetView1();
      SwapView(MyScreen);     /* Swap the display buffers         */

      /* Free up the raster */
      for (i=0; i<gadgets_iff_num_planes; i++)
      {
         FreeRaster(gadgets_iff_bit.Planes[i],
                    (long)gadgets_iff_width,
                    (long)gadgets_iff_height);
      }
   }
   else
   {
/*** Set up the gadgets for non-interlaced modes ***/
      /* Set up our personal BitMap, allocate memory for it and fill it */
      InitBitMap(&gadgets_iff_bit,
                 (long)nl_gadgets_iff_num_planes,
                 (long)nl_gadgets_iff_width,
                 (long)nl_gadgets_iff_height);

      for (i=0; i<nl_gadgets_iff_num_planes; i++)
      {
         if (!(gadgets_iff_bit.Planes[i] = AllocRaster(nl_gadgets_iff_width,
                                           nl_gadgets_iff_height)))
            Die("in allocating raster for gadgets\n");
         
         movewords(&nl_gadgets_iff_data[i][0][0],gadgets_iff_bit.Planes[i],
                   (long)nl_gadgets_iff_words_per_plane);
      }

      /* Print our `gadgets' into the two rastport bitmaps by blitting it
         from our own bitmap
      */

      SetView1();
      display_bitmap = rp1->BitMap;
      BltBitMap(&gadgets_iff_bit,0L,0L,
                display_bitmap,(long)ScrWidth+4,(long)15,
                (long)nl_gadgets_iff_width,(long)nl_gadgets_iff_height,
                204L,255L,0L);

      SetView2();
      display_bitmap = rp2->BitMap;
      BltBitMap(&gadgets_iff_bit,0L,0L,
                display_bitmap,(long)ScrWidth+4,(long)15,
                (long)nl_gadgets_iff_width,(long)nl_gadgets_iff_height,
                204L,255L,0L);

      SwapView(MyScreen);     /* Swap the display buffers         */
      SetView1();
      SwapView(MyScreen);     /* Swap the display buffers         */

      /* Free up the raster */
      for (i=0; i<nl_gadgets_iff_num_planes; i++)
      {
         FreeRaster(gadgets_iff_bit.Planes[i],
                    (long)nl_gadgets_iff_width,
                    (long)nl_gadgets_iff_height);
      }
   }
   
   return(0);
}

/**************************************************************************/
/*>DisplayLogo(void)
   -----------------
   This routine displays the MoG logo graphics
   19.05.92 ANSIed and documented
*/
DisplayLogo(void)
{
   struct   BitMap logo_iff_bit;
   struct   BitMap *display_bitmap;
   int      i;

   /* Set up our personal BitMap, allocate memory for it and fill it */

   InitBitMap(&logo_iff_bit,
              (long)logo_iff_num_planes,
              (long)logo_iff_width,
              (long)logo_iff_height);

   for (i=0; i<logo_iff_num_planes; i++)
   {
      if (!(logo_iff_bit.Planes[i] = AllocRaster(logo_iff_width,
                                        logo_iff_height)))
         Die("in allocating raster for logo\n");
         
      movewords(&logo_iff_data[i][0][0],logo_iff_bit.Planes[i],
                (long)logo_iff_words_per_plane);
   }

   /* Print our `logo' into the two rastport bitmaps by blitting it
      from our own bitmap
   */

   SetView1();
   display_bitmap = rp1->BitMap;
   BltBitMap(&logo_iff_bit,0L,0L,
             display_bitmap,(long)ScrWidth+7L,(long)(ScrHeight-logo_iff_height),
             (long)logo_iff_width,(long)logo_iff_height,
             204L,255L,0L);

   SetView2();
   display_bitmap = rp2->BitMap;
   BltBitMap(&logo_iff_bit,0L,0L,
             display_bitmap,(long)ScrWidth+7L,(long)(ScrHeight-logo_iff_height),
             (long)logo_iff_width,(long)logo_iff_height,
             204L,255L,0L);

   SwapView(MyScreen);     /* Swap the display buffers         */
   SetView1();
   SwapView(MyScreen);     /* Swap the display buffers         */

   /* Free up the raster */
   for (i=0; i<logo_iff_num_planes; i++)
   {
      FreeRaster(logo_iff_bit.Planes[i],
                 (long)logo_iff_width,
                 (long)logo_iff_height);
   }
   
   return(0);
}

/**************************************************************************/
/*>GetScreenSizes(void)
   --------------------
   This routine gets the screen sizes from the WB and sets up to use
   the same size. The global Lace flag will over-ride the Workbench's
   dimensions, doubling or halving the y-resolution as appropriate.
   19.05.92 ANSIed and documented
*/
GetScreenSizes(void)
{
   struct Screen ScreenBuffer;
   
   GetScreenData(&ScreenBuffer,sizeof(struct Screen), WBENCHSCREEN, NULL);

   /* Get the height of the WB screen */
   ScrHeight      = ScreenBuffer.Height;
   HalfScrHeight  = ScrHeight/2.0;

   if(Lace)
   {
      /* If it wasn't interlace, make it so */
      if(ScrHeight < 300)
      {
         ScrHeight      *= 2;
         HalfScrHeight  *= 2;
      }
   }
   else
   {
      /* If it was interlace, unintelace it */
      if(ScrHeight > 300)
      {
         ScrHeight      /= 2;
         HalfScrHeight  /= 2;
      }
   }
   
   /* Now get the width */
   ScreenWidth = ScreenBuffer.Width;
   if(ScreenWidth == 0)
   {
      /* We're using 1.3 */
      ScreenWidth = 640;
      ScrWidth    = 540;
      HalfScrWidth= 270;
   }
   else
   {
      /* We're using 2.0 */
      ScrWidth    = ScreenWidth - 100;
      HalfScrWidth= ScrWidth/2;
   }
   
   return(0);
}
#endif /* !__linux__ (DisplayGadgets, DisplayLogo, GetScreenSizes) */

/**************************************************************************/
/*>ReadDefaults(void)
   ------------------
   This routine attempts to open a defaults file from the current
   directory. If not found, looks in S: and then gives up.
   If a file is opened, it calls the interpreter with the setup flag set
   and closes the file again.
   19.05.92 ANSIed and documented
*/
ReadDefaults(void)
{
   struct FileHandle *fh = NULL;

   if(fh=(struct FileHandle *)Open("mog.def",MODE_OLDFILE))
   {  /* Try this directory */
      Interpret(fh,1);
   }
   else if(fh=(struct FileHandle *)Open("s:mog.def",MODE_OLDFILE))
   {  /* Look in S: */
      Interpret(fh,1);
   }

   if(fh) Close((BPTR)fh);

   return(0);
}

/**************************************************************************
 **************************************************************************
 **                                                                      **
 **      Routines used only by the Demo version of the software          **
 **                                                                      **
 **************************************************************************
 **************************************************************************/
#ifdef DEMO_VERSION
/**************************************************************************/
/*>Choose(void)
   ------------
   Get the user to select which demo structure to choose. Returns either
   0 or 1 depending on user's selection.
   19.05.92 ANSIed and documented
*/
Choose(void)
{
   struct IntuiText  IText,
                     OK,
                     CANCEL;
   int               plen;
   
   CreateIText(&IText,30,25,"Load which demo structure?");
   CreateIText(&OK,AUTOLEFTEDGE,AUTOTOPEDGE,"ORGANIC");
   CreateIText(&CANCEL,AUTOLEFTEDGE,AUTOTOPEDGE,"PROTEIN");
   plen = 8*26;
   
   return((int)STSAutoRequest(DWindow,&IText,&OK,&CANCEL,NULL,NULL,plen+64,100));
}

/**************************************************************************/
/*>LoadDemoStruc(char *filename, int atoms, REAL firstx, REAL firsty,
                 REAL firstz, REAL thrntx, REAL thrnty, REAL thrntz)
   ---------------------------------------------------------------------
   Load one fo the two demo structures. Checks the number of atoms and 
   two of the coordinates to check the correct structure has been loaded.
   19.05.92 ANSIed and documented
*/
LoadDemoStruc(char *filename,
              int  atoms,
              REAL firstx,
              REAL firsty,
              REAL firstz,
              REAL thrntx,
              REAL thrnty,
              REAL thrntz)
{
   static struct FileHandle *fh;
   
   fh = (struct FileHandle *)Open(filename,MODE_OLDFILE);

   if(fh==NULL)
   {
      ReqMessage(DWindow,"Unable to open file",0);
      RefreshDisplay(0);
   }
   else
   {
      ReadCoord(fh,0);

      if((NAtom == atoms) &&
         (mol[0].truex  > firstx-0.01) &&
         (mol[0].truex  < firstx+0.01) &&
         (mol[0].truey  > firsty-0.01) &&
         (mol[0].truey  < firsty+0.01) &&
         (mol[0].truez  > firstz-0.01) &&
         (mol[0].truez  < firstz+0.01) &&
         (mol[12].truex > thrntx-0.01) &&
         (mol[12].truex < thrntx+0.01) &&
         (mol[12].truey > thrnty-0.01) &&
         (mol[12].truey < thrnty+0.01) &&
         (mol[12].truez > thrntz-0.01) &&
         (mol[12].truez < thrntz+0.01))
      {
         DoInitialScaling();
         Display(1);

         EndDisplay();
         if(fit_true) free(fit_true);
         if(fit_disp) free(fit_disp);
         fit_true = (COOR *)malloc(NAtom * sizeof(COOR));
         fit_disp = (COOR *)malloc(NAtom * sizeof(COOR));
      }
      else
      {
         ReqMessage(DWindow,"No atoms read.",0);
      }
      Close((BPTR)fh);
      fh = NULL;
   }

   return(0);
}

#endif /* DEMO_VERSION */
