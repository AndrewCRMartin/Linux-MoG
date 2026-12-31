/************************************************************************/
/**

   Program:    MoGLi
   \file       rou3_protos.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Prototypes for functions defined in /rou3.c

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
   Prototypes for functions defined in /rou3.c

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

int DoXRot1(APTR object);
int DoXRot2(APTR object);
int DoYRot1(APTR object);
int DoYRot2(APTR object);
int DoZRot1(APTR object);
int DoZRot2(APTR object);
int DoXTrans1(APTR object);
int DoXTrans2(APTR object);
int DoYTrans1(APTR object);
int DoYTrans2(APTR object);
int DoZTrans1(APTR object);
int DoZTrans2(APTR object);
int DoMagnify(APTR object);
int DoReduce(APTR object);
