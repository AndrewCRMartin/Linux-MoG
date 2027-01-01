/************************************************************************/
/**

   Program:    MoGLi
   \file       rou1.c

   \version    V1.10.0
   \date       01.01.27
   \brief      Menu handler routines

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
   Menu handler routines.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    25.09.91 First full working version.
-  V1.1.0    15.10.91 Switches off menu items during group or torsion
                      moves.
                      New routine to kill unlinked atoms.
                      New routine to retype an atom.
                      Checks atoms are all different for distance, angle
                      and torsion calc.
                      Demo version actually dummies routines not
                      required.
-  V1.2.0    31.10.91 Changed rangecheck for rotation step size to 0.01--
                      180 (rather than 0--360)
-  V1.3.0    07.11.91 Fixed RunCPK() to put returns after PREVIEW and
                      RENDER commands
-  V1.4.0    06.03.92 Changed BondMake() to check bond length.
-  V1.5.0    13.07.93 Changed terminate() to TERMINATE()
                      Compiles cleanly under SAS/C V6.3
-  V1.5.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.6.0    31.12.26 Colour PostScript on the background colour, or
                      white paper (File > Plot's Background colour)
                      By: CLAUDE
-  V1.7.0    31.12.26 Black & White PostScript as a picture of what only
                      OpenGL draws   By: CLAUDE
-  V1.7.1    31.12.26 ReadCol() unused (Render > Read Colour File
                      removed)   By: CLAUDE
-  V1.8.0    31.12.26 The files read kept, for File > Save
                      (LxSessionRead())   By: CLAUDE
-  V1.8.1    31.12.26 CPKSetup() unused, to be purged (Ray Trace > Setup
                      is LxRayTraceSetup())   By: CLAUDE
-  V1.9.0    01.01.27 ToBackScreen() unused (Display > Minimise Window
                      hidden); RunCPK() unused (Ray Trace > Run CPK
                      removed), to be purged   By: CLAUDE
-  V1.10.0   01.01.27 File > About's version MOGLI_VERSION (mogli.h)
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <dos.h>
#include <stdlib.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"
#include "mogli.h"

#include "AmigaSupp.h"
#include "PDLib.h"
#include "myio.h"
#include "pdfplot.h"   /* Linux: gPSColour, LxColourPlot()             */

/************************************************************************/
/* Prototypes
*/
static int LxReadMOGFile(char *file);
static int LxHasExt(char *file, char *ext);

/************************************************************************/
/*>int OpenFile(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Puts up a file requester, reads a file, does initial scaling and
   display of the structure.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 The file read kept, for File > Save   By: CLAUDE
*/
int OpenFile(APTR object)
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
               /* Linux: the file read, for File > Save (session.c)    */
               LxSessionRead(file,LX_SESS_MOG,FALSE);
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

/************************************************************************/
/*>int AddFile(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Puts up a file requester, reads a file, does initial scaling and
   display of the structure. As OpenFile(), but adds this structure to
   the last.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 The fragment read kept, for File > Save   By: CLAUDE
*/
int AddFile(APTR object)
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
               /* Linux: the file read, for File > Save (session.c)    */
               LxSessionRead(file,LX_SESS_MOG,TRUE);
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


extern struct  Gadget      SetConvertCANCEL;
extern char                SetConvertSetConvertStrSIBuff[80];

/************************************************************************/
/*>int SetConvert(APTR object)
   ---------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Puts up a requester which prompts for the file conversion command to
   be used.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems()); to be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetConvert(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Do requester                                                     */
   strcpy(SetConvertSetConvertStrSIBuff,ConvertCommand);
   {
      LxDialog *d = lx_dialog_new("Set Conversion Command",
                     "Enter the command to convert to MoG format:");
      lx_dialog_entry(d,NULL,SetConvertSetConvertStrSIBuff,80,NULL);
      MIAddress = lx_dialog_run(d,"_OK",NULL) ? NULL
                                              : (APTR)&SetConvertCANCEL;
      lx_dialog_free(d);
   }
   if(MIAddress != (APTR) &SetConvertCANCEL)
   {
      strcpy(ConvertCommand,SetConvertSetConvertStrSIBuff);
   }
   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int Convert(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Performs the actual file format conversion by calling system() to
   execute the specified command.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems()); to be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Convert(APTR object)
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

   if(GetAFile(AslBase,DWindow,MyScreen,"File to Convert",fname,fdir,
               file))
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

/************************************************************************/
/*>int About(APTR object)
   ----------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays the About Requester

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  01.01.27 The version MOGLI_VERSION (mogli.h)   By: CLAUDE
*/
int About(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Do requester                                                     */
   lx_about("MoGLi",MOGLI_VERSION,
            "Molecular Graphics\n(for the Amiga, now for Linux)");

   RefreshDisplay(0);

   return(0);
}

extern struct  Gadget      SetStepCANCEL;
extern char                SetStepSetStepRotateSIBuff[20];
extern char                SetStepSetStepTranslateSIBuff[20];
extern char                SetStepSetStepMagnifySIBuff[20];

/************************************************************************/
/*>int SetStepSize(APTR object)
   ----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Display requester to get the step sizes for the transformations

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetStepSize(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Copy in the current values                                       */
   sprintf(SetStepSetStepRotateSIBuff,"%-6.2g",rotstep);
   sprintf(SetStepSetStepTranslateSIBuff,"%-6.2g",transstep);
   sprintf(SetStepSetStepMagnifySIBuff,"%-6.2g",magstep);
   /* Do requester                                                     */
   {
      LxDialog *d =
         lx_dialog_new("Set Step Sizes",
                       "Enter step sizes for transformations");
      lx_dialog_entry(d,"Rotate:",SetStepSetStepRotateSIBuff,20,
                      "degrees");
      lx_dialog_entry(d,"Translate:",SetStepSetStepTranslateSIBuff,20,
                      "units");
      lx_dialog_entry(d,"Magnify:",SetStepSetStepMagnifySIBuff,20,
                      "\xc3\x97");
      MIAddress =
         lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&SetStepCANCEL;
      lx_dialog_free(d);
   }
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

extern struct  Gadget      SetViewCANCEL;
extern char                SetViewSetView1_1SIBuff[20];
extern char                SetViewSetView1_2SIBuff[20];
extern char                SetViewSetView1_3SIBuff[20];
extern char                SetViewSetView2_1SIBuff[20];
extern char                SetViewSetView2_2SIBuff[20];
extern char                SetViewSetView2_3SIBuff[20];
extern char                SetViewSetView3_1SIBuff[20];
extern char                SetViewSetView3_2SIBuff[20];
extern char                SetViewSetView3_3SIBuff[20];

