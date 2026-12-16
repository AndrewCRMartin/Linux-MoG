/****************************************************************************

   Program:    MoG
   File:       rou1.c
   
   Version:    V1.5
   Date:       08.02.91
   Function:   Menu handler routines
   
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
   V1.0  25.09.91
   First full working version.

   V1.1  15.10.91
   Switches off menu items during group or torsion moves.
   New routine to kill unlinked atoms.
   New routine to retype an atom.
   Checks atoms are all different for distance, angle and torsion calc.
   Demo version actually dummies routines not required.
   
   V1.2  31.10.91
   Changed rangecheck for rotation step size to 0.01--180 (rather 
   than 0--360)
   
   V1.3  07.11.91
   Fixed RunCPK() to put returns after PREVIEW and RENDER commands
   
   V1.4  06.03.92
   Changed BondMake() to check bond length.

   V1.5  13.07.93
   Changed terminate() to TERMINATE()
   Compiles cleanly under SAS/C V6.3

****************************************************************************/
#ifdef FPU
#include <m68881.h>
#endif

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <dos.h>
#include <stdlib.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"

#include "mylib:AmigaSupp.h"
#include "mylib:PDLib.h"
#include "mylib:MyIO.h"

/***************************************************************************/
/*>OpenFile(APTR object)
   ---------------------
   Puts up a file requester, reads a file, does initial scaling and display
   of the structure. NULL routine if DEMO_VERSION defined.
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION

OpenFile(APTR object)
{
   return(0);
}
#else

OpenFile(APTR object)
{
   static char    fname[SMALLBUFF],
                  fdir[SMALLBUFF],
                  file[SMALLBUFF];
   static UBYTE   firstcall = TRUE;
   static struct FileHandle *fh;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
      fh          = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Read MOG File",fname,fdir,file))
   {
      if(CheckExt(DWindow,file,"mog"))
      {
         fh = (struct FileHandle *)Open(file,MODE_OLDFILE);

         if(fh==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
            RefreshDisplay(0);
         }
         else
         {
            ReadCoord(fh,0);
            if(NAtom)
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
      }
   }
   else
   {
      RefreshDisplay(0);
   }
   return(0); 
}
#endif

/***************************************************************************/
/*>AddFile(APTR object)
   --------------------
   Puts up a file requester, reads a file, does initial scaling and display
   of the structure. As OpenFile(), but adds this structure to the last.
   NULL routine if DEMO_VERSION defined
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION
AddFile(APTR object)
{
   return(0);
}
#else

AddFile(APTR object)
{
   static char    fname[SMALLBUFF],
                  fdir[SMALLBUFF],
                  file[SMALLBUFF];
   static UBYTE   firstcall = TRUE;
   static struct FileHandle *fh;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
      fh          = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Read MOG File",fname,fdir,file))
   {
      if(CheckExt(DWindow,file,"mog"))
      {
         fh = (struct FileHandle *)Open(file,MODE_OLDFILE);

         if(fh==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
            RefreshDisplay(0);
         }
         else
         {
            ReadCoord(fh,1);
            if(NAtom)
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
      }
   }
   else
   {
      RefreshDisplay(0);
   }
   return(0); 
}
#endif

/***************************************************************************/
/*>SetConvert(APTR object)
   -----------------------
   Puts up a requester which prompts for the file conversion command to be
   used. NULL routine if DEMO_VERSION defined.
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION
SetConvert(APTR object)
{
   return(0);
}
#else

extern struct  Requester   SetConvertRequesterStructure2;
extern struct  Gadget      SetConvertCANCEL;
extern struct  Gadget      SetConvertStr;
extern UBYTE               SetConvertSetConvertStrSIBuff[80];

SetConvert(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Do requester */
   strcpy(SetConvertSetConvertStrSIBuff,ConvertCommand);
#ifdef __linux__
   {
      LxDialog *d = lx_dialog_new("Set Conversion Command",
                     "Enter the command to convert to MoG format:");
      lx_dialog_entry(d,NULL,SetConvertSetConvertStrSIBuff,80,NULL);
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL
                                              : (APTR)&SetConvertCANCEL;
      lx_dialog_free(d);
   }
#else
   Request(&SetConvertRequesterStructure2,DWindow);
   if(Style3D) Make3D(&SetConvertRequesterStructure2,1,1,15,0);
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif
   ActivateGadget(&SetConvertStr,DWindow,&SetConvertRequesterStructure2);
   MIAddress = WaitForReq(DWindow);
#endif
   if(MIAddress != (APTR) &SetConvertCANCEL)
   {
      strcpy(ConvertCommand,SetConvertSetConvertStrSIBuff);
   }
   RefreshDisplay(0);

   return(0);
}
#endif

/***************************************************************************/
/*>Convert(APTR object)
   --------------------
   Performs the actual file format conversion by calling system() to execute
   the specified command.
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION
Convert(APTR object)
{
   return(0);
}
#else

Convert(APTR object)
{
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];

   static UBYTE   firstcall = TRUE;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
   }
               
   if(GetAFile(AslBase,DWindow,MyScreen,"File to Convert",fname,fdir,file))
   {
      char  comstr[LARGEBUFF],
            *p;
            
      p = stpcpy(comstr,ConvertCommand);
      p = stpcpy(p," >nil: \"");
      p = stpcpy(p,file);
      p = stpcpy(p,"\" \"");
      setextn(file,".mog");
      p = stpcpy(p,file);
      p = stpcpy(p,"\"");

      if(system(comstr)) ReqMessage(DWindow,"Convert Failed!",0);
   }
   RefreshDisplay(0);

   return(0); 
}
#endif

/***************************************************************************/
/*>About(APTR object)
   ------------------
   Displays the About Requester
   19.05.92 ANSIed
*/
extern struct  Requester   AboutRequesterStructure3;
About(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Do requester */
#ifdef __linux__
   lx_about("MoG","V2.0",
            "Molecular Graphics\n(for the Amiga, now for Linux)");
#else
   Request(&AboutRequesterStructure3,DWindow);
   if(Style3D) Make3D(&AboutRequesterStructure3,1,1,15,0);
   MIAddress = WaitForReq(DWindow);
#endif

   RefreshDisplay(0);

   return(0);
}

/***************************************************************************/
/*>SetStepSize(APTR object)
   ------------------------
   Display requester to get the step sizes for the transformations
   19.05.92 ANSIed
*/
extern struct  Requester   SetStepRequesterStructure4;
extern struct  Gadget      SetStepCANCEL;
extern UBYTE               SetStepSetStepRotateSIBuff[20];
extern UBYTE               SetStepSetStepTranslateSIBuff[20];
extern UBYTE               SetStepSetStepMagnifySIBuff[20];

SetStepSize(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Copy in the current values */
   sprintf(SetStepSetStepRotateSIBuff,"%-6.2lg",rotstep);
   sprintf(SetStepSetStepTranslateSIBuff,"%-6.2lg",transstep);
   sprintf(SetStepSetStepMagnifySIBuff,"%-6.2lg",magstep);
   /* Do requester */
#ifdef __linux__
   {
      LxDialog *d = lx_dialog_new("Set Step Sizes",
                                  "Enter step sizes for transformations");
      lx_dialog_entry(d,"Rotate:",SetStepSetStepRotateSIBuff,20,"degrees");
      lx_dialog_entry(d,"Translate:",SetStepSetStepTranslateSIBuff,20,
                      "units");
      lx_dialog_entry(d,"Magnify:",SetStepSetStepMagnifySIBuff,20,"\xc3\x97");
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&SetStepCANCEL;
      lx_dialog_free(d);
   }
#else
   Request(&SetStepRequesterStructure4,DWindow);
   if(Style3D) Make3D(&SetStepRequesterStructure4,1,1,15,0);
   MIAddress = WaitForReq(DWindow);
#endif
   if(MIAddress != (APTR) &SetStepCANCEL)
   {
      sscanf(SetStepSetStepRotateSIBuff,"%lf",&rotstep);
      rotstep = RANGECHECK(rotstep,0.01,180.0);
      sscanf(SetStepSetStepTranslateSIBuff,"%lf",&transstep);
      sscanf(SetStepSetStepMagnifySIBuff,"%lf",&magstep);
      
      sinxrot = sinyrot = sinzrot = sin(PI*rotstep/180.0);
      cosxrot = cosyrot = coszrot = cos(PI*rotstep/180.0);
   }
   RefreshDisplay(0);

   return(0);
}

/***************************************************************************/
/*>SetView(APTR object)
   --------------------
   Displays requester to set the current view from a rotation matrix
   19.05.92 ANSIed
*/
extern struct  Requester   SetViewRequesterStructure5;
extern struct  Gadget      SetViewCANCEL;
extern UBYTE               SetViewSetView1_1SIBuff[20];
extern UBYTE               SetViewSetView1_2SIBuff[20];
extern UBYTE               SetViewSetView1_3SIBuff[20];
extern UBYTE               SetViewSetView2_1SIBuff[20];
extern UBYTE               SetViewSetView2_2SIBuff[20];
extern UBYTE               SetViewSetView2_3SIBuff[20];
extern UBYTE               SetViewSetView3_1SIBuff[20];
extern UBYTE               SetViewSetView3_2SIBuff[20];
extern UBYTE               SetViewSetView3_3SIBuff[20];

