/************************************************************************/
/**

   Program:    MoGLi
   \file       general.c

   \version    V1.5.1
   \date       31.12.26
   \brief      Generally useful routines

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
   These are generally useful C routines, mostly string handling.

**************************************************************************

   Usage:
   ======
   StringToLower(string1,string2)
   Input:      char  *string1       A character string
   Output:     char  *string2       A second string

   This routine converts an upper or mixed case string to lower case


   StringToUpper(string1,string2)
   Input:      char  *string1       A character string
   Output:     char  *string2       A second string

   This routine converts a lower or mixed case string to upper case



   char *KillLeadSpaces(string)
   Input:      char  *string        A character string
   Returns:   *char                 A pointer to the string with the
   leading
                                    spaces removed
   This routine strips leading spaces from a string.


   KillLine(fp)
   Input:      FILE  *fp            A file pointer

   This routine reads characters from a file till it reaches a '\n' or
   the end of file.


   setextn(file,extn)
   Input:      char  *extn          The extension to be forced
   I/O:        char  *file          The filename to be modified

   This routine modifies a string to force a particular extension


   index(string,ch)
   Input:      char  *string        A string
                     ch             A character for which to search
   Returns:    int                  The offset of ch in string.

   Returns the offset of a character in a string. -1 if not found.


   Word(string1,string2)
   Input:      char  *string1       A string
   Output:     char  *string2       A new string

   Removes leading spaces and extracts a space/tab delimited word.

   WordN(string1,string2)
   Input:      char  *string1       A string
               int   MaxChar        Max characters to copy
   Output:     char  *string2       A new string

   Removes leading spaces and extracts a space/tab delimited word. A
   maximum of MaxChar characters will be copied into the word. If
   necessary a terminating NULL will be added *after* MaxChar other
   characters. Thus MaxChar should always be at least 1 smaller than the
   size of string2.

**************************************************************************

   Revision History:
   =================
-  V1.1.0    08.02.91 Added KillLine()
-  V1.2.0    10.02.91 Added setextn() and index()
-  V1.3.0    20.03.91 Added Word()
-  V1.4.0    28.05.92 ANSIed
-  V1.5.0    22.06.92 Added tab check to Word(). Improved setextn().
                      Added WordN(). Documented other routines.
-  V1.5.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional
                      #includes; index() redirected here   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <string.h>
#include <ctype.h>
#include <stdio.h>

#ifndef TRUE
#define TRUE   1
#define FALSE  0
#endif

#include "general.h"

/************************************************************************/
/*>int StringToLower(char *string1, char *string2)
   -----------------------------------------------
*//**

   \param[in]     string1  A character string
   \param[out]    string2  A second string
   \return                 Always 0

   This routine converts a lower or mixed case string to lower case.

-  06.02.91 Original   By: ACRM
-  28.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int StringToLower(char *string1,
                  char *string2)
{
   int i;

   for(i=0;i<strlen(string1);i++)
      string2[i]=tolower(string1[i]);
   string2[i]='\0';

   return(0);
}

/************************************************************************/
/*>int StringToUpper(char *string1, char *string2)
   -----------------------------------------------
*//**

   \param[in]     string1  A character string
   \param[out]    string2  A second string
   \return                 Always 0

   This routine converts a lower or mixed case string to upper case.

-  06.02.91 Original   By: ACRM
-  28.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int StringToUpper(char *string1,
                  char *string2)
{
   int i;

   for(i=0;i<strlen(string1);i++)
      string2[i]=toupper(string1[i]);
   string2[i]='\0';

   return(0);
}

/************************************************************************/
/*>char *KillLeadSpaces(char *string)
   ----------------------------------
*//**

   \param[in]     string   A character string
   \return                 A pointer to the string with the leading
                           spaces removed

   This routine strips leading spaces from a string.

-  06.02.91 Original   By: ACRM
-  28.05.92 ANSIed
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
char *KillLeadSpaces(char *string)
{
   while (*string == ' ') string ++;
   return(string);
}

/************************************************************************/
/*>int KillLine(FILE *fp)
   ----------------------
*//**

   \param[in]     fp       A file pointer
   \return                 Always 0

   This routine reads characters from a file till it reaches a '\n' or
   the end of file.

-  08.02.91 Original   By: ACRM
-  28.05.92 ANSIed
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
int KillLine(FILE *fp)
{
   int ch;

   ch = getc(fp);
   while(ch!='\n' && !feof(fp)) ch=getc(fp);

   return(0);
}
/************************************************************************/
/*>int setextn(char *File, char *Ext)
   ----------------------------------
*//**

   \param[in,out] File     The file name: its extension made Ext
   \param[in]     Ext      The extension (without its '.')
   \return                 Always 0

   Force a filename extension. Modifies the input filename to have the
   specified extension. Note that the string File should be large enough
   to cope with longer extensions, if required.

-  10.02.91 Original   By: ACRM
-  28.05.92 ANSIed
-  22.06.92 Improved to work from end of string for Unix filenames, etc.
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int setextn(char *File, char *Ext)
{
   int   pos,
         InDir    = FALSE;

   pos = strlen(File);

   while(--pos >= 0 && File[pos] != '.')
   {
      if(File[pos] == ':' || File[pos] == '/')
      {
         InDir = TRUE;
         break;
      }
   }

   if(pos >= 0 && !InDir)  /* Dot found, change extension              */
   {
      strcpy(File+pos+1, Ext);
      File[pos+1+strlen(Ext)] = '\0';
   }
   else  /* No dot found, just append ext.                             */
   {
      strcat(File,".");
      strcat(File,Ext);
   }

   return(0);
}
/************************************************************************/
/*>int index(char *string, char ch)
   --------------------------------
*//**

   \param[in]     string   A string
   \param[in]     ch       A character for which to search
   \return                 The offset of ch in string.

   Returns the offset of a character in a string. -1 if not found. This
   is used in a similar manner to strchr(), but gives an offset in the
   string rather than a pointer to the character.

-  10.02.91 Original   By: ACRM
-  28.05.92 ANSIed
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int index(char  *string,
          char  ch)
{
   int count;

   for(count=0;count<strlen(string);count++)
      if(string[count] == ch) break;

   if(count >= strlen(string)) count = -1;

   return(count);
}
/************************************************************************/
/*>int Word(char *string1, char *string2)
   --------------------------------------
*//**

   \param[in]     string1  A string
   \param[out]    string2  A new string
   \return                 Always 0

   Removes leading spaces and extracts a space/tab delimited word.
   string2 must have the same amount of space as string1.

-  20.03.91 Original   By: ACRM
-  28.05.92 ANSIed
-  22.06.92 Added tab check.
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int Word(char  *string1,
         char  *string2)
{
   int j;
   char *str;

   str = KillLeadSpaces(string1);
   strcpy(string2,str);

   for(j=0;j<strlen(string2);j++)
   {
      if(string2[j] == ' ' || string2[j] == '\t')
      {
         string2[j] = '\0';
         break;
      }
   }

   return(0);
}

/************************************************************************/
/*>int WordN(char *string1, char *string2, int MaxChar)
   ----------------------------------------------------
*//**

   \param[in]     string1  A string
   \param[out]    string2  A new string
   \param[in]     MaxChar  Max characters to copy
   \return                 Always 0

   Removes leading spaces and extracts a space/tab delimited word. A
   maximum of MaxChar characters will be copied into the word. If
   necessary a terminating NULL will be added *after* MaxChar other
   characters. Thus MaxChar should always be at least 1 smaller than the
   size of string2.

-  22.06.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int WordN(char  *string1,
          char  *string2,
          int   MaxChar)
{
   int j;
   char *str;

   str = KillLeadSpaces(string1);
   strncpy(string2,str,MaxChar);
   string2[MaxChar] = '\0';

   for(j=0; j<strlen(string2); j++)
   {
      if(string2[j] == ' ' || string2[j] == '\t')
      {
         string2[j] = '\0';
         break;
      }
   }

   return(0);
}