/************************************************************************/
/*>int SetView(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays requester to set the current view from a rotation matrix

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetView(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;
   static REAL matrix[3][3] =
      {{1.0,0.0,0.0},{0.0,1.0,0.0},{0.0,0.0,1.0}};

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Copy in the current values                                       */
   sprintf(SetViewSetView1_1SIBuff,"%-9.4g",matrix[0][0]);
   sprintf(SetViewSetView1_2SIBuff,"%-9.4g",matrix[0][1]);
   sprintf(SetViewSetView1_3SIBuff,"%-9.4g",matrix[0][2]);
   sprintf(SetViewSetView2_1SIBuff,"%-9.4g",matrix[1][0]);
   sprintf(SetViewSetView2_2SIBuff,"%-9.4g",matrix[1][1]);
   sprintf(SetViewSetView2_3SIBuff,"%-9.4g",matrix[1][2]);
   sprintf(SetViewSetView3_1SIBuff,"%-9.4g",matrix[2][0]);
   sprintf(SetViewSetView3_2SIBuff,"%-9.4g",matrix[2][1]);
   sprintf(SetViewSetView3_3SIBuff,"%-9.4g",matrix[2][2]);

   /* Do requester                                                     */
   {
      LxDialog *d = lx_dialog_new("Set View",
                     "Enter the rotation matrix for the view you "
                     "require.");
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
      MIAddress =
         lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&SetViewCANCEL;
      lx_dialog_free(d);
   }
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

/************************************************************************/
/*>int LabAllAtoms(APTR object)
   ----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Switches on labels for all atoms

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int LabAllAtoms(APTR object)
{
   int j;

   for(j=0;j<NAtom;j++) mol[j].label = 1;
   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int LabelsOff(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Switches off labels for all atoms

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int LabelsOff(APTR object)
{
   int j;

   for(j=0;j<NAtom;j++) mol[j].label = 0;
   RefreshDisplay(1);

   return(0);
}

/************************************************************************/
/*>int ToggleShowCoords(APTR object)
   ---------------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Toggles the flag for showing coordinates when an atom is selected

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Changed to use TOGGLE macro.
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ToggleShowCoords(APTR object)
{
   TOGGLE(showcoords);

   return(0);
}

/************************************************************************/
/*>int CalcDist(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on 2 atoms, calculates and displays the
   distance between them.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CalcDist(APTR object)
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
      /* Linux: Escape cancels it (LxPickAtoms())                      */
      int lxAtoms[2];
      if(!LxPickAtoms(2,lxAtoms)) return(0);
      atom1 = lxAtoms[0];
      atom2 = lxAtoms[1];
      x1 = mol[atom1].truex;
      y1 = mol[atom1].truey;
      z1 = mol[atom1].truez;
      x2 = mol[atom2].truex;
      y2 = mol[atom2].truey;
      z2 = mol[atom2].truez;

      if(atom1 != atom2)
      {
         dist =
            sqrt((x1-x2)*(x1-x2) + (y1-y2)*(y1-y2) + (z1-z2)*(z1-z2));
         sprintf(buffer,"Distance = %7.3f",dist);
         ReqMessage(DWindow,buffer,0);
         RefreshDisplay(0);
      }
   }

   return(0);
}

/************************************************************************/
/*>int CalcAngle(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on 3 atoms, calculates and displays the
   angle between them.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CalcAngle(APTR object)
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
      /* Linux: Escape cancels it (LxPickAtoms())                      */
      int lxAtoms[3];
      if(!LxPickAtoms(3,lxAtoms)) return(0);
      atom1 = lxAtoms[0];
      atom2 = lxAtoms[1];
      atom3 = lxAtoms[2];
      x1 = mol[atom1].truex;
      y1 = mol[atom1].truey;
      z1 = mol[atom1].truez;
      x2 = mol[atom2].truex;
      y2 = mol[atom2].truey;
      z2 = mol[atom2].truez;
      x3 = mol[atom3].truex;
      y3 = mol[atom3].truey;
      z3 = mol[atom3].truez;

      if((atom1 != atom2) && (atom1 != atom3) && (atom2 != atom3))
      {
         ang = angle(x1,y1,z1,x2,y2,z2,x3,y3,z3);
         ang = simpleangle(ang);
         ang   *= 180.0;
         ang   /= PI;

         sprintf(buffer,"Angle = %7.3f",ang);
         ReqMessage(DWindow,buffer,0);
         RefreshDisplay(0);
      }
   }

   return(0);
}

/************************************************************************/
/*>int CalcTorsion(APTR object)
   ----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on 4 atoms, calculates and displays the
   torsion angle between them.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CalcTorsion(APTR object)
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
      /* Linux: Escape cancels it (LxPickAtoms())                      */
      int lxAtoms[4];
      if(!LxPickAtoms(4,lxAtoms)) return(0);
      atom1 = lxAtoms[0];
      atom2 = lxAtoms[1];
      atom3 = lxAtoms[2];
      atom4 = lxAtoms[3];
      x1 = mol[atom1].truex;
      y1 = mol[atom1].truey;
      z1 = mol[atom1].truez;
      x2 = mol[atom2].truex;
      y2 = mol[atom2].truey;
      z2 = mol[atom2].truez;
      x3 = mol[atom3].truex;
      y3 = mol[atom3].truey;
      z3 = mol[atom3].truez;
      x4 = mol[atom4].truex;
      y4 = mol[atom4].truey;
      z4 = mol[atom4].truez;

      if((atom1 != atom2) && (atom1 != atom3) && (atom1 != atom4) &&
         (atom2 != atom3) && (atom2 != atom4) && (atom3 != atom4))
      {
         tor = phi(x1,y1,z1,x2,y2,z2,x3,y3,z3,x4,y4,z4);

         tor *= 180.0;
         tor /= PI;
         sprintf(buffer,"Torsion = %7.3f",tor);
         ReqMessage(DWindow,buffer,0);
         RefreshDisplay(0);
      }
   }

   return(0);
}

