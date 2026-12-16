/***************************************************************************

   Program:    CPK
   File:       rou2.c
   
   Version:    V1.1
   Date:       08.02.91
   Function:   Main function routines
   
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
   V1.1     07/11/91
   Added WaitPointer() for ReadFile.
   Changed calls to mygets() to mygetsbuff().

***************************************************************************/
#ifdef FPU
#include <m68881.h>
#endif

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "cpk.h"
#include "menudefs.h"

#include "mylib:myio.h"
#ifdef __linux__
/* Version 2 of the MoG format is read in fixed columns (bioplib's
   fsscanf()): x, y, z 1-24, 8 links 25-64, atom name 66-69, residue
   name 71-74, residue number 75-79 (then the optional insertion code,
   81, and chain, 83, which CPK does not use)
*/
int fsscanf(char *buffer, char *format, ...);
#define LX_MOG2_FORMAT \
   "%8f%8f%8f%5d%5d%5d%5d%5d%5d%5d%5d%1x%4s%1x%4s%5d"
static void LxTrim(char *s)              /* less trailing spaces          */
{
   int n = strlen(s);
   while(n > 0 && s[n-1] == ' ') s[--n] = '\0';
}
#endif

/**************************************************************************/
/*
   Reads a file of commands
*/
ReadFile(file,ados)
char *file;
int  ados;
{
   int      retval = 0;

   if(ados)
      comfile=(struct FileHandle *)Open(file,MODE_OLDFILE);
   else
      doscomfile=fopen(file,"r");

   if(comfile==NULL && doscomfile==NULL)
   {
      ReqMessage2(CWindow,"Unable to open file",file,0);
   }
   else
   {
      if(CWindow) WaitPointer(CWindow);
      if(ados)
      {
         retval = Interpret(comfile,NULL,0);
         Close(comfile); comfile = NULL;
      }
      else
      {
         retval = Interpret(NULL,doscomfile,0);
      }
      if(CWindow) ClearPointer(CWindow);
   }

   return(retval);
}


