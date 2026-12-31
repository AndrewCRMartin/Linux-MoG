/************************************************************************/
/**

   Program:    MoGLi
   \file       pad.c

   \version    V1.1.1
   \date       31.12.26
   \brief      pad.c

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
   pad(string,length)
   ------------------
   Pads a string to length with spaces

   padterm(string,length)
   ----------------------
   Pads a string to length with spaces and puts a null in the next
   position.

**************************************************************************

   Usage:
   ======
   pad(string,length)
   I/O:     char     *string     String to be padded
   Input:   int      length      Length to which to pad

   padterm(string,length)
   I/O:     char     *string     String to be padded
   Input:   int      length      Length to which to pad

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.12.92 Includes string.h
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <string.h>

/************************************************************************/
/*>int pad(char *string, int length)
   ---------------------------------
*//**

   \param[in,out] string   The string, padded
   \param[in]     length   The length to pad it to
   \return                 Always 0

   Pads a string with spaces to length (not terminated there).

-  08.12.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int pad(char *string,
        int  length)
{
   int i;

   for(i=strlen(string); i<length; i++)
      string[i] = ' ';

   return(0);
}

/************************************************************************/
/*>int padterm(char *string, int length)
   -------------------------------------
*//**

   \param[in,out] string   The string, padded and terminated
   \param[in]     length   The length to pad it to
   \return                 Always 0

   Pads a string with spaces to length, and terminates it there.

-  08.12.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int padterm(char *string,
            int  length)
{
   int i;

   for(i=strlen(string); i<length; i++)
      string[i] = ' ';
   string[length] = '\0';

   return(0);
}