/************************************************************************/
/*>int SetPalette(APTR object)
   ---------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Put up the colour requester window

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetPalette(APTR object)
{
   int j;

   DoColorWindow(MyScreen,10,10,1,TRUE);
   /* Save the current colour map                                      */
   for(j=0; j<16; j++)
      Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);
   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int BondMake(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on 2 atoms and makes a bond between them
   by adding a link.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int BondMake(APTR object)
{
   int   atom1,
         atom2,
         doit,
         lxAtoms[2];
   REAL x1,y1,z1,
         x2,y2,z2,
         dist;

   if(NAtom)
   {
      doit = TRUE;

      /* Linux: Escape cancels it (LxPickAtoms())                      */
      if(!LxPickAtoms(2,lxAtoms)) return(0);
      atom1 = lxAtoms[0];
      atom2 = lxAtoms[1];
      x1 = mol[atom1].truex;
      y1 = mol[atom1].truey;
      z1 = mol[atom1].truez;
      x2 = mol[atom2].truex;
      y2 = mol[atom2].truey;
      z2 = mol[atom2].truez;

      if((dist = sqrt((x1-x2)*(x1-x2) + (y1-y2)*(y1-y2) +
                      (z1-z2)*(z1-z2))) > MaxLen)
      {
         char buffer[80];

         sprintf(buffer,"Length = %7.3f",dist);
         doit = ReqMessage3(DWindow,"This is a very long bond!",
                            buffer,"Do you wish to proceed?",1);
      }

      if(doit)
         if(!DoMake(atom1,atom2))
            ReqMessage(DWindow,"Unable to make link",0);

      /* Refresh the display                                           */
      RefreshDisplay(0);
   }

   return(0);
}

/************************************************************************/
/*>int BondBreak(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on 2 atoms and breaks a bond between them
   by removing a link.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int BondBreak(APTR object)
{
   int   atom1,
         atom2;

   if(NAtom)
   {
      /* Linux: Escape cancels it (LxPickAtoms())                      */
      int lxAtoms[2];
      if(!LxPickAtoms(2,lxAtoms)) return(0);
      atom1 = lxAtoms[0];
      atom2 = lxAtoms[1];

      if(!DoBreak(atom1,atom2))
         ReqMessage(DWindow,"Unable to find link",0);

      /* Refresh the display                                           */
      RefreshDisplay(1);
   }

   return(0);
}

/************************************************************************/
/*>int IFFPlot(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and writes the screen as an IFF-ILBM file.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int IFFPlot(APTR object)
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

   /* GTK: the picture is written as a PNG                             */
   if(GetAFile(AslBase,DWindow,MyScreen,"Write PNG Picture",fname,fdir,
               file))
   {
      WaitPointer(DWindow);
      RefreshDisplay(0);
      WriteIFF(DWindow,MyScreen,file,1);
      ClearPointerV2(DWindow);
   }

   RefreshDisplay(0);
   return(0);
}

/************************************************************************/
/*>int DepthCue(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Toggle the depth cueing flag and set the colours as appropriate

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Changed to use TOGGLE() macro
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DepthCue(APTR object)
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

/************************************************************************/
/*>int ToBackScreen(APTR object)
   -----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Send the MoGLi screen to the back

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  01.01.27 Unused (Display > Minimise Window hidden), to be purged
            By: CLAUDE
*/
int ToBackScreen(APTR object)
{
   ScreenToBack(MyScreen);
   return(0);
}

extern struct  Gadget      PaperCANCEL;
extern struct  Gadget      PaperOutline;
extern struct  Gadget      PaperXOffset;
extern struct  Gadget      PaperYOffset;
extern char                PaperPaperXSizeSIBuff[20],
                           PaperPaperYSizeSIBuff[20],
                           PaperPaperXOffsetSIBuff[20],
                           PaperPaperYOffsetSIBuff[20];
/************************************************************************/
/*>int SetPaper(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Get paper size, EPSF flag and outline flag for PS output

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Changed to use TOGGLE() macro
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems(); File > Plot's requester has it, plot.c); to
            be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetPaper(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   int saveEPSF,
       saveOUTL;
   APTR  MIAddress;

   saveEPSF = EPSF;
   saveOUTL = boxit;

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Put the current Sizes and offsets into the buffers               */
   sprintf(PaperPaperXSizeSIBuff,"%6.3f",PSxpicsize);
   sprintf(PaperPaperYSizeSIBuff,"%6.3f",PSypicsize);
   sprintf(PaperPaperXOffsetSIBuff,"%6.3f",PSxoffset);
   sprintf(PaperPaperYOffsetSIBuff,"%6.3f",PSyoffset);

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
      lx_dialog_toggle(d,"Encapsulated PostScript (EPSF)",&EPSF,xoff,
                       yoff);
      lx_dialog_toggle(d,"Outline",&boxit,-1,-1);
      MIAddress =
         lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&PaperCANCEL;
      lx_dialog_free(d);
   }


   /* If the user has cancelled return without doing anything          */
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

char  pal_fname[SMALLBUFF],
      pal_fdir[SMALLBUFF],
      pal_file[SMALLBUFF];
UBYTE pal_firstcall = TRUE;

/************************************************************************/
/*>int SavePalette(APTR object)
   ----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and saves the current palette from the Pen
   array. Filenames, etc are global and are used by both save and load
   palette.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SavePalette(APTR object)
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
            /* Save the palette                                        */
            for(j=0; j<16; j++)
            {
               /* Update the Pen array                                 */
               Pen[j] = GetRGB4((&MyScreen->ViewPort)->ColorMap,j);

               /* Get RGB and write them to the file                   */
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

/************************************************************************/
/*>int LoadPalette(APTR object)
   ----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a requester and reads a palette. Is actually the same as
   reading a defaults file and thus calls Interpret().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int LoadPalette(APTR object)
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
            /* Simply call the command interpreter with the setup flag
               clear
            */
            Interpret(fh,0);
            Close((BPTR)fh);
         }
      }
   }

   RefreshDisplay(0);
   return(0);
}