/**************************************************************************/
/*
   Actually interpret commands from AmigaDOS or Level2 file
*/
Interpret(fh,fp,init)
struct   FileHandle *fh;
FILE     *fp;
int      init;
{
   int      temp,
            j,
            defcol     = 1,
            gotstruc   = FALSE,
            setcolours = FALSE,
            firstlamp  = TRUE,
            rendered   = FALSE,
            getok;
   char     buffer[LARGEBUFF];
   LAMP     *p;
   float    tempf[7];
   IOBUFF   iobuff;                             /* V1.1 */

   /* Initilaise i/o buffer */
   iobuff.firstcall = TRUE;                     /* V1.1 */
   
   /* Parse commands from the file */
   if(fh)
      getok = mygetsbuff(fh,buffer,LARGEBUFF-1,&iobuff);    /* V1.1 */
   else
      getok = (int)fgets(buffer,LARGEBUFF-1,fp);
   while(getok > 0)
   {
      terminate(buffer);

top:  switch(parse(buffer,NCOMM,keywords,floatparam,strparam))
      {
         case PARSE_ERRC:
            ReqMessage(CWindow,"Error in command file",0);
            break;
         case PARSE_ERRP:
            ReqMessage(CWindow,"Error in command file parameter",0);
            break;
         case  0: /* PREVIEW                                            */
            if(init) break;
            if(gotstruc)
            {
               if(setcolours) InsertDefColour(defcol);
               Preview((APTR)0);
               rendered = TRUE;
               if(CWindow && DWindow && MyScreen)
               {
                  OnMenu(CWindow,MenuNumSaveIFF);
                  OnMenu(CWindow,MenuNumRemoveImage);
               }
            }
            break;
         case  1: /* RENDER (RT|SHADE)                                  */
            if(init) break;
            if(gotstruc)
            {
               if(toupper(strparam[0][0]) == 'S') ColourMode = 1;
               if(setcolours) InsertDefColour(defcol);
               Render((APTR)0);
               rendered = TRUE;
               if(CWindow && DWindow && MyScreen)
               {
                  OnMenu(CWindow,MenuNumSaveIFF);
                  OnMenu(CWindow,MenuNumRemoveImage);
               }
            }
            break;
         case  2: /* SAVE <iffile>                                      */
            if(init) break;
            if(DWindow && MyScreen && rendered)
               WriteIFF(NULL,MyScreen,strparam[0],1);
            break;
         case  3: /* PDB  <pdbfile>                                     */
            if(init) break;
            DoLoadPDB(strparam[0]);
            for(j=0; j<World.numsp;j++)
            {
               World.sp[j].set = FALSE;
            }
            gotstruc = TRUE;
            break;
         case  4: /* MOG  <mogfile>                                     */
            if(init) break;
            DoLoadMOG(strparam[0]);
            for(j=0; j<World.numsp;j++)
            {
               World.sp[j].set = FALSE;
            }
            gotstruc = TRUE;
            break;
         case  5: /* VIEW <11> <12> <13> <21> <22> <23> <31> <32> <33>  */
            if(init) break;
            matrix[0][0] = (double)floatparam[0];
            matrix[0][1] = (double)floatparam[1];
            matrix[0][2] = (double)floatparam[2];
            matrix[1][0] = (double)floatparam[3];
            matrix[1][1] = (double)floatparam[4];
            matrix[1][2] = (double)floatparam[5];
            matrix[2][0] = (double)floatparam[6];
            matrix[2][1] = (double)floatparam[7];
            matrix[2][2] = (double)floatparam[8];
            break;
         case  6: /* ZONE <resnum1> <resnum2> <col>                     */
            if(init) break;
            SetZoneColour((int)floatparam[0],
                          (int)floatparam[1],
                          (int)floatparam[2]);
            setcolours = TRUE;
            break;
         case  7: /* ATOM <type> <col>                                  */
            if(init) break;
            sscanf(strparam[1],"%d",&temp);
            SetAtomColour(strparam[0],temp);
            setcolours = TRUE;
            break;
         case  8: /* RESIDUE <type> <col>                               */
            if(init) break;
            sscanf(strparam[1],"%d",&temp);
            SetResColour(strparam[0],temp);
            setcolours = TRUE;
            break;
         case  9: /* DEFAULT <col>                                      */
            if(init) break;
            defcol = (int)floatparam[0];
            break;
         case 10: /* HAM                                                */
            ScreenMode = 0;
            break;
         case 11: /* EHB                                                */
            ScreenMode = 1;
            break;
         case 12: /* SIZE <n>                                           */
            Size = (int)floatparam[0];
            break;
         case 13: /* BACKGROUND <r> <g> <b>                             */
            World.skyhor[0] = World.skyzen[0] = (double)floatparam[0];
            World.skyhor[1] = World.skyzen[1] = (double)floatparam[1];
            World.skyhor[2] = World.skyzen[2] = (double)floatparam[2];
            break;
         case 14: /* AMBIENT <r> <g> <b>                                */
            World.illum[0] = (double)floatparam[0];
            World.illum[1] = (double)floatparam[1];
            World.illum[2] = (double)floatparam[2];
            break;
         case 15: /* LIGHT <x> <y> <z> <r> <g> <b> <rad>                */
            p = lamplist;
            if(firstlamp)
            {
               firstlamp = FALSE;
            }
            else
            {
               World.numlmp++;
               LAST(p);
               ALLOCNEXT(p,LAMP);
               if(!p)
               {
                  Die("allocating memory for lamp");
               }
            }
            p->pos[0]   =  (double)floatparam[2];
            p->pos[1]   = -(double)floatparam[0];
            p->pos[2]   =  (double)floatparam[1];
            p->color[0] =  (double)floatparam[3];
            p->color[1] =  (double)floatparam[4];
            p->color[2] =  (double)floatparam[5];
            p->radius   =  (double)floatparam[6];

            break;
         case 16: /* SHINY                                              */
            surface = BRIGHT;
            break;
         case 17: /* MATT                                               */
            surface = DULL;
            break;
         case 18: /* PALETTE <n> <r> <g> <b>                            */
            palette[(int)floatparam[0]][0] = (double)floatparam[1];
            palette[(int)floatparam[0]][1] = (double)floatparam[2];
            palette[(int)floatparam[0]][2] = (double)floatparam[3];
            break;
         case 19: /* SPHERE <n>                                         */
            if(init) break;
            World.numsp = (int)floatparam[0];
            
            if(World.sp)
            {
               free(World.sp);
               World.sp = NULL;
            }
            World.sp = (SPHERE *)malloc(World.numsp * sizeof(SPHERE));
            if(!World.sp) Die("allocating memory for atom spheres.");

            if(mol)
            {
               free(mol);
               mol = NULL;
            }
            mol = (COOR *)malloc(World.numsp * sizeof(COOR));
            if(!mol) Die("allocating memory for structure.");

            for(j=0; j<World.numsp; j++)
            {
               if(fh)
                  getok = mygetsbuff(fh,buffer,LARGEBUFF-1,&iobuff);     /* V1.1 */
               else
                  getok = (int)fgets(buffer,LARGEBUFF-1,fp);
                  
               if(getok <= 0) break;
               
               terminate(buffer);
               /* If we don't read 10 items, then there must have been
                  missing spheres, so this is a command line. Go back
                  and interpret it.
               */
               temp = sscanf(buffer,"%f %f %f %f %f %f %f %s %s %d",
                            &tempf[0], &tempf[1], &tempf[2],
                            &tempf[3], &tempf[4], &tempf[5],
                            &tempf[6],
                             World.sp[j].atnam,
                             World.sp[j].resnam,
                            &World.sp[j].resnum);
               if(temp < 10)
               {
                  World.numsp = j;
                  goto top;
               }
               mol[j].x = (double)tempf[0];
               mol[j].y = (double)tempf[1];
               mol[j].z = (double)tempf[2];
               World.sp[j].color[0] = (double)tempf[3];
               World.sp[j].color[1] = (double)tempf[4];
               World.sp[j].color[2] = (double)tempf[5];
               World.sp[j].radius   = (double)tempf[6];
               World.sp[j].type = surface;
               World.sp[j].set  = FALSE;
               gotstruc = TRUE;
            }
            break;
         case 20: /* QUIT                                               */
            if(init) break;
            return(-1);
            break;
         case 21: /* YPOSITION <y>                                      */
            yscreenpos = (int)floatparam[0];
            if(yscreenpos < 0)
               yscreenpos = 0;
            else if(yscreenpos > ScrHeight-20)
               yscreenpos = ScrHeight-20;
            break;
         case 22: /* ASPECT <x>                                         */
            aspect = (double)floatparam[0];
            break;
         case 23: /* 3DSTYLE                                            */
            if(init) Style3D = TRUE;
      }
      if(fh)
         getok = mygetsbuff(fh,buffer,LARGEBUFF-1,&iobuff);        /* V1.1 */
      else
         getok = (int)fgets(buffer,LARGEBUFF-1,fp);
   }
   if(gotstruc && CWindow)
   {
      OnMenu(CWindow,MenuNumRender);
      OnMenu(CWindow,MenuNumPreview);
   }

   return(0);
}
/**************************************************************************/
/*
   Loads a PDB file into the World sphere array
*/
DoLoadPDB(file)
char *file;
{
   int            natom,
                  i;
   PDB            *pdb,
                  *p;
   static FILE    *fp = NULL;

/***
   if(fp)
      fp = freopen(file,"r",fp);
   else
***/
   fp=fopen(file,"r");

   if(fp==NULL)
   {
      ReqMessage(CWindow,"Unable to open PDB file",0);
   }
   else
   {
      /* Read PDB file */
#ifdef __linux__
      pdb = blReadPDB(fp,&natom);       /* bioplib allocates the list   */
#else
      init_pdb(pdb);
      ReadPDB(fp,pdb,&natom);
#endif
      
      /* Transfer the linked list into the sphere list */
      World.numsp = natom;
      if(World.sp)
      {
         free(World.sp);
         World.sp = NULL;
      }
      World.sp = (SPHERE *)malloc(natom * sizeof(SPHERE));
      if(!World.sp) Die("allocating memory for atom spheres.");

      if(mol)
      {
         free(mol);
         mol = NULL;
      }
      mol = (COOR *)malloc(natom * sizeof(COOR));
      if(!mol) Die("allocating memory for structure.");
      
      i=0;
      for(p=pdb;p;NEXT(p))
      {
         /* Copy coordinates, etc. */

         mol[i].x = p->x;
         mol[i].y = p->y;
         mol[i].z = p->z;
         strcpy(World.sp[i].atnam,p->atnam);
         strcpy(World.sp[i].resnam,p->resnam);
         World.sp[i].resnum = (double)p->resnum;
         World.sp[i].type = surface;
         World.sp[i].set  = FALSE;

         /* Set default colours and radii */
         if(!strncmp(p->atnam,"C",1))
         {  /* Carbon: white */
            World.sp[i].color[0] = 1.0;
            World.sp[i].color[1] = 1.0;
            World.sp[i].color[2] = 1.0;
            World.sp[i].radius   = 1.7;
         }
         else if(!strncmp(p->atnam,"N",1))
         {  /* Nitrogen: blue */
            World.sp[i].color[0] = 0.0;
            World.sp[i].color[1] = 0.0;
            World.sp[i].color[2] = 1.0;
            World.sp[i].radius   = 1.7;
         }
         else if(!strncmp(p->atnam,"O",1))
         {  /* Oxygen: red */
            World.sp[i].color[0] = 1.0;
            World.sp[i].color[1] = 0.0;
            World.sp[i].color[2] = 0.0;
            World.sp[i].radius   = 1.35;
         }
         else if(!strncmp(p->atnam,"S",1))
         {  /* Sulphur: yellow */
            World.sp[i].color[0] = 1.0;
            World.sp[i].color[1] = 1.0;
            World.sp[i].color[2] = 0.0;
            World.sp[i].radius   = 1.7;
         }
         else if(!strncmp(p->atnam,"H",1))
         {  /* Hydrogen: grey */
            World.sp[i].color[0] = 0.6;
            World.sp[i].color[1] = 0.6;
            World.sp[i].color[2] = 0.6;
            World.sp[i].radius   = 1.0;
         }
         else
         {  /* Otherwise: green */
            World.sp[i].color[0] = 0.0;
            World.sp[i].color[1] = 1.0;
            World.sp[i].color[2] = 0.0;
            World.sp[i].radius   = 1.7;
         }
          i++;
      }
      /* Free the PDB list */
      FREELIST(pdb,PDB);
      pdb = NULL;
   }
   
   return(0);
}

