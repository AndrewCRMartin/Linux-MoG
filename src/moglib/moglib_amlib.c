/************************************************************************/
/**

   Program:    MoGLi
   \file       moglib_amlib.c

   \version    V1.0.1
   \date       31.12.26
   \brief      AMLib routines that UnConvert calls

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
   AMLib (Andrew C. R. Martin's Amiga library) has no source in
   src/routines/, only the compiled amlib.lib and its documentation,
   src/routines/amlib.doc. This file has those of its routines that are
   still called: terminate(), which UnConvert calls.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    09.12.26 Original
-  V1.0.1    31.12.26 Header to CLAUDE.md   By: CLAUDE

*************************************************************************/
/* Includes
*/

/************************************************************************/
/* Defines and macros
*/

/************************************************************************/
/* Globals
*/

/************************************************************************/
/* Prototypes
*/
int terminate(char *string);

/************************************************************************/
/*>int terminate(char *string)
   ---------------------------
*//**

   \param[in,out] string   The string, ended at its first '\n'
   \return                 Always 0

   AMLib's terminate(): ends a string at its first newline
   (src/routines/amlib.doc). MoGLi itself moved to the TERMINATE() macro
   in 1992; UnConvert still calls the function, so it is that macro as a
   function.

-  31.12.26 Original   By: CLAUDE
*/
int terminate(char *string)
{
   int j;
   if(!string) return(0);
   for(j = 0; string[j]; j++)
   {
      if(string[j] == '\n')
      {
         string[j] = '\0';
         break;
      }
   }
   return(0);
}
