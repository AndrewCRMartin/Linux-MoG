/************************************************************************/
/**

   Program:    MoGLi
   \file       parse.h

   \version    V1.1.1
   \date       31.12.26
   \brief      Include file for the command parser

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
   Here are defined the MAKEKEY macro, STRING and NUMBER defines, the
   KeyWd structure and return values for the parser.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.12.92 Defines prototypes
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_PARSE_H
#define ROUTINES_PARSE_H

/* Defines used for the MAKEKEY macro                                  */
#define STRING 1
#define NUMBER 0

/* Return values from parse()                                          */
#define PARSE_ERRC    -1
#define PARSE_ERRP    -2
#define PARSE_COMMENT -3

/* Definition of the KeyWd structure in which we store keywords        */
typedef struct
{
   char  *name;
   int   string, nparam;
}  KeyWd;

/* Macro to create a keyword                                           */
#define MAKEKEY(x,w,v,z) \
        (x).name = (char *)malloc((strlen(w)+2) * sizeof(char)); \
        strcpy((x).name,w); \
        (x).string = v; \
        (x).nparam = z


/* Prototypes                                                          */
char *KillLeadSpaces(char *string);
int parse(char  *comline,
          int   nkeys,
          KeyWd *keywords,
          double *floatparam,
          char  **strparam);
int match(char *comstring,
          char *string2,
          int  *nletters);
int GetString(char *command,
              char *strparam);
int GetParam(char  *command,
             double *value,
             int   *nletters);

#endif /* ROUTINES_PARSE_H                                             */
