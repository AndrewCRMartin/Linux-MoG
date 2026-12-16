/***************************************************************************

   Program:    Convert
   File:       rou2.c
   
   Version:    V1.2
   Date:       06.09.91
   Function:   Actual conversion routines
   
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
   V1.1  30.09.91 
   Now makes more stringent distance check for H's and makes inter-residue
   checks for DNA.


   V1.1  26.11.92
   For release V1.02, now allows 48 atoms in a residue
***************************************************************************/
#include "includes.h"

#include <string.h>
#include "mylib:pdb.h"
#include "mylib:cssr.h"

/**************************************************************************/
/* Convert a PDB file to a MOG file.
   Input:   char     *filename      Name of the .PDB file
   Globals: int      selection      The atom selection code
*/
PDB2MOG(char *filename)
{
   FILE *fpin, *fpout;
   PDB  *pdb;
   int  natom;
   char mogfname[160];
   
   pdb = (PDB *)malloc(sizeof(PDB));
   pdb->next = NULL;

   /* Open the input file */
   if((fpin = fopen(filename,"r"))==NULL)
   {
      ReqMessage(Window,"Unable to open input file",0);
   }
   else
   {
      if(Window) WaitPointer(Window);
#ifdef __linux__
      free(pdb);                        /* bioplib allocates the list   */
      pdb = blReadPDB(fpin,&natom);
#else
      ReadPDB(fpin,pdb,&natom);
#endif
      
      /* Apparent bug means this is commented out....
//      fclose(fpin);
      */

      CreateMOGName(filename,mogfname,selection);
      /* Open output filename */
      if((fpout = fopen(mogfname,"w"))==NULL)
      {
         ReqMessage(Window,"Unable to open output file",0);
      }
      else
      {
         WritePDBAsMOG(fpout,pdb,natom,selection);

         /* Apparent bug means this is commented out....
//         fclose(fpout);
         */
      }
      if(Window) ClearPointerV2(Window);
   }
   
   FREELIST(pdb,PDB);
      
   return(0);
}

/**************************************************************************/
/* Create a MOG filename. Any extension will be replaced with .mog and,
   if supress_rename is not set, a qualifier will be added before the
   extension to describe the atom selection.

   Input:   char     *filename   The input filename
            int      select      The selection code
   Output:  char     (mogname    The MOG filename
*/
CreateMOGName(char *filename,
              char *mogfname,
              int  select)
{
   int len;
   
   /* Copy the string */
   strcpy(mogfname,filename);
   len = strlen(mogfname);
   /* Work back to the . and terminate the string there */
   while(len) 
   {
      if(mogfname[--len] == '.')
      {
         mogfname[len] = '\0';
         break;
      }
   }

   if(!supress_rename)
   {
      /* Add a qualifier to the filename depending on the selection */
      switch(select)
      {
      case SELECT_NOH:
         strcat(mogfname,"_NoH");
         break;
      case SELECT_CA:
         strcat(mogfname,"_CA");
         break;
      case SELECT_NCAC:
         strcat(mogfname,"_NCAC");
         break;
      case SELECT_NCACO:
         strcat(mogfname,"_NCACO");
         break;
      default:
         break;
      }
   }

   /* Append .mog */
   {
      strcat(mogfname,".mog");
   }

   return(0);
}
/**************************************************************************/
/* Does the actual work of converting a PDB linked list to a MOG file.
   Input:   FILE     *fp         File pointer for output file
            PDB      *pdb        Pointer to start of PDB linked list
            int      natom       Number of atoms
            int      select      The atom selection code
*/
#ifdef __linux__
/* Linux: a MoG file is written in version 2 of the format, its first
   line "VERSION 2.0" and 8 connection columns, unless LxMogVersion is 1:
   the old format, with no VERSION line and 4 columns. LXMAXCON is the
   connections a file can hold; MAXCON, the array's size, has room for
   one more, which is reported.
*/
int LxMogVersion = 2;
#define LXMAXCON  (LxMogVersion == 1 ? 4 : 8)
#define MAXCON    9