SetView(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;
   static REAL matrix[3][3] = {1.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,1.0};

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Copy in the current values */
   sprintf(SetViewSetView1_1SIBuff,"%-9.4lg",matrix[0][0]);
   sprintf(SetViewSetView1_2SIBuff,"%-9.4lg",matrix[0][1]);
   sprintf(SetViewSetView1_3SIBuff,"%-9.4lg",matrix[0][2]);
   sprintf(SetViewSetView2_1SIBuff,"%-9.4lg",matrix[1][0]);
   sprintf(SetViewSetView2_2SIBuff,"%-9.4lg",matrix[1][1]);
   sprintf(SetViewSetView2_3SIBuff,"%-9.4lg",matrix[1][2]);
   sprintf(SetViewSetView3_1SIBuff,"%-9.4lg",matrix[2][0]);
   sprintf(SetViewSetView3_2SIBuff,"%-9.4lg",matrix[2][1]);
   sprintf(SetViewSetView3_3SIBuff,"%-9.4lg",matrix[2][2]);

   /* Do requester */
#ifdef __linux__
   {
      LxDialog *d = lx_dialog_new("Set View",
                     "Enter the rotation matrix for the view you require.");
      void *row1[3] = {SetViewSetView1_1SIBuff,SetViewSetView1_2SIBuff,
                       SetViewSetView1_3SIBuff};
      void *row2[3] = {SetViewSetView2_1SIBuff,SetViewSetView2_2SIBuff,
                       SetViewSetView2_3SIBuff};
      void *row3[3] = {SetViewSetView3_1SIBuff,SetViewSetView3_2SIBuff,
                       SetViewSetView3_3SIBuff};
      static const int sizes[3] = {20,20,20};
      lx_dialog_entries(d,NULL,3,row1,sizes,NULL);
      lx_dialog_entries(d,NULL,3,row2,sizes,NULL);
      lx_dialog_entries(d,NULL,3,row3,sizes,NULL);
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&SetViewCANCEL;
      lx_dialog_free(d);
   }
#else
   Request(&SetViewRequesterStructure5,DWindow);
   if(Style3D) Make3D(&SetViewRequesterStructure5,1,1,15,0);
   MIAddress = WaitForReq(DWindow);
#endif
   if(MIAddress != (APTR) &SetViewCANCEL)
   {
      sscanf(SetViewSetView1_1SIBuff,"%lg",&matrix[0][0]);
      sscanf(SetViewSetView1_2SIBuff,"%lg",&matrix[0][1]);
      sscanf(SetViewSetView1_3SIBuff,"%lg",&matrix[0][2]);
      sscanf(SetViewSetView2_1SIBuff,"%lg",&matrix[1][0]);
      sscanf(SetViewSetView2_2SIBuff,"%lg",&matrix[1][1]);
      sscanf(SetViewSetView2_3SIBuff,"%lg",&matrix[1][2]);
      sscanf(SetViewSetView3_1SIBuff,"%lg",&matrix[2][0]);
      sscanf(SetViewSetView3_2SIBuff,"%lg",&matrix[2][1]);
      sscanf(SetViewSetView3_3SIBuff,"%lg",&matrix[2][2]);
      
      if(NAtom) ApplyMatrix(matrix);
   }
   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>LabAllAtoms(APTR object)
   ------------------------
   Switches on labels for all atoms
   19.05.92 ANSIed
*/
LabAllAtoms(APTR object)
{
   int j;
   
   for(j=0;j<NAtom;j++) mol[j].label = 1;
   RefreshDisplay(0);
   
   return(0); 
}

/***************************************************************************/
/*>LabelsOff(APTR object)
   ----------------------
   Switches off labels for all atoms
   19.05.92 ANSIed
*/
LabelsOff(APTR object)
{
   int j;
   
   for(j=0;j<NAtom;j++) mol[j].label = 0;
   RefreshDisplay(1);
   
   return(0); 
}

/***************************************************************************/
/*>ToggleShowCoords(APTR object)
   -----------------------------
   Toggles the flag for showing coordinates when an atom is selected
   19.05.92 ANSIed
   08.12.92 Changed to use TOGGLE macro.
*/
ToggleShowCoords(APTR object)
{
   TOGGLE(showcoords);
   
   return(0);
}

/***************************************************************************/
/*>CalcDist(APTR object)
   ---------------------
   Waits for the user to click on 2 atoms, calculates and displays the
   distance between them.
   19.05.92 ANSIed
*/
CalcDist(APTR object)
{
   REAL x1,x2,
         y1,y2,
         z1,z2,
         dist;
   char  buffer[SMALLBUFF];
   int   atom1,
         atom2;
         
   if(NAtom)
   {
      TwoPointer(DWindow);
      atom1 = WaitAndFindAtom(&x1,&y1,&z1);
      OnePointer(DWindow);
      atom2 = WaitAndFindAtom(&x2,&y2,&z2);
      ClearPointerV2(DWindow);
      
      if(atom1 != atom2)
      {
         dist = sqrt((x1-x2)*(x1-x2) + (y1-y2)*(y1-y2) + (z1-z2)*(z1-z2));
         sprintf(buffer,"Distance = %7.3lf",dist);
         ReqMessage(DWindow,buffer,0);
         RefreshDisplay(0);
      }
   }
   
   return(0); 
}

/***************************************************************************/
/*>CalcAngle(APTR object)
   ----------------------
   Waits for the user to click on 3 atoms, calculates and displays the
   angle between them.
   19.05.92 ANSIed
*/
CalcAngle(APTR object)
{
   REAL x1,x2,x3,
         y1,y2,y3,
         z1,z2,z3,
         ang;
   char  buffer[SMALLBUFF];
   int   atom1,
         atom2,
         atom3;
         
   if(NAtom)
   {
      ThreePointer(DWindow);
      atom1 = WaitAndFindAtom(&x1,&y1,&z1);
      TwoPointer(DWindow);
      atom2 = WaitAndFindAtom(&x2,&y2,&z2);
      OnePointer(DWindow);
      atom3 = WaitAndFindAtom(&x3,&y3,&z3);
      ClearPointerV2(DWindow);
   
      if((atom1 != atom2) && (atom1 != atom3) && (atom2 != atom3))
      {
         ang = angle(x1,y1,z1,x2,y2,z2,x3,y3,z3);
         ang = simpleangle(ang);
         ang   *= 180.0;
         ang   /= PI;
      
         sprintf(buffer,"Angle = %7.3lf",ang);
         ReqMessage(DWindow,buffer,0);
         RefreshDisplay(0);
      }
   }
   
   return(0); 
}

/***************************************************************************/
/*>CalcTorsion(APTR object)
   ------------------------
   Waits for the user to click on 4 atoms, calculates and displays the
   torsion angle between them.
   19.05.92 ANSIed
*/
CalcTorsion(APTR object)
{
   REAL x1,x2,x3,x4,
         y1,y2,y3,y4,
         z1,z2,z3,z4,
         tor;
   char  buffer[SMALLBUFF];
   int   atom1,
         atom2,
         atom3,
         atom4;
         
   if(NAtom)
   {
      FourPointer(DWindow);
      atom1 = WaitAndFindAtom(&x1,&y1,&z1);
      ThreePointer(DWindow);
      atom2 = WaitAndFindAtom(&x2,&y2,&z2);
      TwoPointer(DWindow);
      atom3 = WaitAndFindAtom(&x3,&y3,&z3);
      OnePointer(DWindow);
      atom4 = WaitAndFindAtom(&x4,&y4,&z4);
      ClearPointerV2(DWindow);
      
      if((atom1 != atom2) && (atom1 != atom3) && (atom1 != atom4) &&
         (atom2 != atom3) && (atom2 != atom4) && (atom3 != atom4))
      {
         tor = phi(x1,y1,z1,x2,y2,z2,x3,y3,z3,x4,y4,z4);

         tor *= 180.0;
         tor /= PI;
         sprintf(buffer,"Torsion = %7.3lf",tor);
         ReqMessage(DWindow,buffer,0);
         RefreshDisplay(0);
      }
   }
   
   return(0); 
}

/***************************************************************************/
/*>SetPalette(APTR object)
   -----------------------
   Put up the colour requester window
   19.05.92 ANSIed
*/
SetPalette(APTR object)
{
   int j;
   
   DoColorWindow(MyScreen,10,10,1,TRUE);
   /* Save the current colour map */
   for(j=0; j<16; j++) Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);
   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>BondMake(APTR object)
   ---------------------
   Waits for the user to click on 2 atoms and makes a bond between them by
   adding a link.
   19.05.92 ANSIed
*/
BondMake(APTR object)
{
   int   atom1,
         atom2,
         doit;
   REAL x1,y1,z1,
         x2,y2,z2,
         dist;
       
   if(NAtom)
   {
      doit = TRUE;
      
      TwoPointer(DWindow);
      atom1 = WaitAndFindAtom(&x1,&y1,&z1);
      OnePointer(DWindow);
      atom2 = WaitAndFindAtom(&x2,&y2,&z2);
      ClearPointerV2(DWindow);

      if((dist = sqrt((x1-x2)*(x1-x2) + (y1-y2)*(y1-y2) + (z1-z2)*(z1-z2))) > MaxLen)
      {
         char buffer[80];

         sprintf(buffer,"Length = %7.3lf",dist);
         doit = ReqMessage3(DWindow,"This is a very long bond!",
                            buffer,"Do you wish to proceed?",1);
      }

      if(doit)
         if(!DoMake(atom1,atom2)) ReqMessage(DWindow,"Unable to make link",0);
   
      /* Refresh the display */
      RefreshDisplay(0);
   }

   return(0); 
}

/***************************************************************************/
/*>BondBreak(APTR object)
   ----------------------
   Waits for the user to click on 2 atoms and breaks a bond between them by
   removing a link.
   19.05.92 ANSIed
*/
BondBreak(APTR object)
{
   int   atom1,
         atom2;
   REAL x,y,z;
       
   if(NAtom)
   {
      TwoPointer(DWindow);
      atom1 = WaitAndFindAtom(&x,&y,&z);
      OnePointer(DWindow);
      atom2 = WaitAndFindAtom(&x,&y,&z);
      ClearPointerV2(DWindow);
   
      if(!DoBreak(atom1,atom2)) ReqMessage(DWindow,"Unable to find link",0);
   
      /* Refresh the display */
      RefreshDisplay(1);
   }

   return(0); 
}

/***************************************************************************/
/*>IFFPlot(APTR object)
   --------------------
   Displays a file requester and writes the screen as an IFF-ILBM file.
   19.05.92 ANSIed
*/
IFFPlot(APTR object)
{
   static char    fname[SMALLBUFF],
                  fdir[SMALLBUFF],
                  file[SMALLBUFF];
   static UBYTE   firstcall = TRUE;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
   }
   
#ifdef __linux__
   /* GTK: the picture is written as a PNG */
   if(GetAFile(AslBase,DWindow,MyScreen,"Write PNG Picture",fname,fdir,file))
#else
   if(GetAFile(AslBase,DWindow,MyScreen,"Write IFF File",fname,fdir,file))
#endif
   {
      WaitPointer(DWindow);
      RefreshDisplay(0);
      WriteIFF(DWindow,MyScreen,file,1);
      ClearPointerV2(DWindow);
   }

   RefreshDisplay(0);
   return(0); 
}

/***************************************************************************/
/*>DepthCue(APTR object)
   ---------------------
   Toggle the depth cueing flag and set the colours as appropriate
   19.05.92 ANSIed
   08.12.92 Changed to use TOGGLE() macro
*/
DepthCue(APTR object)
{
   TOGGLE(DepthCueFlag);
   if(DepthCueFlag)
   {
      SetDCColours(MyScreen);
   }
   else
   {
      ResetDCColours(MyScreen);
   }
   RefreshDisplay(0);
   
   return(0); 
}

/***************************************************************************/
/*>ToBackScreen(APTR object)
   -------------------------
   Send the MoG screen to the back
   19.05.92 ANSIed
*/
ToBackScreen(APTR object)
{
   ScreenToBack(MyScreen);
   return(0); 
}

