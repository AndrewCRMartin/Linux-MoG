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
extern struct Gadget FileName;

/* Other interface externs */
extern UBYTE FileNameSIBuff[160];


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