/************************************************************************/
/*>int ReadDef(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and reads a defaults file by calling the
   main command interpreter, Interpret(). Defaults to reading from the
   CON: device. If it is reading from CON: it temporarily puts the
   Workbench to the front.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems()); to be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ReadDef(APTR object)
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
      fname[0]    = '\0';
      file[0]     = '\0';
      fh          = NULL;
   }

   if(GetAFile(AslBase,DWindow,MyScreen,"Read Defaults File",fname,fdir,
               file))
   {
      /* If it's the console set the flag                              */
      if(!strncmp(file,"CON:",4) || !strncmp(file,"con:",4))
         conflag = TRUE;

      /* If it's not a console, check the extension                    */
      if(!conflag) ext_ok = CheckExt(DWindow,file,"def");

      if(ext_ok)  /* Extension will be OK if a console                 */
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

            /* If a console, put the WBench to the back again          */
            if(conflag) WBenchToBack();
         }
      }
   }

   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int ReadCol(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and reads a colouring file to specify zones,
   atom and residue types.

   Linux: unused (Render > Read Colour File is gone; Macros > Run reads
   a colour file), to be purged.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Unused: Render > Read Colour File removed   By: CLAUDE
*/
int ReadCol(APTR object)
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

   if(GetAFile(AslBase,DWindow,MyScreen,"Read Colouring File",fname,fdir,
               file))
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

extern char             ColourColourRes1SIBuff[8];
extern char             ColourColourAtm1SIBuff[8];
extern char             ColourColourRes2SIBuff[8];
extern char             ColourColourAtm2SIBuff[8];
extern char             ColourColourAtTypeSIBuff[8];
extern char             ColourColourResTypeSIBuff[8];
extern char             ColourColourAtColSIBuff[2];
extern char             ColourColourTyColSIBuff[2];
extern char             ColourColourZoColSIBuff[2];
extern char             ColourColourLiColSIBuff[2];
/************************************************************************/
/*>int SetColours(APTR object)
   ---------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a requester to set colours of atoms. Also builds list of atom
   colour specifications which have been used.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  27.12.26 Linux: Gradual dimming (By: CLAUDE)
-  27.12.26 Linux: CPK colours' box under Zone's colour button, its label
            to its left (By: CLAUDE)
-  31.12.26 Linux: Cancel puts the colours and dimming back as they were
            when it was opened, though Apply or Reset has been pressed
            (By: CLAUDE)
-  31.12.26 Linux: unused, its menu item hidden (Render > Style and
            Colours, setstyle.c, has its rows); to be purged By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetColours(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   LxDialog *d;
   ENTRY    *lxsaved;                     /* for Cancel: the colours   */
   int       lxr,
             lxj,
             lxk,
             lxolddim  = LxDimming,
             lxoldgrad = gGradualDim;

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Do the requester                                                 */
   ResetColourReq();
   {
      /* Linux: no pens. A colour button for each (the colour chooser:
         any of 16.7M colours), kept from one Set Colours to the next.
         No Link: (bonds are drawn in halves, in their atoms' colours).
         A script's entries: Atom 0-1, Type 2-3, Zone 4-6, Chain 7-8,
         Dimming 9; toggles: CPK colours 0, Gradual dimming 1. (Its
         Background: row went to Display > Background Colour 28.12.26
         By: CLAUDE)
      */
      static int lxcol[4],
                 lxset = FALSE,
                 lxZoneCPK = FALSE;      /* Zone by element            */
      static char lxchain[8];  /* Chain: (empty: none)                 */
      int         lxdim,                        /* Dimming: (%)        */
                  lxgrad;                       /* Gradual dimming     */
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
         for(lxj=0; lxj<4; lxj++) lxcol[lxj] = LxColour(gDrawColour);
         lxset = TRUE;
      }
      d = lx_dialog_new("Set Colouring",
                        "Enter the data and choose the colours, then "
                        "click "
                        "\xe2\x80\x98" "Apply" "\xe2\x80\x99 to make "
                                               "the "
                        "changes, or \xe2\x80\x98" "OK" "\xe2\x80\x99 "
                                                        "to "
                        "make them and close (\xe2\x80\x98" "Cancel"
                        "\xe2\x80\x99 closes without making them).");
      lx_dialog_entries_colour(d,"Atom:",1,atom,size1,atnames,"Colour",
                               &lxcol[0]);
      lx_dialog_entries_colour(d,"Type:",1,type,size1,tynames,"Colour",
                               &lxcol[1]);
      lx_dialog_entries_colour(d,"Zone:",2,zone,size2,zonames,"Colour",
                               &lxcol[2]);
      /* The zone in CPK colours, each atom by its element as Render >
         Colour By > Atom Type does, in place of Zone's colour (entry
         6, greyed out while it is ticked). A script's toggle 0
      */
      LxDialogToggleRight(d,"CPK colours (by atom type)",&lxZoneCPK,
                          6,6);
      /* A whole chain (entries 7 and 8)                               */
      lxchain[0] = '\0';
      lx_dialog_entries_colour(d,"Chain:",1,chain,size1,chnames,"Colour",
                               &lxcol[3]);
      /* How much darker depth cueing makes what is behind (entry 9):
         0% as no depth cueing, 100% black; as it is now (33% at first)
      */
      lxdim = LxDimming;
      lx_dialog_scale(d,"Dimming:",&lxdim,0,100,"%");
      /* The dimming graded by depth, none for the nearest atom and
         Dimming's for the farthest, not a step at the centre
      */
      lxgrad = gGradualDim;
      lx_dialog_toggle(d,"Gradual dimming (darker with depth)",&lxgrad,
                       -1,-1);
      /* Buttons Reset, Apply (the Amiga's Do It!), Cancel (close, not
         applying what is in the dialog) and OK (Apply, then close)
      */
      lx_dialog_button(d,"_Reset",LX_USER);
      lx_dialog_button(d,"_Apply",LX_APPLY);

      /* Each Apply colours what the entries give: a chain first, the
         widest, then in the order the Amiga's Do It! did (zone, residue
         type, atom type), so each may colour part of it; Reset
         makes every atom and bond colour 1; OK applies and ends; Cancel
         ends
      */
      lxsaved = LxAtomsSave();
      while((lxr = lx_dialog_run(d,"_OK",NULL)) != LX_CANCEL)
      {
         if(lxr == LX_USER)
         {
            for(lxj=0; lxj<NAtom; lxj++)
            {
               mol[lxj].atcol = LxColour(gDrawColour);
               for(lxk=0; lxk<MAXLINK; lxk++)
                  mol[lxj].colour[lxk] = LxColour(gDrawColour);
            }
         }
         else
         {
            if(strlen(lxchain))
               LxSetChainColour(lxchain,lxcol[3]);
            /* Zones by residue specification, with chains and insertion
               codes (src/mogli/colzone.c)
            */
            if(strlen(ColourColourRes1SIBuff) &&
               strlen(ColourColourRes2SIBuff))
               LxSetZoneColour(ColourColourRes1SIBuff,
                               ColourColourRes2SIBuff,
                               lxZoneCPK ? LX_ATOMTYPE : lxcol[2]);
            if(strlen(ColourColourResTypeSIBuff))
               SetResColour(ColourColourResTypeSIBuff,lxcol[1]);
            if(strlen(ColourColourAtTypeSIBuff))
               SetAtomColour(ColourColourAtTypeSIBuff,lxcol[0]);
            ResetColourReq();
            lxchain[0] = '\0';
            lx_dialog_reload(d);
         }
         LxDimming   = lxdim;
         gGradualDim = lxgrad;
         RefreshDisplay(0);
         if(lxr == LX_OK) break;
      }
      lx_dialog_free(d);
      if(lxr == LX_CANCEL)                /* as it was before          */
      {
         LxAtomsRestore(lxsaved, LX_SAVE_COLOURS);
         LxDimming   = lxolddim;
         gGradualDim = lxoldgrad;
      }
      else
      {
         LxAtomsFree(lxsaved);
      }
   }
   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int ResetColourReq(void)
   ------------------------