/***************************************************************************/
/*>SetPaper(APTR object)
   ---------------------
   Get paper size, EPSF flag and outline flag for PS output
   19.05.92 ANSIed
   08.12.92 Changed to use TOGGLE() macro
*/
extern struct  Requester   PaperRequesterStructure6;
extern struct  Gadget      PaperCANCEL;
extern struct  Gadget      PaperEPSF;
extern struct  Gadget      PaperOutline;
extern struct  Gadget      PaperXOffset;
extern struct  Gadget      PaperYOffset;
extern UBYTE               PaperPaperXSizeSIBuff[20],
                           PaperPaperYSizeSIBuff[20],
                           PaperPaperXOffsetSIBuff[20],
                           PaperPaperYOffsetSIBuff[20];
SetPaper(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   int saveEPSF,
       saveOUTL;
   struct IntuiMessage *message;
   ULONG Signals;
   ULONG MIClass;
   APTR  MIAddress;

   saveEPSF = EPSF;
   saveOUTL = boxit;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Put the current Sizes and offsets into the buffers */
   sprintf(PaperPaperXSizeSIBuff,"%6.3lf\0",PSxpicsize);
   sprintf(PaperPaperYSizeSIBuff,"%6.3lf\0",PSypicsize);
   sprintf(PaperPaperXOffsetSIBuff,"%6.3lf\0",PSxoffset);
   sprintf(PaperPaperYOffsetSIBuff,"%6.3lf\0",PSyoffset);
   
#ifdef __linux__
   {
      LxDialog *d = lx_dialog_new("PostScript Paper",NULL);
      int      xoff, yoff;
      lx_dialog_heading(d,"Size");
      lx_dialog_entry(d,"X:",PaperPaperXSizeSIBuff,20,"inches");
      lx_dialog_entry(d,"Y:",PaperPaperYSizeSIBuff,20,"inches");
      lx_dialog_heading(d,"Offset");
      xoff = lx_dialog_entry(d,"X:",PaperPaperXOffsetSIBuff,20,"inches");
      yoff = lx_dialog_entry(d,"Y:",PaperPaperYOffsetSIBuff,20,"inches");
      lx_dialog_heading(d,"Options");
      lx_dialog_toggle(d,"Encapsulated PostScript (EPSF)",&EPSF,xoff,yoff);
      lx_dialog_toggle(d,"Outline",&boxit,-1,-1);
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&PaperCANCEL;
      lx_dialog_free(d);
   }
#else
   if(EPSF)
      Select(&PaperEPSF);
   else
      Unselect(&PaperEPSF);
      
   if(boxit)
      Select(&PaperOutline);
   else
      Unselect(&PaperOutline);

   /* Do the requester */
   Request(&PaperRequesterStructure6,DWindow);
   if(Style3D) Make3D(&PaperRequesterStructure6,1,1,15,0);
   if(EPSF)
   {
      OffGadget(&PaperXOffset,DWindow,&PaperRequesterStructure6);
      OffGadget(&PaperYOffset,DWindow,&PaperRequesterStructure6);
   }
   else
   {
      OnGadget(&PaperXOffset,DWindow,&PaperRequesterStructure6);
      OnGadget(&PaperYOffset,DWindow,&PaperRequesterStructure6);
   }
   /* Wait till the user has satisfied the Requester */
   do
   {
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
      while(message=(struct IntuiMessage *)
            GetMsg(DWindow->UserPort))
      {
         /* On responding to the string gadget, or selecting the Cancel
            gadget, 2 messages are sent. The first is GADGETUP (why not
            down????) and the second is REQCLEAR. We need the address
            associated with the GADGETUP to check whether or not the
            Cancel gadget was selected.
         */
         if((MIClass = message->Class) == GADGETUP)
            MIAddress = message->IAddress;
#ifdef DEBUG
         printf("Message from requester %x,%d\n",MIClass,MIClass);
#endif
         ReplyMsg((struct Message *)message);
      }
      
      if (MIAddress == (APTR) &PaperEPSF)
      {
         TOGGLE(EPSF);
         if(EPSF)
         {
            OffGadget(&PaperXOffset,DWindow,&PaperRequesterStructure6);
            OffGadget(&PaperYOffset,DWindow,&PaperRequesterStructure6);
         }
         else
         {
            OnGadget(&PaperXOffset,DWindow,&PaperRequesterStructure6);
            OnGadget(&PaperYOffset,DWindow,&PaperRequesterStructure6);
         }
      }
      else if (MIAddress == (APTR) &PaperOutline)
      {
         TOGGLE(boxit);
      }
   } while (MIClass != REQCLEAR);
#endif


   /* If the user has cancelled return without doing anything */
   if (MIAddress == (APTR) &PaperCANCEL)
   {
      EPSF  = saveEPSF;
      boxit = saveOUTL;
   }
   else
   {
      sscanf(PaperPaperXSizeSIBuff,"%lf",&PSxpicsize);
      sscanf(PaperPaperYSizeSIBuff,"%lf",&PSypicsize);
      sscanf(PaperPaperXOffsetSIBuff,"%lf",&PSxoffset);
      sscanf(PaperPaperYOffsetSIBuff,"%lf",&PSyoffset);
   }
   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>SavePalette(APTR object)
   ------------------------
   Displays a file requester and saves the current palette from the Pen
   array. Filenames, etc are global and are used by both save and load
   palette.
   19.05.92 ANSIed
*/
char  pal_fname[SMALLBUFF],
      pal_fdir[SMALLBUFF],
      pal_file[SMALLBUFF];
UBYTE pal_firstcall = TRUE;

SavePalette(APTR object)
{
   struct FileHandle *fh;
   int               j;
   USHORT            R,G,B;
   char              buffer[SMALLBUFF];

   if(pal_firstcall)
   {
      pal_firstcall  = FALSE;
      pal_fname[0]   = '\0';
      getcd(0,pal_fdir);
      pal_file[0]    = '\0';
      fh             = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Save Palette",
               pal_fname,pal_fdir,pal_file))
   {
      if(CheckExt(DWindow,pal_file,"pal"))
      {
         if((fh=(struct FileHandle *)Open(pal_file,MODE_NEWFILE))==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
         }
         else
         {
            /* Save the palette */
            for(j=0; j<16; j++)
            {
               /* Update the Pen array */
               Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);
   
               /* Get RGB and write them to the file */
               R   = (Pen[j] >> 8) &0xF;
               G   = (Pen[j] >> 4) &0xF;
               B   = (Pen[j] >> 0) &0xF;
               sprintf(buffer,"PEN %3d %3d %3d %3d\n",j,R,G,B);
               myputs(fh,buffer);
            }
   
            Close((BPTR)fh);
         }
      }
   }

   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>LoadPalette(APTR object)
   ------------------------
   Displays a requester and reads a palette. Is actually the same as reading
   a defaults file and thus calls Interpret().
   19.05.92 ANSIed
*/
LoadPalette(APTR object)
{
   struct FileHandle *fh;

   if(pal_firstcall)
   {
      pal_firstcall  = FALSE;
      pal_fname[0]   = '\0';
      getcd(0,pal_fdir);
      pal_file[0]    = '\0';
      fh             = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Load Palette",
               pal_fname,pal_fdir,pal_file))
   {
      if(CheckExt(DWindow,pal_file,"pal"))
      {
         if((fh=(struct FileHandle *)Open(pal_file,MODE_OLDFILE))==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
         }
         else
         {
            /* Simply call the command interpreter with the setup flag clear */
            Interpret(fh,0);
            Close((BPTR)fh);
         }
      }
   }

   RefreshDisplay(0);
   return(0); 
}

