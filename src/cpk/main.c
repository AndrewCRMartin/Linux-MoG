/***************************************************************************

   Program:    CPK
   File:       main.c
   
   Version:    V1.01
   Date:       12.03.91
   Function:   Main definitions and control loop
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.0     07/10/91
   First full working version
   V1.01    13.10.91
   Altered control window to 200 pixels high for NTSC

***************************************************************************/

#define MAIN 1


/* Amiga system includes */
#include "includes.h"
#include <proto/graphics.h>

/* C includes */
#include <string.h>
#include <math.h>

/* External definitions, structures, etc. */
#include "cpk.h"

/**************************************************************************/
main(int argc, char **argv)
{
   int j,
       k;

   /* Set up global variables */
   structfile[0] = '\0';

   World.numsp = 0;
   World.sp    = NULL;
   matrix[0][0] = 1.0;
   matrix[0][1] = 0.0;
   matrix[0][2] = 0.0;
   matrix[1][0] = 0.0;
   matrix[1][1] = 1.0;
   matrix[1][2] = 0.0;
   matrix[2][0] = 0.0;
   matrix[2][1] = 0.0;
   matrix[2][2] = 1.0;

   /* Default lights */
   INIT(lamplist,LAMP);
   if(!lamplist) Die("allocating memory for lamp list.");
   lamplist->pos[0]     = -100.0;
   lamplist->pos[1]     = -100.0;
   lamplist->pos[2]     =  100.0;
   lamplist->color[0]   =    1.0;
   lamplist->color[1]   =    1.0;
   lamplist->color[2]   =    1.0;
   lamplist->radius     =   10.0;
   
   World.numlmp = 1;
   World.lmp    = NULL;

   /* Set ambient lighting level */
   World.illum[0]             =  0.3;
   World.illum[1]             =  0.3;
   World.illum[2]             =  0.3;
   
   /* Set colour of sky at zenith */
   World.skyzen[0]            =  0.1;
   World.skyzen[1]            =  0.1;
   World.skyzen[2]            =  1.0;
   
   /* Set colour of sky at horizon */
   World.skyhor[0]            =  0.1;
   World.skyhor[1]            =  0.1;
   World.skyhor[2]            =  1.0;

   /* Set up observer */
   Observer.fl = 50.0 * 0.028;   

   /* View Direction */
   altitude = 0.0;
   azimuth  = 0.0;

   /* Set view to include all atoms */
   ViewMin.x = ViewMin.y = ViewMin.z = -(double)9e10;
   ViewMax.x = ViewMax.y = ViewMax.z =  (double)9e10;

   /* Set up the command parser */
   for(j=0;j<MAXSTRPARAM;j++)
   {
      strparam[j] = (char *)malloc(SMALLBUFF * sizeof(char));
      if(!strparam[j])
      {
         for(k=j-1;k>=0;k--) free(strparam[j]);
         Die("allocating strings");
      }
   }

/***********************
>>>>>                                                             <<<<<
>>>>> Don't forget to alter NCOMM in cpk.h when adding commands   <<<<<
>>>>>                                                             <<<<<
***********************/
   MAKEKEY(keywords[0], "PREVIEW",      NUMBER,0);
   MAKEKEY(keywords[1], "RENDER",       STRING,1);
   MAKEKEY(keywords[2], "SAVE",         STRING,1);
   MAKEKEY(keywords[3], "PDB",          STRING,1);
   MAKEKEY(keywords[4], "MOG",          STRING,1);
   MAKEKEY(keywords[5], "VIEW",         NUMBER,9);
   MAKEKEY(keywords[6], "ZONE",         NUMBER,3);
   MAKEKEY(keywords[7], "ATOM",         STRING,2);
   MAKEKEY(keywords[8], "RESIDUE",      STRING,2);
   MAKEKEY(keywords[9], "DEFAULT",      NUMBER,1);
   MAKEKEY(keywords[10],"HAM",          NUMBER,0);
   MAKEKEY(keywords[11],"EHB",          NUMBER,0);
   MAKEKEY(keywords[12],"SIZE",         NUMBER,1);
   MAKEKEY(keywords[13],"BACKGROUND",   NUMBER,3);
   MAKEKEY(keywords[14],"AMBIENT",      NUMBER,3);
   MAKEKEY(keywords[15],"LIGHT",        NUMBER,7);
   MAKEKEY(keywords[16],"SHINY",        NUMBER,0);
   MAKEKEY(keywords[17],"MATT",         NUMBER,0);
   MAKEKEY(keywords[18],"PALETTE",      NUMBER,4);
   MAKEKEY(keywords[19],"SPHERE",       NUMBER,1);
   MAKEKEY(keywords[20],"QUIT",         NUMBER,0);
   MAKEKEY(keywords[21],"YPOSITION",    NUMBER,1);
   MAKEKEY(keywords[22],"ASPECT",       NUMBER,1);
   MAKEKEY(keywords[23],"3DLOOK",       NUMBER,0);
/***********************
>>>>>                                                             <<<<<
>>>>> Don't forget to alter NCOMM in cpk.h when adding commands   <<<<<
>>>>>                                                             <<<<<
***********************/


   lx_set_program("cpk");
   lx_init();
   /* Open libraries */
   

   ReadDefaults();

   if(argc > 1)
   {
      GetScreenSizes();         /* Returns -1 if found QUIT command */
      if(ReadFile(argv[1],0) > -1)
      {
         /* Wait for a mouse click to get out */
         lx_image_wait();     /* GTK: until clicked or closed */
      }
      QuitProgram(0);
   }
   else
   {
      OpenControlWindow();
      DoEventLoop();
   }
   return(0);
}
/**************************************************************************/
/*
   Opens a window for interactive setup of parameters
*/
extern struct Menu Menu1;

