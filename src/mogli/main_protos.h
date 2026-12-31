/************************************************************************/
/**

   Program:    MoGLi
   \file       main_protos.h

   \version    V1.0.3
   \date       31.12.26
   \brief      Prototypes for functions defined in main.c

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
   main.c

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    09.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.0.2    31.12.26 strparam[] MAXSTRPARAM long   By: CLAUDE
-  V1.0.3    31.12.26 floatparam[] MAXFLOATPARAM long   By: CLAUDE

*************************************************************************/

extern struct Window * DWindow;

extern struct Window * CWindow;

extern struct Screen * MyScreen;




extern struct RastPort * rp1;

extern struct RastPort * rp2;

extern struct RastPort * rp;

extern ENTRY * mol;

extern int NAtom;

extern int ScrHeight;

extern int ScrWidth;

extern int HalfScrHeight;

extern int HalfScrWidth;

extern int ScreenWidth;

extern int DepthCueFlag;

extern int RenumFlag;

extern int showcoords;

extern int boxit;

extern int PSOverride;

extern int DispOverride;

extern int DoGroups;

extern int group;

extern int DoTorsion;

extern int tor1;

extern int tor2;

extern int tor3;

extern int tor4;

extern int centreatom;

extern int labelpen;

extern int labelsize;

extern int CPKMode;

extern int CPKDisplay;

extern int CPKSurface;

extern int CPKYoff;

extern int CPKSize;

extern int CPKDispose;

extern int Style3D;

extern int Lace;

extern REAL xmin;

extern REAL xmax;

extern REAL ymin;

extern REAL ymax;

extern REAL zmin;

extern REAL zmax;

extern char ConvertCommand[101];

extern char labelfont[40];

extern REAL Aspect;

extern REAL sinxrot;

extern REAL cosxrot;

extern REAL sinyrot;

extern REAL cosyrot;

extern REAL sinzrot;

extern REAL coszrot;

extern REAL rotstep;

extern REAL transstep;

extern REAL magstep;

extern REAL CofG[3];

extern REAL TCofG[3];

extern REAL CPKBack[3];

extern REAL CPKAmb[3];

extern REAL MaxLen;

extern UWORD Pen[16];

extern COOR * fit_true;

extern COOR * fit_disp;

extern KeyWd keywords[NCOMM];   /* Linux: keywords.c's (mog.h's
                                   NCOMM)
                                */

extern char * strparam[MAXSTRPARAM]; /* Linux: mog.h's (31.12.26)      */

extern REAL floatparam[MAXFLOATPARAM];  /* Linux: mog.h's (31.12.26)   */

extern UWORD logo_iff_data[4][102][5];


int main(int argc, char **argv);

extern USHORT Palette[16];

int OpenDisplay(void);

int Die(char * );

int QuitProgram(APTR );

int DisplayGadgets(void);

int DisplayLogo(void);

int GetScreenSizes(void);

int ReadDefaults(void);