/***************************************************************************/
/*>ReadDef(APTR object)
   --------------------
   Displays a file requester and reads a defaults file by calling the main
   command interpreter, Interpret(). Defaults to reading from the CON:
   device. If it is reading from CON: it temporarily puts the Workbench to 
   the front.
   19.05.92 ANSIed
*/
ReadDef(APTR object)
{
   static char       fname[SMALLBUFF],
                     fdir[SMALLBUFF],
                     file[SMALLBUFF];
   static UBYTE      firstcall = TRUE;
   struct FileHandle *fh;
   int               conflag   = FALSE,
                     ext_ok    = TRUE;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fdir[0]     = '\0';
#ifdef __linux__
      fname[0]    = '\0';
#else
      strcpy(fname,"CON:10/10/600/100/MoG-Control");
#endif
      file[0]     = '\0';
      fh          = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Read Defaults File",fname,fdir,file))
   {
      /* If it's the console set the flag */
      if(!strncmp(file,"CON:",4) || !strncmp(file,"con:",4)) conflag = TRUE;

      /* If it's not a console, check the extension */
      if(!conflag) ext_ok = CheckExt(DWindow,file,"def");
      
      if(ext_ok)  /* Extension will be OK if a console */
      {
         if((fh=(struct FileHandle *)Open(file,MODE_OLDFILE))==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
         }
         else
         {
            /* If its a console we need to refresh the screen and put the
               WBench to the front
            */
            if(conflag)
            {
               RefreshDisplay(0);
               WBenchToFront();
            }
            
            Interpret(fh,0);
            Close((BPTR)fh);
            
            /* If a console, put the WBench to the back again */
            if(conflag) WBenchToBack();
         }
      }
   }

   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>ReadCol(APTR object)
   --------------------
   Displays a file requester and reads a colouring file to specify zones, 
   atom and residue types.
   19.05.92 ANSIed
*/
ReadCol(APTR object)
{
   static char       fname[SMALLBUFF],
                     fdir[SMALLBUFF],
                     file[SMALLBUFF];
   static UBYTE      firstcall = TRUE;
   struct FileHandle *fh;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
      fh          = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Read Colouring File",fname,fdir,file))
   {
      if(CheckExt(DWindow,file,"col"))
      {
         if((fh=(struct FileHandle *)Open(file,MODE_OLDFILE))==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
         }
         else
         {
            Interpret(fh,0);
            Close((BPTR)fh);
         }
      }
   }

   RefreshDisplay(0);
   return(0); 
}

/***************************************************************************/
/*>SetColours(APTR object)
   -----------------------
   Displays a requester to set colours of atoms. Also builds list of atom
   colour specifications which have been used.
   19.05.92 ANSIed
*/
extern struct Requester ColourRequesterStructure7;
extern struct Gadget    ColourDoIt;
extern UBYTE            ColourColourRes1SIBuff[8];
extern UBYTE            ColourColourAtm1SIBuff[8];
extern UBYTE            ColourColourRes2SIBuff[8];
extern UBYTE            ColourColourAtm2SIBuff[8];
extern UBYTE            ColourColourAtTypeSIBuff[8];
extern UBYTE            ColourColourResTypeSIBuff[8];
extern UBYTE            ColourColourAtColSIBuff[2];
extern UBYTE            ColourColourTyColSIBuff[2];
extern UBYTE            ColourColourZoColSIBuff[2];
extern UBYTE            ColourColourLiColSIBuff[2];
SetColours(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   struct IntuiMessage *message;
   ULONG Signals;
   ULONG MIClass;
   APTR  MIAddress;
   int   col;
#ifdef __linux__
   LxDialog *d;
   int       lxr,
             lxj,
             lxk;
#endif

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Do the requester */
   ResetColourReq();
#ifdef __linux__
   {
      /* Linux: no pens. A colour button for each (the colour chooser:
         any of 16.7M colours), kept from one Set Colours to the next.
         No Link: (bonds are drawn in halves, in their atoms' colours).
         A script's entries: Atom 0-1, Type 2-3, Zone 4-6, Chain 7-8,
         Background 9, Dimming 10 */
      static int lxcol[4],
                 lxset = FALSE;
      static char lxchain[8];                   /* Chain: (empty: none) */
      int         lxback,                       /* Background:          */
                  lxdim;                        /* Dimming: (%)         */
      static const char *const atnames[1] = {"Atom Type"};
      static const char *const tynames[1] = {"Residue Type"};
      static const char *const zonames[2] = {"Res1","Res2"};
      static const char *const chnames[1] = {"Chain"};
      static const int   size1[1] = {8},
                         size2[2] = {8,8};
      void *atom[1] = {ColourColourAtTypeSIBuff},
           *type[1] = {ColourColourResTypeSIBuff},
           *zone[2] = {ColourColourRes1SIBuff, ColourColourRes2SIBuff},
           *chain[1] = {lxchain};
      if(!lxset)
      {
         for(lxj=0; lxj<4; lxj++) lxcol[lxj] = LxColour(1);
         lxset = TRUE;
      }
      d = lx_dialog_new("Set Colouring",
                        "Enter the data and choose the colours, then click "
                        "\xe2\x80\x98" "Apply" "\xe2\x80\x99 to make the "
                        "changes, or \xe2\x80\x98" "OK" "\xe2\x80\x99 to "
                        "make them and close (\xe2\x80\x98" "Cancel"
                        "\xe2\x80\x99 closes without making them).");
      lx_dialog_entries_colour(d,"Atom:",1,atom,size1,atnames,"Colour",
                               &lxcol[0]);
      lx_dialog_entries_colour(d,"Type:",1,type,size1,tynames,"Colour",
                               &lxcol[1]);
      lx_dialog_entries_colour(d,"Zone:",2,zone,size2,zonames,"Colour",
                               &lxcol[2]);
      /* A whole chain (entries 7 and 8) */
      lxchain[0] = '\0';
      lx_dialog_entries_colour(d,"Chain:",1,chain,size1,chnames,"Colour",
                               &lxcol[3]);
      /* The display's background (entry 9): as it is now, at first
         black (Colour > Background Colour the same) */
      lxback = LxColour(LxBackground);
      lx_dialog_entries_colour(d,"Background:",0,NULL,NULL,NULL,NULL,
                               &lxback);
      /* How much darker depth cueing makes what is behind (entry 10):
         0% as no depth cueing, 100% black; as it is now (33% at first)
      */
      lxdim = LxDimming;
      lx_dialog_scale(d,"Dimming:",&lxdim,0,100,"%");
      /* Buttons Reset, Apply (the Amiga's Do It!), Cancel (close, not
         applying what is in the dialog) and OK (Apply, then close) */
      lx_dialog_button(d,"_Reset",LX_USER);
      lx_dialog_button(d,"_Apply",LX_APPLY);

      /* Each Apply colours what the entries give: a chain first, the
         widest, then in the order the Amiga's Do It! did (zone, residue
         type, atom type), so each may colour part of it; Reset
         makes every atom and bond colour 1; OK applies and ends; Cancel
         ends */
      while((lxr = lx_dialog_run(d,"_OK",NULL)) != LX_CANCEL)
      {
         if(lxr == LX_USER)
         {
            for(lxj=0; lxj<NAtom; lxj++)
            {
               mol[lxj].atcol = LxColour(1);
               for(lxk=0; lxk<MAXLINK; lxk++)
                  mol[lxj].colour[lxk] = LxColour(1);
            }
         }
         else
         {
            if(strlen(lxchain))
               LxSetChainColour(lxchain,lxcol[3]);
            /* Zones by residue specification, with chains and insertion
               codes (linux/mog/colzone.c) */
            if(strlen(ColourColourRes1SIBuff) &&
               strlen(ColourColourRes2SIBuff))
               LxSetZoneColour(ColourColourRes1SIBuff,
                               ColourColourRes2SIBuff,lxcol[2]);
            if(strlen(ColourColourResTypeSIBuff))
               SetResColour(ColourColourResTypeSIBuff,lxcol[1]);
            if(strlen(ColourColourAtTypeSIBuff))
               SetAtomColour(ColourColourAtTypeSIBuff,lxcol[0]);
            ResetColourReq();
            lxchain[0] = '\0';
            lx_dialog_reload(d);
         }
         LxDimming = lxdim;
         if(lxback != LxColour(LxBackground))
         {
            LxBackground = lxback;
            RefreshDisplay(TRUE);           /* erased in the new colour */
         }
         else
         {
            RefreshDisplay(0);
         }
         if(lxr == LX_OK) break;
      }
      lx_dialog_free(d);
   }
#else
   Request(&ColourRequesterStructure7,DWindow);
   if(Style3D) Make3D(&ColourRequesterStructure7,1,1,15,0);
   /* Wait till the user has satisfied the Requester */
   do
   {
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
      while(message=(struct IntuiMessage *)
            GetMsg(DWindow->UserPort))
      {
         /* On responding to the string gadget, or selecting the Cancel
            gadget, 2 messages are sent. The first is GADGETUP (why not
            down????) and the second is REQCLEAR. We need the address
            associated with the GADGETUP to check whether or not the
            Cancel gadget was selected.
         */
         if((MIClass = message->Class) == GADGETUP)
            MIAddress = message->IAddress;
         ReplyMsg((struct Message *)message);
      }
      
      if (MIAddress == (APTR) &ColourDoIt)
      {
         /* Zone first */
         if(strlen(ColourColourRes1SIBuff) &&
            strlen(ColourColourRes2SIBuff))
         {
            int res1, res2;
            sscanf(ColourColourRes1SIBuff,"%d",&res1);
            sscanf(ColourColourRes2SIBuff,"%d",&res2);
            if(strlen(ColourColourZoColSIBuff))
            {
               sscanf(ColourColourZoColSIBuff,"%d",&col);
               col = RANGECHECK(col,0,15);
               SetZoneColour(res1,res2,col);
            }
         }
         /* Residue type */
         if(strlen(ColourColourResTypeSIBuff))
         {
            if(strlen(ColourColourTyColSIBuff))
            {
               sscanf(ColourColourTyColSIBuff,"%d",&col);
               col = RANGECHECK(col,0,15);
               SetResColour(ColourColourResTypeSIBuff,col);
            }
         }
         /* Atom type */
         if(strlen(ColourColourAtTypeSIBuff))
         {
            if(strlen(ColourColourAtColSIBuff))
            {
               sscanf(ColourColourAtColSIBuff,"%d",&col);
               col = RANGECHECK(col,0,15);
               SetAtomColour(ColourColourAtTypeSIBuff,col);
            }
         }
         /* Link type */
         if(strlen(ColourColourAtm1SIBuff) &&
            strlen(ColourColourAtm2SIBuff))
         {
            if(strlen(ColourColourLiColSIBuff))
            {
               sscanf(ColourColourLiColSIBuff,"%d",&col);
               col = RANGECHECK(col,0,15);
               SetLinkColour(ColourColourAtm1SIBuff,ColourColourAtm2SIBuff,col);
            }
         }
         RefreshDisplay(0);
         ResetColourReq();
         RefreshGadgets(&ColourGadgetList,DWindow,&ColourRequesterStructure7);

      }
   } while (MIClass != REQCLEAR);
#endif
   RefreshDisplay(0);

   return(0);
}

/***************************************************************************/
/*>ResetColourReq(void)
   --------------------
   Clears the items in the colour requester.
   19.05.92 ANSIed
*/
ResetColourReq(void)
{
   /* Blank the strings */
   ColourColourRes1SIBuff[0] = '\0';
   ColourColourAtm1SIBuff[0] = '\0';
   ColourColourRes2SIBuff[0] = '\0';
   ColourColourAtm2SIBuff[0] = '\0';
   ColourColourAtTypeSIBuff[0] = '\0';
   ColourColourResTypeSIBuff[0] = '\0';
   ColourColourAtColSIBuff[0] = '\0';
   ColourColourTyColSIBuff[0] = '\0';
   ColourColourZoColSIBuff[0] = '\0';
   ColourColourLiColSIBuff[0] = '\0';
   
   return(0);
}

/***************************************************************************/
/*>SaveAs(APTR object)
   -------------------
   Displays file requester and calls Save() to save the structure. The 
   filename, etc. are external so they can be shared by Save(). NULL routine
   if DEMO_VERSION is defined.
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION
SaveAs(APTR object)
{
   return(0);
}
#else

static char       SA_fname[SMALLBUFF],
                  SA_fdir[SMALLBUFF],
                  SA_file[SMALLBUFF];
UBYTE             SA_firstcall = TRUE;

SaveAs(APTR object)
{
   /* Nothing to save: WriteCoords() would read atom 0 of none */
   if(!NAtom)
   {
      ReqMessage(DWindow,"No structure to save.",0);
      RefreshDisplay(0);
      return(0);
   }
   if(SA_firstcall)
   {
      SA_fname[0]    = '\0';
      getcd(0,SA_fdir);
      SA_file[0]     = '\0';
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Write MOG File",
               SA_fname,SA_fdir,SA_file))
   {
      SA_firstcall   = FALSE;
      Save((APTR)1);
   }
   else
   {
      RefreshDisplay(0);
   }

   return(0);
}
#endif

