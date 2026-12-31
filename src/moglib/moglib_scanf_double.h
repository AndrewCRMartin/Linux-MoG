/************************************************************************/
/**

   Program:    MoGLi
   \file       moglib_scanf_double.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Force-included into src/Unconvert/rou2.c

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
   Force-included into src/Unconvert/rou2.c (see moglib_scanf_double.c).
   <stdio.h> comes first: glibc declares sscanf() with an asm label, so
   the macro must only apply after that declaration.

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

#ifndef MOGLIB_SCANF_DOUBLE_H
#define MOGLIB_SCANF_DOUBLE_H
#include <stdio.h>
int moglib_sscanf_double(const char *str, const char *format, ...);
#define sscanf moglib_sscanf_double
#endif
