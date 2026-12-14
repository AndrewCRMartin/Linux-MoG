/***************************************************************************

   Program:    UnConvert
   File:       main.c
   
   Version:    V1.0
   Date:       22.09.91
   Function:   Main definitions and control loop
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============
   UnConvert is a conversion utility for creating PDB and CSSR files from
   .MOG files.

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/

#define MAIN 1

/* Amiga system includes */
#include "includes.h"
#include <proto/graphics.h>
#include <intuition/intuitionbase.h>

/* C includes */
#include <string.h>
#include <math.h>

/* External gadget structures */
extern struct Gadget Select;
extern struct Gadget CSSR;
extern struct Gadget PDB;
extern struct Gadget OK;
extern struct Gadget CONVERT;
extern struct Gadget CANCEL;

/* Other interface externs */
extern struct IntuiText IText7;
extern UBYTE FileNameSIBuff[160];

#ifdef __linux__

/**************************************************************************/
/* GTK: the window is a dialog. Convert converts and stays; OK converts
   too if anything has changed since (or a file was named on the command
   line), then quits; Cancel quits.
*/
static int LxConvertWindow(void)
{
   static const char *const types[2] = {"PDB","CSSR"};
   static const int         typev[2] = {TYPE_PDB,TYPE_CSSR};
   LxDialog *d;
   char     last[160];
   int      lasttype = filetype;

   strcpy(last,(char *)FileNameSIBuff);
   d = lx_dialog_new("PDB/CSSR File Creation Utility. V1.0",
                     "Convert a MoG file into a PDB or CSSR file.");
   lx_dialog_file(d,"File:",FileNameSIBuff,160,"File to Convert");
   lx_dialog_choice(d,"Create File Type:",&filetype,2,types,typev);
   for(;;)
   {
      switch(lx_dialog_run(d,"_OK","C_onvert"))
      {
      case LX_APPLY:
         GadgetCONVERT((APTR)&CONVERT);
         strcpy(last,(char *)FileNameSIBuff);
         lasttype = filetype;
         break;
      case LX_OK:
         if(strcmp(last,(char *)FileNameSIBuff) || lasttype != filetype)
            do_convert = 1;
         GadgetOK((APTR)&OK);
         break;
      default:
         GadgetCANCEL((APTR)&CANCEL);
         break;
      }
   }
   return(0);
}
#endif
/**************************************************************************/
/* Main routine
*/
main(int argc,
     char **argv)
{
   int mousex,
       mousey,
       quiet_mode = FALSE;

   /* Variables for IDCMP handling */
   struct   IntuiMessage *message;
   ULONG    Signals;
   ULONG    MIClass;
   USHORT   MICode;
   APTR     MIAddress;

   /* Open libraries */
   OpenLibraries();
   
   if(argc) 
   {
      argc--;
      argv++;
   }
   do_convert = 0;
   
   /* Process any command line arguments */
   while(argc)
   {
      if(argv[0][0] == '-')
      {
         /* It's a switch */
         switch(argv[0][1])
         {
         case 'q': case 'Q':  /* Quiet, no interface mode         */
            quiet_mode = TRUE;
            break;
         case 'p': case 'P':  /* Convert to PDB                   */
            filetype = TYPE_PDB;
            break;
         case 's': case 'S':  /* Convert to CSSR                  */
            filetype = TYPE_CSSR;
            break;
         default:
            break;            /* Ignore anything else             */
         }
      }
      else
      {
         /* The filename was given so copy it. We only copy the first filename
            given as a second (dummy) filename might be given for the output
         */
         if(!do_convert) strcpy(FileNameSIBuff,argv[0]);
         do_convert = 1;
      }
      argc--;
      argv++;
   }

   if(quiet_mode)
   {
      if(do_convert)
      {
         GadgetCONVERT((APTR)1);
      }
   }
   else
   {
      /* Open the display */
      OpenDisplay();
   
      /* Main program event loop */
#ifdef __linux__
      LxConvertWindow();
#else
      for(;;)
      {
         /* Wait for messages from either window */
         Signals = Wait(1<<Window->UserPort->mp_SigBit);
         /* Handle messages from the display window */
         while (message = (struct IntuiMessage *)
            GetMsg(Window->UserPort))
         {
            MIClass   = message->Class;
            MICode    = message->Code;
            MIAddress = message->IAddress;
            mousex    = message->MouseX;
            mousey    = message->MouseY;
            
   
            ReplyMsg(message);
   
            switch (MIClass)
            {
               case GADGETDOWN:
                  break;
   
               case GADGETUP:
                  HandleGadget(MIAddress);
                  break;
   
               default:
                  break;
            }
         }
      }
#endif
   }
   return(0);
}
   