/**************************************************************************/
/*
   Loads a MOG file into the World sphere array
*/
DoLoadMOG(file)
char *file;
{
   struct FileHandle *fh = NULL;
   int               natom,
                     i;
   char              buffer[SMALLBUFF];
   IOBUFF            iobuff;                    /* V1.1 */
#ifdef __linux__
   int               lxmog2 = FALSE;            /* 8 connection columns */
   char              lxver[SMALLBUFF];
#endif
   
   /* Initilaise i/o buffer */
   iobuff.firstcall = TRUE;                     /* V1.1 */

   fh = (struct FileHandle *)Open(file,MODE_OLDFILE);

   if(fh==NULL)
   {
      ReqMessage(CWindow,"Unable to open MOG file",0);
   }
   else
   {
      /* Read MOG file

         Get number of atoms
      */
      mygetsbuff(fh,buffer,SMALLBUFF-1,&iobuff);      /* V1.1 */
      terminate(buffer);
#ifdef __linux__
      /* Linux: version 2 of the format starts "VERSION 2.0" (or "VERSION
         mog2", as it was first written), and has 8 connection columns,
         not 4
      */
      if(!strncmp(buffer,"VERSION",7))
      {
         lxver[0] = '\0';
         sscanf(buffer+7,"%s",lxver);
         if(strcmp(lxver,"2.0") && strcmp(lxver,"mog2"))
         {
            ReqMessage(CWindow,"Unknown MoG file version",0);
            Close((BPTR)fh);
            return(0);
         }
         lxmog2 = TRUE;
         mygetsbuff(fh,buffer,SMALLBUFF-1,&iobuff);
         terminate(buffer);
      }
#endif
      sscanf(buffer,"%d",&natom);
      World.numsp = natom;
      if(World.sp)
      {
         free(World.sp);
         World.sp = NULL;
      }
      World.sp = (SPHERE *)malloc(natom * sizeof(SPHERE));
      if(!World.sp) Die("allocating memory for atom spheres");

      if(mol)
      {
         free(mol);
         mol = NULL;
      }
      mol = (COOR *)malloc(natom * sizeof(COOR));
      if(!mol) Die("allocating memory for structure.");
      
      /* Get limits */
      mygetsbuff(fh,buffer,SMALLBUFF-1,&iobuff);      /* V1.1 */

      /* Get actual atoms */
      for(i=0;i<natom;i++)
      {
         int   dummyi;
         float temp1,
               temp2,
               temp3;
         
         if(!mygetsbuff(fh,buffer,SMALLBUFF-1,&iobuff)) break;    /* V1.1 */
         terminate(buffer);
         if(strlen(buffer) < 10) break;
         
#ifdef __linux__
         if(lxmog2)
         {
            fsscanf(buffer,LX_MOG2_FORMAT,
               &temp1, &temp2, &temp3,
               &dummyi, &dummyi, &dummyi, &dummyi,   /* Links not needed */
               &dummyi, &dummyi, &dummyi, &dummyi,
                World.sp[i].atnam,
                World.sp[i].resnam,
               &World.sp[i].resnum);
            LxTrim(World.sp[i].atnam);
            LxTrim(World.sp[i].resnam);
         }
         else
#endif
         sscanf(buffer,"%f%f%f%d%d%d%d%s%s%d",
            &temp1,
            &temp2,
            &temp3,
            &dummyi,                /* Links not needed */
            &dummyi,
            &dummyi,
            &dummyi,
             World.sp[i].atnam,
             World.sp[i].resnam,
            &World.sp[i].resnum);
             
         mol[i].x = (double)temp1;  /* Prat about, since seems to be a bug in */
         mol[i].y = (double)temp2;  /* sscanf() into a double!                */
         mol[i].z = (double)temp3;
             
         /* Set default surface type */
         World.sp[i].type = BRIGHT;
         World.sp[i].set  = FALSE;

         /* Set default colours and radii */
         if(!strncmp(World.sp[i].atnam,"C",1))
         {  /* Carbon: white */
            World.sp[i].color[0] = 1.0;
            World.sp[i].color[1] = 1.0;
            World.sp[i].color[2] = 1.0;
            World.sp[i].radius   = 1.7;
         }
         else if(!strncmp(World.sp[i].atnam,"N",1))
         {  /* Nitrogen: blue */
            World.sp[i].color[0] = 0.0;
            World.sp[i].color[1] = 0.0;
            World.sp[i].color[2] = 1.0;
            World.sp[i].radius   = 1.7;
         }
         else if(!strncmp(World.sp[i].atnam,"O",1))
         {  /* Oxygen: red */
            World.sp[i].color[0] = 1.0;
            World.sp[i].color[1] = 0.0;
            World.sp[i].color[2] = 0.0;
            World.sp[i].radius   = 1.35;
         }
         else if(!strncmp(World.sp[i].atnam,"S",1))
         {  /* Sulphur: yellow */
            World.sp[i].color[0] = 1.0;
            World.sp[i].color[1] = 1.0;
            World.sp[i].color[2] = 0.0;
            World.sp[i].radius   = 1.7;
         }
         else if(!strncmp(World.sp[i].atnam,"H",1))
         {  /* Hydrogen: grey */
            World.sp[i].color[0] = 0.6;
            World.sp[i].color[1] = 0.6;
            World.sp[i].color[2] = 0.6;
            World.sp[i].radius   = 1.0;
         }
         else
         {  /* Otherwise: green */
            World.sp[i].color[0] = 0.0;
            World.sp[i].color[1] = 1.0;
            World.sp[i].color[2] = 0.0;
            World.sp[i].radius   = 1.7;
         }
      }
      if(i<natom) World.numsp = i;         
   }
   
   return(0);
}

