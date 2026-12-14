/***************************************************************************

   Program:    MakeMOG
   File:       makemog.h
   
   Version:    V1.0
   Date:       13.09.91
   Function:   Main include file
   
   Copyright:  1991
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============
   Main include file for MakeMOG. This file defines global variables.

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/

/************* Defines *****************/
#define SMALLBUFF 101
#define LARGEBUFF 255

#define SELECT_ALL   0
#define SELECT_NOH   1
#define SELECT_CA    2
#define SELECT_NCAC  3
#define SELECT_NCACO 4
#define TYPE_PDB     0
#define TYPE_CSSR    1

/************* Includes *****************/
/* C includes */
#include <string.h>
#include <math.h>
#include <stdio.h>

/* Amiga system includes */
#include <exec/types.h>
#include <intuition/intuition.h>

/* Other includes */
#include "pdb.h"
#include "cssr.h"

/* Prototype file */
#include "prototypes.h"

/************* Macros *****************/
#define NEXT(x) (x)=(x)->next
/* FREELIST takes 2 parameters:
   y: name of list
   z: type of list
*/
#define FREELIST(y,z)   while((y)) \
                        {  z *q; \
                           q = (y)->next; \
                           free((char *)(y)); \
                           (y) = q; \
                        }

/************* Globals *****************/
/*------------------------------------------------------------------------*/
#ifdef MAIN
int   selection  = SELECT_ALL,
      filetype   = TYPE_PDB,
      do_convert = 0,
      supress_rename = FALSE;
char  FileName[160];
struct IntuitionBase *IntuitionBase = NULL;


/*------------------------------------------------------------------------*/
#else
extern int  selection,
            filetype,
            do_convert,
            supress_rename;
extern char FileName[160];
extern struct IntuitionBase *IntuitionBase;


#endif
