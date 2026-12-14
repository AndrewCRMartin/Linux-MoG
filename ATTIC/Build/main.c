/***************************************************************************

   Program:    Build
   File:       main.c
   
   Version:    V1.0
   Date:       08.03.91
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

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/

#define MAIN 1

/* Amiga system includes */
#include <proto/graphics.h>

/* C includes */
#include <string.h>
#include <math.h>

/* External definitions, structures, etc. */
#include "includes.h"
#include "build.h"
#include "menudefs.h"
#include "protos.h"

/* The graphics for the pretend gadgets and logo */
// #include "gadget_graphics.h"
// #include "logo_graphics.h"


/**************************************************************************/
main()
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

   /* Set up the command parser */
//   for(j=0;j<MAXSTRPARAM;j++)
//   {
//      strparam[j] = (char *)malloc(SMALLBUFF * sizeof(char));
//      if(!strparam[j])
//      {
//         for(k=j-1;k>=0;k--) free(strparam[j]);
//         Die("allocating strings");
//      }
//   }

/***********************
>>>>>                                                             <<<<<
>>>>> Don't forget to alter NCOMM in mog.h when adding commands   <<<<<
>>>>>                                                             <<<<<
***********************/
//   MAKEKEY(keywords[0],"PEN",       NUMBER,4);
/***********************
>>>>>                                                             <<<<<
>>>>> Don't forget to alter NCOMM in mog.h when adding commands   <<<<<
>>>>>                                                             <<<<<
***********************/


   /* Open libraries */
   OpenLibraries();
   
   /* Read the defaults file */
//   ReadDefaults();
   
   /* Set up display */
   OpenDisplay();

   /* Check any menu items set by the command file */
//   if(showcoords)    Check(&MenuShowCoords);
//   if(DepthCueFlag)
//   {
//      Check(&MenuDepthCue);
//      SetDCColours(MyScreen);
//   }
//
//   if(!PSOverride)
//   {
//      /* Set default PS paper size to same aspect ratio as screen */
//      PSxpicsize = 6.0;
//      PSypicsize = 6.0 * ScrHeight / ScrWidth;
//   }


   ReadKnownGroups();


   /* Main program event loop */
   for(;;)
   {
      /* Wait for messages from either window */
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
      /* Handle messages from the display window */
      while (message = (struct IntuiMessage *)
         GetMsg(DWindow->UserPort))
      {
         MIClass   = message->Class;
         MICode    = message->Code;
         MIAddress = message->IAddress;
         mousex    = message->MouseX;
         mousey    = message->MouseY;
         

         ReplyMsg(message);

         switch (MIClass)
         {
            case MENUPICK:
               if ((MICode) != MENUNULL)
               {
                  HandleMenu(MICode);
               }
               break;

            case GADGETDOWN:
#ifdef DEBUG
               printf("Unexpected GADGETDOWN message in Display window!\n");
#endif
               break;

            case GADGETUP:
               HandleEvent(MIAddress);
               break;

            case MOUSEBUTTONS:
               if(MICode == SELECTDOWN) PickAtom(mousex,mousey);
               break;
               
            case CLOSEWINDOW:
               QuitProgram((APTR)1);
               break;

            default:
               printf("Unhandled IDCMP Message\n");
               break;
         }
      }
   }
}


/**************************************************************************/
HandleMenu(USHORT firstcode)
{
   struct MenuItem *item;
   USHORT nextcode = firstcode;
   while(nextcode != MENUNULL)
   {
      item = (struct MenuItem *)ItemAddress(&Menu1, (long)nextcode);
      HandleEvent((APTR)item);
      nextcode = item->NextSelect;
   }
   return(0);
}