/* GTK: Project > Save IFF becomes Export, with a sub-menu of formats
   (ExportImage() in rou1.c) */
extern struct MenuItem MenuItem15;
extern struct IntuiText IText52;
int ExportImage();
static struct IntuiText LxExportText[3] =
{
   {0,1,JAM1,0,0,NULL,"IFF Picture",NULL},
   {0,1,JAM1,0,0,NULL,"PNG Picture",NULL},
   {0,1,JAM1,0,0,NULL,"JPEG Picture",NULL}
};
static struct MenuItem LxExportItem[3] =
{
   {&LxExportItem[1],0,0,0,0,ITEMTEXT+ITEMENABLED+HIGHCOMP,0,
    (APTR)&LxExportText[0],NULL,0,NULL,MENUNULL},
   {&LxExportItem[2],0,0,0,0,ITEMTEXT+ITEMENABLED+HIGHCOMP,0,
    (APTR)&LxExportText[1],NULL,0,NULL,MENUNULL},
   {NULL,            0,0,0,0,ITEMTEXT+ITEMENABLED+HIGHCOMP,0,
    (APTR)&LxExportText[2],NULL,0,NULL,MENUNULL}
};

/* GTK: the control window's menus call these */
static void LxMenu(void *item)
{
   int k;
   for(k=0; k<3; k++)
   {
      if(item == (void *)&LxExportItem[k])
      {
         ExportImage(k);
         return;
      }
   }
   HandleEvent((APTR)item);
}
static void LxQuit(void)
{
   QuitProgram((APTR)1);
}

/* GTK: a window with CPK's menus and a table of its settings */
OpenControlWindow(void)
{
   GetScreenSizes();
   IText52.IText       = "Export";
   MenuItem15.SubItem  = &LxExportItem[0];
   lx_open_control("CPK SciTech Software \xc2\xa9 1991", &Menu1);
   CWindow = lx_window();
   lx_set_handlers(LxMenu, NULL, NULL, NULL, LxQuit);
   RefreshMessages();
   lx_show();
   return(0);
}
/**************************************************************************/
/*
   Main program event loop
*/
DoEventLoop(void)
{
   /* Variables for IDCMP handling */

   lx_main();                 /* GTK runs the control window */
   return(0);
}


/**************************************************************************/


/**************************************************************************/
Die(char *string)
{
   printf("Program initialisation fails. Error in %s\n",string);

   QuitProgram(0);

   return(0);
}


/**************************************************************************/
/*
   Get out of the program, clearing up anything we have open.
   If called with a non-NULL parameter, prompts first
*/
QuitProgram(APTR object)
{
   /* Linux: only the window's close button asks (object (APTR)1, from
      LxQuit()); Project > Quit, or Ctrl-Q, quits at once
   */
   if(object == (APTR)1)
   {
      if(!ReqMessage(CWindow,"Quit-Are you sure?",1))
      {
         return(0);
      }
   }
   
   if(comfile) Close(comfile);
   
   if(mol) free(mol);
   if(lamplist) FREELIST(lamplist,LAMP);
   if(World.sp) free(World.sp);
   if(World.lmp) free(World.lmp);

   exit(0);
   return(0);
}


/**************************************************************************/
/*
   This routine gets the screen sizes from the WB and sets up to use
   the same size, but non-interlace.
*/
GetScreenSizes(void)
{

   /* GTK: a 640 x 512 picture (ScrWidth is halved for it, as the
      Amiga's was), in a window that can be resized */
   ScrWidth  = 1280;
   ScrHeight = 512;
   return(0);
}

/**************************************************************************/
/*
   This routine attempts to open a defaults file from the current
   directory. If not found, looks in S: and then gives up.
   If a file is opened, it calls the interpreter with the setup flag set.
*/
ReadDefaults(void)
{
   struct FileHandle *fh = NULL;

   if(fh=(struct FileHandle *)Open("cpk.def",MODE_OLDFILE))
   {  /* Try this directory */
      Interpret(fh,NULL,1);
   }
   else if(fh=(struct FileHandle *)Open("s:cpk.def",MODE_OLDFILE))
   {  /* Look in S: */
      Interpret(fh,NULL,1);
   }

   if(fh) Close(fh);

   return(0);
}
