/***************************************************************************

   Program:    Convert
   File:       convert.h
   
   Version:    V0.1
   Date:       05.09.91
   Function:   Main include file
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org

****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============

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

#define GRAPHICS_REV 29
#define INTUITION_REV 29
#define ASL_REV 36

#define SELECT_ALL   0
#define SELECT_NOH   1
#define SELECT_CA    2
#define SELECT_NCAC  3
#define SELECT_NCACO 4
#define TYPE_PDB     0
#define TYPE_CSSR    1

/************* FPU include ****************/
#ifdef FPU
#include <m68881.h>
#endif

/************* Structure definitions **************/

/*------------------------------------------------------------------------*/
/* Externals from interface.c */

/*------------------------------------------------------------------------*/
#ifdef MAIN
/* System globals */
struct Window        *Window        = NULL;
struct GfxBase       *GfxBase       = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct Library       *AslBase       = NULL;
struct RastPort      *rp1           = NULL;

/* Other globals */
int selection  = SELECT_ALL,
    filetype   = TYPE_PDB,
    do_convert = 0,
    supress_rename = FALSE;



/*------------------------------------------------------------------------*/
#else
/* System globals */
extern struct Window        *Window;
extern struct GfxBase       *GfxBase;
extern struct IntuitionBase *IntuitionBase;
extern struct Library       *AslBase;
extern struct RastPort      *rp1;

/* Other globals */
extern int selection,
           filetype,
           do_convert,
           supress_rename;


#endif