/**************************************************************************/
OpenLibraries()
{
   if ((IntuitionBase=(struct IntuitionBase *)
               OpenLibrary("intuition.library",INTUITION_REV)) == NULL)
               Die("opening Intuition library");

   if ((GfxBase=(struct GfxBase *)
               OpenLibrary("graphics.library",GRAPHICS_REV)) == NULL)
               Die("opening Graphics library");

   AslBase=(struct Library *)OpenLibrary("asl.library",ASL_REV);
   /* We don't make any checks as AslBase isn't essential */

/*
   if ((DiskfontBase = (struct DiskfontBase *)
               OpenLibrary("diskfont.library",0)) == NULL)
               Die("opening DiskFont library");
*/
   return(0);
}


/**************************************************************************/
extern struct Gadget GadgetList1;
OpenDisplay()
{
   /************* Display Window *************/
   struct NewWindow NewWindowStructure1 = {
   	0,0,	/* window XY origin relative to TopLeft of screen */
   	320,200,	/* window width and height */
   	0,1,	/* detail and block pens */
   	CLOSEWINDOW+GADGETUP+GADGETDOWN+MOUSEBUTTONS+MENUPICK+REQCLEAR,	/* IDCMP flags */
   	WINDOWSIZING+WINDOWDRAG+WINDOWDEPTH+WINDOWCLOSE+ACTIVATE+NOCAREREFRESH+SMART_REFRESH,	/* other window flags */
   	&GadgetList1,	/* first gadget in gadget list */
   	NULL,	/* custom CHECKMARK imagery */
   	"Build. SciTech Software 1991",	/* window title */
   	NULL,	/* custom screen pointer */
   	NULL,	/* custom bitmap */
   	5,5,	/* minimum width and height */
   	-1,-1,	/* maximum width and height */
   	WBENCHSCREEN	/* destination screen type */
   };

   GetScreenSizes();

   NewWindowStructure1.Width  = ScreenWidth;
   NewWindowStructure1.Height = ScrHeight;

   if((DWindow = (struct Window *)OpenWindow(&NewWindowStructure1))==NULL)
   {
      Die("opening display window\n");
   }
   
   rp = (struct RastPort *)DWindow->RPort;

   SetMenuStrip(DWindow, &Menu1);
   SetDrMd(rp, JAM1);

   return(0);
}

/**************************************************************************/
Die(string)
char *string;
{
   printf("Program initialisation fails. Error in %s\n",string);

   QuitProgram(0);

   return(0);
}


/**************************************************************************/
QuitProgram(object)
APTR object;
{
   if(object)
   {
      if(!ReqMessage(DWindow,"Quit-Are you sure?",1))
      {
         return(0);
      }
   }
   if(DWindow) 
   {
      ClearMenuStrip(DWindow);
      CloseWindow(DWindow);
   }

   if(IntuitionBase) CloseLibrary(IntuitionBase);
   if(GfxBase)       CloseLibrary(GfxBase);
   if(AslBase)       CloseLibrary(AslBase);

   exit(0);
   return(0);
}



/**************************************************************************/
/*
   This routine gets the screen sizes from the WB and sets up to use
   the same size.
*/
GetScreenSizes()
{
   struct Screen ScreenBuffer;
   
   GetScreenData(&ScreenBuffer,sizeof(struct Screen), WBENCHSCREEN, NULL);

   /* Get the height of the WB screen */
   ScrHeight      = ScreenBuffer.Height;
   HalfScrHeight  = ScrHeight/2.0;
   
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

///**************************************************************************/
///*
//   This routine attempts to open a defaults file from the current
//   directory. If not found, looks in S: and then gives up.
//   If a file is opened, it calls the interpreter with the setup flag set.
//*/
//ReadDefaults()
//{
//   struct FileHandle *fh = NULL;
//
//   if(fh=(struct FileHandle *)Open("mog.def",MODE_OLDFILE))
//   {  /* Try this directory */
//      Interpret(fh,1);
//   }
//   else if(fh=(struct FileHandle *)Open("s:mog.def",MODE_OLDFILE))
//   {  /* Look in S: */
//      Interpret(fh,1);
//   }
//
//   if(fh) Close(fh);
//
//   return(0);
//}
/**************************************************************************/
PickAtom(x,y)
int x,y;
{
   return(0);
}
