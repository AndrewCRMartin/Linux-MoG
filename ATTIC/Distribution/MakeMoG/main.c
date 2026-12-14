/***************************************************************************

   Program:    MakeMOG
   File:       main.c
   
   Version:    V1.0
   Date:       13.09.91
   Function:   Main definitions and control loop
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============
   MakeMOG is a conversion utility for creating .MOG files from PDB and
   CSSR files. The user may select all atoms, backbone, CA's etc.

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/

#define MAIN 1

#include "makemog.h"

/**************************************************************************/
/* Main routine
*/
main(int argc,
     char **argv)
{
   if(argc)
   {
      argc--; 
      argv++;
   }

   if(argc==0)
   {
      /* No parameter supplied, just give the usage message */
      Usage();
      exit(0);
   }

   do_convert = 0;
   
   /* Process any command line arguments */
   while(argc)
   {
      if(argv[0][0] == '?')
      {
         Usage();
         exit(0);
      }
      if(argv[0][0] == '-')
      {
         /* It's a switch */
         switch(argv[0][1])
         {
         case 'p': case 'P':  /* Convert a PDB file               */
            filetype = TYPE_PDB;
            break;
         case 's': case 'S':  /* Convert a CSSR file              */
            filetype = TYPE_CSSR;
            break;
         case 'a': case 'A':  /* Select all atoms                 */
            selection = SELECT_ALL;
            break;
         case 'h': case 'H':  /* Select no H atoms                */
            selection = SELECT_NOH;
            break;
         case 'c': case 'C':  /* Select CA atoms                  */
            selection = SELECT_CA;
            break;
         case 'b': case 'B':  /* Select N,CA,C atoms              */
            selection = SELECT_NCAC;
            break;
         case 'm': case 'M':  /* Select N,CA,C,O atoms            */
            selection = SELECT_NCACO;
            break;
         case 'r': case 'R':  /* Supress renaming of .mog files   */
            supress_rename = TRUE;
            break;
         default:
            break;            /* Ignore anything else             */
         }
      }
      else
      {
         /* The filename was given so copy it. We only copy the first filename
            given as a second (dummy) filename might be given for the output
         */
         if(!do_convert) strcpy(FileName,argv[0]);
         do_convert = 1;
      }
      argc--;
      argv++;
   }

   if(do_convert)
   {
      if ((IntuitionBase=(struct IntuitionBase *)
                  OpenLibrary("intuition.library",0)) == NULL)
                  Die("Unable to open Intuition library");

      switch(filetype)
      {
      case TYPE_PDB:
         if(CheckExt(NULL,FileName,"pdb")) PDB2MOG(FileName);
         break;
      case TYPE_CSSR:
         if(CheckExt(NULL,FileName,"cssr")) CSSR2MOG(FileName);
         break;
      }
   }

   if(IntuitionBase) CloseLibrary(IntuitionBase);
   return(0);
}
/**************************************************************************/
/* Checks the extension of a filename and displays a requester if the name
   doesn't match the required extension. Returns 1 if the extension was OK
   or the user selects OK at the requester.
   
   Input:   struct Window     *wind    Window in which to display requester
            char              *string  Filename to check
            char              *ext     Required extension
   Returns: int                        1: Extension OK
                                       0: Extension not OK.
*/
CheckExt(wind,string,ext)
struct Window  *wind;
char           *string,
               *ext;
{
   int   extl     = strlen(ext),
         strl     = strlen(string),
         retval   = 1;
   char  buffer[80],
         buff1[240],
         buff2[20];
         
   StringToUpper(string,buff1);
   StringToUpper(ext,   buff2);
         
   if(strncmp(buff2,buff1+(strl-extl),extl))
   {
      sprintf(buffer,"File does not have %s extension",ext);
      retval = ReqMessage3(wind,buffer," ","Select it anyway?",1);
   }
   
   return(retval);
}

   

/**************************************************************************/
/* Exit from the program after issuing an error message

   Input:   char     *string     Error message
*/
Die(string)
char *string;
{
   printf("Program fails. %s",string);
   if(IntuitionBase) CloseLibrary(IntuitionBase);

   exit(0);
   return(0);
}