/***************************************************************************/
/*>Save(APTR object)
   -----------------
   If a file name has previously been specified by SaveAs(), the structure 
   is saved under this name, otherwise a file requester is displayed first.
   NULL routine id DEMO_VERSION is defined.
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION
Save(APTR object)
{
   return(0);
}
#else

Save(APTR object)
{
   struct FileHandle *fh = NULL;

   /* Nothing to save: WriteCoords() would read atom 0 of none */
   if(!NAtom)
   {
      ReqMessage(DWindow,"No structure to save.",0);
      RefreshDisplay(0);
      return(0);
   }
   if(SA_firstcall)
   {
      SA_fname[0]    = '\0';
      getcd(0,SA_fdir);
      SA_file[0]     = '\0';
      if(!GetAFile(AslBase,DWindow,MyScreen,"Write MOG File",
                   SA_fname,SA_fdir,SA_file))
      {
         RefreshDisplay(0);
         return(0);
      }
      SA_firstcall   = FALSE;
   }
   
   if(CheckExt(DWindow,SA_file,"mog"))
   {
      if((fh=(struct FileHandle *)Open(SA_file,MODE_NEWFILE))==NULL)
      {
         ReqMessage(DWindow,"Unable to open file",0);
         SA_firstcall   = TRUE;
      }
      else
      {
         WaitPointer(DWindow);
         WriteCoords(fh);
         Close((BPTR)fh);
         ClearPointerV2(DWindow);
      }
   }
   RefreshDisplay(0);

   return(0);
}
#endif

#ifdef __linux__
#include "mog_convert.h"
#include "atomsel.h"

/***************************************************************************/
/*>LxReadMOGFile(char *file)
   -------------------------
   GTK: reads a MoG file and displays it, as OpenFile() does once it has
   the file's name. Returns TRUE if atoms were read.
*/
static int LxReadMOGFile(char *file)
{
   struct FileHandle *fh;

   if((fh = (struct FileHandle *)Open(file,MODE_OLDFILE)) == NULL)
   {
      ReqMessage(DWindow,"Unable to open file",0);
      RefreshDisplay(0);
      return(0);
   }
   ReadCoord(fh,0);
   if(NAtom)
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
   return(NAtom != 0);
}

/***************************************************************************/
/*>LxHasExt(char *file, char *ext)
   -------------------------------
   GTK: TRUE if file ends in .ext (any case)
*/
static int LxHasExt(char *file, char *ext)
{
   int fl = strlen(file),
       el = strlen(ext);
   return(fl > el && file[fl-el-1] == '.' &&
          !strcasecmp(file+fl-el,ext));
}

/***************************************************************************/
/*>ImportStructure(int type)
   -------------------------
   GTK: Project > Open > PDB File or CSSR File (type MC_PDB, MC_CSSR).
   Convert's routines make the file, all its atoms, a MoG file (in a
   temporary file), which is read as by Open > MoG File.
*/
static int LxImportFile(char *file, int type);
int ImportStructure(int type)
{
   static char       fname[2][SMALLBUFF],
                     fdir[2][SMALLBUFF],
                     file[2][SMALLBUFF];
   static int        firstcall[2] = {TRUE, TRUE};
   int               ok = FALSE;

   if(type != MC_CSSR) type = MC_PDB;
   if(firstcall[type])
   {
      firstcall[type] = FALSE;
      fname[type][0]  = '\0';
      getcd(0,fdir[type]);
      file[type][0]   = '\0';
   }
   if(GetAFile(AslBase,DWindow,MyScreen,
               type == MC_PDB ? "Read PDB File" : "Read CSSR File",
               fname[type],fdir[type],file[type]) &&
      ((type == MC_PDB  && (LxHasExt(file[type],"pdb") ||
                            LxHasExt(file[type],"ent"))) ||
       (type == MC_CSSR && LxHasExt(file[type],"cssr")) ||
       CheckExt(DWindow,file[type],type == MC_PDB ? "pdb" : "cssr")))
   {
      ok = LxImportFile(file[type],type);
   }
   if(!ok) RefreshDisplay(0);

   return(0);
}

/***************************************************************************/
/*>LxImportFile(char *file, int type)
   ----------------------------------
   GTK: reads a PDB or CSSR file (type MC_PDB, MC_CSSR), all its atoms,
   through a temporary MoG file. Returns TRUE if atoms were read.
*/
static int LxImportFile(char *file, int type)
{
   const char *err;
   char       tmp[SMALLBUFF];
   int        ok = FALSE;

   if(!mc_temp_file(tmp,sizeof(tmp),".mog"))
   {
      ReqMessage(DWindow,"Unable to make a temporary file",0);
   }
   else
   {
      WaitPointer(DWindow);
      err = mc_to_mog(file,type,MC_ALL,tmp);
      ClearPointerV2(DWindow);
      if(err)
         ReqMessage(DWindow,(char *)err,0);
      else
      {
         /* fewer-atom versions (Atom Selection) for PDB files only */
         lx_sel_source(type == MC_PDB);
         ok = LxReadMOGFile(tmp);
         lx_sel_source(TRUE);
      }
      remove(tmp);
   }
   return(ok);
}

/***************************************************************************/
/*>LxLoadFile(char *file)
   ----------------------
   GTK: the file given on the command line (mog FILE): a MoG, PDB or CSSR
   file, as its extension says (.mog; .pdb or .ent; .cssr; any case).
   Returns TRUE if atoms were read.
*/
int LxLoadFile(char *file)
{
   int ok = FALSE;

   if(LxHasExt(file,"mog"))
      ok = LxReadMOGFile(file);
   else if(LxHasExt(file,"pdb") || LxHasExt(file,"ent"))
      ok = LxImportFile(file,MC_PDB);
   else if(LxHasExt(file,"cssr"))
      ok = LxImportFile(file,MC_CSSR);
   else
      ReqMessage(DWindow,
                 "Unknown file type: MoG reads .mog, .pdb, .ent and "
                 ".cssr files",0);
   if(!ok) RefreshDisplay(0);
   return(ok);
}

