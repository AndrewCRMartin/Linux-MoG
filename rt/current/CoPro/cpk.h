/***************************************************************************

   Program:    CPK
   File:       cpk.h
   
   Version:    V1.0
   Date:       08.02.91
   Function:   Main include file
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.0     07/10/91
   First full working version

***************************************************************************/

/************* Defines *****************/
#define SMALLBUFF 101
#define LARGEBUFF 255
#define BIG       1.0e10
#define SMALL     1.0e-3
#define DULL      0
#define BRIGHT    1
#define MIRROR    2

#define GRAPHICS_REV 29
#define INTUITION_REV 29
#define ASL_REV 36

/************* Command parser defines *****************/
#define NCOMM 24
#define MAXSTRPARAM 11
#define MAXFLOATPARAM 10

/************* Structure definitions **************/
typedef struct lamp {
   double pos[3];      /* position of lamp */
   double color[3];    /* color of lamp */
   double radius;      /* size of lamp */
   struct lamp *next;
} LAMP;
 
typedef struct sphere {
   double pos[3];      /* position of sphere */
   double color[3];    /* color of sphere */
   double radius;      /* size of sphere */
   int    type;        /* type of surface, DULL, BRIGHT or MIRROR */
   char   atnam[5];    /* Atom name */
   char   resnam[5];   /* Residue name */
   int    resnum;      /* Residue number */
   int    set;         /* Flag to say special colour set */
   struct sphere *next;
} SPHERE;
 
struct patch {          /* a small bit of something visible */
   double pos[3];      /* position */
   double normal[3];   /* direction 90 degrees to surface */
   double color[3];    /* color of patch */
};
 
struct world {  /* everything in the universe, except observer */
   int numsp;          /* number of spheres */
   SPHERE *sp;  /* array of spheres */
   int numlmp;         /* number of lamps */
   LAMP *lmp;   /* array of lamps */
   double illum[3];    /* background diffuse illumination */
   double skyhor[3];   /* sky color at horizon */
   double skyzen[3];   /* sky color overhead */
};
 
struct observer {       /* now the observer */
   double obspos[3];   /* his position */
   double viewdir[3];  /* direction he is looking */
   double uhat[3];     /* left to right in view plane */
   double vhat[3];     /* down to up in view plane */
   double fl,px,py;    /* focal length and pixel sizes */
   int nx,ny;          /* number of pixels */
};

typedef struct {
   double x,y,z;
} COOR;

/*------------------------------------------------------------------------*/
/* Externals from interface.c */
// extern struct Menu Menu1;

/*------------------------------------------------------------------------*/
#ifdef MAIN
/* System globals */
struct Window        *DWindow       = NULL,
                     *CWindow       = NULL;
struct Screen        *MyScreen      = NULL;
struct GfxBase       *GfxBase       = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct Library       *AslBase       = NULL;
struct RastPort      *rp            = NULL;
struct ViewPort      *viewport      = NULL;

/* Globals */
int      ScrWidth   = 640,                      /* Screen width               */
         ScrHeight  = 256,                      /* Screen height              */
         yscreenpos = 0,                        /* Screen offset              */
         ScreenMode = 0,                        /* Default mode = HAM         */
         ColourMode = 0,                        /* Default mode = RT          */
         Size       = 1,                        /* Scale-down factor          */
         threshhold = 4,                        /* Register allocation        */
         nallocr    = 2,                        /* Number of registers used   */
         surface    = BRIGHT,                   /* Surface type               */
         currentlamp= 0,                        /* Current lamp number        */
         Style3D    = FALSE;                    /* 3D gadget randering style  */
struct   world World;                           /* The world!                 */
struct   observer Observer;                     /* The observer               */
COOR     *mol       = NULL,                     /* Array to store molecule    */
         MinSp,MaxSp,                           /* Min and max spheres        */
         ViewMin,ViewMax;                       /* Min and max coors in view  */