/**************************************************************************/
/* Generates a requester containing 3 strings.

   Input:   struct Window  *wind       Window in which to diaplay requester
            char           *string1    The 3 strings to display
            char           *string2
            char           *string3
            int            flag        0: Display 2 OK gadgets
                                       1: Display OK and CANCEL gadgets
   Return:  int                        0: CANCEL selected
                                       1: OK selected
*/
ReqMessage3(wind,string1,string2,string3,flag)
struct Window  *wind;
char           *string1,
               *string2,
               *string3;
int            flag;
{
   struct IntuiText  IText1,
                     IText2,
                     IText3,
                     OK,
                     CANCEL;
   int               clen,
                     plen,
                     offset = 32;
   
   clen = max(strlen(string1),strlen(string2));
   clen = max(clen,strlen(string3));
   plen = clen * 8;

   CreateIText(&IText1,offset+4*(clen-strlen(string1)),25,string1);
   CreateIText(&IText2,offset+4*(clen-strlen(string2)),35,string2);
   CreateIText(&IText3,offset+4*(clen-strlen(string3)),45,string3);
   IText1.NextText = &IText2;
   IText2.NextText = &IText3;

   CreateIText(&OK,3,3,"OK");
   CreateIText(&CANCEL,3,3,"CANCEL");
   
   if(flag)
      return(AutoRequest(wind,&IText1,&OK,&CANCEL,NULL,NULL,plen+64,120));
   else
   {
      AutoRequest(wind,&IText1,&OK,&OK,NULL,NULL,plen+64,120);
      return(1);
   }
   
   return(0);
}

/**************************************************************************/
/* Build a string into an IntuiText structure using Topaz 80.

   Input:   SHORT             left  Offset coordinates of string
            SHORT             top
            UBYTE             *mesg String to build into IntuiText structure
   Output:  struct IntuiText  *str  Intuitext structure
*/

struct TextAttr CIT_TOPAZ80 = {
   (STRPTR)"topaz.font",
   TOPAZ_EIGHTY,0,0
};

CreateIText(str,left,top,mesg)
struct IntuiText  *str;
SHORT  left, top;
UBYTE  *mesg;
{
   str->FrontPen  = 0;
   str->BackPen   = 1;
   str->DrawMode  = JAM1;
   str->LeftEdge  = left;
   str->TopEdge   = top;
   str->ITextFont = &CIT_TOPAZ80;
   str->IText     = mesg;
   str->NextText  = NULL;
   return(0);
}

/**************************************************************************/
/* Issues instructions on the use of makemog.
*/
Usage()
{
   printf("\nMakeMoG: Convert a PDB or CSSR file to MoG format\n\n");
   printf("Usage:   MakeMoG [-p | -s][-a | -h | -c | -b | -m][-r] <filename>\n");
   printf("         -p Filetype PDB (default)\n");
   printf("         -s Filetype CSSR\n");
   printf("         -a Select all atoms\n");
   printf("         -h Exclude hydrogens\n");
   printf("         -c Select only CA atoms\n");
   printf("         -b Select N, CA, C atoms\n");
   printf("         -m Select N, CA, C, O atoms\n");
   printf("         -r Supress renaming of MoG files\n\n");
   printf("MakeMoG will create a MoG file from a PDB or CSSR file. By default, PDB\n");
   printf("files are processed (the -s switch selects CSSR files). The atoms to be\n");
   printf("included in the MoG file are selected by the -a, -h, -c, -b, -m switches.\n");
   printf("By default, all atoms are included; the -c, -b and -m switches are only\n");
   printf("applicable to PDB files; if specified with CSSR files, they will be\n");
   printf("ignored. If more than one of these switches is given, the last one to be\n");
   printf("specified will be used. MakeMoG will create a filename for the output.\n");
   printf("By default, the output filename will reflect the atom selection. The -r\n");
   printf("switch prevents this behaviour and the output file will have the same\n");
   printf("name as the input file, but with the extension .mog\n\n");
   
   return(0);
}