/**************************************************************************/
/*
   Apply the rotation matrix and transfer coords to the World structure
*/
MolToWorld()
{
   int   i,j;
   COOR  mean  = {0.0,0.0,0.0};

   MinSp.x     =  99999.0;
   MinSp.y     =  99999.0;
   MinSp.z     =  99999.0;
   MaxSp.x     = -99999.0;
   MaxSp.y     = -99999.0;
   MaxSp.z     = -99999.0;

   /* Apply the matrix */
   for(i=0,j=0;i<World.numsp;i++)
   {
      World.sp[j].pos[1] = -(mol[i].x * matrix[0][0] +
                             mol[i].y * matrix[0][1] +
                             mol[i].z * matrix[0][2]);
      World.sp[j].pos[2] =   mol[i].x * matrix[1][0] +
                             mol[i].y * matrix[1][1] +
                             mol[i].z * matrix[1][2];
      World.sp[j].pos[0] = -(mol[i].x * matrix[2][0] +
                             mol[i].y * matrix[2][1] +
                             mol[i].z * matrix[2][2]);
      /* Only keep the sphere if within the View range */
      if((World.sp[j].pos[0] >=  ViewMin.z) &&
         (World.sp[j].pos[0] <=  ViewMax.z) &&
         (World.sp[j].pos[1] <= -ViewMin.x) &&
         (World.sp[j].pos[1] >= -ViewMax.x) &&
         (World.sp[j].pos[2] >=  ViewMin.y) &&
         (World.sp[j].pos[2] <=  ViewMax.y))
      {
         j++;
      }
   }
   
   /* Correct the number of spheres */
   World.numsp = j;

   /* Find min and max */
   for(i=0;i<World.numsp;i++)
   {
      if(World.sp[i].pos[0] < MinSp.x) MinSp.x  = World.sp[i].pos[0] ;
      if(World.sp[i].pos[1] < MinSp.y) MinSp.y  = World.sp[i].pos[1] ;
      if(World.sp[i].pos[2] < MinSp.z) MinSp.z  = World.sp[i].pos[2] ;
      if(World.sp[i].pos[0] > MaxSp.x) MaxSp.x  = World.sp[i].pos[0] ;
      if(World.sp[i].pos[1] > MaxSp.y) MaxSp.y  = World.sp[i].pos[1] ;
      if(World.sp[i].pos[2] > MaxSp.z) MaxSp.z  = World.sp[i].pos[2] ;
   }
   /* Find mid-point */   
   mean.x = MinSp.x + (MaxSp.x - MinSp.x)/2;
   mean.y = MinSp.y + (MaxSp.y - MinSp.y)/2;
   mean.z = MinSp.z + (MaxSp.z - MinSp.z)/2;
   /* Move midpoint to origin */
   for(i=0;i<World.numsp;i++)
   {
      World.sp[i].pos[0] -= mean.x ;
      World.sp[i].pos[1] -= mean.y ;
      World.sp[i].pos[2] -= mean.z ;
   }
   
   return(0);
}
/********************************************************************/
/*
   This function sets up anything not set elsewhere and adjusts the
   exposure.
*/
SetUp(o,w)
struct   observer *o;
struct   world    *w;
{
   double   alt,
            az,
            degtorad;
   int      i,j,k;
   double   t,r,
            tp[3],
            lampfac,
            maxsize,
            width,
            height,
            ang;
   LAMP     *l;
   
