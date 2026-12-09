/***************************************************************************

   Program:    Convert
   File:       rou1.c
   
   Version:    V1.0
   Date:       05.09.91
   Function:   Gadget handling routines
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============
   Convert is a conversion utility for creating .MOG files from PDB and
   CSSR files. The user may select all atoms, backbone, CA's etc.

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/
#include "includes.h"

/* External gadget structures */
extern struct Gadget Select;
extern struct Gadget CSSR;
extern struct Gadget PDB;
extern struct Gadget NCACO;
extern struct Gadget NCAC;
extern struct Gadget CA;
extern struct Gadget NoH;
extern struct Gadget All;
extern struct Gadget FileName;

/* Other interface externs */
extern UBYTE FileNameSIBuff[160];

/**************************************************************************/
/* Respond to Select All gadget
*/
SelectAll(APTR object)
{
   ClearSelect();
   Highlight(&All);
   RefreshGList(&All,Window,NULL,5);
   selection = SELECT_ALL;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Select NoH gadget
*/
SelectNoH(APTR object)
{
   ClearSelect();
   Highlight(&NoH);
   RefreshGList(&All,Window,NULL,5);
   selection = SELECT_NOH;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Select CA gadget
*/
SelectCA(APTR object)
{
   ClearSelect();
   Highlight(&CA);
   RefreshGList(&All,Window,NULL,5);
   selection = SELECT_CA;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Select N,CA,C gadget
*/
SelectNCAC(APTR object)
{
   ClearSelect();
   Highlight(&NCAC);
   RefreshGList(&All,Window,NULL,5);
   selection = SELECT_NCAC;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Select N,CA,C,O gadget
*/
SelectNCACO(APTR object)
{
   ClearSelect();
   Highlight(&NCACO);
   RefreshGList(&All,Window,NULL,5);
   selection = SELECT_NCACO;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Type PDB gadget
*/
TypePDB(APTR object)
{
   ClearTypes();
   Highlight(&PDB);
   RefreshGList(&PDB,Window,NULL,2);
   filetype = TYPE_PDB;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Type CSSR gadget
*/
TypeCSSR(APTR object)
{
   ClearTypes();
   Highlight(&CSSR);
   RefreshGList(&PDB,Window,NULL,2);
   filetype = TYPE_CSSR;
   do_convert = 1;
   return(0);
}

/**************************************************************************/
/* Respond to Choose File gadget, putting up a file requester
*/
ChooseFile(APTR object)
{
   static char filename[160],
               fdir[80],
               fbuff[80];
   static int  firstcall = TRUE;
   
   if(firstcall)
   {
      firstcall = FALSE;
      getcd(0,fdir);
   }
               
   do_convert = 1;

   if(GetAFile(AslBase,Window,NULL,"File to Convert",filename,fdir,fbuff))
   {
      strcpy(FileNameSIBuff,fbuff);
      RefreshGadgets(&FileName,Window,NULL);
   }

   return(0);
}

/**************************************************************************/
/* Respond to OK gadget
*/
GadgetOK(APTR object)
{
   if(do_convert) GadgetCONVERT(object);

   QuitProgram(object);
             
   return(0);
}

/**************************************************************************/
/* Respond to CONVERT gadget
*/
GadgetCONVERT(APTR object)
{
   switch(filetype)
   {
   case TYPE_PDB:
      if(CheckExt(Window,FileNameSIBuff,"pdb"))
         PDB2MOG(FileNameSIBuff);
      break;
   case TYPE_CSSR:
      if(CheckExt(Window,FileNameSIBuff,"cssr"))
         CSSR2MOG(FileNameSIBuff);
      break;
   }
   
   do_convert = 0;

   return(0);
}

/**************************************************************************/
/* Respond to CANCEL gadget
*/
GadgetCANCEL(APTR object)
{
   QuitProgram(object);
   return(0);
}
/**************************************************************************/
/* Highlight a gadget by changing the pen colour. The gadget must be
   refreshed after this call.

   Input:   struct Gagdet     *gadget     The gadget to highlight
*/
Highlight(gadget)
struct Gadget *gadget;
{
   gadget->GadgetText->FrontPen = 1;
   return(0);
}
/**************************************************************************/
/* Unhighlight a gadget by changing the pen colour. The gadget must be
   refreshed after this call.

   Input:   struct Gagdet     *gadget     The gadget to unhighlight
*/
Unhighlight(gadget)
struct Gadget *gadget;
{
   gadget->GadgetText->FrontPen = 3;
   return(0);
}