*//**

   \return                 Always 0

   Clears the items in the colour requester.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ResetColourReq(void)
{
   /* Blank the strings                                                */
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


static char       SA_fname[SMALLBUFF],
                  SA_fdir[SMALLBUFF],
                  SA_file[SMALLBUFF];
UBYTE             SA_firstcall = TRUE;

/************************************************************************/
/*>int SaveAs(APTR object)
   -----------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays file requester and calls Save() to save the structure. The
   filename, etc. are external so they can be shared by Save().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems()); to be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SaveAs(APTR object)
{
   /* Nothing to save: WriteCoords() would read atom 0 of none         */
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

/************************************************************************/
/*>int Save(APTR object)
   ---------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   If a file name has previously been specified by SaveAs(), the
   structure is saved under this name, otherwise a file requester is
   displayed first.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems()); to be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Save(APTR object)
{
   struct FileHandle *fh = NULL;

   /* Nothing to save: WriteCoords() would read atom 0 of none         */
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

#include "mog_convert.h"
#include "atomsel.h"

/************************************************************************/
/*>static int LxReadMOGFile(char *file)
   ------------------------------------
*//**

   \param[in]     file     The file's name
   \return                 TRUE if atoms were read

   GTK: reads a MoG file and displays it, as OpenFile() does once it has
   the file's name. Returns TRUE if atoms were read.

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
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

/************************************************************************/
/*>static int LxHasExt(char *file, char *ext)
   ------------------------------------------
*//**

   \param[in]     file     A file name
   \param[in]     ext      The extension (without its '.')
   \return                 TRUE if the file name ends in .ext (any case)

   GTK: TRUE if file ends in .ext (any case)

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
static int LxHasExt(char *file, char *ext)
{
   int fl = strlen(file),
       el = strlen(ext);
   return(fl > el && file[fl-el-1] == '.' &&
          !strcasecmp(file+fl-el,ext));
}

static int LxImportFile(char *file, int type);
/************************************************************************/
/*>int ImportStructure(int type)
   -----------------------------
*//**

   \param[in]     type     The file's type: MC_PDB or MC_CSSR
   \return                 Always 0

   GTK: File > Open > PDB File or CSSR File (type MC_PDB, MC_CSSR).
   Convert's routines make the file, all its atoms, a MoG file (in a
   temporary file), which is read as by Open > MoG File.

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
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

/************************************************************************/
/*>static int LxImportFile(char *file, int type)
   ---------------------------------------------
*//**

   \param[in]     file     The file's name
   \param[in]     type     Its type: MC_PDB or MC_CSSR
   \return                 TRUE if atoms were read

   GTK: reads a PDB or CSSR file (type MC_PDB, MC_CSSR), all its atoms,
   through a temporary MoG file. Returns TRUE if atoms were read.

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
-  31.12.26 The file read kept, for File > Save   By: CLAUDE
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
         /* fewer-atom versions (Atom Selection) for PDB files only    */
         lx_sel_source(type == MC_PDB);
         ok = LxReadMOGFile(tmp);
         lx_sel_source(TRUE);
         if(ok)                       /* for File > Save (session.c)   */
            LxSessionRead(file, type == MC_PDB ? LX_SESS_PDB
                                               : LX_SESS_CSSR, FALSE);
      }
      remove(tmp);
   }
   return(ok);
}

/************************************************************************/
/*>int LxLoadFile(char *file)
   --------------------------
*//**

   \param[in]     file     The file's name
   \return                 TRUE if atoms were read

   GTK: the file given on the command line (mogli FILE): a MoG, PDB or
   CSSR file, as its extension says (.mog; .pdb or .ent; .cssr; any
   case). Returns TRUE if atoms were read.

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
-  31.12.26 The file read kept, for File > Save   By: CLAUDE
*/
int LxLoadFile(char *file)
{
   int ok = FALSE;

   if(LxHasExt(file,"mog"))
   {
      if((ok = LxReadMOGFile(file)) != FALSE)  /* for File > Save      */
         LxSessionRead(file,LX_SESS_MOG,FALSE);
   }
   else if(LxHasExt(file,"pdb") || LxHasExt(file,"ent"))
      ok = LxImportFile(file,MC_PDB);
   else if(LxHasExt(file,"cssr"))
      ok = LxImportFile(file,MC_CSSR);
   else
      ReqMessage(DWindow,
                 "Unknown file type: MoGLi reads .mog, .pdb, .ent and "
                 ".cssr files",0);
   if(!ok) RefreshDisplay(0);
   return(ok);
}