   degtorad = 0.0174533;

   /* Calc position of observer */
   width    = MaxSp.y-MinSp.y;
   height   = MaxSp.z-MinSp.z;
   maxsize  = (double)max(width,height)/2.0;
   maxsize  += 1.7;  /* Account for radii of atoms */

   ang      = (double)degtorad * (ViewAng/2.0);

   o->obspos[0] =  -1 * (double)(maxsize/(double)tan(ang));
   o->obspos[0] *= Scale;
   o->obspos[1] =  0.;
   o->obspos[2] =  0.;

#ifdef DEBUG
   printf("\nObserver is at %f %f %f\n",o->obspos[1],o->obspos[2],o->obspos[0]);
#endif
   
   o->nx = (ScrWidth > 400) ? ScrWidth/2 : ScrWidth;
   o->ny = ScrHeight;
#ifdef __linux__
   /* GTK: square pixels; the height of the view as before */
   o->px = 1.0/o->ny;
#else
   o->px = 1.0/o->nx;
#endif
   o->py = aspect/o->ny;
   
#ifdef DEBUG
   printf("View angles x: %f y: %f\n",azimuth,altitude);
#endif

   alt   = altitude * degtorad;
   az    = azimuth  * degtorad;
   
   o->viewdir[0] = cos(az) * cos(alt);
   o->viewdir[1] = sin(az) * cos(alt);
   o->viewdir[2] = sin(alt);
   