static void LxMogHeader(FILE *fp)
{
   if(LxMogVersion != 1) fprintf(fp,"VERSION 2.0\n");
}

static void LxMogLinks(FILE *fp, int *link)
{
   int i;
   for(i=0; i<LXMAXCON; i++) fprintf(fp,"%5d",link[i]);
}

/* The end of an atom's line, after the residue number (columns 75-79).
   Version 2, read in fixed columns: the insertion code in column 81 and
   the chain in column 83, each optional (a space when blank). Version
   1: the chain, "0" when blank (the caller has made it so)
*/
#define LXBLANK(s) (((s) && (s)[0]) ? (s)[0] : ' ')
static void LxMogEnd(FILE *fp, char *insert, char *chain)
{
   if(LxMogVersion == 1)
      fprintf(fp," %1s\n",chain);
   else
      fprintf(fp," %c %c\n",LXBLANK(insert),LXBLANK(chain));
}
#else
#define MAXCON    4        /* Maximum allowed connections   */
#endif
#define MAXATOM   48       /* Max atoms in a residue        */
#define CUTSQ     3.61     /* Cutoff^2 for bonds (1.9A)     */
#define CUTHSQ    1.5      /* Cutoff^2 for bonds to H       */
#define CACUTSQ   25.0     /* Cutoff^2 for CA-CA bonds (5A) */

/**************************************************************************/
/* Atoms with an x, y or z coordinate over FARCOORD have no position (a
   PDB file gives them as 9999.000): every conversion leaves them out.
   DropFarPDB() and DropFarCSSR() unlink and free them from a linked list,
   returning its new start (NULL if no atom is left) and setting *natom
   (if natom is not NULL) to the number kept. With keep_leading, those
   before the first atom kept are passed over, not freed: they are still
   linked from the list's first entry, which its owner frees.
*/
#define FARCOORD  9998.0   /* Coordinates over this: no position */
#define NOPOSITION(p) ((p)->x > FARCOORD || (p)->y > FARCOORD || \
                       (p)->z > FARCOORD)

PDB *DropFarPDB(PDB *pdb, int *natom, int keep_leading)
{
   PDB *p, *q, *last = NULL, *start = NULL;
   int  n = 0;

   for(p = pdb; p; p = q)
   {
      q = p->next;
      if(!NOPOSITION(p))
      {
         if(!start) start = p;
         last = p;
         n++;
      }
      else if(!start && keep_leading)
      {
         continue;
      }
      else
      {
         if(last) last->next = q;
         free(p);
      }
   }
   if(natom) *natom = n;
   return(start);
}

CSSR *DropFarCSSR(CSSR *cssr, int *natom, int keep_leading)
{
   CSSR *p, *q, *last = NULL, *start = NULL;
   int   n = 0;

   for(p = cssr; p; p = q)
   {
      q = p->next;
      if(!NOPOSITION(p))
      {
         if(!start) start = p;
         last = p;
         n++;
      }
      else if(!start && keep_leading)
      {
         continue;
      }
      else
      {
         if(last) last->next = q;
         free(p);
      }
   }
   if(natom) *natom = n;
   return(start);
}

