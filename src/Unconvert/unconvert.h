/***************************************************************************

   Program:    UnConvert
   File:       unconvert.h
   
   Version:    V0.1
   Date:       22.09.91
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

#define TYPE_PDB     0
#define TYPE_CSSR    1

/************* Structure definitions **************/

/*------------------------------------------------------------------------*/
/* Externals from interface.c */

/*------------------------------------------------------------------------*/
#ifdef MAIN
/* System globals */
struct Window        *Window        = NULL;

/* Other globals */
int filetype   = TYPE_PDB,
    do_convert = 0;



/*------------------------------------------------------------------------*/
#else
/* System globals */
extern struct Window        *Window;

/* Other globals */
extern int filetype,
           do_convert;


#endif