   o->uhat[0]    =  sin(az);
   o->uhat[1]    = -cos(az);
   o->uhat[2]    =  0.0;
   
   o->vhat[0]    = -cos(az) * sin(alt);
   o->vhat[1]    = -sin(az) * sin(alt);
   o->vhat[2]    =  cos(alt);

#ifdef DEBUG
   printf("View Direction %f %f %f\n",o->viewdir[1],o->viewdir[2],o->viewdir[0]);
#endif

   /* Trnasfer lamps from the lamp linked list to the World structure */

   if(World.lmp)
   {
      free(World.lmp);
      World.lmp = NULL;
   }
   World.lmp   = (LAMP *)malloc(World.numlmp * sizeof(LAMP));
   if(!World.lmp) Die("allocating memory for lamps.");
  
   /* Modify the lamp brightness so as to get the right exposure */
   lampfac = BIG;
   for(i=0; i<w->numsp; ++i)     
   {
      for(l=lamplist; l; NEXT(l))
      {
         vecsub(tp,w->sp[i].pos,l->pos);
         r  = sqrt(dot(tp,tp));
         r -= w->sp[i].radius;

         for (k=0; k<3; ++k)
         {
            t = w->sp[i].color[k] * l->color[k] / (r*r);
            if(t == 0.0)
               continue;

            t = (1.0 - w->sp[i].color[k] * w->illum[k])/t;
            if(t<lampfac)
               lampfac=t;
         }
      }
   }

