/***************************************************************************

   Program:    CPK
   File:       rou1.c
   
   Version:    V1.1
   Date:       08.02.91
   Function:   Menu handler routines
   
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
   V1.1     07/11/91
   Fixed path for SaveIFF.

***************************************************************************/

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "cpk.h"
#include "menudefs.h"

/**************************************************************************/
/*
   Opens and reads a file of commands and executes them
*/
OpenFile(APTR object)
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
   
   if(GetAFile(AslBase,CWindow,MyScreen,"Read Control File",fname,fdir,file))
   {
      if(CheckExt(CWindow,file,".cpk"))
         if(ReadFile(file,1) > -1)
         {
            /* Wait for a mouse click to get out */
         }
   }
   RefreshMessages();

   return(0);
}

/**************************************************************************/
/*
   Change screen mode to HAM
*/
SetHAM(APTR object)
{
   ScreenMode = 0;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Change screen mode to EHB
*/
SetEHB(APTR object)
{
   ScreenMode = 1;
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Sets the size scaling factor
*/
SetFullSize(APTR object)
{
   Size = 1;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Sets the size scaling factor
*/
SetHalfSize(APTR object)
{
   Size = 2;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Sets the size scaling factor
*/
SetQuarterSize(APTR object)
{
   Size = 4;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Sets the size scaling factor
*/
SetEighthSize(APTR object)
{
   Size = 8;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Set rendering mode to Ray Trace
*/
SetRT(APTR object)
{
   ColourMode = 0;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Set rendering mode to constant shading
*/
SetShade(APTR object)
{
   ColourMode = 1;
   RefreshMessages();
   
   return(0);
}
/**************************************************************************/
/*
   Put up requester to load a PDB file
*/
LoadPDB(APTR object)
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
   
   if(GetAFile(AslBase,CWindow,MyScreen,"Read PDB File",fname,fdir,file))
   {
      if(CheckExt(CWindow,file,".pdb"))
      {
         WaitPointer(CWindow);
         DoLoadPDB(file);
         OnMenu(CWindow,MenuNumRender);
         OnMenu(CWindow,MenuNumPreview);
         ClearPointer(CWindow);
         strcpy(structfile,file);
      }
   }
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Put up requester to load a MOG file
*/
LoadMOG(APTR object)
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
   
   if(GetAFile(AslBase,CWindow,MyScreen,"Read MOG File",fname,fdir,file))
   {
      if(CheckExt(CWindow,file,".mog"))
      {
         WaitPointer(CWindow);
         DoLoadMOG(file);
         OnMenu(CWindow,MenuNumRender);
         OnMenu(CWindow,MenuNumPreview);
         ClearPointer(CWindow);
         strcpy(structfile,file);
      }
   }
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Render an image.

   Switch off menus,
   Apply the matrix and set up spheres,
   Set up observer and world parameters,
   Do the actual rendering.
*/
Render(APTR object)
{
   /* Variables for IDCMP handling */

   if(object)
   {
      OffMenu(CWindow,MenuNumProject);
      OffMenu(CWindow,MenuNumStructure);
      OffMenu(CWindow,MenuNumDisplay);
      OffMenu(CWindow,MenuNumAttributes);
   }
   
   MolToWorld();

   SetUp(&Observer,&World);   

   DoRayTrace();

   if(object && DWindow && MyScreen)
   {

      OnMenu(CWindow,MenuNumProject);
      OnMenu(CWindow,MenuNumStructure);
      OnMenu(CWindow,MenuNumDisplay);
      OnMenu(CWindow,MenuNumAttributes);

      if(DWindow && MyScreen)
      {
         OnMenu(CWindow,MenuNumSaveIFF);
         OnMenu(CWindow,MenuNumRemoveImage);
      }
   }
         
   return(0);
}
/**************************************************************************/
/*
   Preview an image.

   Apply the matrix and set up spheres,
   Set up observer and world parameters,
   Do the actual preview.
*/
Preview(APTR object)
{
   /* Variables for IDCMP handling */
   MolToWorld();

   SetUp(&Observer,&World);   

   DoPreview();

   if(object && DWindow && MyScreen)
   {
   
      if(DWindow && MyScreen)
      {
         OnMenu(CWindow,MenuNumSaveIFF);
         OnMenu(CWindow,MenuNumRemoveImage);
      }
   }
         
   return(0);
}

/**************************************************************************/
/*
   Writes the screen as an IFF file
*/
SaveIFF(APTR object)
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
   
   /* GTK: the picture is written as a PNG */
   if(GetAFile(AslBase,CWindow,NULL,"Write PNG Picture",fname,fdir,file))
   {
      WaitPointer(CWindow);
      WaitPointer(DWindow);
      WriteIFF(CWindow,MyScreen,file,1);
      ClearPointer(CWindow);
      ClearPointer(DWindow);
   }

   return(0);
}

/**************************************************************************/
/* GTK: Project > Export > IFF, PNG or JPEG Picture (format 0, 1, 2)
*/
ExportImage(int format)
{
   static char *titles[3] = {"Export IFF Picture","Export PNG Picture",
                             "Export JPEG Picture"},
               *formats[3] = {"iff","png","jpeg"},
               *exts[3]    = {".iff",".png",".jpg"};
   static char fname[SMALLBUFF],
               fdir[SMALLBUFF],
               file[SMALLBUFF];
   static UBYTE firstcall = TRUE;

   if(format < 0 || format > 2) return(0);
   if(firstcall)
   {
      firstcall   = FALSE;
      fname[0]    = '\0';
      getcd(0,fdir);
      file[0]     = '\0';
   }
   if(GetAFile(AslBase,CWindow,NULL,titles[format],fname,fdir,file))
   {
      if(CheckExt(CWindow,file,exts[format]))
      {
         WaitPointer(CWindow);
         lx_image_export(file,formats[format]);
         ClearPointer(CWindow);
      }
   }
   return(0);
}

/**************************************************************************/
/*
   Sets the current rotation matrix
*/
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

ApplyMatrix(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

#if TRACE
   printf("Entered SetView()\n");
#endif

   /* Copy in the current values */
   sprintf(SetViewSetView1_1SIBuff,"%-9.4g",matrix[0][0]);
   sprintf(SetViewSetView1_2SIBuff,"%-9.4g",matrix[0][1]);
   sprintf(SetViewSetView1_3SIBuff,"%-9.4g",matrix[0][2]);
   sprintf(SetViewSetView2_1SIBuff,"%-9.4g",matrix[1][0]);
   sprintf(SetViewSetView2_2SIBuff,"%-9.4g",matrix[1][1]);
   sprintf(SetViewSetView2_3SIBuff,"%-9.4g",matrix[1][2]);
   sprintf(SetViewSetView3_1SIBuff,"%-9.4g",matrix[2][0]);
   sprintf(SetViewSetView3_2SIBuff,"%-9.4g",matrix[2][1]);
   sprintf(SetViewSetView3_3SIBuff,"%-9.4g",matrix[2][2]);

   /* Do requester */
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
   if(MIAddress != (APTR) &SetViewCANCEL)
   {
      float temp;
      
      sscanf(SetViewSetView1_1SIBuff,"%g",&temp);
      matrix[0][0] = (double)temp;
      sscanf(SetViewSetView1_2SIBuff,"%g",&temp);
      matrix[0][1] = (double)temp;
      sscanf(SetViewSetView1_3SIBuff,"%g",&temp);
      matrix[0][2] = (double)temp;
      sscanf(SetViewSetView2_1SIBuff,"%g",&temp);
      matrix[1][0] = (double)temp;
      sscanf(SetViewSetView2_2SIBuff,"%g",&temp);
      matrix[1][1] = (double)temp;
      sscanf(SetViewSetView2_3SIBuff,"%g",&temp);
      matrix[1][2] = (double)temp;
      sscanf(SetViewSetView3_1SIBuff,"%g",&temp);
      matrix[2][0] = (double)temp;
      sscanf(SetViewSetView3_2SIBuff,"%g",&temp);
      matrix[2][1] = (double)temp;
      sscanf(SetViewSetView3_3SIBuff,"%g",&temp);
      matrix[2][2] = (double)temp;
   }

   return(0); 
}

/**************************************************************************/
/*
   Put up colouring requester and set colours
*/
extern struct Gadget    ColourDoIt;
extern UBYTE            ColourColourRes1SIBuff[8];
extern UBYTE            ColourColourRes2SIBuff[8];
extern UBYTE            ColourColourAtTypeSIBuff[8];
extern UBYTE            ColourColourResTypeSIBuff[8];
extern UBYTE            ColourColourAtColSIBuff[2];
extern UBYTE            ColourColourTyColSIBuff[2];
extern UBYTE            ColourColourZoColSIBuff[2];
extern UBYTE            ColourColourDefColSIBuff[4];
DoColouring(APTR object)
{
   APTR  MIAddress;
   int   col,
         j;
   static int firstcall = TRUE;
   LxDialog *d;

#ifdef TRACE
   printf("Entered DoColouring()\n");
#endif

   /* Set all spheres to use default colour */
   if(firstcall)
   {
      strcpy(ColourColourDefColSIBuff,"1");
      for(j=0; j<World.numsp;j++)
      {
         World.sp[j].set = FALSE;
      }
      firstcall = FALSE;
   }

   /* Do the requester */
   ResetColourReq();
   {
      static const char *const atnames[2] = {"Atom Type","Colour"};
      static const char *const tynames[2] = {"Residue Type","Colour"};
      static const char *const zonames[3] = {"Res1","Res2","Colour"};
      static const int         size2[2]   = {8,2},
                               size3[3]   = {8,8,2};
      void *atom[2] = {ColourColourAtTypeSIBuff, ColourColourAtColSIBuff},
           *type[2] = {ColourColourResTypeSIBuff,ColourColourTyColSIBuff},
           *zone[3] = {ColourColourRes1SIBuff,   ColourColourRes2SIBuff,
                       ColourColourZoColSIBuff};
      d = lx_dialog_new("Set Colouring",
                        "Enter the data, then click \xe2\x80\x98" "Do It!"
                        "\xe2\x80\x99 to make the changes.");
      /* As on the Amiga: names up to 7 characters, a colour 1 digit */
      lx_dialog_entries(d,"Atom:",2,atom,size2,atnames);
      lx_dialog_entries(d,"Type:",2,type,size2,tynames);
      lx_dialog_entries(d,"Zone:",3,zone,size3,zonames);
      lx_dialog_entry(d,"Default Atom Colour:",ColourColourDefColSIBuff,4,
                      NULL);
   }
   /* Each `Do It!' applies the entries; Close ends */
   while(lx_dialog_run(d,NULL,"_Do It!") == LX_APPLY)
   {
      MIAddress = (APTR)&ColourDoIt;
      if (MIAddress == (APTR) &ColourDoIt)
      {
         /* Zone first */
         if(strlen(ColourColourRes1SIBuff) &&
            strlen(ColourColourRes2SIBuff))
         {
            int res1, res2;
            sscanf(ColourColourRes1SIBuff,"%d",&res1);
            sscanf(ColourColourRes2SIBuff,"%d",&res2);
            sscanf(ColourColourZoColSIBuff,"%d",&col);
            SetZoneColour(res1,res2,col);
         }
         /* Residue type */
         if(strlen(ColourColourResTypeSIBuff))
         {
            sscanf(ColourColourTyColSIBuff,"%d",&col);
            SetResColour(ColourColourResTypeSIBuff,col);
         }
         /* Atom type */
         if(strlen(ColourColourAtTypeSIBuff))
         {
            sscanf(ColourColourAtColSIBuff,"%d",&col);
            SetAtomColour(ColourColourAtTypeSIBuff,col);
         }
         ResetColourReq();
         lx_dialog_reload(d);

      }
   }
   lx_dialog_free(d);

   /* Set any remaining atoms to default colour */
   sscanf(ColourColourDefColSIBuff,"%d",&col);
   for(j=0; j<World.numsp;j++)
   {
      if(!World.sp[j].set)
      {
         int k;
         
         for(k=0;k<3;k++)
            World.sp[j].color[k] = palette[col][k];
      }
   }

   return(0);
}

ResetColourReq(void)
{
   /* Blank the strings */
   ColourColourRes1SIBuff[0] = '\0';
   ColourColourRes2SIBuff[0] = '\0';
   ColourColourAtTypeSIBuff[0] = '\0';
   ColourColourResTypeSIBuff[0] = '\0';
   ColourColourAtColSIBuff[0] = '\0';
   ColourColourTyColSIBuff[0] = '\0';
   ColourColourZoColSIBuff[0] = '\0';
   
   return(0);
}

/**************************************************************************/
/*
   Put up colouring requester and set colours
*/
RemoveImage(APTR object)
{
   lx_image_close();

   DWindow  = NULL;
   MyScreen = NULL;

   OffMenu(CWindow,MenuNumSaveIFF);
   OffMenu(CWindow,MenuNumRemoveImage);
   
   return(0);
}
/**************************************************************************/
/*
   Put up the About requester
*/
About(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

#if TRACE
   printf("Entered About()\n");
#endif

   /* Do requester */
   lx_about("CPK","V2.0","Space Filling Molecules\n(for the Amiga, now for Linux)");

   return(0);
}
/**************************************************************************/
/*
   Set background colours
*/
extern struct Gadget BackgroundCANCEL;
extern UBYTE BackgroundBackgroundTopRSIBuff[8];
extern UBYTE BackgroundBackgroundTopGSIBuff[8];
extern UBYTE BackgroundBackgroundTopBSIBuff[8];
SetBackground(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   APTR  MIAddress;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

#ifdef TRACE
   printf("Entered SetAmbient()\n");
#endif

   /* Set up the current values */
   sprintf(BackgroundBackgroundTopRSIBuff,"%-5.2f",World.skyzen[0]);
   sprintf(BackgroundBackgroundTopGSIBuff,"%-5.2f",World.skyzen[1]);
   sprintf(BackgroundBackgroundTopBSIBuff,"%-5.2f",World.skyzen[2]);

   {
      LxDialog *d = lx_dialog_new("Set Background Colour",
                     "Enter values between 0.0 and 1.0 for Red, Green and Blue.");
      lx_dialog_entry(d,"R",BackgroundBackgroundTopRSIBuff,8,NULL);
      lx_dialog_entry(d,"G",BackgroundBackgroundTopGSIBuff,8,NULL);
      lx_dialog_entry(d,"B",BackgroundBackgroundTopBSIBuff,8,NULL);
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&BackgroundCANCEL;
      lx_dialog_free(d);
   }
   if(MIAddress != (APTR)&BackgroundCANCEL)
   {
      float temp;
      
      sscanf(BackgroundBackgroundTopRSIBuff,"%f",&temp);
      World.skyzen[0] = (double)temp;
      RangeCheck(&World.skyzen[0],0.0,1.0);
      sscanf(BackgroundBackgroundTopGSIBuff,"%f",&temp);
      World.skyzen[1] = (double)temp;
      RangeCheck(&World.skyzen[1],0.0,1.0);
      sscanf(BackgroundBackgroundTopBSIBuff,"%f",&temp);
      World.skyzen[2] = (double)temp;
      RangeCheck(&World.skyzen[2],0.0,1.0);

      World.skyhor[0] = World.skyzen[0];
      World.skyhor[1] = World.skyzen[1];
      World.skyhor[2] = World.skyzen[2];
   }
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Set ambient light level and colour
*/
extern struct Gadget    AmbientCANCEL;
extern UBYTE  AmbientAmbientAmbRSIBuff[8];
extern UBYTE  AmbientAmbientAmbGSIBuff[8];
extern UBYTE  AmbientAmbientAmbBSIBuff[8];

SetAmbient(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   APTR  MIAddress;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

#ifdef TRACE
   printf("Entered SetAmbient()\n");
#endif

   /* Set up the current values */
   sprintf(AmbientAmbientAmbRSIBuff,"%-5.2f",World.illum[0]);
   sprintf(AmbientAmbientAmbGSIBuff,"%-5.2f",World.illum[1]);
   sprintf(AmbientAmbientAmbBSIBuff,"%-5.2f",World.illum[2]);

   {
      LxDialog *d = lx_dialog_new("Set Ambient Light",
                     "Set the Red, Green and Blue levels for the ambient (background) light. Use values between 0.0 and 1.0.");
      lx_dialog_entry(d,"Red:",AmbientAmbientAmbRSIBuff,8,NULL);
      lx_dialog_entry(d,"Green:",AmbientAmbientAmbGSIBuff,8,NULL);
      lx_dialog_entry(d,"Blue:",AmbientAmbientAmbBSIBuff,8,NULL);
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&AmbientCANCEL;
      lx_dialog_free(d);
   }
   if(MIAddress != (APTR)&AmbientCANCEL)
   {
      float temp;
      
      sscanf(AmbientAmbientAmbRSIBuff,"%f",&temp);
      World.illum[0] = (double)temp;
      RangeCheck(&World.illum[0],0.0,1.0);
      sscanf(AmbientAmbientAmbGSIBuff,"%f",&temp);
      World.illum[1] = (double)temp;
      RangeCheck(&World.illum[1],0.0,1.0);
      sscanf(AmbientAmbientAmbBSIBuff,"%f",&temp);
      World.illum[2] = (double)temp;
      RangeCheck(&World.illum[2],0.0,1.0);
   }
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Set surface type
*/
SetSurfaceShiny(APTR object)
{
   surface = BRIGHT;
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Set surface type
*/
SetSurfaceMatt(APTR object)
{
   surface = DULL;
   RefreshMessages();

   return(0);
}
/**************************************************************************/
/*
   Add new lights for ray-tracing
*/
extern struct Gadget    LightCANCEL;
extern struct Gadget    LightNext;
extern struct Gadget    LightPrev;
extern struct Gadget    LightKill;
extern UBYTE  LightLightRadSIBuff[8];
extern UBYTE  LightLightRSIBuff[8];
extern UBYTE  LightLightGSIBuff[8];
extern UBYTE  LightLightBSIBuff[8];
extern UBYTE  LightLightPosXSIBuff[8];
extern UBYTE  LightLightPosYSIBuff[8];
extern UBYTE  LightLightPosZSIBuff[8];
extern UBYTE  LightLightCurrentSIBuff[2];

SetLights(APTR object)
{
   APTR     MIAddress;
   LAMP     *p;
   int      j;
   float    temp;
   LxDialog *d;
   int      r;

   /* Pause to ensure menu activity over */
#ifndef DEBUG
   for(j = 0; j < 50000; j++);
#endif

   /* Put current values in buffers */
   for(p=lamplist,j=0; p && j<currentlamp; NEXT(p), j++);
   sprintf(LightLightRadSIBuff,  "%-6.2f",p->radius);
   sprintf(LightLightRSIBuff,    "%-5.3f",p->color[0]);
   sprintf(LightLightGSIBuff,    "%-5.3f",p->color[1]);
   sprintf(LightLightBSIBuff,    "%-5.3f",p->color[2]);
   sprintf(LightLightPosXSIBuff, "%-6.1f",-(p->pos[1]));
   sprintf(LightLightPosYSIBuff, "%-6.1f",p->pos[2]);
   sprintf(LightLightPosZSIBuff, "%-6.1f",p->pos[0]);
   sprintf(LightLightCurrentSIBuff, "%-d",currentlamp+1);
   
   /* Do the requester */
   {
      static const char *const xyz[3]  = {"X","Y","Z"};
      static const char *const rgb[3]  = {"R","G","B"};
      static const int         size8[3] = {8,8,8};
      void *pos[3] = {LightLightPosXSIBuff,LightLightPosYSIBuff,
                      LightLightPosZSIBuff},
           *col[3] = {LightLightRSIBuff,LightLightGSIBuff,LightLightBSIBuff};
      d = lx_dialog_new("Define Lights",
                        "Colours: use values between 0.0 and 1.0 for R, G "
                        "and B.");
      lx_dialog_value(d,"Lamp:",LightLightCurrentSIBuff);
      lx_dialog_entries(d,"Position:",3,pos,size8,xyz);
      lx_dialog_entries(d,"Light:",3,col,size8,rgb);
      lx_dialog_entry(d,"Radius:",LightLightRadSIBuff,8,NULL);
      lx_dialog_button(d,"_Previous",LX_USER);
      lx_dialog_button(d,"_Next",LX_USER+1);
      lx_dialog_button(d,"_Delete",LX_USER+2);
   }
   /* Previous, Next and Delete move between the lamps; OK or Cancel
      end (Cancel dropping changes to this lamp) */
   while((r = lx_dialog_run(d,"_OK",NULL)) >= LX_USER)
   {
      MIAddress = r == LX_USER   ? (APTR)&LightPrev :
                  r == LX_USER+1 ? (APTR)&LightNext : (APTR)&LightKill;
      if(MIAddress == (APTR) &LightNext)
      {
         /* Put the values from the buffers into the current lamp */
         sscanf(LightLightRadSIBuff,  "%f",&temp); p->radius=(double)temp;
         sscanf(LightLightRSIBuff,    "%f",&temp); p->color[0]=(double)temp;
         sscanf(LightLightGSIBuff,    "%f",&temp); p->color[1]=(double)temp;
         sscanf(LightLightBSIBuff,    "%f",&temp); p->color[2]=(double)temp;
         sscanf(LightLightPosXSIBuff, "%f",&temp); p->pos[1]= -(double)temp;
         sscanf(LightLightPosYSIBuff, "%f",&temp); p->pos[2]=(double)temp;
         sscanf(LightLightPosZSIBuff, "%f",&temp); p->pos[0]=(double)temp;
         
         currentlamp++;
         
         /* Allocate space for lamps if necessary */
         while(World.numlmp<=currentlamp)
         {
            LAST(p);
            ALLOCNEXT(p,LAMP);
            if(!p)
            {
               ReqMessage(CWindow,"No Memory for Lamp!",0);
            }
            else
            {
               p->radius = 10.0;
               p->color[0] = 1.0;
               p->color[1] = 1.0;
               p->color[2] = 1.0;
               p->pos[0]   = -100.0;
               p->pos[1]   = -100.0;
               p->pos[2]   = 100.0;
               World.numlmp++;
            }
         }
         
         /* Move to current lamp and put values in buffers */
         for(p=lamplist,j=0; p && j<currentlamp; NEXT(p), j++);
         sprintf(LightLightRadSIBuff,  "%-6.2f",p->radius);
         sprintf(LightLightRSIBuff,    "%-5.3f",p->color[0]);
         sprintf(LightLightGSIBuff,    "%-5.3f",p->color[1]);
         sprintf(LightLightBSIBuff,    "%-5.3f",p->color[2]);
         sprintf(LightLightPosXSIBuff, "%-6.1f",-(p->pos[1]));
         sprintf(LightLightPosYSIBuff, "%-6.1f",p->pos[2]);
         sprintf(LightLightPosZSIBuff, "%-6.1f",p->pos[0]);
         sprintf(LightLightCurrentSIBuff, "%-d",currentlamp+1);
         
         lx_dialog_reload(d);
      }
      else if(MIAddress == (APTR) &LightPrev)
      {
         /* Put the values from the buffers into the current lamp */
         sscanf(LightLightRadSIBuff,  "%f",&temp); p->radius=(double)temp;
         sscanf(LightLightRSIBuff,    "%f",&temp); p->color[0]=(double)temp;
         sscanf(LightLightGSIBuff,    "%f",&temp); p->color[1]=(double)temp;
         sscanf(LightLightBSIBuff,    "%f",&temp); p->color[2]=(double)temp;
         sscanf(LightLightPosXSIBuff, "%f",&temp); p->pos[1]= -(double)temp;
         sscanf(LightLightPosYSIBuff, "%f",&temp); p->pos[2]=(double)temp;
         sscanf(LightLightPosZSIBuff, "%f",&temp); p->pos[0]=(double)temp;
         
         currentlamp--;
         
         if(currentlamp < 0) currentlamp = 0;
         
         /* Move to current lamp and put values in buffers */
         for(p=lamplist,j=0; p && j<currentlamp; NEXT(p), j++);
         sprintf(LightLightRadSIBuff,  "%-6.2f",p->radius);
         sprintf(LightLightRSIBuff,    "%-5.3f",p->color[0]);
         sprintf(LightLightGSIBuff,    "%-5.3f",p->color[1]);
         sprintf(LightLightBSIBuff,    "%-5.3f",p->color[2]);
         sprintf(LightLightPosXSIBuff, "%-6.1f",-(p->pos[1]));
         sprintf(LightLightPosYSIBuff, "%-6.1f",p->pos[2]);
         sprintf(LightLightPosZSIBuff, "%-6.1f",p->pos[0]);
         sprintf(LightLightCurrentSIBuff, "%-d",currentlamp+1);
         
         lx_dialog_reload(d);
      }
      else if(MIAddress == (APTR) &LightKill)
      {
         if(World.numlmp > 1)
         {
            /* Special case! */
            if(currentlamp == 0)
            {
               p = lamplist->next;
               free(lamplist);
               lamplist = p;
            }
            else
            {
               LAMP *q;
               /* Move to previous lamp in list */
               for(p=lamplist,j=0; p && j<currentlamp-1; NEXT(p), j++);
               /* Save the next pointer from the lamp we're going to kill */
               q = p->next->next;
               /* Kill the lamp */
               free(p->next);
               /* Update the pointer */
               p->next = q;
               /* Move on if there is another lamp */
               if(q)
                  p = q;
               else
                  currentlamp--;
            }
            
            /* Decrement number of lamps */
            World.numlmp--;

            /* refresh the buffers */
            sprintf(LightLightRadSIBuff,  "%-6.2f",p->radius);
            sprintf(LightLightRSIBuff,    "%-5.3f",p->color[0]);
            sprintf(LightLightGSIBuff,    "%-5.3f",p->color[1]);
            sprintf(LightLightBSIBuff,    "%-5.3f",p->color[2]);
            sprintf(LightLightPosXSIBuff, "%-6.1f",-(p->pos[1]));
            sprintf(LightLightPosYSIBuff, "%-6.1f",p->pos[2]);
            sprintf(LightLightPosZSIBuff, "%-6.1f",p->pos[0]);
            sprintf(LightLightCurrentSIBuff, "%-d",currentlamp+1);
         
            lx_dialog_reload(d);
         }
      }
   }
   lx_dialog_free(d);

   /* Put the values from the buffers into the current lamp */
   sscanf(LightLightRadSIBuff,  "%f",&temp); p->radius=(double)temp;
   sscanf(LightLightRSIBuff,    "%f",&temp); p->color[0]=(double)temp;
   sscanf(LightLightGSIBuff,    "%f",&temp); p->color[1]=(double)temp;
   sscanf(LightLightBSIBuff,    "%f",&temp); p->color[2]=(double)temp;
   sscanf(LightLightPosXSIBuff, "%f",&temp); p->pos[1]= -(double)temp;
   sscanf(LightLightPosYSIBuff, "%f",&temp); p->pos[2]=(double)temp;
   sscanf(LightLightPosZSIBuff, "%f",&temp); p->pos[0]=(double)temp;

   RefreshMessages();

   return(0);
}
