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
extern UBYTE FileNameSIBuff[160];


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
/**************************************************************************/
/* Main routine
*/
main(int argc,
     char **argv)
{
   int quiet_mode = FALSE;

   /* Variables for IDCMP handling */

   /* Open libraries */
   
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
      LxConvertWindow();
   }
   return(0);
}
   


/**************************************************************************/
/* Open up the display putting the window on the MoGLi screen if we're running
   V2.0 and the screen's available.
*/

/* GTK: just open the display; LxConvertWindow() is the window */
OpenDisplay(void)
{
   lx_set_program("unconvert");
   lx_init();
   Window = lx_window();
   return(0);
}


/**************************************************************************/
/* Exit the program, cleaning up properly first

   Input:   APTR  object      Ignored!
*/
void QuitProgram(APTR object)
{
   exit(0);
}