   for(l=lamplist, j=0; l && j<World.numlmp; NEXT(l), j++)
   {
      for(k=0; k<3; ++k)
         w->lmp[j].color[k] = l->color[k] * lampfac;
      w->lmp[j].pos[0] = l->pos[0];
      w->lmp[j].pos[1] = l->pos[1];
      w->lmp[j].pos[2] = l->pos[2];
      w->lmp[j].radius = l->radius;
   }

   
#ifdef DEBUG
   printf("lampfac=%f\n",lampfac);
#endif

   return(0);
}
/********************************************************************/
/*
   Set colours based on a residue zone 
*/
SetZoneColour(res1,res2,col)
int   res1,
      res2,
      col;
{
   int   j,
         k;
         
   if(col > 15) col = 15;
   if(col <  0) col =  0;
   
   if(res2 < res1)
   {
      int temp;
      
      temp = res1;
      res1 = res2;
      res2 = temp;
   }
   
   for(j=0;j<World.numsp;j++)
   {
      if(World.sp[j].resnum >= res1 && World.sp[j].resnum <= res2)
      {
         World.sp[j].set = TRUE;
         for(k=0;k<3;k++)
            World.sp[j].color[k] = palette[col][k];
      }
   }
   
   return(0);
}

/********************************************************************/
/*
   Set colours based on a residue name
*/
SetResColour(res,col)
char  *res;
int   col;
{
   int   j,
         k;
   char  buffer[20];
         
   if(col > 15) col = 15;
   if(col <  0) col =  0;
   
   StringToUpper(res,buffer);
   
   for(j=0;j<World.numsp;j++)
   {
      if(!strncmp(World.sp[j].resnam,buffer,3))
      {
         World.sp[j].set = TRUE;
         for(k=0;k<3;k++)
            World.sp[j].color[k] = palette[col][k];
      }
   }
   
   return(0);
}

/********************************************************************/
/*
   Set colours based on an atom name
*/
SetAtomColour(atm,col)
char  *atm;
int   col;
{
   int   j,
         k,
         star_pos;
   char  buff1[20],
         buff2[20];
         
   if(col > 15) col = 15;
   if(col <  0) col =  0;
   
   StringToUpper(atm,buff1);
   
   /* Search for a * */
   star_pos = index(atm,'*');
   
   /* If it wasn't found, we compare all 4 characters */
   if(star_pos == -1) star_pos = 4;
   /* If it was the first character, just return      */
   if(star_pos == 0) return(0);
   /* Otherwise we will compare a number of characters equal to the
      position of the *, i.e. all characters upto (not including)
      the * itself.
   */

   for(j=0;j<World.numsp;j++)
   {
      Word(World.sp[j].atnam,buff2);
      if(!strncmp(buff1,buff2,star_pos))
      {
         World.sp[j].set = TRUE;
         for(k=0;k<3;k++)
            World.sp[j].color[k] = palette[col][k];
      }
   }
   
   return(0);
}


