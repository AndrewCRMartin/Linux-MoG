/************************************************************************/
/**

   Program:    MoGLi
   \file       font.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Include file for font.c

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
   Inlcude file for font.c which defines SetUpFont

**************************************************************************

   Usage:
   ======
   Is included by font.c and should be included by all routines calling
   SetUpFont()

**************************************************************************

   Revision History:
   =================
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

#ifndef _FONT_H
#define _FONT_H

typedef struct FontEntry
{
   char name[81];
   char PSname[81];
   int  size;
   struct TextFont *font;
   struct FontEntry *next,
                    *prev;
} LOADEDFONT;

/************************************************************************/
#ifdef FONT_MAIN
LOADEDFONT *fontlist = NULL;
#else
extern LOADEDFONT *fontlist;
#endif

/************************************************************************/
/* Prototypes
*/
int SetUpFont(struct RastPort *RPort, char *fontname, int size);
struct TextFont *infontlist(LOADEDFONT *fontlist, char *name, int size);
char *CorrectPSCase(char *font);


#endif