/***************************************************************************/
/*>ExportStructure(int type, int ask)
   ----------------------------------
   GTK: Project > Save As > PDB File or CSSR File (type MC_PDB, MC_CSSR;
   ask TRUE), and Save > PDB File or CSSR File (ask FALSE: as Save, the
   name last given for that type, asking only if there is none). The
   structure is written as by Save (to a temporary file), which
   UnConvert's routines make a PDB or CSSR file.
*/
int ExportStructure(int type, int ask)
{
   static char       fname[2][SMALLBUFF],
                     fdir[2][SMALLBUFF],
                     file[2][SMALLBUFF];
   static int        firstcall[2] = {TRUE, TRUE},
                     named[2]     = {FALSE, FALSE};
   struct FileHandle *fh;
   const char        *err;
   char              tmp[SMALLBUFF];

   if(type != MC_CSSR) type = MC_PDB;
   if(firstcall[type])
   {
      firstcall[type] = FALSE;
      fname[type][0]  = '\0';
      getcd(0,fdir[type]);
      file[type][0]   = '\0';
   }
   if(!NAtom)
   {
      ReqMessage(DWindow,"No structure to save.",0);
      RefreshDisplay(0);
      return(0);
   }
   if(ask || !named[type])
   {
      if(!GetAFile(AslBase,DWindow,MyScreen,
                   type == MC_PDB ? "Write PDB File" : "Write CSSR File",
                   fname[type],fdir[type],file[type]))
      {
         RefreshDisplay(0);
         return(0);
      }
      named[type] = TRUE;
   }
   if((type == MC_PDB  && (LxHasExt(file[type],"pdb") ||
                           LxHasExt(file[type],"ent"))) ||
      (type == MC_CSSR && LxHasExt(file[type],"cssr")) ||
      CheckExt(DWindow,file[type],type == MC_PDB ? "pdb" : "cssr"))
   {
      tmp[0] = '\0';
      if(!mc_temp_file(tmp,sizeof(tmp),".mog") ||
         (fh = (struct FileHandle *)Open(tmp,MODE_NEWFILE)) == NULL)
      {
         ReqMessage(DWindow,"Unable to make a temporary file",0);
      }
      else
      {
         WaitPointer(DWindow);
         WriteCoords(fh);
         Close((BPTR)fh);
         err = mc_from_mog(tmp,type,file[type]);
         ClearPointerV2(DWindow);
         if(err)
         {
            ReqMessage(DWindow,(char *)err,0);
            named[type] = FALSE;          /* as Save: ask next time */
         }
      }
      if(tmp[0]) remove(tmp);
   }
   RefreshDisplay(0);

   return(0);
}
#endif
/***************************************************************************/
/*>MoveAtoms(APTR object)
   ----------------------
   Calls MakeGroups() to defines groups then waits for the user to click
   on an atom. Sets flag so transformations act only on the group containing
   this atom.
   19.05.92 ANSIed
   08.12.92 Changed to use TOGGLE() macro
*/
MoveAtoms(APTR object)
{
   REAL x,y,z;
   
   TOGGLE(DoGroups);
   
   if(NAtom < 4)
   {
      ReqMessage(DWindow,"Too few atoms.",0);
      Uncheck(&MenuGroup);
      DoGroups = FALSE;
   }
   else if(DoGroups)
   {
      /* Clear the group flags and define groups */
      if(MakeGroups()) /* Returns 0, if there was an error */
      {
         /* Wait for a mouse click to see which group we're handling */
         OnePointer(DWindow);
         centreatom  = WaitAndFindAtom(&x,&y,&z);
         if(centreatom >= 0)
         {
            GroupMenusOff(1);
            group = mol[centreatom].group;
#ifdef CENTREGROUP
            CalcCofG();
#else
            CofG[0]  = mol[centreatom].x;
            CofG[1]  = mol[centreatom].y;
            CofG[2]  = mol[centreatom].z;
            TCofG[0] = mol[centreatom].truex;
            TCofG[1] = mol[centreatom].truey;
            TCofG[2] = mol[centreatom].truez;
#endif
         }
         ClearPointerV2(DWindow);
      }
      /* Errors are handled in MakeGroups() */
   }

   if(!DoGroups) GroupMenusOn(1);

   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>CalcView(APTR object)
   ---------------------
   Calculates the current view matrix by LSQ fitting and displays the matrix
   19.05.92 ANSIed
*/
CalcView(APTR object)
{
   int   j;
   REAL cg1[3],
         cg2[3],
         rm[3][3];
   char  buff1[40],
         buff2[40],
         buff3[40];
   
   /* Copy in the coordinates and find CofG's */
   cg1[0] = cg1[1] = cg1[2] = 0.0;
   cg2[0] = cg2[1] = cg2[2] = 0.0;
   for (j=0;j<NAtom;j++)
   {
      fit_true[j].x = mol[j].truex;
      fit_true[j].y = mol[j].truey;
      fit_true[j].z = mol[j].truez;
      cg1[0]   += fit_true[j].x;
      cg1[1]   += fit_true[j].y;
      cg1[2]   += fit_true[j].z;
      
      fit_disp[j].x = mol[j].x;
      fit_disp[j].y = mol[j].y;
      fit_disp[j].z = mol[j].z;
      cg2[0]   += fit_disp[j].x;
      cg2[1]   += fit_disp[j].y;
      cg2[2]   += fit_disp[j].z;
   }
   cg1[0] /= NAtom;
   cg1[1] /= NAtom;
   cg1[2] /= NAtom;
   cg2[0] /= NAtom;
   cg2[1] /= NAtom;
   cg2[2] /= NAtom;
   
   /* Move to origin */
   for(j=0;j<NAtom;j++)
   {
      fit_true[j].x -= cg1[0];
      fit_true[j].y -= cg1[1];
      fit_true[j].z -= cg1[2];

      fit_disp[j].x -= cg2[0];
      fit_disp[j].y -= cg2[1];
      fit_disp[j].z -= cg2[2];
   }
   
   /* Fit */
   if(!matfit(fit_true,fit_disp,rm,NAtom,0,NULL,0,0))
   {
      ReqMessage(DWindow,"Fewer than 2 reference points.",0);
      RefreshDisplay(0);
      return(0);
   }

   /* Move back from origin */
   for(j=0;j<NAtom;j++)
   {
      fit_true[j].x += cg1[0];
      fit_true[j].y += cg1[1];
      fit_true[j].z += cg1[2];

      fit_disp[j].x += cg2[0];
      fit_disp[j].y += cg2[1];
      fit_disp[j].z += cg2[2];
   }
   
   sprintf(buff1,"%7.4lf %7.4lf %7.4lf",rm[0][0],rm[0][1],rm[0][2]);
   sprintf(buff2,"%7.4lf %7.4lf %7.4lf",rm[1][0],rm[1][1],rm[1][2]);
   sprintf(buff3,"%7.4lf %7.4lf %7.4lf",rm[2][0],rm[2][1],rm[2][2]);

   ReqMessage4(DWindow,"Rotation matrix",buff1,buff2,buff3,0);
   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>CentreAtom(APTR object)
   -----------------------
   Waits for the user to click on an atom and centres the display on this
   atom.
   19.05.92 ANSIed
*/
CentreAtom(APTR object)
{
   int   j,
         atom;
   REAL x,y,z;
   
   if(NAtom)
   {
      OnePointer(DWindow);
      atom = WaitAndFindAtom(&x,&y,&z);
      x = mol[atom].x;
      y = mol[atom].y;
      z = mol[atom].z;
      
      for(j=0;j<NAtom;j++)
      {
         mol[j].x -= x;
         mol[j].y -= y;
         mol[j].z -= z;
      }
      MakeDispArray();
      RefreshDisplay(1);
      ClearPointerV2(DWindow);
   }

   return(0); 
}

/***************************************************************************/
/*>SetTor(APTR object)
   -------------------
   Waits for the user to click on 4 atoms. The atoms connected to the last
   atom clicked then become mobile and may be rotated as a torsion group.
   Calls MakeTorsionGroup() to flag the mobile atoms.
   19.05.92 ANSIed
   08.12.92 Changed to use TOGGLE() macro
*/
SetTor(APTR object)
{
   int   atom1,
         atom2,
         ok,
         j;
   REAL x,y,z;
   
   TOGGLE(DoTorsion);
   
   if(NAtom<4)
   {
      ReqMessage(DWindow,"Too few atoms.",0);
      DoTorsion = FALSE;
      Uncheck(&MenuTorsion);
   }
   else if(DoTorsion)
   {
#ifdef __linux__
      /* Linux: the molecule can be turned, moved and zoomed while the
         atoms are picked, so it is drawn then: as usual, not yet in
         Torsion mode, whose group and atoms are not set yet (else its
         angle is NaN, and, before any group is made, every atom is in
         group 0, colour 0, the background's) */
      DoTorsion = FALSE;
#endif
      FourPointer(DWindow);
      tor3 = WaitAndFindAtom(&x,&y,&z);
      ThreePointer(DWindow);
      atom1 = WaitAndFindAtom(&x,&y,&z);
      TwoPointer(DWindow);
      atom2 = WaitAndFindAtom(&x,&y,&z);
      OnePointer(DWindow);
      tor4 = WaitAndFindAtom(&x,&y,&z);
      ClearPointerV2(DWindow);
#ifdef __linux__
      DoTorsion = TRUE;
#endif

      /* Check these atoms are linked */
      ok = FALSE;
      for(j=0;j<MAXLINK && mol[atom1].link[j];j++)
         if(atom1 + mol[atom1].link[j] == atom2) ok = TRUE;
      if(!ok)
         for(j=0;j<MAXLINK && mol[atom2].link[j];j++)
            if(atom2 + mol[atom2].link[j] == atom1) ok = TRUE;
            
      /* If not give a message to abort */
      if(!ok)
      {
         ReqMessage(DWindow,"Atoms are not linked.",0);
         DoTorsion = FALSE;
         Uncheck(&MenuTorsion);
      }
      else
      {
         /* Work out which atoms are in the group */
         if(!MakeTorsionGroup(atom1,atom2))
         {
            ReqMessage(DWindow,"Unable to define torsion group.",0);
            DoTorsion = FALSE;
            group = 0;
            Uncheck(&MenuTorsion);
         }
      }
   }

   if(DoTorsion)
      GroupMenusOff(2);
   else
      GroupMenusOn(2);
#ifdef __linux__
   /* Linux: the panel's Torsion buttons, only in Torsion mode */
   LxTorsionButtons();
#endif

   RefreshDisplay((DoTorsion ? 0 : 1));

   return(0); 
}

/***************************************************************************/
/*>CPKSetup(APTR object)
   ---------------------
   Display and process setup requester for CPK spacefilling program
   19.05.92 ANSIed
*/
extern struct Requester CPKRequesterStructure8;
extern struct Gadget    CPKPreview;
extern struct Gadget    CPKShade;
extern struct Gadget    CPKRayT;
extern struct Gadget    CPKHAM;
extern struct Gadget    CPKEHB;
extern struct Gadget    CPKShiny;
extern struct Gadget    CPKMatt;
extern struct Gadget    CPKCANCEL;
extern struct Gadget    CPKFull;
extern struct Gadget    CPKHalf;
extern struct Gadget    CPKQuarter;
extern struct Gadget    CPKEighth;
extern UBYTE  CPKCPKBackRSIBuff[8];
extern UBYTE  CPKCPKBackGSIBuff[8];
extern UBYTE  CPKCPKBackBSIBuff[8];
extern UBYTE  CPKCPKAmbRSIBuff[8];
extern UBYTE  CPKCPKAmbGSIBuff[8];
extern UBYTE  CPKCPKAmbBSIBuff[8];
extern UBYTE  CPKCPKYOffSIBuff[8];
CPKSetup(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   int      saveMode,
            saveDisplay,
            saveSurface;
   struct   IntuiMessage *message;
   ULONG    Signals;
   ULONG    MIClass;
   APTR     MIAddress;
#ifdef __linux__
   int      lxrun = FALSE;            /* Run pressed: settings, then CPK */
#endif

   saveMode    = CPKMode;
   saveDisplay = CPKDisplay;
   saveSurface = CPKSurface;   

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Put the current Sizes and offsets into the buffers */
   sprintf(CPKCPKBackRSIBuff,"%-5.3lf\0",CPKBack[0]);
   sprintf(CPKCPKBackGSIBuff,"%-5.3lf\0",CPKBack[1]);
   sprintf(CPKCPKBackBSIBuff,"%-5.3lf\0",CPKBack[2]);
   sprintf(CPKCPKAmbRSIBuff, "%-5.3lf\0",CPKAmb[0]);
   sprintf(CPKCPKAmbGSIBuff, "%-5.3lf\0",CPKAmb[1]);
   sprintf(CPKCPKAmbBSIBuff, "%-5.3lf\0",CPKAmb[2]);
   sprintf(CPKCPKYOffSIBuff, "%-3d",    CPKYoff);
   
   /* Set the mutual exclude gadgets */
   Unhighlight(&CPKPreview);
   Unhighlight(&CPKShade);
   Unhighlight(&CPKRayT);
   switch(CPKMode)
   {
      case 1: Highlight(&CPKPreview);
              break;
      case 2: Highlight(&CPKShade);
              break;
      case 3: Highlight(&CPKRayT);
              break;
   }
   Unhighlight(&CPKHAM);
   Unhighlight(&CPKEHB);
   switch(CPKDisplay)
   {
      case 1: Highlight(&CPKHAM);
              break;
      case 2: Highlight(&CPKEHB);
              break;
   }
   Unhighlight(&CPKShiny);
   Unhighlight(&CPKMatt);
   switch(CPKSurface)
   {
      case 1: Highlight(&CPKShiny);
              break;
      case 2: Highlight(&CPKMatt);
              break;
   }
   Unhighlight(&CPKFull);
   Unhighlight(&CPKHalf);
   Unhighlight(&CPKQuarter);
   Unhighlight(&CPKEighth);
   switch(CPKSize)
   {
      case 1: Highlight(&CPKFull);
              break;
      case 2: Highlight(&CPKHalf);
              break;
      case 4: Highlight(&CPKQuarter);
              break;
      case 8: Highlight(&CPKEighth);
              break;
      default: Highlight(&CPKFull);
   }

#ifdef __linux__
   /* No Display (HAM or EHB: the Amiga's screen modes, which CPK on
      Linux does not use; CPKDisplay is kept as it is). Run takes the
      settings as OK does, then runs CPK, as Space Fill > Run CPK does
   */
   {
      static const char *const modes[3]    = {"Preview","Shade","Ray Trace"};
      static const char *const surfaces[2] = {"Shiny","Matt"};
      static const char *const sizes[4]    = {"Full","1/2","1/4","1/8"};
      static const char *const rgb[3]      = {"R","G","B"};
      static const int         size8[3]    = {8,8,8};
      static const int         modev[3]    = {1,2,3},
                               twov[2]     = {1,2},
                               sizev[4]    = {1,2,4,8};
      void *back[3] = {CPKCPKBackRSIBuff,CPKCPKBackGSIBuff,CPKCPKBackBSIBuff},
           *amb[3]  = {CPKCPKAmbRSIBuff, CPKCPKAmbGSIBuff, CPKCPKAmbBSIBuff};
      LxDialog *d = lx_dialog_new("CPK Setup",NULL);
      int       r;
      if(CPKSize!=1 && CPKSize!=2 && CPKSize!=4 && CPKSize!=8) CPKSize = 1;
      lx_dialog_choice(d,"Mode:",&CPKMode,3,modes,modev);
      lx_dialog_choice(d,"Surface:",&CPKSurface,2,surfaces,twov);
      lx_dialog_choice(d,"Size:",&CPKSize,4,sizes,sizev);
      lx_dialog_heading(d,"Lighting (use values between 0.0 and 1.0)");
      lx_dialog_entries(d,"Background:",3,back,size8,rgb);
      lx_dialog_entries(d,"Ambient Light:",3,amb,size8,rgb);
      lx_dialog_entry(d,"Screen Y-Offset:",CPKCPKYOffSIBuff,8,NULL);
      lx_dialog_button(d,"_Run",LX_USER);
      r = lx_dialog_run(d,"_OK",NULL);
      MIAddress = r ? NULL : (APTR)&CPKCANCEL;
      lxrun     = (r == LX_USER);
      lx_dialog_free(d);
   }
#else
   /* Do the requester */
   Request(&CPKRequesterStructure8,DWindow);
   if(Style3D) Make3D(&CPKRequesterStructure8,1,1,15,0);
   /* Wait till the user has satisfied the Requester */
   do
   {
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
      while(message=(struct IntuiMessage *)
            GetMsg(DWindow->UserPort))
      {
         /* On responding to the string gadget, or selecting the Cancel
            gadget, 2 messages are sent. The first is GADGETUP (why not
            down????) and the second is REQCLEAR. We need the address
            associated with the GADGETUP to check whether or not the
            Cancel gadget was selected.
         */
         if((MIClass = message->Class) == GADGETUP)
            MIAddress = message->IAddress;
         ReplyMsg((struct Message *)message);
      }
      
      if (MIAddress == (APTR) &CPKPreview)                  /****** Mode ******/
      {
         Highlight(&CPKPreview);
         Unhighlight(&CPKShade);
         Unhighlight(&CPKRayT);
         RefreshGList(&CPKPreview,DWindow,&CPKRequesterStructure8,3);
         CPKMode = 1;
      }
      else if (MIAddress == (APTR) &CPKShade)
      {
         Unhighlight(&CPKPreview);
         Highlight(&CPKShade);
         Unhighlight(&CPKRayT);
         RefreshGList(&CPKPreview,DWindow,&CPKRequesterStructure8,3);
         CPKMode = 2;
      }
      else if (MIAddress == (APTR) &CPKRayT)
      {
         Unhighlight(&CPKPreview);
         Unhighlight(&CPKShade);
         Highlight(&CPKRayT);
         RefreshGList(&CPKPreview,DWindow,&CPKRequesterStructure8,3);
         CPKMode = 3;
      }
      else if (MIAddress == (APTR) &CPKHAM)                 /****** Display ******/
      {
         Highlight(&CPKHAM);
         Unhighlight(&CPKEHB);
         RefreshGList(&CPKHAM,DWindow,&CPKRequesterStructure8,2);
         CPKDisplay = 1;
      }
      else if (MIAddress == (APTR) &CPKEHB)
      {
         Unhighlight(&CPKHAM);
         Highlight(&CPKEHB);
         RefreshGList(&CPKHAM,DWindow,&CPKRequesterStructure8,2);
         CPKDisplay = 2;
      }
      else if (MIAddress == (APTR) &CPKShiny)               /****** Surface ******/
      {
         Highlight(&CPKShiny);
         Unhighlight(&CPKMatt);
         RefreshGList(&CPKShiny,DWindow,&CPKRequesterStructure8,2);
         CPKSurface = 1;
      }
      else if (MIAddress == (APTR) &CPKMatt)
      {
         Unhighlight(&CPKShiny);
         Highlight(&CPKMatt);
         RefreshGList(&CPKShiny,DWindow,&CPKRequesterStructure8,2);
         CPKSurface = 2;
      }
      else if (MIAddress == (APTR) &CPKFull)                /****** Size ******/
      {
         Highlight(&CPKFull);
         Unhighlight(&CPKHalf);
         Unhighlight(&CPKQuarter);
         Unhighlight(&CPKEighth);
         RefreshGList(&CPKFull,DWindow,&CPKRequesterStructure8,4);
         CPKSize = 1;
      }
      else if (MIAddress == (APTR) &CPKHalf)
      {
         Unhighlight(&CPKFull);
         Highlight(&CPKHalf);
         Unhighlight(&CPKQuarter);
         Unhighlight(&CPKEighth);
         RefreshGList(&CPKFull,DWindow,&CPKRequesterStructure8,4);
         CPKSize = 2;
      }
      else if (MIAddress == (APTR) &CPKQuarter)
      {
         Unhighlight(&CPKFull);
         Unhighlight(&CPKHalf);
         Highlight(&CPKQuarter);
         Unhighlight(&CPKEighth);
         RefreshGList(&CPKFull,DWindow,&CPKRequesterStructure8,4);
         CPKSize = 4;
      }
      else if (MIAddress == (APTR) &CPKEighth)
      {
         Unhighlight(&CPKFull);
         Unhighlight(&CPKHalf);
         Unhighlight(&CPKQuarter);
         Highlight(&CPKEighth);
         RefreshGList(&CPKFull,DWindow,&CPKRequesterStructure8,4);
         CPKSize = 8;
      }
   } while (MIClass != REQCLEAR);
#endif


   /* If the user has cancelled return without doing anything */
   if (MIAddress == (APTR) &CPKCANCEL)
   {
      CPKMode    = saveMode;
      CPKDisplay = saveDisplay;
      CPKSurface = saveSurface;
   }
   else
   {
      sscanf(CPKCPKBackRSIBuff,"%lf",&CPKBack[0]);
      sscanf(CPKCPKBackGSIBuff,"%lf",&CPKBack[1]);
      sscanf(CPKCPKBackBSIBuff,"%lf",&CPKBack[2]);
      sscanf(CPKCPKAmbRSIBuff, "%lf",&CPKAmb[0]);
      sscanf(CPKCPKAmbGSIBuff, "%lf",&CPKAmb[1]);
      sscanf(CPKCPKAmbBSIBuff, "%lf",&CPKAmb[2]);
      sscanf(CPKCPKYOffSIBuff, "%d",&CPKYoff);

      CPKBack[0] = RANGECHECK(CPKBack[0],0.0,1.0);
      CPKBack[1] = RANGECHECK(CPKBack[1],0.0,1.0);
      CPKBack[2] = RANGECHECK(CPKBack[2],0.0,1.0);
      CPKAmb[0]  = RANGECHECK(CPKAmb[0], 0.0,1.0);
      CPKAmb[1]  = RANGECHECK(CPKAmb[1], 0.0,1.0);
      CPKAmb[2]  = RANGECHECK(CPKAmb[2], 0.0,1.0);
      CPKYoff    = RANGECHECK(CPKYoff,   0,  190);
   }
   RefreshDisplay(0);
#ifdef __linux__
   if(lxrun) RunCPK(object);
#endif

   return(0);
}

/***************************************************************************/
/*>Highlight(struct Gadget *gadget)
   --------------------------------
   Highlight a gadget by changing the pen colour
   19.05.92 ANSIed
*/
Highlight(struct Gadget *gadget)
{
   gadget->GadgetText->FrontPen = 0;
   return(0);
}

/***************************************************************************/
/*>Unhighlight(struct Gadget *gadget)
   ----------------------------------
   Unhighlight a gadget by changing the pen colour
   19.05.92 ANSIed
*/
Unhighlight(struct Gadget *gadget)
{
   gadget->GadgetText->FrontPen = 1;
   return(0);
}

/***************************************************************************/
/*>RunCPK(APTR object)
   -------------------
   Writes a CPK control file and runs the program. The filename for the 
   control file is created from the current date and time. If DEMO_VERSION
   is defined this is a NULL routine. If the global CPKDispose flag is set, 
   the control file will be deleted after CPK has been run.
   19.05.92 ANSIed
*/
#ifdef DEMO_VERSION
RunCPK(APTR object)
{
   return(0);
}
#else

#include <time.h>
RunCPK(APTR object)
{
   struct tm *time_struc;
   long   time_value;
   char   file[SMALLBUFF],
          direc[SMALLBUFF],
          buffer[160];
   int    j,
          NIn,
          PenNum;
   struct FileHandle *fh=NULL;
   REAL  R,G,B,
          rad;

   time(&time_value);
   time_struc = localtime(&time_value);
   sprintf(file,"%s",asctime(time_struc));
   for(j=0;j<strlen(file);j++) if(file[j] == ' ' || file[j] == ':') file[j] = '-';
   TERMINATE(file);
   strcat(file,".cpk");
   
   fh = (struct FileHandle *)Open(file,MODE_NEWFILE);
   if(!fh)
   {
      ReqMessage(DWindow,"Unable to open CPK file",0);
      return(0);
   }
   
   WaitPointer(DWindow);

   if(CPKYoff)
   {
      sprintf(buffer,"YPOSITION %d\n",CPKYoff);
      myputs(fh,buffer);
   }

   sprintf(buffer,"BACKGROUND %lf %lf %lf\n",(REAL)CPKBack[0],
                                          (REAL)CPKBack[1],
                                          (REAL)CPKBack[2]);
   myputs(fh,buffer);
   sprintf(buffer,"AMBIENT %lf %lf %lf\n",   (REAL)CPKAmb[0],
                                          (REAL)CPKAmb[1],
                                          (REAL)CPKAmb[2]);
   myputs(fh,buffer);

   switch(CPKDisplay)
   {
      case 1: myputs(fh,"HAM\n");
              break;
      case 2: myputs(fh,"EHB\n");
              break;
   }
   switch(CPKSurface)
   {
      case 1: myputs(fh,"SHINY\n");
              break;
      case 2: myputs(fh,"MATT\n");
              break;
   }
   
   sprintf(buffer,"SIZE %d\n",CPKSize);
   myputs(fh,buffer);

   /* Count the number of spheres within the display limits */
   for(j=0, NIn = 0; j<NAtom; j++) 
      if(mol[j].dispx > 0 && mol[j].dispx < ScrWidth &&
         mol[j].dispy > 0 && mol[j].dispy < ScrHeight)  NIn++;
   sprintf(buffer,"SPHERE %d\n",NIn);
   myputs(fh,buffer);

   /* Put these spheres to the file */
   for(j=0; j<NAtom; j++)
   {
      if(mol[j].dispx > 0 && mol[j].dispx < ScrWidth &&
         mol[j].dispy > 0 && mol[j].dispy < ScrHeight)
      {
         PenNum = mol[j].atcol;
#ifdef __linux__
         /* Linux: the atom's colour itself (LX_RGB | 0xRRGGBB) */
         R   = (REAL)((lx_rgb(PenNum) >> 16) & 0xFF)/255.0;
         G   = (REAL)((lx_rgb(PenNum) >>  8) & 0xFF)/255.0;
         B   = (REAL)((lx_rgb(PenNum) >>  0) & 0xFF)/255.0;
#else
         PenNum = RANGECHECK(PenNum,0,15);
         
         R   = (REAL)((Pen[PenNum] >> 8) & 0xF)/15.0;
         G   = (REAL)((Pen[PenNum] >> 4) & 0xF)/15.0;
         B   = (REAL)((Pen[PenNum] >> 0) & 0xF)/15.0;
#endif
         switch(mol[j].atnam[0])
         {
            case 'C':   rad = 1.7;
                        break;
            case 'N':   rad = 1.7;
                        break;
            case 'O':   rad = 1.35;
                        break;
            case 'S':   rad = 1.7;
                        break;
            case 'H':   rad = 1.0;
                        break;
            default:    rad = 1.7;
                        break;
         }

         sprintf(buffer,"%lf %lf %lf %lf %lf %lf %lf %-4s %-4s %d\n",
                 mol[j].x, mol[j].y, mol[j].z,
                 R,        G,        B,
                 rad,
                 mol[j].atnam, mol[j].resnam, mol[j].resnum);
         myputs(fh,buffer);
      }
   }
   
   switch(CPKMode)
   {
      case 1: myputs(fh,"PREVIEW\n");           /* V1.3 */
              break;
      case 2: myputs(fh,"RENDER SHADE\n");      /* V1.3 */
              break;
      case 3: myputs(fh,"RENDER RT\n");         /* V1.3 */
              break;
   }
   
   Close((BPTR)fh);
   
   strcpy(buffer,"mog:cpk >nil: ");
   getcd(0,direc);
   strcat(buffer,direc);
   if(buffer[strlen(buffer-1)] != ':') strcat(buffer,"/");
   strcat(buffer,file);
   
   system(buffer);   
   if(CPKDispose)
   {
      remove(file);
   }
   ClearPointerV2(DWindow);
   
   return(0);
}
#endif

/***************************************************************************/
/*>PSPlot(APTR object)
   -------------------
   Displays a file requester and opens a file for a PS plot. Calls the main
   plotting routine, doPSPlot().
   19.05.92 ANSIed
*/
PSPlot(APTR object)
{
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];
   static UBYTE   firstcall = TRUE;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
      PSFile      = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Write PostScript File",fname,fdir,file))
   {
      if((PSFile=(struct FileHandle *)Open(file,MODE_NEWFILE))==NULL)
      {
         ReqMessage(DWindow,"Unable to open file",0);
      }
      else
      {
         WaitPointer(DWindow);
         doPSPlot(file);
         Close((BPTR)PSFile);
         ClearPointerV2(DWindow);
      }
   }

   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>HPGLPlot(APTR object)
   ---------------------
   Displays a file requester and opens a file for a HPGL plot. Calls the main
   plotting routine, doHPGLPlot().
   19.05.92 ANSIed
*/
HPGLPlot(APTR object)
{
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];
   static UBYTE   firstcall = TRUE;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fdir[0]     = '\0';
      strcpy(fname,"PLT:");
      file[0]     = '\0';
      HPGLFile    = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Write HPGL File",fname,fdir,file))
   {
      if((HPGLFile=(struct FileHandle *)Open(file,MODE_NEWFILE))==NULL)
      {
         ReqMessage(DWindow,"Unable to open file",0);
      }
      else
      {
         WaitPointer(DWindow);
         doHPGLPlot();
         Close((BPTR)HPGLFile);
         ClearPointerV2(DWindow);
      }
   }

   RefreshDisplay(0);

   return(0); 
}

/***************************************************************************/
/*>WriteDef(APTR object)
   ---------------------
   Displays a file requester and writes a defaults file from the current
   settings by calling doWriteDef().
   19.05.92 ANSIed
*/
WriteDef(APTR object)
{
   static char       fname[SMALLBUFF],
                     fdir[SMALLBUFF],
                     file[SMALLBUFF];
   static UBYTE      firstcall = TRUE;
   struct FileHandle *fh;
               
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
      fh          = NULL;
   }
   
   if(GetAFile(AslBase,DWindow,MyScreen,"Write Defaults File",fname,fdir,file))
   {
      if(CheckExt(DWindow,file,"def"))
      {
         if((fh=(struct FileHandle *)Open(file,MODE_NEWFILE))==NULL)
         {
            ReqMessage(DWindow,"Unable to open file",0);
         }
         else
         {
            WaitPointer(DWindow);
            doWriteDef(fh);
            Close((BPTR)fh);
            ClearPointerV2(DWindow);
         }
      }
   }

   RefreshDisplay(0);
   return(0); 
}

