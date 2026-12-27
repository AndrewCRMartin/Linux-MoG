/***************************************************************************

   Program:    Convert
   File:       main.c
   
   Version:    V1.0
   Date:       05.09.91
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
   Convert is a conversion utility for creating .MOG files from PDB and
   CSSR files. The user may select all atoms, backbone, CA's etc.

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

extern int LxMogVersion;       /* rou2.c: 2, or 1 for the old format    */

/**************************************************************************/
/* GTK: the window is a dialog. Convert converts and stays; OK converts
   too if anything has changed since (or a file was named on the command
   line), then quits; Cancel quits.
*/
static int LxConvertWindow(void)
{
   static const char *const types[2] = {"PDB","CSSR"};
   static const int         typev[2] = {TYPE_PDB,TYPE_CSSR};
   static const char *const sels[5] = {"All","No H's","C-alpha","N,CA,C",
                                       "N,CA,C,O"};
   static const int         selv[5] = {SELECT_ALL,SELECT_NOH,SELECT_CA,
                                       SELECT_NCAC,SELECT_NCACO};
   static const char *const vers[2] = {"MoG 2 (8 connections)",
                                       "MoG 1 (old, 4 connections)"};
   static const int         verv[2] = {2,1};
   LxDialog *d;
   char     last[160];
   int      lasttype = filetype,
            lastsel  = selection,
            lastver  = LxMogVersion;

   strcpy(last,(char *)FileNameSIBuff);
   d = lx_dialog_new("MoG File Creation Utility. V1.02",
                     "Convert a PDB or CSSR file into a MoG file.");
   lx_dialog_file(d,"File:",FileNameSIBuff,160,"File to Convert");
   lx_dialog_choice(d,"File Type:",&filetype,2,types,typev);
   lx_dialog_choice(d,"Atom Selection:",&selection,5,sels,selv);
   lx_dialog_choice(d,"Write As:",&LxMogVersion,2,vers,verv);
   for(;;)
   {
      switch(lx_dialog_run(d,"_OK","C_onvert"))
      {
      case LX_APPLY:
         GadgetCONVERT((APTR)&CONVERT);
         strcpy(last,(char *)FileNameSIBuff);
         lasttype = filetype;
         lastsel  = selection;
         lastver  = LxMogVersion;
         break;
      case LX_OK:
         if(strcmp(last,(char *)FileNameSIBuff) || lasttype != filetype ||
            lastsel != selection || lastver != LxMogVersion)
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
         case 'p': case 'P':  /* Convert a PDB file               */
            filetype = TYPE_PDB;
            break;
         case 's': case 'S':  /* Convert a CSSR file              */
            filetype = TYPE_CSSR;
            break;
         case 'a': case 'A':  /* Select all atoms                 */
            selection = SELECT_ALL;
            break;
         case 'h': case 'H':  /* Select no H atoms                */
            selection = SELECT_NOH;
            break;
         case 'c': case 'C':  /* Select CA atoms                  */
            selection = SELECT_CA;
            break;
         case 'b': case 'B':  /* Select N,CA,C atoms              */
            selection = SELECT_NCAC;
            break;
         case 'm': case 'M':  /* Select N,CA,C,O atoms            */
            selection = SELECT_NCACO;
            break;
         case 'r': case 'R':  /* Supress renaming of .mog files   */
            supress_rename = TRUE;
            break;
         case 'o': case 'O':  /* Write the old MoG format (4 links) */
            LxMogVersion = 1;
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
   lx_set_program("convert");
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