double   matrix[3][3],                          /* View matrix                */
         aspect     = 1.0,                      /* Aspect ratio               */
         ViewAng    = 20.0,                     /* View angle                 */
         Scale      = 0.75,                     /* Scale picture down         */
         palette[16][3] =                       /* Palette for colouring      */
         {{0.0,0.0,0.0},
          {1.0,1.0,1.0},
          {1.0,0.0,0.0},
          {0.0,1.0,0.0},
          {0.0,0.0,1.0},
          {1.0,1.0,0.0},
          {0.0,1.0,1.0},
          {1.0,0.0,1.0},
          {0.5,0.5,0.5},
          {1.0,0.5,0.0},
          {1.0,0.0,0.5},
          {0.0,1.0,0.5},
          {0.5,1.0,0.0},
          {0.0,0.5,1.0},
          {0.5,0.0,1.0},
          {.75,.75,.75}
         },
         altitude,                              /* View angles                */
         azimuth;
LAMP     *lamplist = NULL;                      /* List of lamps from user    */
UWORD    AreaBuf[200];                          /* For area fills             */
PLANEPTR TBuf;
struct   TmpRas TRas;
struct   AreaInfo AInfo;
struct   FileHandle *comfile = NULL;            /* Command file               */
FILE     *doscomfile = NULL;                    /* Level 2 command file       */
char     structfile[SMALLBUFF];                 /* Structure file             */

/* Command parser */
KeyWd keywords[NCOMM];                          /* Keywords array             */
char  *strparam[MAXSTRPARAM];                   /* String parameters          */
float floatparam[MAXFLOATPARAM];                /* Numeric parameters         */

/*------------------------------------------------------------------------*/
#else
/* System globals */
extern struct Window        *DWindow,
                            *CWindow;
extern struct Screen        *MyScreen;
extern struct GfxBase       *GfxBase;
extern struct IntuitionBase *IntuitionBase;
extern struct Library       *AslBase;
extern struct RastPort      *rp;
extern struct ViewPort      *viewport;

/* Globals */
extern   int      ScrWidth,                     /* Screen width               */
                  ScrHeight,                    /* Screen height              */
                  yscreenpos,                   /* Screen offset              */
                  ScreenMode,                   /* Default mode = HAM         */
                  ColourMode,                   /* Default mode = RT          */
                  Size,                         /* Scale-down factor          */
                  threshhold,                   /* Register allocation        */
                  nallocr,                      /* Number of registers used   */
                  surface,                      /* Surface type               */
                  currentlamp,                  /* Current lamp number        */
                  Style3D;                      /* 3D gadget randering style  */
extern   struct   world World;                  /* The world!                 */
extern   struct   observer Observer;            /* The observer               */
extern   COOR     *mol,                         /* Array to store molecule    */
                  MinSp,MaxSp,                  /* Min and max spheres        */
                  ViewMin,ViewMax;              /* Min and max coors in view  */
extern   double   matrix[3][3],                 /* View matrix                */
                  aspect,                       /* Aspect ratio               */
                  ViewAng,                      /* View angle                 */
                  Scale,                        /* Scale picture down         */
                  palette[16][3],               /* Palette for colouring      */
                  altitude,                     /* View angles                */
                  azimuth;
extern   LAMP     *lamplist;                    /* List of lamps from user    */
extern   UWORD    AreaBuf[200];                 /* For area fills             */
extern   PLANEPTR TBuf;
extern   struct   TmpRas TRas;
extern   struct   AreaInfo AInfo;
extern   struct   FileHandle *comfile;          /* Command file               */
extern   FILE     *doscomfile;                  /* Level 2 command file       */
extern   char     structfile[SMALLBUFF];        /* Structure file             */

/* Command parser */
extern KeyWd keywords[NCOMM];                   /* Keywords array             */
extern char  *strparam[MAXSTRPARAM];            /* String parameters          */
extern float floatparam[MAXFLOATPARAM];         /* Numeric parameters         */

#endif
