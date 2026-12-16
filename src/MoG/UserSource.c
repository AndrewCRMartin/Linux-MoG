/****************************************************************************

   Program:    MoG
   File:       UserSource.c
   
   Version:    V1.07
   Date:       20.05.92
   Function:   Routines the user may need to alter for the link library 
               version
   
   Copyright:  1992
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
*****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

*****************************************************************************

   Description:
   ============
   This file contains source for routines which the user may need to alter
   when adding code to MoG with the MoG linkable version.

*****************************************************************************

   Usage:
   ======
   
   SetupParser(void)
   -----------------
   Allocates memory for returned strings and initialises keywords for the
   command parser.
   
   UserInit(void)
   --------------
   Dummy routine to perform and user-specific initialisation. Is called
   by main() immediately prior to the IDCMP loop.
   
   OpenLibraries(void)
   -------------------
   Opens any required libraries.
   
   User(APTR object)
   -----------------
   Called when the Main/Project menu item is selected. Is thus the main
   entry point for user's code.
   
   UserCleanup(void)
   -----------------
   Cleanup anything which has been done by user code. e.g. Close any
   additional libraries, free allocated memory.
   
   Interpret(struct FileHandle *fh, int setup)
   -------------------------------------------
   Calls the command parser to handle defaults files. If new keywords are
   added they should be handled here. The setup flag is TRUE when this
   is a mog.def file read on program startup.


*****************************************************************************

   Revision History:
   =================

****************************************************************************/
/* C includes
*/
#ifdef FPU
#include <m68881.h>
#endif
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

/***************************************************************************/
/* Amiga system includes
*/
#include "includes.h"

/***************************************************************************/
/* External definitions, structures, etc.
*/
#include "mog.h"
#include "menudefs.h"

/***************************************************************************/
/* These point to a directory in which the MoG library file includes are
   stored.
*/
#include "M:AmigaSupp.h"
#include "M:MyIO.h"

