/************************************************************************/
/**

   Program:    MoGLi
   \file       rou2a_protos.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Prototypes for functions defined in rou2a.c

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
   rou2a.c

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

int DoInitialScaling(void);

int Display(int );

int MakeDispArray(void);

int Erase(struct RastPort * );

int EndDisplay(void);

int RefreshDisplay(int );

int xrotate1(void);

int xrotate2(void);

int yrotate1(void);

int yrotate2(void);

int zrotate1(void);

int zrotate2(void);

int translate(int , int , int );

int magnify(void);

int reduce(void);

int xrotate1b(void);

int xrotate2b(void);

int yrotate1b(void);

int yrotate2b(void);

int zrotate1b(void);

int zrotate2b(void);

int translateb(int , int , int );

int DrawIt(struct RastPort * );

int ApplyMatrix(REAL matrix[3][3]);

int DisplayLabels(void);

int PickAtom(int , int );

int WaitAndFindAtom(REAL * , REAL * , REAL * );

int SetDCColours(struct Screen * );

int ResetDCColours(struct Screen * );

int SetAtomColour(char * , int );

int SetResColour(char * , int );

int SetZoneColour(int , int , int );


int MakeGroups(void);