/**************************************************************************/
WritePDBAsMOG(FILE *fp,
              PDB  *pdb,
              int  natom,
              int  select)
{
   PDB   *p;
   float xmin,xmax,
         ymin,ymax,
         zmin,zmax,
         x[MAXATOM],
         y[MAXATOM],
         z[MAXATOM];
   int   ninres,
         resnum,
         atnum[MAXATOM],
         c_posn,
         o3_posn;
   char  insert[8],
         resnam[8],
         chain[8],
         atnam[MAXATOM][8];
         
   /* Leave out atoms with no position (any before the first one kept
      are freed by the caller, with the rest of the list)
   */
   if((pdb = DropFarPDB(pdb,&natom,1)) == NULL)
   {
      ReqMessage(Window,"No atoms to write.",0);
      return(0);
   }

   /* Search for min & max coords */
   p = pdb;
   xmin = xmax = p->x;
   ymin = ymax = p->y;
   zmin = zmax = p->z;
   for(NEXT(p);p;NEXT(p))
   {
      if(p->x < xmin)      xmin = p->x;
      else if(p->x > xmax) xmax = p->x;
      if(p->y < ymin)      ymin = p->y;
      else if(p->y > ymax) ymax = p->y;
      if(p->z < zmin)      zmin = p->z;
      else if(p->z > zmax) zmax = p->z;
   }
   


   /* Deal with C-alpha only selection (linkage is a special case) */
   if(select == SELECT_CA)
   {
      for(p=pdb, natom = 0; p; NEXT(p))
         if(!strncmp(p->atnam,"CA  ",3)) natom++;
         
      /* Write out the number of atoms and the mins and maxes */
#ifdef __linux__
      LxMogHeader(fp);
#endif
      fprintf(fp,"%5d\n",natom);
      fprintf(fp,"%8.3f%8.3f%8.3f%8.3f%8.3f%8.3f\n",xmin,xmax,ymin,ymax,zmin,zmax);

      /* Step through the list writing out CA's only */
      for(p=pdb; p; NEXT(p))
      {
         resnum = p->resnum;
         strcpy(insert,p->insert);
         strcpy(chain,p->chain);

         if(!strncmp(p->atnam,"CA  ",3))
         {
            PDB *q;
            int link;
            
            /* Assume there is no link, then look forward to see if the next 
               residue is in the same chain. If so, there is a link
            */
            link = 0;
            for(q=p; q; NEXT(q))
            {
               if(q->resnum != resnum || strncmp(q->insert,insert,1))
               {
                  if(!strncmp(q->chain,chain,1)) link = 1;
                  break;
               }
            }

            /* Only if that CA, the next written (which the link points
               to), is within 5A: a longer gap is a chain break
            */
            if(link)
            {
               for(q=p->next; q; NEXT(q))
                  if(!strncmp(q->atnam,"CA  ",3)) break;
               if(q == NULL ||
                  (p->x - q->x) * (p->x - q->x) +
                  (p->y - q->y) * (p->y - q->y) +
                  (p->z - q->z) * (p->z - q->z) > CACUTSQ)
                  link = 0;
            }
            
#ifdef __linux__
            if(LxMogVersion == 1)    /* version 2: a blank chain is blank */
#endif
            if(!strncmp(chain," ",1)) strcpy(chain,"0");
            
#ifdef __linux__
            if(LxMogVersion != 1)
            {
               fprintf(fp,"%8.3f%8.3f%8.3f%5d    0    0    0    0    0    0    0 %-4s %-4s%5d",
                       p->x, p->y, p->z, link,
                       p->atnam, p->resnam, p->resnum);
               LxMogEnd(fp,p->insert,chain);
            }
            else
#endif
            fprintf(fp,"%8.3f%8.3f%8.3f%5d    0    0    0 %-4s %-4s%5d %1s\n",
                    p->x,
                    p->y,
                    p->z,
                    link,
                    p->atnam,
                    p->resnam,
                    p->resnum,
                    chain);
         }
      }
   }
   else  /* Other cases, where linkage is done by distance */
   {
      /* Count the atoms selected, as they are below: the count written
         was all the atoms, more than written with -h (if any H's), -b
         and -m
      */
      for(p=pdb, natom=0; p; NEXT(p))
      {
         if(select == SELECT_NOH && !strncmp(p->atnam,"H",1)) continue;
         if(select == SELECT_NCAC &&
            strncmp(p->atnam,"N   ",3) &&
            strncmp(p->atnam,"CA  ",3) &&
            strncmp(p->atnam,"C   ",3)) continue;
         if(select == SELECT_NCACO &&
            strncmp(p->atnam,"N   ",3) &&
            strncmp(p->atnam,"CA  ",3) &&
            strncmp(p->atnam,"C   ",3) &&
            strncmp(p->atnam,"O   ",3)) continue;
         natom++;
      }

      /* Write out the number of atoms and the mins and maxes */
#ifdef __linux__
      LxMogHeader(fp);
#endif
      fprintf(fp,"%5d\n",natom);
      fprintf(fp,"%8.3f%8.3f%8.3f%8.3f%8.3f%8.3f\n",xmin,xmax,ymin,ymax,zmin,zmax);

      /* Initialise variables which change only with residue */
      ninres = 0;
      resnum = pdb->resnum;
      strcpy(insert,pdb->insert);
      strcpy(resnam,pdb->resnam);
      strcpy(chain,pdb->chain);
      o3_posn = c_posn = 0;
      
      /* Now step through the list, copying out a residue into arrays */
      for(p=pdb; p; NEXT(p))
      {
         if(p->resnum != resnum || strncmp(p->insert,insert,1))
         {
            /* We've come out of the current residue, so process it */
            ProcessResidue(fp,p,ninres,resnum,insert,resnam,chain,
                           atnam,atnum,x,y,z,c_posn,o3_posn);
            
            /* Reset residue dependent variables */
            ninres = 0;
            resnum = p->resnum;
            strcpy(insert,p->insert);
            strcpy(chain,p->chain);
            strcpy(resnam,p->resnam);
         }
   
         /* Copy in the atom for this residue, checking based on selection */
         /* Check for skipping H's */
         if(select == SELECT_NOH && !strncmp(p->atnam,"H",1)) continue;

         /* Check for one of the backbone only selections */
         if(select == SELECT_NCAC)
         {
            if(strncmp(p->atnam,"N   ",3) &&
               strncmp(p->atnam,"CA  ",3) &&
               strncmp(p->atnam,"C   ",3)) continue;
         }
         if(select == SELECT_NCACO)
         {
            if(strncmp(p->atnam,"N   ",3) &&
               strncmp(p->atnam,"CA  ",3) &&
               strncmp(p->atnam,"C   ",3) &&
               strncmp(p->atnam,"O   ",3)) continue;
         }
         
         strcpy(atnam[ninres],p->atnam);
         atnum[ninres] = p->atnum;
         x[ninres] = p->x;
         y[ninres] = p->y;
         z[ninres] = p->z;
         /* Record the position of the C and O3* */
         if(!strncmp(p->atnam,"C   ",3)) c_posn  = ninres;
         if(!strncmp(p->atnam,"O3* ",3)) o3_posn = ninres;
         if(++ninres > MAXATOM)
         {
            ReqMessage(Window,"Residue atom limit exceeded",0);
            QuitProgram(0);
         }
      }

      /* Process the last residue in the list */
      ProcessResidue(fp,p,ninres,resnum,insert,resnam,chain,
                     atnam,atnum,x,y,z,c_posn,o3_posn);
   }
   return(0);
}
 
 
/**************************************************************************/
/* Process and output data for an amino acid.

   Input:   FILE  *fp         File pointer for output file
            PDB   *p          Pointer to start of next amino acid
            int   ninres      Number of atoms in residue
            int   resnum      The residue number
            char  *insert     Insertion code for this residue
            char  *resnam     Residue name
            char  *chain      Chain name
            char  atnam[][8]  Atom names for this residue
            int   *atnum      Atom numbers for this residue
            float *x          Atom coordinates for this residue
            float *y
            float *z
            int   c_posn      Position of C in this residue
            int   o3_posn     Position of O3* in this residue (DNA)
*/
ProcessResidue(FILE  *fp,
               PDB   *p,
               int   ninres,
               int   resnum,
               char  *insert,
               char  *resnam,
               char  *chain,
               char  atnam[MAXATOM][8],
               int   *atnum,
               float *x,
               float *y,
               float *z,
               int   c_posn,
               int   o3_posn)
{
   int   i, j,
         nconnect,
         connect[MAXATOM][MAXCON],
         offset;
   float distsq;
   PDB   *q;

   /* Check we've got some atoms */
   if(!ninres) return(0);

   /* Blank the connectsions */
   for(i=0; i<MAXCON; i++)
      for(j=0; j<MAXATOM; j++)
         connect[j][i] = 0;
   /* Search for internal connections */
   for(i=0; i<ninres-1; i++)
   {
      nconnect = 0;
      for(j=i+1; j<ninres; j++)
      {
         /* Check first distance cutoff */
         if((distsq=(x[i]-x[j])*(x[i]-x[j]) +
                    (y[i]-y[j])*(y[i]-y[j]) +
                    (z[i]-z[j])*(z[i]-z[j])) <= CUTSQ)
         {
            /* V1.1: Now make a second check for H's */
            if((atnam[j][0] != 'H' && atnam[j][0] != 'h' &&
                atnam[i][0] != 'H' && atnam[i][0] != 'h') ||
                distsq <= CUTHSQ)
            {
#ifdef __linux__
               /* (one past the limit is kept, unwritten, as on the Amiga;
                  any more are dropped rather than overrun the array) */
               if(nconnect < MAXCON) connect[i][nconnect] = j-i;
               nconnect++;
               if(nconnect > LXMAXCON)
#else
               connect[i][nconnect++] = j-i;
               if(nconnect > MAXCON)
#endif
               {
                  ReqMessage(Window,"Too many connections!",0);
               }
            }
         }
      }
   }
         
   /* Search for external connections */
   for(q=p, offset = ninres - c_posn; q; NEXT(q), offset++)
   {
      if(!strncmp(q->atnam,"N   ",3) && !strncmp(q->chain,chain,1))
      {
         if((x[c_posn] - q->x)*(x[c_posn] - q->x) +
            (y[c_posn] - q->y)*(y[c_posn] - q->y) +
            (z[c_posn] - q->z)*(z[c_posn] - q->z) <= CUTSQ)
         {
            nconnect = 0;
#ifdef __linux__
            while(connect[c_posn][nconnect] && nconnect < LXMAXCON) nconnect++;
            if(nconnect >= LXMAXCON)
#else
            while(connect[c_posn][nconnect] && nconnect < MAXCON) nconnect++;
            if(nconnect >= MAXCON)
#endif
            {
               ReqMessage(Window,"Too many connections!",0);
            }
            connect[c_posn][nconnect] = offset;
         }
      }
   }
         
   /* V1.1: Repeat search for DNA external connections */
   for(q=p, offset = ninres - o3_posn; q; NEXT(q), offset++)
   {
      if(!strncmp(q->atnam,"P   ",3) && !strncmp(q->chain,chain,1))
      {
         if((x[o3_posn] - q->x)*(x[o3_posn] - q->x) +
            (y[o3_posn] - q->y)*(y[o3_posn] - q->y) +
            (z[o3_posn] - q->z)*(z[o3_posn] - q->z) <= CUTSQ)
         {
            nconnect = 0;
#ifdef __linux__
            while(connect[o3_posn][nconnect] && nconnect < LXMAXCON) nconnect++;
            if(nconnect >= LXMAXCON)
#else
            while(connect[o3_posn][nconnect] && nconnect < MAXCON) nconnect++;
            if(nconnect >= MAXCON)
#endif
            {
               ReqMessage(Window,"Too many connections!",0);
            }
            connect[o3_posn][nconnect] = offset;
         }
      }
   }
         
   /* Write out residue */
#ifdef __linux__
   if(LxMogVersion == 1)             /* version 2: a blank chain is blank */
#endif
   if(!strncmp(chain," ",1)) strcpy(chain,"0");
   for(i=0; i<ninres; i++)
   {
#ifdef __linux__
      fprintf(fp,"%8.3f%8.3f%8.3f",x[i],y[i],z[i]);
      LxMogLinks(fp,connect[i]);
      fprintf(fp," %-4s %-4s%5d",atnam[i],resnam,resnum);
      LxMogEnd(fp,insert,chain);
#else
      fprintf(fp,"%8.3f%8.3f%8.3f%5d%5d%5d%5d %-4s %-4s%5d %1s\n",
              x[i],
              y[i],
              z[i],
              connect[i][0],
              connect[i][1],
              connect[i][2],
              connect[i][3],
              atnam[i],
              resnam,
              resnum,
              chain);
#endif
   }
         
   return(0);
}
/**************************************************************************/
/* Convert a CSSR file to a MOG file.

   Input:   char  *filename      CSSR filename to convert
*/
CSSR2MOG(char *filename)
{
   FILE *fpin, *fpout;
   CSSR *cssr;
   int  natom;
   char mogfname[160],
        name[80],
        title[80];
   
   cssr = (CSSR *)malloc(sizeof(CSSR));
   cssr->next = NULL;

   /* Open the input file */
   if((fpin = fopen(filename,"r"))==NULL)
   {
      ReqMessage(Window,"Unable to open input file",0);
   }
   else
   {
      if(Window) WaitPointer(Window);
#ifdef __linux__
      free(cssr);                       /* bioplib allocates the list   */
      cssr = blReadCSSR(fpin,&natom,name,title);
#else
      ReadCSSR(fpin,cssr,&natom,name,title);
#endif
      
      /* Apparent bug means this is commented out....
//      fclose(fpin);
      */
      
      CreateMOGName(filename,mogfname,
                    (selection==SELECT_NOH ? SELECT_NOH : SELECT_ALL));
      /* Open output filename */
      if((fpout = fopen(mogfname,"w"))==NULL)
      {
         ReqMessage(Window,"Unable to open output file",0);
      }
      else
      {
         WriteCSSRAsMOG(fpout,cssr,natom,
                        (selection==SELECT_NOH ? SELECT_NOH : SELECT_ALL));

         /* Apparent bug means this is commented out....
//         fclose(fpout);
         */
      }
      if(Window) ClearPointerV2(Window);
   }

   FREELIST(cssr,CSSR);
      
   return(0);
}
/**************************************************************************/
/* Does the actual work of converting a CSSR linked list to a MOG file.

   Input:   FILE  *fp      Pointer to output .MOG file
            CSSR  *cssr    Pointer to start of CSSR linked list
            int   natom    Number of atoms
            int   select   Atom selection code
*/
WriteCSSRAsMOG(FILE *fp,
               CSSR *cssr,
               int  natom,
               int  select)
{
   CSSR  *p,
         *q,
         *last;
   float xmin,xmax,
         ymin,ymax,
         zmin,zmax;
   int   offset,
#ifdef __linux__
         link[8],
#else
         link[4],
#endif
         i, j,
         ok,
         nlink;
         
   /* Leave out atoms with no position, and for SELECT_NOH any H's before
      the first atom kept: both are passed over, not freed, as the caller
      frees the list from its first entry (freeing a first H, as below
      did, left that entry pointing at freed memory)
   */
   if((cssr = DropFarCSSR(cssr,&natom,1)) != NULL && select == SELECT_NOH)
   {
      while(cssr && cssr->atnam[0] == 'H')
         cssr = cssr->next;
   }
   if(cssr == NULL)
   {
      ReqMessage(Window,"No atoms to write.",0);
      return(0);
   }

   /* Remove H's from the linked list if appropriate */
   if(select == SELECT_NOH)
   {
      /* last points to the previous entry in the list */
      for(last = NULL, p = cssr; p; )
      {
         int freed;
         
         freed = FALSE;
         
         if(p->atnam[0] == 'H')
         {
            if(last) last->next = p->next;   /* Remake the link in the list   */
            q = p;                           /* Record what this record is    */
            NEXT(p);                         /* Step on                       */
            free(q);                         /* Free the unlinked record      */
            freed = TRUE;                    /* Set flag                      */
         }
         /* If an item didn't get freed, simply update last and step on */
         if(!freed) 
         {
            last = p;
            NEXT(p);
         }
      }

      /* The atoms left: the count written included the H's removed */
      for(p=cssr, natom=0; p; NEXT(p)) natom++;
   }

   /* Search for min & max coords */
   p = cssr;
   xmin = xmax = p->x;
   ymin = ymax = p->y;
   zmin = zmax = p->z;
   for(NEXT(p);p;NEXT(p))
   {
      if(p->x < xmin)      xmin = p->x;
      else if(p->x > xmax) xmax = p->x;
      if(p->y < ymin)      ymin = p->y;
      else if(p->y > ymax) ymax = p->y;
      if(p->z < zmin)      zmin = p->z;
      else if(p->z > zmax) zmax = p->z;
   }
   

   /* Write out the number of atoms and the mins and maxes */
#ifdef __linux__
   LxMogHeader(fp);
#endif
   fprintf(fp,"%5d\n",natom);
   fprintf(fp,"%8.3f%8.3f%8.3f%8.3f%8.3f%8.3f\n",xmin,xmax,ymin,ymax,zmin,zmax);

   /* Step through the list removing redundancies from the connectivities */
   for(p=cssr; p; NEXT(p))
   {
      q=p;
      for(NEXT(q); q; NEXT(q))            /* Search forward          */
      {
         for(i=0; i<8; i++)               /* For each possible link  */
         {
            if(p->link[i] == q->atnum)    /* Link exists             */
            {
               /* Remove the reverse link */
               for(j=0; j<8; j++)
               {
                  if(q->link[j] == p->atnum)
                  {
                     q->link[j] = 0;
                     break;
                  }
               }
            }
         }
      }
   }
   
   /* Recalculate the connectivities to use our offset style */
   for(p=cssr; p; NEXT(p))
   {
      for(i=0; i<8; i++)                        /* For each possible link  */
      {
         if(p->link[i])                         /* If there is a link here */
         {
            ok = 0;
            /* Calculate the offset */
            for(q=p->next, offset = 1; q; NEXT(q),offset++)
            {
               ok = 0;
               if(p->link[i] == q->atnum) 
               {
                  ok = 1;
                  break;
               }
            }
            p->link[i] = ok ? offset : 0;    /* Reset the link to our style */
         }
      }
   }
   
   /* Now write out the structure */
   for(p=cssr; p; NEXT(p))
   {
      /* Make our local link list */
#ifdef __linux__
      for(i=0; i<8; i++) link[i] = 0;
      for(i=0, nlink=0; i<8 && nlink<LXMAXCON; i++)
      {
         if(p->link[i]) link[nlink++] = p->link[i];
      }

      fprintf(fp,"%8.3f%8.3f%8.3f",p->x,p->y,p->z);
      LxMogLinks(fp,link);
      fprintf(fp," %-4s ATM    1",p->atnam);
      LxMogEnd(fp," ",LxMogVersion == 1 ? "0" : " ");  /* none in CSSR */
      continue;
#else
      link[0] = link[1] = link[2] = link[3] = 0;
      for(i=0, nlink=0; i<8 && nlink<4; i++)
      {
         if(p->link[i]) link[nlink++] = p->link[i];
      }
#endif

      /* Actually write it out */
      fprintf(fp,"%8.3f%8.3f%8.3f%5d%5d%5d%5d %-4s ATM    1 0\n",
              p->x,
              p->y,
              p->z,
              link[0],
              link[1],
              link[2],
              link[3],
              p->atnam);
   }
   
   return(0);
}
