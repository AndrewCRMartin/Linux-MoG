/***************************************************************************

   Program:    Build
   File:       build.h
   
   Version:    V0.1
   Date:       08.03.91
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

#define MAXGROUP 50

/************* Command parser defines *****************/
#define NCOMM 21
#define MAXSTRPARAM 5
#define MAXFLOATPARAM 10

/************* FPU include ****************/
#ifdef FPU
#include <m68881.h>
#endif

/************* Structure definitions **************/
typedef struct groupitem {
   char  label[4];      /* A label to put in the middle                       */
   int   centx,centy;   /* Centre position                                    */
   int   njoin;         /* Number of joins                                    */
   int   *x,*y;         /* Screen coords of joins wrt centx, centy            */
   float *truex,        /* True coords of the joins with the centre at 0,0,0  */
         *truey,
         *truez;
   int   *link;         /* Links to draw image                                */
   struct groupitem *next;
   struct groupitem *prev;
}  GROUP;

/*------------------------------------------------------------------------*/
/* Externals from interface.c */
extern struct Menu Menu1;

/*------------------------------------------------------------------------*/
#ifdef MAIN
/* System globals */
struct Window        *DWindow       = NULL;
struct GfxBase       *GfxBase       = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct Library       *AslBase       = NULL;
struct RastPort      *rp            = NULL;

/* Other globals */
int    ScrHeight                    = 400,      /* Display height             */
       ScrWidth                     = 600,      /* Display width              */
       HalfScrHeight                = 200,      /* Half Display height        */
       HalfScrWidth                 = 300,      /* Half Display width         */
       ScreenWidth                  = 700,      /* Screen width               */
       NAtom                        = 0;        /* Number of atoms placed     */
GROUP  *molstart,*mol               = NULL,     /* The main structure list    */
       groups[MAXGROUP];                        /* Known group types          */
/* Command parser */
KeyWd keywords[NCOMM];                          /* Keywords array             */
char  *strparam[MAXSTRPARAM];                   /* String parameters          */
float floatparam[MAXFLOATPARAM];                /* Numeric parameters         */

/*------------------------------------------------------------------------*/
#else
/* System globals */
extern struct Window        *DWindow;
extern struct GfxBase       *GfxBase;
extern struct IntuitionBase *IntuitionBase;
extern struct Library       *AslBase;
extern struct RastPort      *rp;

/* Other globals */
extern int    ScrHeight,                        /* Display height             */
              ScrWidth,                         /* Display width              */
              HalfScrHeight,                    /* Half Display height        */
              HalfScrWidth,                     /* Half Display width         */
              ScreenWidth,                      /* Screen width               */
              NAtom;                            /* Number of atoms placed     */
extern GROUP  *molstart,*mol,                   /* The main structure list    */
              groups[MAXGROUP];                 /* Known group types          */
/* Command parser */
extern KeyWd keywords[NCOMM];                   /* Keywords array             */
extern char  *strparam[MAXSTRPARAM];            /* String parameters          */
extern float floatparam[MAXFLOATPARAM];         /* Numeric parameters         */

#endif