/***************************************************************************/
/*>SetupParser(void)
   -----------------
   Allocates arrays for returned strings and defines all the keywords for
   the command parser.
   20.05.92 Extracted from main().
*/
SetupParser(void)
{
   int j, k;
   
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
>>>>> Don't forget to alter NCOMM in mog.h when adding commands   <<<<<
>>>>>                                                             <<<<<
***********************/
   MAKEKEY(keywords[0],"PEN",          NUMBER,4);
   MAKEKEY(keywords[1],"SIZE",         NUMBER,2);
   MAKEKEY(keywords[2],"OFFSET",       NUMBER,2);
   MAKEKEY(keywords[3],"EPSF",         NUMBER,0);
   MAKEKEY(keywords[4],"OUTLINE",      NUMBER,0);
   MAKEKEY(keywords[5],"NOOUTLINE",    NUMBER,0);
   MAKEKEY(keywords[6],"CONVERT",      STRING,1);
   MAKEKEY(keywords[7],"ASPECT",       NUMBER,1);
   MAKEKEY(keywords[8],"SHOWCOORDS",   NUMBER,0);
   MAKEKEY(keywords[9],"DEPTHCUE",     NUMBER,0);
   MAKEKEY(keywords[10],"ROTSTEP",     NUMBER,1);
   MAKEKEY(keywords[11],"TRANSSTEP",   NUMBER,1);
   MAKEKEY(keywords[12],"MAGSTEP",     NUMBER,1);
   MAKEKEY(keywords[13],"LABELSIZE",   NUMBER,1);
   MAKEKEY(keywords[14],"LABELFONT",   STRING,1);
   MAKEKEY(keywords[15],"DISPLAY",     NUMBER,2);
   /* Colouring */
   MAKEKEY(keywords[16],"ATOM",        STRING,2);
   MAKEKEY(keywords[17],"TYPE",        STRING,2);
#ifdef __linux__
   /* Linux: residue specifications and colours (#RRGGBB) are words */
   MAKEKEY(keywords[18],"ZONE",        STRING,3);
#else
   MAKEKEY(keywords[18],"ZONE",        NUMBER,3);
#endif
   MAKEKEY(keywords[19],"LINK",        STRING,3);
#ifdef __linux__
   MAKEKEY(keywords[20],"LABELPEN",    STRING,1);
#else
   MAKEKEY(keywords[20],"LABELPEN",    NUMBER,1);
#endif
   /* This lot are for the space filling */
   MAKEKEY(keywords[21],"PREVIEW",     NUMBER,0);
   MAKEKEY(keywords[22],"SHADE",       NUMBER,0);
   MAKEKEY(keywords[23],"RAYTRACE",    NUMBER,0);
   MAKEKEY(keywords[24],"HAM",         NUMBER,0);
   MAKEKEY(keywords[25],"EHB",         NUMBER,0);
   MAKEKEY(keywords[26],"SHINY",       NUMBER,0);
   MAKEKEY(keywords[27],"MATT",        NUMBER,0);
   MAKEKEY(keywords[28],"CPKSIZE",     STRING,1);
   MAKEKEY(keywords[29],"BACKGROUND",  NUMBER,3);
   MAKEKEY(keywords[30],"AMBIENT",     NUMBER,3);
   MAKEKEY(keywords[31],"YOFFSET",     NUMBER,1);
   MAKEKEY(keywords[32],"DISPOSE",     NUMBER,0);
   MAKEKEY(keywords[33],"NODEPTHCUE",  NUMBER,0);
   /* Other bits & pieces */
   MAKEKEY(keywords[34],"RENUMBER",    NUMBER,0);
   MAKEKEY(keywords[35],"NORENUMBER",  NUMBER,0);
   MAKEKEY(keywords[36],"NODISPOSE",   NUMBER,0);
   MAKEKEY(keywords[37],"3DLOOK",      NUMBER,0);
   MAKEKEY(keywords[38],"NOLACE",      NUMBER,0);
   MAKEKEY(keywords[39],"MAXBOND",     NUMBER,1);
#ifdef __linux__
   /* Linux: the display's background colour (#RRGGBB, or 0-15) */
   MAKEKEY(keywords[40],"BACKCOLOUR",  STRING,1);
   /* Linux: a whole chain's colour (as Set Colours' Chain:) */
   MAKEKEY(keywords[41],"CHAIN",       STRING,2);
   /* Linux: depth cueing's dimming, 0-100% (Set Colours' Dimming:) */
   MAKEKEY(keywords[42],"DIMMING",     NUMBER,1);
#endif

/***********************
>>>>>                                                             <<<<<
>>>>> Don't forget to alter NCOMM in mog.h when adding commands   <<<<<
>>>>>                                                             <<<<<
***********************/

   return(0);
}

/***************************************************************************/
/*>UserInit(void)
   --------------
   Performs any user-specific initialisation.
   20.05.92 Framework
*/
UserInit(void)
{
   return(0);
}

/**************************************************************************/
/*>OpenLibraries(void)
   -------------------
   Opens the Intuition, Graphics and ASL libraries
   19.05.92 ANSIed and documented
*/
OpenLibraries(void)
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

/***************************************************************************/
/*>UserCleanup(void)
   -----------------
   Performs any user-specific cleanup.
   20.05.92 Framework
*/
UserCleanup(void)
{
   return(0);
}

/***************************************************************************/
/*>User(APTR object)
   -----------------
   Dummy for user interface. This routine is called when the Project/User
   menu item is selected from the main menu.
   19.05.92 ANSIed
*/
User(APTR object)
{
   ReqMessage2(DWindow,"This is a dummy routine","to interface your own code.",0);

   RefreshDisplay(0);
   return(0); 
}

/***************************************************************************/
/*>Interpret(struct FileHandle *fh, int setup)
   -------------------------------------------
   Interpret commands from the defaults file, colour file, etc. The file
   has previously been opened as an AmigaDOS file. If the setup flag is
   TRUE, commands only applicable to the mog.def file read on startup
   will be processed; else they will be ignored.
   19.05.92 ANSIed and documented
   13.07.93 Changed terminate() to TERMAINATE() macro
*/
extern USHORT Palette[16];  /* This is used for the default colours */

