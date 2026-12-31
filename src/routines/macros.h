/************************************************************************/
/**

   Program:    MoGLi
   \file       macros.h

   \version    V2.0.1
   \date       31.12.26
   \brief      Useful macros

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
   If not Amiga defines abs().
   Defines max(), min() and PI if not done.
   Defines list handling macros.
   Defines newline() and toggle() macros.

**************************************************************************

   Usage:
   ======
   init(x,y)            Initialise list of name x and type y.
                        Set x->next to NULL
   INIT(x,y)            Ditto
   INITPREV(x,y)        Ditto, but also sets x->prev to NULL
   NEXT(x)              Step on in linked list
   PREV(x)              Step back in linked list
   ALLOCNEXT(x,y)       Allocate next item in list and step on
   ALLOCNEXTPREV(x,y)   Allocate next item in list and step on.
                        Also set ->prev item in next item
   LAST(x)              Move to end of list
   FREELIST(y,z)        Free list y of type z
   NEWLINE              Print a newline character ty stdout
   TOGGLE(x)            Toggle a flag
   RANGECHECK(x,y,z)    Return x constrained to range y to z
   TERMINATE(x)         Terminate a string at the first \n
   MAX(x,y)             max() as macro
   MIN(x,y)             min() as macro
   ABS(x,y)             abs() as macro
   UPPER(x)             Converts a string to upper case
   KILLLEADSPACES(x,y)  Makes x a pointer into string y after any spaces
                        or tabs.

**************************************************************************

   Revision History:
   =================
-  V1.1.0    15.02.91 Moved PI definition to non-Amiga's only
-  V1.2.0    21.03.91 Added RANGECHECK
-  V1.3.0    06.09.91 Added DIST, DISTSQ and Vec3f
-  V1.4.0    09.09.91 Fixed multi-command macros with {}
-  V1.5.0    24.01.92 Fixed for 32 bit addresses and added malloc checks.
-  V1.6.0    03.04.92 Small change to ALLOCNEXT and ALLOCNEXTPREV, so
                      will do a NEXT() even if malloc() fails.
-  V1.7.0    06.05.92 Added TERMINATE()
-  V1.8.0    06.07.92 Added MAX(), MIN() and ABS()
-  V1.9.0    22.07.92 Fixed ABS()
-  V1.10.0   28.09.92 Added TRUE & FALSE and UPPER()
-  V1.11.0   03.11.92 Changed TOGGLE and newline is now upper case.
-  V1.12.0   16.11.92 Added KILLLEADSPACES()
-  V1.13.0   18.11.92 Fixed UPPER() for MicrosoftC which returns strlen()
                      as unsigned
-  V1.14.0   20.11.92 ABS() now uses 0 rather than 0.0, so we don't try
                      to use floats with ints...
-  V2.0.0    24.11.92 Removed all small letter macros
-  V2.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_MACROS_H
#define ROUTINES_MACROS_H

/* **************************** Maths macros
   ******************************
*/
#ifndef AMIGA
#ifndef PI
#define PI (4.0 * atan(1.0))
#endif
#endif  /* AMIGA                                                       */

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define RANGECHECK(x,y,z) ((x)<(y)) ? (y) : ((x)>(z)) ? (z) : (x)
typedef struct
{  double x, y, z;
}  Vec3f;
#define DISTSQ(a,b) (((a)->x - (b)->x) * ((a)->x - (b)->x) + \
                     ((a)->y - (b)->y) * ((a)->y - (b)->y) + \
                     ((a)->z - (b)->z) * ((a)->z - (b)->z))
#define DIST(a,b) sqrt(((a)->x - (b)->x) * ((a)->x - (b)->x) + \
                       ((a)->y - (b)->y) * ((a)->y - (b)->y) + \
                       ((a)->z - (b)->z) * ((a)->z - (b)->z))
/* Linux: GLib's (gmacros.h) are the same; whichever comes first is
   kept (31.12.26 By: CLAUDE)
*/
#ifndef ABS
#define ABS(x)   (((x)<0)   ? (-(x)) : (x))
#endif
#ifndef MAX
#define MAX(a,b) (((a)>(b)) ? (a)    : (b))
#endif
#ifndef MIN
#define MIN(a,b) (((a)<(b)) ? (a)    : (b))
#endif

/* **************************** List macros
   *******************************
*/
#define INIT(x,y) { x=(y *)malloc(sizeof(y)); \
                    if(x != NULL) x->next = NULL; }
#define INITPREV(x,y) { x=(y *)malloc(sizeof(y));\
                        if(x != NULL) {x->next = NULL; x->prev = NULL;} }
#define NEXT(x) (x)=(x)->next
#define PREV(x) (x)=(x)->prev
#define ALLOCNEXT(x,y) { (x)->next=(y *)malloc(sizeof(y));\
                         if((x)->next != NULL) { (x)->next->next=NULL; }\
                         NEXT(x); }
#define ALLOCNEXTPREV(x,y) { (x)->next=(y *)malloc(sizeof(y));\
                             if((x)->next != NULL)\
                             { (x)->next->prev = (x); \
                               (x)->next->next=NULL; } \
                             NEXT(x);}
#define LAST(x)   while((x)->next != NULL) NEXT(x)
/* FREELIST takes 2 parameters:
   y: name of list
   z: type of list
*/
#define FREELIST(y,z)   while((y)!=NULL) \
                        {  z *q; \
                           q = (y)->next; \
                           free((char *)(y)); \
                           (y) = q; \
                        }


/* **************************** Misc. macros
   ******************************
*/
#define NEWLINE printf("\n")

#define TOGGLE(x) (x) = (x) ? FALSE : TRUE

#define TERMINATE(x) {  int j;               \
                        for(j=0; x[j]; j++)  \
                        {  if(x[j] == '\n')  \
                           {  x[j] = '\0';   \
                              break;         \
                     }  }  }
#define UPPER(x) {  int i; \
                    for(i=0; i<(int)strlen(x) && x[i]; i++) \
                       x[i] = (char)toupper(x[i]);          \
                 }
#define KILLLEADSPACES(y,x)                           \
                 {  for((y)=(x); *(y) == ' ' || *(y) == '\t'; (y)++) ; }

#endif /* ROUTINES_MACROS_H                                            */