/********************************************************************/
/*
   Checks a value is within range and sets to an extreme if not
*/
RangeCheck(value,minval,maxval)
double   *value,
         minval,
         maxval;
{
   if(*value < minval)
   {
      *value = minval;
      return(0);
   }
   if(*value > maxval)
   {
      *value = maxval;
      return(0);
   }
   return(0);
}
/********************************************************************/
/*
   Set any remaining spheres to default colour
*/
InsertDefColour(defcol)
int defcol;
{
   int j;
   
   /* Set any remaining atoms to default colour */
   for(j=0; j<World.numsp; j++)
   {
      if(!World.sp[j].set)
      {
         int k;
         
         for(k=0;k<3;k++)
            World.sp[j].color[k] = palette[defcol][k];
      }
   }
   
   return(0);
}
/********************************************************************/
/*
   Refresh messages in the control Window
*/
RefreshMessages()
{
   struct RastPort *rp;
   int basex,
       basey;
   char buffer[SMALLBUFF];
   
   /* Return if we haven't got a control window */
   if(!CWindow) return(0);
#ifdef __linux__

   /* GTK: the settings as a table in the control window */
   lx_info(0,"Structure:",*structfile ? structfile : "(none)");
   lx_info(1,"Mode:",ColourMode ? "Shade" : "Ray Trace");
   switch(Size)
   {
      case 1:  strcpy(buffer,"Full");    break;
      case 2:  strcpy(buffer,"Half");    break;
      case 4:  strcpy(buffer,"Quarter"); break;
      case 8:  strcpy(buffer,"Eighth");  break;
      default: sprintf(buffer,"1/%1d",Size); break;
   }
   lx_info(2,"Size:",buffer);
   lx_info(3,"Screen:",ScreenMode ? "EHB" : "HAM");
   sprintf(buffer,"R: %5.3f G: %5.3f B: %5.3f",World.skyhor[0],
                                               World.skyhor[1],
                                               World.skyhor[2]);
   lx_info(4,"Background:",buffer);
   sprintf(buffer,"R: %5.3f G: %5.3f B: %5.3f",World.illum[0],
                                               World.illum[1],
                                               World.illum[2]);
   lx_info(5,"Ambient:",buffer);
   sprintf(buffer,"%d",World.numlmp);
   lx_info(6,"Number of lights:",buffer);
   lx_info(7,"Surface:",surface == BRIGHT ? "Shiny" : "Matt");
   return(0);
#endif
   
   rp = CWindow->RPort;
   
   SetAPen(rp,1);
   SetBPen(rp,0);
   SetDrMd(rp,JAM2);
   
   /* First put in the labels */
   basey = 30;
   basex = 10;
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Structure:",10);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Mode:",5);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Size:",5);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Screen:",7);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Background:",11);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Ambient:",8);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Number of lights:",17);
   Move(rp,basex,basey); basey += rp->TxHeight; Text(rp,"Surface:",8);

   /* Now fill in the data */
   basey = 30;
   basex += 20 + TextLength(rp,"Number of lights:",17);  /* Longest string */
/* Structure */
   Move(rp,basex,basey);
   if(*structfile) 
   {
      Text(rp,"                                        ",40);
      Move(rp,basex,basey);
      Text(rp,structfile,strlen(structfile));
   }
   basey += rp->TxHeight;
/* Mode */
   Move(rp,basex,basey); basey += rp->TxHeight;
   switch(ColourMode)
   {
      case 0: Text(rp,"Ray Trace",9);
              break;
      case 1: Text(rp,"Shade    ",9);
              break;
   }
/* Size */
   Move(rp,basex,basey); basey += rp->TxHeight;
   switch(Size)
   {
      case 1:  Text(rp,"Full   ",7);
               break;
      case 2:  Text(rp,"Half   ",7);
               break;
      case 4:  Text(rp,"Quarter",7);
               break;
      case 8:  Text(rp,"Eighth ",7);
               break;
      default: sprintf(buffer,"1/%1d    ",Size);
               Text(rp,buffer,strlen(buffer));
               break;
   }
/* Screen */
   Move(rp,basex,basey); basey += rp->TxHeight;
   switch(ScreenMode)
   {
      case 0:  Text(rp,"HAM",3);
               break;
      case 1:  Text(rp,"EHB",3);
               break;
   }
/* Background */
   Move(rp,basex,basey); basey += rp->TxHeight;
   sprintf(buffer,"R: %5.3f G: %5.3f B: %5.3f",World.skyhor[0],
                                               World.skyhor[1],
                                               World.skyhor[2]);
   Text(rp,buffer,strlen(buffer));
/* Ambient */
   Move(rp,basex,basey); basey += rp->TxHeight;
   sprintf(buffer,"R: %5.3f G: %5.3f B: %5.3f",World.illum[0],
                                               World.illum[1],
                                               World.illum[2]);
   Text(rp,buffer,strlen(buffer));
/* Lights */
   Move(rp,basex,basey); basey += rp->TxHeight; 
   sprintf(buffer,"%d",World.numlmp);
   Text(rp,buffer,strlen(buffer));
/* Surface */
   Move(rp,basex,basey); basey += rp->TxHeight;
   switch(surface)
   {
      case BRIGHT:   Text(rp,"Shiny ",6);
                     break;
      case DULL:     Text(rp,"Matt  ",6);
                     break;
   }
   
   return(0);
}