/**************************************************************************/
/* Open the Amiga libraries
*/
OpenLibraries()
{
#ifdef __linux__
   /* The GTK version uses no Amiga libraries */
   return(0);
#endif
   if ((IntuitionBase=(struct IntuitionBase *)
               OpenLibrary("intuition.library",INTUITION_REV)) == NULL)
               Die("Unable to open Intuition library");

   if ((GfxBase=(struct GfxBase *)
               OpenLibrary("graphics.library",GRAPHICS_REV)) == NULL)
               Die("Unable to open Graphics library");

   AslBase=(struct Library *)OpenLibrary("asl.library",ASL_REV);
   /* We don't make any checks as AslBase isn't essential */

   return(0);
}


/**************************************************************************/
/* Open up the display putting the window on the MoG screen if we're running
   V2.0 and the screen's available.
*/
struct Screen *MoGScreen = NULL;
#ifdef __linux__

/* GTK: just open the display; LxConvertWindow() is the window */
OpenDisplay()
{
   lx_set_program("unconvert");
   lx_init();
   Window = lx_window();
   return(0);
}
#else

OpenDisplay()
{

   struct NewWindow NewWindowStructure1 = {
	   0,0,	/* window XY origin relative to TopLeft of screen */
   	370,150,	/* window width and height */
	   0,1,	/* detail and block pens */
   	REQCLEAR+GADGETUP+GADGETDOWN,	/* IDCMP flags */
	   WINDOWDRAG+ACTIVATE+NOCAREREFRESH,	/* other window flags */
   	&OK,	/* first gadget in gadget list */
	   NULL,	/* custom CHECKMARK imagery */
   	"PDB/CSSR File Creation Utility. V1.0",	/* window title */
	   NULL,	/* custom screen pointer */
   	NULL,	/* custom bitmap */
	   5,5,	/* minimum width and height */
   	-1,-1,	/* maximum width and height */
	   WBENCHSCREEN	/* destination screen type */
   };


   /* If we're V2.0 or above we can try to open on the MoG public screen */
   if(IntuitionBase->LibNode.lib_Version >= 36)
   {
      /* See if we can get the MoG screen */
      MoGScreen = LockPubScreen("MoGScreen");
   
      /* If so, modify the NewWindow structure to point to this screen */
      if(MoGScreen)
      {
         NewWindowStructure1.Screen = MoGScreen;
         NewWindowStructure1.Type   = PUBLICSCREEN;
      }
   }

   if((Window = (struct Window *)OpenWindow(&NewWindowStructure1))==NULL)
   {
      Die("Unable to open window\n");
   }

   /* Make the gadgets 3D, using the default pens if we're on the WB */
   if(MoGScreen)
      Make3D(Window,0,1,15,14);
   else
      Make3D(Window,0,0,0,0);
   
   ClearPointerV2(Window);
   
   if(MoGScreen)
      UnlockPubScreen(NULL,MoGScreen);
   else
      WBenchToFront();  /* We haven't opened on the MoG screen, so put WB to front */
   
   rp1 = Window->RPort;

   SetDrMd(rp1, JAM1);

   PrintIText(rp1,&IText7,0,0);

   /* Set the gadgets for mutual exclude */
   ClearTypes();
   switch(filetype)
   {
   case TYPE_PDB:
      Highlight(&PDB);
      break;
   case TYPE_CSSR:
      Highlight(&CSSR);
      break;
   default:
      break;
   }
   
   RefreshGadgets(&OK,Window,NULL);

   return(0);
}
#endif

/**************************************************************************/
/* Unhighlight all file types
*/
ClearTypes()
{
   Unhighlight(&PDB);
   Unhighlight(&CSSR);   

   return(0);
}

/**************************************************************************/
/* Exit from the program after issuing an error message requester

   Input:   char     *string     Error message
*/
Die(string)
char *string;
{

   /* Doesn't matter if Window is null: will go to Workbench */
   ReqMessage(Window,string,0);

   QuitProgram(0);

   return(0);
}


/**************************************************************************/
/* Exit the program, cleaning up properly first

   Input:   APTR  object      Ignored!
*/
void QuitProgram(object)
APTR object;
{
#ifndef __linux__
   if(Window)        CloseWindow(Window);
#endif
   
   /* If we didn't get the MoG screen we can put the WorkBench to the back again */
   if(!MoGScreen)    WBenchToBack();

   if(IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
   if(GfxBase)       CloseLibrary((struct Library *)GfxBase);
   if(AslBase)       CloseLibrary((struct Library *)AslBase);

   exit(0);
}

/**************************************************************************/
/* Handle gadgets calling appropriate routine depending on address passed.

   Input:   APTR  object      Address of gadget selected.
*/
HandleGadget(object)
APTR object;
{
   if (object == (APTR)&PDB)     { TypePDB(object);         return(0); }
   if (object == (APTR)&CSSR)    { TypeCSSR(object);        return(0); }
   if (object == (APTR)&Select)  { ChooseFile(object);      return(0); }
   if (object == (APTR)&OK)      { GadgetOK(object);        return(0); }
   if (object == (APTR)&CONVERT) { GadgetCONVERT(object);   return(0); }
   if (object == (APTR)&CANCEL)  { GadgetCANCEL(object);    return(0); }

   return(0);
}   