Interpret(struct FileHandle *fh,
          int               setup)
{
   char  buffer[LARGEBUFF];
   int   key,
         colour,
         j;

   while(mygets(fh,buffer,LARGEBUFF-1) > 0)
   {
      TERMINATE(buffer);
      key = parse(buffer,NCOMM,keywords,floatparam,strparam);
      
      switch(key)
      {
         case PARSE_ERRC:
            if(!setup)
            {
               ReqMessage(DWindow,"Error in command file",0);
               RefreshDisplay(0);
            }
            break;
         case PARSE_ERRP:
            if(!setup)
            {
               ReqMessage(DWindow,"Error in command file parameter",0);
               RefreshDisplay(0);
            }
            break;
         case 0: /* PEN pen r g b */
            if(floatparam[0] <  0.0) floatparam[0] =  0.0;
            if(floatparam[0] > 15.0) floatparam[0] = 15.0;
            if(floatparam[1] <  0.0) floatparam[1] =  0.0;
            if(floatparam[1] > 15.0) floatparam[1] = 15.0;
            if(floatparam[2] <  0.0) floatparam[2] =  0.0;
            if(floatparam[2] > 15.0) floatparam[2] = 15.0;
            if(floatparam[3] <  0.0) floatparam[3] =  0.0;
            if(floatparam[3] > 15.0) floatparam[3] = 15.0;

            if(setup)
            {
               USHORT r,g,b;
               r = (USHORT)floatparam[1];
               g = (USHORT)floatparam[2];
               b = (USHORT)floatparam[3];

               Pen[(USHORT)floatparam[0]] =
                  Palette[(int)floatparam[0]] =
                  (r << 8) | (g << 4) | (b << 0);
            }
            else
            {
               SetRGB4((&MyScreen->ViewPort),(USHORT)floatparam[0],
                       (USHORT)floatparam[1],
                       (USHORT)floatparam[2],
                       (USHORT)floatparam[3]);
               Pen[(USHORT)floatparam[0]] =
                  GetRGB4((&MyScreen->ViewPort)->ColorMap,(USHORT)floatparam[0]);
            }
            break;
         case 1: /* SIZE x y */
            PSOverride = TRUE;
            PSxpicsize = floatparam[0];
            PSypicsize = floatparam[1];
            break;
         case 2: /* OFFSET x y */
            PSxoffset = floatparam[0];
            PSyoffset = floatparam[1];
            break;
         case 3: /* EPSF */
            EPSF = TRUE;
            break;
         case 4: /* OUTLINE */
            boxit = TRUE;
            break;
         case 5: /* NOOUTLINE */
            boxit = FALSE;
            break;
         case 6: /* CONVERT command */
            strcpy(ConvertCommand,strparam[0]);
            break;
         case 7: /* ASPECT ratio */
            if(setup) Aspect = floatparam[0];
            break;
         case 8: /* SHOWCOORDS */
            showcoords = TRUE;
            if(!setup)Check(&MenuShowCoords);
            break;
         case 9: /* DEPTHCUE */
            DepthCueFlag = TRUE;
            if(!setup)
            {
               Check(&MenuDepthCue);
               SetDCColours(MyScreen);
               RefreshDisplay(0);
            }
            break;
         case 10: /* ROTSTEP step */
            rotstep = floatparam[0];
            sinxrot = sinyrot = sinzrot = sin(PI*rotstep/180.0);
            cosxrot = cosyrot = coszrot = cos(PI*rotstep/180.0);
            break;
         case 11: /* TRANSSTEP step */
            transstep = floatparam[0];
            break;
         case 12: /* MAGSTEP step */
            magstep = floatparam[0];
            break;
         case 13: /* LABELSIZE size */
            labelsize = (int)floatparam[0];
            break;
         case 14: /* LABELFONT font */
            strcpy(labelfont,strparam[0]);
            break;
         case 15: /* DISPLAY x y */
            if(setup)
            {
               DispOverride = TRUE;
               ScreenWidth = (int)floatparam[0];
#ifdef __linux__
               /* A window: any size, as long as there's room to draw */
               if(ScreenWidth < 300) ScreenWidth = 300;
#else
               /* Set min size */
               if(ScreenWidth < 565) ScreenWidth = 565;
               /* Set max size */
               if(ScreenWidth > 724) ScreenWidth = 724;
               /* Don't overscan if < V2.0 */
               if(!AslBase && ScreenWidth > 640) ScreenWidth = 640;
#endif
               ScrWidth    = ScreenWidth - 100;
               HalfScrWidth= ScrWidth/2.0;

               ScrHeight   = (int)floatparam[1];
            }
            break;
#ifdef __linux__
         /* Linux: a colour is #RRGGBB, or 0-15, a standard colour (the
            PEN lines'), as before; ZONE's residues are residue
            specifications (24, L24, 1.24A: linux/mog/colzone.c). Anything
            else is an error in a parameter. No LINK (bonds are drawn in
            halves, in their atoms' colours): an error, as an unknown
            command, below. CHAIN colours a whole chain
            (a chain with no atoms, as an ATOM with none, colours
            nothing) */
         case 16: /* ATOM atnam colour */
         case 17: /* TYPE resnam colour */
         case 18: /* ZONE res1 res2 colour */
         case 20: /* LABELPEN colour */
         case 40: /* BACKCOLOUR colour */
         case 41: /* CHAIN chain colour */
            {
               int ok;
               ok = LxParseColour(strparam[key == 18 ? 2 :
                                           key == 20 || key == 40 ? 0 : 1],
                                  &colour);
               if(ok)
               {
                  switch(key)
                  {
                     case 16: SetAtomColour(strparam[0],colour);  break;
                     case 17: SetResColour(strparam[0],colour);   break;
                     case 41: LxChainColour(strparam[0],colour);  break;
                     case 18: ok = !LxZoneColour(strparam[0],strparam[1],
                                                 colour);
                              break;
                     case 20: labelpen     = colour;              break;
                     case 40: LxBackground = colour;
                              /* erased in it (the Amiga's pen 0 changed
                                 what was on the screen) */
                              if(!setup) RefreshDisplay(TRUE);
                              break;
                  }
               }
               if(!ok && !setup)
               {
                  ReqMessage(DWindow,"Error in command file parameter",0);
                  RefreshDisplay(0);
               }
            }
            break;
         case 19: /* LINK: no more */
            if(!setup)
            {
               ReqMessage(DWindow,"Error in command file",0);
               RefreshDisplay(0);
            }
            break;
         case 42: /* DIMMING percent */
            LxDimming = (int)(floatparam[0] + 0.5);
            if(LxDimming < 0)   LxDimming = 0;
            if(LxDimming > 100) LxDimming = 100;
            break;
#else
         case 16: /* ATOM atnam colour */
            sscanf(strparam[1],"%d",&colour);
            if(colour < 0)  colour = 0;
            if(colour > 15) colour = 15;
            SetAtomColour(strparam[0],colour);
            break;
         case 17: /* TYPE resnam colour */
            sscanf(strparam[1],"%d",&colour);
            if(colour < 0)  colour = 0;
            if(colour > 15) colour = 15;
            SetResColour(strparam[0],colour);
            break;
         case 18: /* ZONE resnum1 resnum2 colour */
            colour = (int)floatparam[2];
            if(colour < 0)  colour = 0;
            if(colour > 15) colour = 15;
            SetZoneColour((int)floatparam[0],(int)floatparam[1],colour);
            break;
         case 19: /* LINK atnam1 atnam2 colour */
            sscanf(strparam[2],"%d",&colour);
            if(colour < 0)  colour = 0;
            if(colour > 15) colour = 15;
            SetLinkColour(strparam[0],strparam[1],colour);
            break;
         case 20: /* LABELPEN colour */
            labelpen = (int)floatparam[0];
            if(labelpen < 0)  labelpen = 0;
            if(labelpen > 15) labelpen = 15;
            break;
#endif
         case 21: /* PREVIEW */
            CPKMode = 1;
            break;
         case 22: /* SHADE */
            CPKMode = 2;
            break;
         case 23: /* RAYTRACE */
            CPKMode = 3;
            break;
         case 24: /* HAM */
            CPKDisplay = 1;
            break;
         case 25: /* EHB */
            CPKDisplay = 2;
            break;
         case 26: /* SHINY */
            CPKSurface = 1;
            break;
         case 27: /* MATT */
            CPKSurface = 2;
            break;
         case 28: /* SIZE (FULL | HALF | QUARTER | EIGHTH) */
            switch(strparam[0][0])
            {
               case 'f': case 'F':
                  CPKSize = 1;
                  break;
               case 'h': case 'H':
                  CPKSize = 2;
                  break;
               case 'q': case 'Q':
                  CPKSize = 4;
                  break;
               case 'e': case 'E':
                  CPKSize = 8;
                  break;
               default:
                  CPKSize = 1;
            }
            break;
         case 29: /* BACKGROUND r g b */
            CPKBack[0] = floatparam[0];
            CPKBack[1] = floatparam[1];
            CPKBack[2] = floatparam[2];
            for(j=0;j<3;j++)
            {
               if(CPKBack[j] < 0.0) CPKBack[j] = 0.0;
               if(CPKBack[j] > 1.0) CPKBack[j] = 1.0;
            }
            break;
         case 30: /* AMBIENT    r g b */
            CPKAmb[0]  = floatparam[0];
            CPKAmb[1]  = floatparam[1];
            CPKAmb[2]  = floatparam[2];
            for(j=0;j<3;j++)
            {
               if(CPKAmb[j] < 0.0) CPKAmb[j] = 0.0;
               if(CPKAmb[j] > 1.0) CPKAmb[j] = 1.0;
            }
            break;
         case 31: /* YOFFSET    n */
            CPKYoff    = (int)floatparam[0];
            break;
         case 32: /* DISPOSE */
            CPKDispose = TRUE;
            break;
         case 33: /* NODEPTHCUE */
            DepthCueFlag = FALSE;
            if(!setup)
            {
               Uncheck(&MenuDepthCue);
               ResetDCColours(MyScreen);
               RefreshDisplay(0);
            }
            break;
         case 34: /* RENUMBER */
            RenumFlag = TRUE;
            break;
         case 35: /* NORENUMBER */
            RenumFlag = FALSE;
            break;
         case 36: /* NODISPOSE */
            CPKDispose = FALSE;
            break;
         case 37: /* 3DLOOK */
            if(setup) Style3D = TRUE;
            break;
         case 38: /* NOLACE */         /* Added 22.01.92       */
            if(setup) Lace = FALSE;
            break;
         case 39: /* MAXBOND */        /* Added 10.04.92       */
            MaxLen = floatparam[0];
            break;
         default:
            break;
      }
   }

   /* If mog.def has specified the display size, check it's OK.
      22.01.92 Changed and moved out of main parser loop.
   */
   if(setup && DispOverride)           
   {
#ifdef __linux__
      /* A window has square pixels, whatever LACE says, and no limit
         but a sensible minimum
      */
      if(ScrHeight < 200) ScrHeight = 200;
#else
      USHORT pal,
             genlock;
                      
      if(Lace)
      {
         /* Set min size */
         if(ScrHeight < 400) ScrHeight = 400;
         /* Set max size */
         if(ScrHeight > 566) ScrHeight = 566;
         /* Don't overscan if < V2.0 */
         if(!AslBase && ScrHeight > 512) ScrHeight = 512;
         /* Check for NTSC */
         disptype(GfxBase,&pal,&genlock);
         if(!pal && ScrHeight > 400) ScrHeight -= 112;
      }
      else
      {
         /* Set min size */
         if(ScrHeight < 200) ScrHeight = 200;
         /* Set max size */
         if(ScrHeight > 283) ScrHeight = 283;
         /* Don't overscan if < V2.0 */
         if(!AslBase && ScrHeight > 256) ScrHeight = 256;
         /* Check for NTSC */
         disptype(GfxBase,&pal,&genlock);
         if(!pal && ScrHeight > 200) ScrHeight -= 56;
         
         Aspect /= 2.0;
      }
#endif
      HalfScrHeight = ScrHeight/2.0;
   }

   return(0);
}