/***************************************************************************/
/*>KillUnlinked(APTR object)
   -------------------------
   Remove any unlinked atoms from the structure. First displays an `Are You
   Sure?' requester.
   19.05.92 ANSIed
   13.07.93 Changed to take object parameter
*/
KillUnlinked(APTR object)
{
   int j,
       k,
       linknum,
       NKill;
   int *atomlist;
   
   if(ReqMessage2(DWindow,"Kill unlinked atoms.","Are You Sure?",1))
   {
      /* Allocate array space */
      atomlist = (int *)malloc(NAtom * MAXLINK * sizeof(int));
      if(!atomlist)
      {
         ReqMessage2(DWindow,"Unable to allocate memory","to kill atoms",0);
         return(0);
      }
      
      /* Copy atom numbers into atomlist array */
      for(j=0; j<NAtom; j++)
      {
         linknum = 0;
         for(k=0; k<MAXLINK; k++) atomlist[j*MAXLINK + k] = 0;
         while((linknum < MAXLINK) && mol[j].link[linknum] != 0)
         {
            atomlist[j*MAXLINK + linknum] = j+mol[j].link[linknum];
            linknum++;
         }
      }
      
      /* Now search for unlinked atoms and correct atomlist */
      NKill = 0;
      for(j=0; j<NAtom-NKill; j++)
      {
         if(mol[j].unlinked)
         {
            NKill++;
            for(k=0; k<NAtom; k++)
            {
               linknum = 0;
               while((linknum<MAXLINK) && atomlist[k*MAXLINK + linknum] != 0)
               {
                  /* If this atom number is above the killed atom, decrement it
                     since the atom won't exist any longer
                  */
                  if(atomlist[k*MAXLINK + linknum] > j)
                     (atomlist[k*MAXLINK + linknum])--;
                  linknum++;
               }
            }
            
            /* Now kill this position in the atom number array and move 
               the rest of the list down.
            */
            for(k=j; k<NAtom-1; k++)
            {
               for(linknum=0; linknum<MAXLINK; linknum++)
               {
                  atomlist[k*MAXLINK + linknum] = atomlist[(k+1)*MAXLINK + linknum];
               }
            }
            for(linknum=0; linknum<MAXLINK; linknum++)
            {
               /* BUGFIX 16.12.26: the last row, NAtom-1; row NAtom is past
                  the end of atomlist (NAtom rows), and writing it
                  corrupted the heap */
               atomlist[(NAtom-1)*MAXLINK + linknum] = 0;
            }
            
            /* Now move the mol array down to match */
            for(k=j; k<NAtom-1; k++)
               CopyItem(&(mol[k]),mol[k+1]);

            /* This only really needs to be done the first time. */
            BlankItem(&(mol[NAtom-1]));
            
            /* We now need to decrement j since we have shifted the list back */
            j--;
         }
      }
      
      /* If we found some unlinked atoms */
      if(NKill)
      {
         NAtom -= NKill;
   
         /* Put the updated link numbers back in the main structure list */
         for(j=0; j<NAtom; j++)
         {
            linknum = 0;
            for(k=0; k<MAXLINK; k++) mol[j].link[k] = 0;
            while((linknum<MAXLINK) && atomlist[j*MAXLINK + linknum]!=0)
            {
               mol[j].link[linknum] = atomlist[j*MAXLINK + linknum]-j;
               linknum++;
            }
         }
         RefreshDisplay(1);
      }
      
      /* Free the atomlist array */
      free(atomlist);
   }
   else
   {
      RefreshDisplay(0);
   }

   return(0);
}