/************************************************************************/
/*>int ExportStructure(int type, int ask)
   --------------------------------------
*//**

   \param[in]     type     The file's type: MC_PDB or MC_CSSR
   \param[in]     ask      TRUE to ask for the file's name (Export As)
   \return                 Always 0

   GTK: File > Export As > PDB File or CSSR File (type MC_PDB, MC_CSSR;
   ask TRUE), and Export > PDB File or CSSR File (ask FALSE: as Save, the
   name last given for that type, asking only if there is none). The
   structure is written as by Save (to a temporary file), which
   UnConvert's routines make a PDB or CSSR file.

-  25.09.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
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
            named[type] = FALSE;          /* as Save: ask next time    */
         }
      }
      if(tmp[0]) remove(tmp);
   }
   RefreshDisplay(0);

   return(0);
}
/************************************************************************/
/*>int MoveAtoms(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Calls MakeGroups() to defines groups then waits for the user to click
   on an atom. Sets flag so transformations act only on the group
   containing this atom.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Changed to use TOGGLE() macro
-  31.12.26 Not while any atom shown is CPK or Cartoon   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int MoveAtoms(APTR object)
{
   REAL x,y,z;

   TOGGLE(DoGroups);

   /* Linux: only with every atom shown Wireframe or Ball and Stick
      (the menu item is greyed out else; 31.12.26 By: CLAUDE)
   */
   if(DoGroups && !LxModifyAllowed())
   {
      ReqMessage(DWindow,"Move Group needs every atom shown as \
Wireframe or Ball and Stick.",0);
      Uncheck(&MenuGroup);
      DoGroups = FALSE;
   }
   else if(NAtom < 4)
   {
      ReqMessage(DWindow,"Too few atoms.",0);
      Uncheck(&MenuGroup);
      DoGroups = FALSE;
   }
   else if(DoGroups)
   {
      /* Clear the group flags and define groups                       */
      if(MakeGroups()) /* Returns 0, if there was an error             */
      {
         /* Wait for a mouse click to see which group we're handling   */
         OnePointer(DWindow);
         centreatom  = WaitAndFindAtom(&x,&y,&z);
         if(centreatom < 0)
         {
            /* Linux: Escape cancelled it: not in Move Group mode      */
            DoGroups = FALSE;
            Uncheck(&MenuGroup);
         }
         else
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
      /* Errors are handled in MakeGroups()                            */
   }

   if(!DoGroups) GroupMenusOn(1);

   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int CalcView(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Calculates the current view matrix by LSQ fitting and displays the
   matrix

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CalcView(APTR object)
{
   int   j;
   REAL cg1[3],
         cg2[3],
         rm[3][3];
   char  buff1[40],
         buff2[40],
         buff3[40];

   /* Copy in the coordinates and find CofG's                          */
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

   /* Move to origin                                                   */
   for(j=0;j<NAtom;j++)
   {
      fit_true[j].x -= cg1[0];
      fit_true[j].y -= cg1[1];
      fit_true[j].z -= cg1[2];

      fit_disp[j].x -= cg2[0];
      fit_disp[j].y -= cg2[1];
      fit_disp[j].z -= cg2[2];
   }

   /* Fit                                                              */
   if(!matfit(fit_true,fit_disp,rm,NAtom,0,NULL,0,0))
   {
      ReqMessage(DWindow,"Fewer than 2 reference points.",0);
      RefreshDisplay(0);
      return(0);
   }

   /* Move back from origin                                            */
   for(j=0;j<NAtom;j++)
   {
      fit_true[j].x += cg1[0];
      fit_true[j].y += cg1[1];
      fit_true[j].z += cg1[2];

      fit_disp[j].x += cg2[0];
      fit_disp[j].y += cg2[1];
      fit_disp[j].z += cg2[2];
   }

   sprintf(buff1,"%7.4f %7.4f %7.4f",rm[0][0],rm[0][1],rm[0][2]);
   sprintf(buff2,"%7.4f %7.4f %7.4f",rm[1][0],rm[1][1],rm[1][2]);
   sprintf(buff3,"%7.4f %7.4f %7.4f",rm[2][0],rm[2][1],rm[2][2]);

   /* Linux: to Display > Popout Results' window if it is open; else
      the requester, as before (29.12.26 By: CLAUDE)
   */
   {
      char lxview[LX_RESULT_LEN];
      snprintf(lxview,sizeof(lxview),"View: rotation matrix\n%s\n%s\n%s",
               buff1,buff2,buff3);
      if(!LxResult(lxview))
         ReqMessage4(DWindow,"Rotation matrix",buff1,buff2,buff3,0);
   }
   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int CentreAtom(APTR object)
   ---------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on an atom and centres the display on this
   atom.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int CentreAtom(APTR object)
{
   int   j,
         atom;
   REAL x,y,z;

   if(NAtom)
   {
      OnePointer(DWindow);
      atom = WaitAndFindAtom(&x,&y,&z);
      if(atom < 0)                 /* Linux: Escape cancelled it       */
      {
         ClearPointerV2(DWindow);
         return(0);
      }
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

/************************************************************************/
/*>int SetTor(APTR object)
   -----------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on 4 atoms. The atoms connected to the
   last atom clicked then become mobile and may be rotated as a torsion
   group. Calls MakeTorsionGroup() to flag the mobile atoms.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  08.12.92 Changed to use TOGGLE() macro
-  31.12.26 Not while any atom shown is CPK or Cartoon   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int SetTor(APTR object)
{
   int   atom1 = 0,
         atom2 = 0,
         ok,
         j;

   TOGGLE(DoTorsion);

   /* Linux: as Move Group (31.12.26 By: CLAUDE)                       */
   if(DoTorsion && !LxModifyAllowed())
   {
      ReqMessage(DWindow,"Torsion needs every atom shown as \
Wireframe or Ball and Stick.",0);
      DoTorsion = FALSE;
      Uncheck(&MenuTorsion);
   }
   else if(NAtom<4)
   {
      ReqMessage(DWindow,"Too few atoms.",0);
      DoTorsion = FALSE;
      Uncheck(&MenuTorsion);
   }
   else if(DoTorsion)
   {
      /* Linux: the molecule can be turned, moved and zoomed while the
         atoms are picked, so it is drawn then: as usual, not yet in
         Torsion mode, whose group and atoms are not set yet (else its
         angle is NaN, and, before any group is made, every atom is in
         group 0, colour 0, the background's)
      */
      DoTorsion = FALSE;
      {
         /* Linux: Escape cancels it (LxPickAtoms()): no Torsion mode,
            and the checks below are not made
         */
         int lxAtoms[4];
         if(LxPickAtoms(4,lxAtoms))
         {
            tor3  = lxAtoms[0];
            atom1 = lxAtoms[1];
            atom2 = lxAtoms[2];
            tor4  = lxAtoms[3];
            DoTorsion = TRUE;
         }
         else
         {
            Uncheck(&MenuTorsion);
         }
      }

      if(DoTorsion)
      {
         /* Check these atoms are linked                               */
         ok = FALSE;
         for(j=0;j<MAXLINK && mol[atom1].link[j];j++)
            if(atom1 + mol[atom1].link[j] == atom2) ok = TRUE;
         if(!ok)
            for(j=0;j<MAXLINK && mol[atom2].link[j];j++)
               if(atom2 + mol[atom2].link[j] == atom1) ok = TRUE;

         /* If not give a message to abort                             */
         if(!ok)
         {
            ReqMessage(DWindow,"Atoms are not linked.",0);
            DoTorsion = FALSE;
            Uncheck(&MenuTorsion);
         }
         else
         {
            /* Work out which atoms are in the group                   */
            if(!MakeTorsionGroup(atom1,atom2))
            {
               ReqMessage(DWindow,"Unable to define torsion group.",0);
               DoTorsion = FALSE;
               group = 0;
               Uncheck(&MenuTorsion);
            }
         }
      }
   }

   if(DoTorsion)
      GroupMenusOff(2);
   else
      GroupMenusOn(2);
   /* Linux: the panel's Torsion buttons, only in Torsion mode         */
   LxTorsionButtons();

   RefreshDisplay((DoTorsion ? 0 : 1));

   return(0);
}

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
extern char   CPKCPKBackRSIBuff[8];
extern char   CPKCPKBackGSIBuff[8];
extern char   CPKCPKBackBSIBuff[8];
extern char   CPKCPKAmbRSIBuff[8];
extern char   CPKCPKAmbGSIBuff[8];
extern char   CPKCPKAmbBSIBuff[8];
extern char   CPKCPKYOffSIBuff[8];
/************************************************************************/
/*>int CPKSetup(APTR object)
   -------------------------
*//**

   \param[in]     object   The menu item (unused)
   \return                 Always 0

   Display and process setup requester for CPK spacefilling program

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Linux: unused, to be purged: Ray Trace > Setup (was Space
            Fill > CPK Setup) opens LxRayTraceSetup() (raytrace.c)
            By: CLAUDE
*/
int CPKSetup(APTR object)
{
#ifndef DEBUG
   int counter;
#endif

   int      saveMode,
            saveDisplay,
            saveSurface;
   APTR     MIAddress;
   int      lxrun = FALSE;  /* Run pressed: settings, then CPK         */

   saveMode    = CPKMode;
   saveDisplay = CPKDisplay;
   saveSurface = CPKSurface;

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

   /* Put the current Sizes and offsets into the buffers               */
   sprintf(CPKCPKBackRSIBuff,"%-5.3f",CPKBack[0]);
   sprintf(CPKCPKBackGSIBuff,"%-5.3f",CPKBack[1]);
   sprintf(CPKCPKBackBSIBuff,"%-5.3f",CPKBack[2]);
   sprintf(CPKCPKAmbRSIBuff, "%-5.3f",CPKAmb[0]);
   sprintf(CPKCPKAmbGSIBuff, "%-5.3f",CPKAmb[1]);
   sprintf(CPKCPKAmbBSIBuff, "%-5.3f",CPKAmb[2]);
   sprintf(CPKCPKYOffSIBuff, "%-3d",    CPKYoff);

   /* Set the mutual exclude gadgets                                   */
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

   /* No Display (HAM or EHB: the Amiga's screen modes, which CPK on
      Linux does not use; CPKDisplay is kept as it is). Run takes the
      settings as OK does, then runs CPK, as Space Fill > Run CPK does
   */
   {
      static const char *const modes[3]    =
         {"Preview","Shade","Ray Trace"};
      static const char *const surfaces[2] = {"Shiny","Matt"};
      static const char *const sizes[4]    = {"Full","1/2","1/4","1/8"};
      static const char *const rgb[3]      = {"R","G","B"};
      static const int         size8[3]    = {8,8,8};
      static const int         modev[3]    = {1,2,3},
                               twov[2]     = {1,2},
                               sizev[4]    = {1,2,4,8};
      void *back[3] =
         {CPKCPKBackRSIBuff,CPKCPKBackGSIBuff,CPKCPKBackBSIBuff},
           *amb[3]  =
              {CPKCPKAmbRSIBuff, CPKCPKAmbGSIBuff, CPKCPKAmbBSIBuff};
      LxDialog *d = lx_dialog_new("CPK Setup",NULL);
      int       r;
      if(CPKSize!=1 && CPKSize!=2 && CPKSize!=4 && CPKSize!=8)
         CPKSize = 1;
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


   /* If the user has cancelled return without doing anything          */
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
   if(lxrun) RunCPK(object);

   return(0);
}

/************************************************************************/
/*>int Highlight(struct Gadget *gadget)
   ------------------------------------
*//**

   \param[in]     gadget   The gadget
   \return                 Always 0

   Highlight a gadget by changing the pen colour

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Highlight(struct Gadget *gadget)
{
   gadget->GadgetText->FrontPen = 0;
   return(0);
}

/************************************************************************/
/*>int Unhighlight(struct Gadget *gadget)
   --------------------------------------
*//**

   \param[in]     gadget   The gadget
   \return                 Always 0

   Unhighlight a gadget by changing the pen colour

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Unhighlight(struct Gadget *gadget)
{
   gadget->GadgetText->FrontPen = 1;
   return(0);
}


#include <time.h>
/************************************************************************/
/*>int RunCPK(APTR object)
   -----------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Writes a CPK control file and runs the program. The filename for the
   control file is created from the current date and time. If the global
   CPKDispose flag is set, the control file will be deleted after CPK has
   been run.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Unused (Ray Trace > Run CPK removed; Setup's Run and Save
            use qtree), to be purged   By: CLAUDE
*/
int RunCPK(APTR object)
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
   for(j=0;j<strlen(file);j++)
      if(file[j] == ' ' || file[j] == ':') file[j] = '-';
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

   sprintf(buffer,"BACKGROUND %f %f %f\n",(REAL)CPKBack[0],
                                          (REAL)CPKBack[1],
                                          (REAL)CPKBack[2]);
   myputs(fh,buffer);
   sprintf(buffer,"AMBIENT %f %f %f\n",   (REAL)CPKAmb[0],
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

   /* Count the number of spheres within the display limits            */
   for(j=0, NIn = 0; j<NAtom; j++)
      if(mol[j].dispx > 0 && mol[j].dispx < ScrWidth &&
         mol[j].dispy > 0 && mol[j].dispy < ScrHeight)  NIn++;
   sprintf(buffer,"SPHERE %d\n",NIn);
   myputs(fh,buffer);

   /* Put these spheres to the file                                    */
   for(j=0; j<NAtom; j++)
   {
      if(mol[j].dispx > 0 && mol[j].dispx < ScrWidth &&
         mol[j].dispy > 0 && mol[j].dispy < ScrHeight)
      {
         PenNum = mol[j].atcol;
         /* Linux: the atom's colour itself (LX_RGB | 0xRRGGBB)        */
         R   = (REAL)((lx_rgb(PenNum) >> 16) & 0xFF)/255.0;
         G   = (REAL)((lx_rgb(PenNum) >>  8) & 0xFF)/255.0;
         B   = (REAL)((lx_rgb(PenNum) >>  0) & 0xFF)/255.0;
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

         sprintf(buffer,"%f %f %f %f %f %f %f %-4s %-4s %d\n",
                 mol[j].x, mol[j].y, mol[j].z,
                 R,        G,        B,
                 rad,
                 mol[j].atnam, mol[j].resnam, mol[j].resnum);
         myputs(fh,buffer);
      }
   }

   switch(CPKMode)
   {
      case 1: myputs(fh,"PREVIEW\n");           /* V1.3                */
              break;
      case 2: myputs(fh,"RENDER SHADE\n");      /* V1.3                */
              break;
      case 3: myputs(fh,"RENDER RT\n");         /* V1.3                */
              break;
   }

   Close((BPTR)fh);

   strcpy(buffer,"mog:cpk >nil: ");
   getcd(0,direc);
   strcat(buffer,direc);
   if(buffer[strlen(buffer)-1] != ':') strcat(buffer,"/");
   strcat(buffer,file);

   system(buffer);
   if(CPKDispose)
   {
      remove(file);
   }
   ClearPointerV2(DWindow);

   return(0);
}

/************************************************************************/
/*>int PSPlot(APTR object)
   -----------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and opens a file for a PS plot. Calls the
   main plotting routine, doPSPlot().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  27.12.26 Linux: or, for File > Plot > PostScript > Colour (gPSColour),
            the colour plot, LxColourPlot() (pdfplot.c) (By: CLAUDE)
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 Linux: the colour plot on the background colour, or white
            paper, as File > Plot says (gPlotBackground)   By: CLAUDE
-  31.12.26 Linux: Black & White as a picture too, of what only OpenGL
            draws (LxPicturePlot(), pdfplot.c)   By: CLAUDE
*/
int PSPlot(APTR object)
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

   if(GetAFile(AslBase,DWindow,MyScreen,"Write PostScript File",fname,
               fdir,file))
   {
      if((PSFile=(struct FileHandle *)Open(file,MODE_NEWFILE))==NULL)
      {
         ReqMessage(DWindow,"Unable to open file",0);
      }
      else
      {
         WaitPointer(DWindow);
         if(gPSColour)              LxColourPlot(file,!gPlotBackground);
         else if(LxPlotAsPicture()) LxPicturePlot(file,TRUE,TRUE);
         else                       doPSPlot(file);
         Close((BPTR)PSFile);
         ClearPointerV2(DWindow);
      }
   }

   RefreshDisplay(0);

   return(0);
}

/************************************************************************/
/*>int HPGLPlot(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and opens a file for a HPGL plot. Calls the
   main plotting routine, doHPGLPlot().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLPlot(APTR object)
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

   if(GetAFile(AslBase,DWindow,MyScreen,"Write HPGL File",fname,fdir,
               file))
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

/************************************************************************/
/*>int WriteDef(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Displays a file requester and writes a defaults file from the current
   settings by calling doWriteDef().

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  28.12.26 Linux: unused, its menu item hidden (main.c's
            hideFileItems()); to be purged   By: CLAUDE
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int WriteDef(APTR object)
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

   if(GetAFile(AslBase,DWindow,MyScreen,"Write Defaults File",fname,fdir,
               file))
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

/************************************************************************/
/*>int KillUnlinked(APTR object)
   -----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Remove any unlinked atoms from the structure. First displays an `Are
   You Sure?' requester.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  13.07.93 Changed to take object parameter
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
-  31.12.26 File > Save told (LxSessionChanged())   By: CLAUDE
*/
int KillUnlinked(APTR object)
{
   int j,
       k,
       linknum,
       NKill;
   int *atomlist;

   if(ReqMessage2(DWindow,"Kill unlinked atoms.","Are You Sure?",1))
   {
      /* Allocate array space                                          */
      atomlist = (int *)malloc(NAtom * MAXLINK * sizeof(int));
      if(!atomlist)
      {
         ReqMessage2(DWindow,"Unable to allocate memory","to kill atoms",
                     0);
         return(0);
      }

      /* Copy atom numbers into atomlist array                         */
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

      /* Now search for unlinked atoms and correct atomlist            */
      NKill = 0;
      for(j=0; j<NAtom-NKill; j++)
      {
         if(mol[j].unlinked)
         {
            NKill++;
            for(k=0; k<NAtom; k++)
            {
               linknum = 0;
               while((linknum<MAXLINK) &&
                     atomlist[k*MAXLINK + linknum] != 0)
               {
                  /* If this atom number is above the killed atom,
                     decrement it since the atom won't exist any longer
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
                  atomlist[k*MAXLINK + linknum] =
                     atomlist[(k+1)*MAXLINK + linknum];
               }
            }
            for(linknum=0; linknum<MAXLINK; linknum++)
            {
               /* BUGFIX 16.12.26: the last row, NAtom-1; row NAtom is
                  past the end of atomlist (NAtom rows), and writing it
                  corrupted the heap
               */
               atomlist[(NAtom-1)*MAXLINK + linknum] = 0;
            }

            /* Now move the mol array down to match                    */
            for(k=j; k<NAtom-1; k++)
               CopyItem(&(mol[k]),mol[k+1]);

            /* This only really needs to be done the first time.       */
            BlankItem(&(mol[NAtom-1]));

            /* We now need to decrement j since we have shifted the list
               back
            */
            j--;
         }
      }

      /* If we found some unlinked atoms                               */
      if(NKill)
      {
         NAtom -= NKill;
         /* Linux: not the atoms read: File > Save saves them all
            (session.c)
         */
         LxSessionChanged();

         /* Put the updated link numbers back in the main structure list
         */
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

      /* Free the atomlist array                                       */
      free(atomlist);
   }
   else
   {
      RefreshDisplay(0);
   }

   return(0);
}

extern struct  Gadget      ChangeCANCEL;
extern char                ChangeChangeAtNamSIBuff[8];
extern char                ChangeChangeResNamSIBuff[8];
extern char                ChangeChangeResNumSIBuff[8];
extern char                ChangeChangeChainSIBuff[8];

/************************************************************************/
/*>int ChangeLabel(APTR object)
   ----------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Waits for the user to click on an atom then displays a requester
   allowing the atom label to be changed.

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int ChangeLabel(APTR object)
{
#ifndef DEBUG
   int  counter;
#endif
   APTR MIAddress;
   REAL x,y,z;
   int atnum;

   /* Pause to ensure menu activity over                               */
#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif
   if(NAtom)
   {
      OnePointer(DWindow);
      atnum = WaitAndFindAtom(&x,&y,&z);
      ClearPointerV2(DWindow);
      if(atnum < 0) return(0);     /* Linux: Escape cancelled it       */

      /* Copy in the current values                                    */
      sprintf(ChangeChangeAtNamSIBuff, "%s",mol[atnum].atnam);
      sprintf(ChangeChangeResNamSIBuff,"%s",mol[atnum].resnam);
      sprintf(ChangeChangeResNumSIBuff,"%d",mol[atnum].resnum);
      sprintf(ChangeChangeChainSIBuff, "%s",mol[atnum].chain);

      /* Do requester                                                  */
      {
         LxDialog *d = lx_dialog_new("Change Atom Label",NULL);
         lx_dialog_entry(d,"Atom Name:",ChangeChangeAtNamSIBuff,5,NULL);
         lx_dialog_entry(d,"Residue Name:",ChangeChangeResNamSIBuff,5,
                         NULL);
         lx_dialog_entry(d,"Residue Number:",ChangeChangeResNumSIBuff,8,
                         NULL);
         lx_dialog_entry(d,"Chain Name:",ChangeChangeChainSIBuff,2,NULL);
         MIAddress =
            lx_dialog_run(d,"_OK",NULL) ? NULL : (APTR)&ChangeCANCEL;
         lx_dialog_free(d);
      }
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
