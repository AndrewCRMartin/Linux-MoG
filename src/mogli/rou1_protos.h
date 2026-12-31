/************************************************************************/
/**

   Program:    MoGLi
   \file       rou1_protos.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Prototypes for functions defined in rou1.c

   \copyright  (c) Prof. Andrew C. R. Martin, 2026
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
   Prototypes for functions defined in
   rou1.c

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    09.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

int OpenFile(APTR );

int AddFile(APTR );

int SetConvert(APTR );

int Convert(APTR );

int About(APTR );

int SetStepSize(APTR );

int SetView(APTR );

int LabAllAtoms(APTR );

int LabelsOff(APTR );

int ToggleShowCoords(APTR );

int CalcDist(APTR );

int CalcAngle(APTR );

int CalcTorsion(APTR );

int SetPalette(APTR );

int BondMake(APTR );

int BondBreak(APTR );

int IFFPlot(APTR );

int DepthCue(APTR );

int ToBackScreen(APTR );

int SetPaper(APTR );

extern char pal_fname[101];

extern char pal_fdir[101];

extern char pal_file[101];

extern UBYTE pal_firstcall;

int SavePalette(APTR );

int LoadPalette(APTR );

int ReadDef(APTR );

int ReadCol(APTR );

int SetColours(APTR );

int ResetColourReq(void);

extern UBYTE SA_firstcall;

int SaveAs(APTR );

int Save(APTR );

int MoveAtoms(APTR );

int CalcView(APTR );

int CentreAtom(APTR );

int SetTor(APTR );

int CPKSetup(APTR );

int Highlight(struct Gadget * );

int Unhighlight(struct Gadget * );

int RunCPK(APTR );

int PSPlot(APTR );

int HPGLPlot(APTR );

int WriteDef(APTR );

int KillUnlinked(APTR );

int ChangeLabel(APTR );

