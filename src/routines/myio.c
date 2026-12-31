/************************************************************************/
/**

   Program:    MoGLi
   \file       myio.c

   \version    V1.3.1
   \date       31.12.26
   \brief      New versions of gets and puts to use AmigaDOS IO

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
   These routines to replace the Lattice gets and puts so direct AmigaDOS
   i/o routines may be used. Note that the string returned by mygets()
   has a '\n' before the '\0' (as with gets()) so it is necessary to call
   terminate() before you can do anything useful.

**************************************************************************

   Usage:
   ======
   mygets(file,string,maxl)
   Input:   struct FileHandle    *file       An AmigaDOS file handle
            int                  maxl        Max length of string
   Output:  char                 *string     A pointer to a string
   Return:  int                              Length of string (including
   '\0')


   myputs(file,string)
   Input:   struct FileHandle    *file       An AmigaDOS file handle
            char                 *string     A pointer to a string
   Return:  int                              Number of characters written


   mygetsbuff(file,string,maxl,iobuff)
   Input:   struct FileHandle    *file       An AmigaDOS file handle
            int                  maxl        Max length of string
   Output:  char                 *string     A pointer to a string
   I/O:     IOBUFF               *iobuff     Buffer for i/o (defined in
   myio.h) Return:  int                              Length of string
   (including '\0')

   iobuff->firstcall should be set to TRUE before the first call.

**************************************************************************

   Revision History:
   =================
-  V1.1.0    13.09.91 Added mygetsbuff()
-  V1.2.0    07.11.91 Fixed mygetsbuff() to work if there's no return on
                      the last line
-  V1.3.0    28.05.92 ANSIed
-  V1.3.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <exec/types.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <libraries/dosextens.h>
#include <proto/dos.h>

#include "myio.h"

/* ----------------------------------------------------------------------
*/
/************************************************************************/
/*>int mygets(struct FileHandle *file, char *string, int maxl)
   -----------------------------------------------------------
*//**

   \param[in]     file     The file
   \param[out]    string   The line read, with its '\n'
   \param[in]     maxl     The size of string
   \return                 The number of characters read (0 at the end of
                           the file)

   As fgets(), for an AmigaDOS file: reads up to a newline, a character
   at a time.

-  13.09.91 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int mygets(struct FileHandle *file,
           char              *string,
           int               maxl)
{
   int j,
       nret,
       first;

   first = 1;

   for(j=0;j<maxl-1;j++)
   {
      nret=Read((BPTR)file, &string[j], 1);
      if(nret<=0)
      {
         if(first)
         {
            j = -1;  /* So the routine returns 0                       */
            break;
         }
         else
         {
            string[j] = '\0';
            j--;
            break;
         }
      }
      first = 0;
      if(string[j]=='\n')
      {
         string[j+1] = '\0';
         break;
      }
   }
   return(j+1);
}

/* ----------------------------------------------------------------------
*/
/************************************************************************/
/*>int mygetsbuff(struct FileHandle *file, char *string, int maxl,
                  IOBUFF *iobuff)
   ---------------------------------------------------------------
*//**

   \param[in]     file     The file
   \param[out]    string   The line read, with its '\n'
   \param[in]     maxl     The size of string
   \param[in,out] iobuff   The file's buffer (firstcall set before the
                           first call)
   \return                 The number of characters read (0 at the end of
                           the file, below 0 for an error)

   As mygets(), but reading the file MYIO_MAXBUFF characters at a time
   into iobuff.

-  13.09.91 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int mygetsbuff(struct   FileHandle *file,
               char                *string,
               int                 maxl,
               IOBUFF              *iobuff)
{
   int j,
       nret;

   /* Initialise stuff if this is the first call                       */
   if(iobuff->firstcall)
   {
      iobuff->firstcall = 0;
      iobuff->ngot      = 0;
      iobuff->bufptr    = 0;
   }

   for(j=0;j<maxl-1;j++)
   {
      /* If we haven't got any characters, read characters into the
         buffer
      */
      if(!iobuff->ngot)
      {
         nret = Read((BPTR)file, iobuff->buffer, MYIO_MAXBUFF);
/* V1.2                                                                */
         if(nret == 0)           /* EOF                                */
         {
            string[j] = '\0';
            return(j);  /* This will be 0 if this is the string start  */
         }
         else if (nret < 0)  /* A real error                           */
            return(nret);  /* Return error                             */
         else
         {
            /* Set to number of chars in our buffer                    */
            iobuff->ngot = nret;
            iobuff->bufptr = 0;  /* Reset pointer to start of buffer   */
         }
      }

      /* Copy the character out of the buffer                          */
      string[j] = iobuff->buffer[(iobuff->bufptr)++];
      iobuff->ngot--;

      /* Check for newline character                                   */
      if(string[j] == '\n')
      {
         j++;
         break;
      }
   }

   string[j] = '\0';

   return(j);
}

/* ----------------------------------------------------------------------
*/
/************************************************************************/
/*>int myputs(struct FileHandle *file, char *string)
   -------------------------------------------------
*//**

   \param[in]     file     The file
   \param[in]     string   The text
   \return                 The number of characters written (below 0 for
                           an error)

   As fputs(), for an AmigaDOS file.

-  13.09.91 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int myputs(struct FileHandle *file,
           char              *string)
{
   int i;
   i=Write((BPTR)file,string,strlen(string));
   return(i);
}




/************************************************************************
*                                                                       *
*                 DEMO CODE --- Define DEMO to compile                  *
*                 Assumes a file called "test.dat" exists               *
*                                                                       *
**************************************************************************
*/

#ifdef DEMO
#include <stdio.h>

/************************************************************************/
/*>int main(void)
   --------------
*//**

   \return                 0

   A test of the routines in this file (compiled only for that).

-  13.09.91 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int main(void)
{
   char string[80];
   struct FileHandle *in,*out;

   out=(struct FileHandle *)Output();

   if((in=(struct FileHandle *)Open("test.dat",MODE_OLDFILE))==NULL)
   {
      printf("Unable to open test.dat\n");
      exit(1);
   }

   while(mygets(in,string,80))
      myputs(out,string);

   Close(in);
}
#endif