/***************************************************************************/
/*>ChangeLabel(APTR object)
   ------------------------
   Waits for the user to click on an atom then displays a requester allowing
   the atom label to be changed.
   19.05.92 ANSIed
*/
extern struct  Requester   ChangeRequesterStructure9;
extern struct  Gadget      ChangeCANCEL;
extern UBYTE               ChangeChangeAtNamSIBuff[8];
extern UBYTE               ChangeChangeResNamSIBuff[8];
extern UBYTE               ChangeChangeResNumSIBuff[8];
extern UBYTE               ChangeChangeChainSIBuff[8];

ChangeLabel(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;
   REAL x,y,z;
   int atnum;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif
   if(NAtom)
   {
      OnePointer(DWindow);
      atnum = WaitAndFindAtom(&x,&y,&z);
      ClearPointerV2(DWindow);
   
      /* Copy in the current values */
      sprintf(ChangeChangeAtNamSIBuff, "%s",mol[atnum].atnam);
      sprintf(ChangeChangeResNamSIBuff,"%s",mol[atnum].resnam);
      sprintf(ChangeChangeResNumSIBuff,"%d",mol[atnum].resnum);
      sprintf(ChangeChangeChainSIBuff, "%s",mol[atnum].chain);
   
      /* Do requester */
#ifdef __linux__
      {
         LxDialog *d = lx_dialog_new("Change Atom Label",NULL);
         lx_dialog_entry(d,"Atom Name:",ChangeChangeAtNamSIBuff,5,NULL);
         lx_dialog_entry(d,"Residue Name:",ChangeChangeResNamSIBuff,5,NULL);
         lx_dialog_entry(d,"Residue Number:",ChangeChangeResNumSIBuff,8,NULL);
         lx_dialog_entry(d,"Chain Name:",ChangeChangeChainSIBuff,2,NULL);
         MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&ChangeCANCEL;
         lx_dialog_free(d);
      }
#else
      Request(&ChangeRequesterStructure9,DWindow);
      if(Style3D) Make3D(&ChangeRequesterStructure9,1,1,15,0);
      MIAddress = WaitForReq(DWindow);
#endif
      if(MIAddress != (APTR) &ChangeCANCEL)
      {
         strncpy(mol[atnum].atnam,ChangeChangeAtNamSIBuff,4);
         mol[atnum].atnam[4] = '\0';
         strncpy(mol[atnum].resnam,ChangeChangeResNamSIBuff,4);
         mol[atnum].resnam[4] = '\0';
         sscanf(ChangeChangeResNumSIBuff,"%d",&(mol[atnum].resnum));
         strncpy(mol[atnum].chain,ChangeChangeChainSIBuff,1);
         mol[atnum].chain[1] = '\0';
      }
      RefreshDisplay(1);
   }

   return(0);
}
