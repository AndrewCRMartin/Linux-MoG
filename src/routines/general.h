/************************************************************************/
/**

   Program:    MoGLi
   \file       general.h

   \version    V1.1.1
   \date       31.12.26
   \brief      Defines for general.c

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
   Defines for general.c.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.12.92 Changed KillLine() to use FILE parameter; only used
                      if _STDIO_H defined.
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes; index() redirected here
                      By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_GENERAL_H
#define ROUTINES_GENERAL_H

/* AMLib's index() returns the offset of ch in string (-1 if absent);
   glibc's index() returns a char *. MoGLi and src/routines use
   AMLib's, so the name is redirected before it is declared. The C
   standard headers were all included earlier by amiga_compat.h, so
   glibc's own declaration is unaffected; general.c includes this
   header too, so its definition is renamed the same way.
*/
#undef  index
#define index amlib_index

int StringToLower(char *string1,
                  char *string2);
int StringToUpper(char *string1,
                  char *string2);
char *KillLeadSpaces(char *string);

#ifdef _STDIO_H
int KillLine(FILE *fp);
#endif

int setextn(char *File,
            char *Ext);
int index(char *string,
          char ch);
int Word(char *string1,
         char *string2);
int WordN(char *string1,
          char *string2,
          int MaxChar);
int pad(char *string,
        int  length);
int padterm(char *string,
            int  length);
int terminate(char *string);   /* moglib/moglib_amlib.c, for AMLib's   */

#endif /* ROUTINES_GENERAL_H                                           */
