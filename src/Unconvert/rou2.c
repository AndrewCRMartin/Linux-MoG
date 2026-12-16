/***************************************************************************

   Program:    UnConvert
   File:       rou2.c
   
   Version:    V1.0
   Date:       22.09.91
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
   UnConvert is a conversion utility for creating PDB and CSSR files from
   .MOG files.

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/
#include "includes.h"

#include <string.h>
#include "mylib:pdb.h"
#include "mylib:cssr.h"

/* Atoms with an x, y or z coordinate over FARCOORD have no position (a
   PDB file gives them as 9999.000): the readers below leave them out
*/
#define FARCOORD  9998.0   /* Coordinates over this: no position */
#define NOPOSITION(p) ((p)->x > FARCOORD || (p)->y > FARCOORD || \
                       (p)->z > FARCOORD)

/**************************************************************************/
/* Convert a MOG file to a PDB file.
   Input:   char     *filename      Name of the MOG file
   Globals: int      selection      The atom selection code
*/
MOG2PDB(char *filename)
{
   FILE *fpin, *fpout;
   PDB  *pdb;
   char pdbfname[160];
   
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
      if(ReadMOGAsPDB(fpin,pdb) < 0)        /* a version not known      */
      {
         fclose(fpin);
         if(Window) ClearPointerV2(Window);
         free(pdb);
         return(0);
      }
#else
      ReadMOGAsPDB(fpin,pdb);
#endif
      
      /* Apparent bug means this is commented out....
//      fclose(fpin);
      */

      CreateName(filename,pdbfname,"pdb");
      /* Open output filename */
      if((fpout = fopen(pdbfname,"w"))==NULL)
      {
         ReqMessage(Window,"Unable to open output file",0);
      }
      else
      {
#ifdef __linux__
         blWritePDB(fpout,pdb);
#else
         WritePDB(fpout,pdb);
#endif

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
/* Set the extension of a filename.

   Input:   char     *inname     The input filename
   Output:  char     *outname    The MOG filename
*/
CreateName(char *inname,
           char *outname,
           char *extension)
{
   int len;
   
   /* Copy the string */
   strcpy(outname,inname);
   len = strlen(outname);
   /* Work back to the . and terminate the string there */
   while(len) 
   {
      if(outname[--len] == '.')
      {
         outname[len] = '\0';
         break;
      }
   }

   /* Append .extension */
   {
      strcat(outname,".");
      strcat(outname,extension);
   }

   return(0);
}
/**************************************************************************/
/* Convert a MOG file to a CSSR file.

   Input:   char  *filename      MOG filename to convert
*/
MOG2CSSR(char *filename)
{
   FILE *fpin, *fpout;
   CSSR *cssr;
   int  natom;
   char cssrfname[160];
   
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
      if(ReadMOGAsCSSR(fpin,cssr,&natom) < 0)   /* a version not known  */
      {
         fclose(fpin);
         if(Window) ClearPointerV2(Window);
         free(cssr);
         return(0);
      }
#else
      ReadMOGAsCSSR(fpin,cssr,&natom);
#endif
      
      /* Apparent bug means this is commented out....
//      fclose(fpin);
      */
      
      CreateName(filename,cssrfname,"cssr");

      /* Open output filename */
      if((fpout = fopen(cssrfname,"w"))==NULL)
      {
         ReqMessage(Window,"Unable to open output file",0);
      }
      else
      {
#ifdef __linux__
         blWriteCSSR(fpout,cssr,"MOGFILE","CSSR structure created from MoG");
#else
         WriteCSSR(fpout,cssr,"MOGFILE","CSSR structure created from MoG");
#endif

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
/* Reads a MOG file into a CSSR linked list and fixes atom links

   Input:   FILE  *fp      Pointer to output .MOG file
            CSSR  *cssr    Pointer to start of CSSR linked list
*/
#define MAXBUFF 160
#ifdef __linux__

/* Linux: reads record 1 of a MoG file, and returns the number of its
   connection columns: 4 for version 1 (record 1 is the number of atoms),
   8 for version 2 (record 1 is "VERSION 2.0", or "VERSION mog2" as it
   was first written; the number of atoms follows), or 0 for a version
   not known
*/
int fsscanf(char *buffer, char *format, ...);   /* bioplib              */

/* Version 2 of the MoG format is read in fixed columns (bioplib's
   fsscanf()): x, y, z 1-24, 8 links 25-64, atom name 66-69, residue
   name 71-74, residue number 75-79, and the optional insertion code
   (81) and chain (83). fsscanf() is not this file's sscanf (see
   moglib_scanf_double.h): the coordinates are doubles, so %lf
*/
#define LX_MOG2_FORMAT \
   "%8lf%8lf%8lf%5d%5d%5d%5d%5d%5d%5d%5d%1x%4s%1x%4s%5d%1x%c%1x%c"

static int LxMogColumns(FILE *fp)
{
   char buffer[MAXBUFF],
        ver[MAXBUFF];

   if(!fgets(buffer,MAXBUFF,fp)) return(4);
   if(strncmp(buffer,"VERSION",7)) return(4);
   ver[0] = '\0';
   sscanf(buffer+7,"%s",ver);
   if(strcmp(ver,"2.0") && strcmp(ver,"mog2")) return(0);
   fgets(buffer,MAXBUFF,fp);
   return(8);
}
#endif

ReadMOGAsCSSR(FILE *fp,
              CSSR *cssr)
{
   CSSR  *p,
         *q,
         *last;
   int   ch,
         atnum,
         resnum,
#ifdef __linux__
         link[8],
         lxn,
#else
         link[4],
#endif
         j,
         k,
         gotit;
   char  buffer[MAXBUFF],
         resnam[8],
         chain[8];

   /*** Record 1, number of atoms (ignored) ***/
#ifdef __linux__
   if(!(lxn = LxMogColumns(fp)))
   {
      ReqMessage(Window,"Unknown MoG file version",0);
      return(-1);
   }
#else
   fgets(buffer,MAXBUFF,fp);
#endif

   /*** Record 2, min & max dimensions (ignored) ***/
   fgets(buffer,MAXBUFF,fp);

   
   /*** Remaining records, coordinate data ***/
   ch    = getc(fp);
   p     = cssr;
   atnum = 1;
   last  = NULL;
   while(!feof(fp) && ch != EOF)
   {
      ungetc(ch,fp);

      fgets(buffer,MAXBUFF,fp);
      terminate(buffer);
      
#ifdef __linux__
      for(j=0; j<8; j++) link[j] = 0;
      if(lxn == 8)
      {
         char lxins, lxchain;           /* not in a CSSR file          */
         fsscanf(buffer,LX_MOG2_FORMAT,
                 &p->x, &p->y, &p->z,
                 &link[0], &link[1], &link[2], &link[3],
                 &link[4], &link[5], &link[6], &link[7],
                 p->atnam, resnam, &resnum, &lxins, &lxchain);
      }
      else
#endif
      sscanf(buffer,"%f%f%f%d%d%d%d%s%s%d%s",
             &p->x,
             &p->y,
             &p->z,
             &link[0],
             &link[1],
             &link[2],
             &link[3],
             p->atnam,
             resnam,
             &resnum,
             chain);
      /* Leave out an atom with no position; its number is kept, as the
         links count from it
      */
      if(NOPOSITION(p))
      {
         atnum++;
         ch = getc(fp);
         continue;
      }

      /* Fix this... */
      padterm(p->atnam,4);
      
      /* Set all links to 0 */
      for(j=0; j<8; j++) p->link[j] = 0;
      
      /* Set the links */
#ifdef __linux__
      for(j=0; j<lxn; j++)
#else
      for(j=0; j<4; j++)
#endif
      {
         if(!link[j]) break;     /* Break out if we've run out of links */
         p->link[j] = atnum + link[j];
      }
      
      /* Set the other bits */
      p->atnum    = atnum++;
      p->charge   = 0.0;
      p->group    = 0;

      /* Allocate space for the next one */
      last = p;
      ALLOCNEXT(p,CSSR);

      ch = getc(fp);
   }
   
   if(!last)                   /* no atom with a position: the first stays */
   {
      p->next = NULL;
      return(0);
   }
   free(p);
   last->next = NULL;

   /* Number the atoms kept 1, 2, ... and their links to match, dropping
      links to atoms left out
   */
   {
      int *newnum = (int *)calloc((size_t)atnum + 1, sizeof(int)), n = 0;
      if(newnum)
      {
         for(p=cssr; p; NEXT(p))
            if(p->atnum > 0 && p->atnum <= atnum) newnum[p->atnum] = ++n;
         for(p=cssr; p; NEXT(p))
         {
            for(j=k=0; j<8; j++)
               if(p->link[j] > 0 && p->link[j] <= atnum &&
                  newnum[p->link[j]])
                  p->link[k++] = newnum[p->link[j]];
            while(k<8) p->link[k++] = 0;
            p->atnum = newnum[p->atnum];
         }
         free(newnum);
      }
   }

   /* Now insert the redundancy into the linkage information.
   
      Step through the linked list looking at the atom numbers for each link.
   */
   for(p=cssr; p; NEXT(p))
   {
      /* Look at the atom numbers for each link */
      for(j=0; j<8; j++)
      {
         if(!(atnum = p->link[j])) break;  /* Break out if we've run out of links */
         /* Look through the list for this atom number */
         for(q=cssr; q; NEXT(q))
         {
            if(atnum == q->atnum)
            {
               /* We've found it.
                  Step through the links from this atom to see if we've got the
                  link in the other direction already.
                  We'll assume we've got it already, so if we run out of room
                  in the link array, we won't try and put in a link.
               */
               gotit = TRUE;
               for(k=0; k<8; k++)
               {
                  if(q->link[k] == p->atnum)
                  {
                     /* We've already got it, gotit is already true so break out */
                     break;
                  }
                  if(!q->link[k])
                  {
                     /* We've run out of links without having broken out of the
                        k loop, so it will be OK to fill in this link
                     */
                     gotit = FALSE;
                     break;
                  }
               }
               if(!gotit) q->link[k] = p->atnum;
               
               break;
            }
         }
      }
   }
   
   /* Now fix the groups. We assume the first type number for each atom name */
   for(p=cssr; p; NEXT(p))
   {
      switch(p->atnam[0])
      {
      case 'C':
         if(p->atnam[1] == 'L')
            p->group = 21;
         else
            p->group = 1;
         break;
      case 'N':
         p->group = 7;
         break;
      case 'O':
         p->group = 13;
         break;
      case 'H':
         p->group = 15;
         break;
      case 'S':
         if(p->atnam[1] == 'I')
            p->group = 19;
         else
            p->group = 16;
         break;
      case 'P':
         p->group = 18;
         break;
      case 'F':
         p->group = 20;
         break;
      case 'B':
         if(p->atnam[1] == 'R') p->group = 22;
         break;
      case 'I':
         p->group = 23;
         break;
      default:
         break;
      }
   }

   return(0);
}
/**************************************************************************/
/* Reads a MOG file into a PDB linked list and fixes atom links

   Input:   FILE  *fp      Pointer to input .MOG file
            PDB   *pdb     Pointer to start of PDB linked list
*/

ReadMOGAsPDB(FILE *fp,
             PDB  *pdb)
{
   PDB   *p,
         *last;
   int   ch,
         atnum,
         link;
   char  buffer[MAXBUFF];
#ifdef __linux__
   int   lxn;
#endif

   /*** Record 1, number of atoms (ignored) ***/
#ifdef __linux__
   if(!(lxn = LxMogColumns(fp)))
   {
      ReqMessage(Window,"Unknown MoG file version",0);
      return(-1);
   }
#else
   fgets(buffer,MAXBUFF,fp);
#endif

   /*** Record 2, min & max dimensions (ignored) ***/
   fgets(buffer,MAXBUFF,fp);

   
   /*** Remaining records, coordinate data ***/
   ch    = getc(fp);
   p     = pdb;
   atnum = 1;
   last  = NULL;
   while(!feof(fp) && ch != EOF)
   {
      ungetc(ch,fp);

      fgets(buffer,MAXBUFF,fp);
      terminate(buffer);
      
#ifdef __linux__
      CLEAR_PDB(p);                   /* bioplib's fields, all blank  */
      if(lxn == 8)
      {
         /* The insertion code and chain are optional (blank: " ") */
         char lxins, lxchain;
         fsscanf(buffer,LX_MOG2_FORMAT,
                 &p->x, &p->y, &p->z,
                 &link, &link, &link, &link, &link, &link, &link, &link,
                 p->atnam, p->resnam, &p->resnum, &lxins, &lxchain);
         p->insert[0] = lxins;   p->insert[1] = '\0';
         p->chain[0]  = lxchain; p->chain[1]  = '\0';
      }
      else
#endif
      sscanf(buffer,"%f%f%f%d%d%d%d%s%s%d%s",
             &p->x,
             &p->y,
             &p->z,
             &link,
             &link,
             &link,
             &link,
             p->atnam,
             p->resnam,
             &p->resnum,
             p->chain);
      /* Leave out an atom with no position */
      if(NOPOSITION(p))
      {
         ch = getc(fp);
         continue;
      }

      /* Fix these... */
      padterm(p->atnam,4);
      padterm(p->resnam,4);
#ifdef __linux__
      if(lxn != 8)             /* version 2: a blank chain is blank      */
#endif
      if(!strncmp(p->chain,"0",1)) strcpy(p->chain," ");
      
      /* Set the other bits */
      p->atnum = atnum++;
#ifdef __linux__
      /* bioplib writes the record type and the atom name as it is in a
         PDB file: a name of up to 3 characters starts in column 14 */
      strcpy(p->record_type,"ATOM  ");
      if(p->atnam[3] == ' ' || p->atnam[3] == '\0')
         sprintf(p->atnam_raw," %.3s",p->atnam);
      else
         strcpy(p->atnam_raw,p->atnam);
#else
      strcpy(p->junk,"ATOM  ");
#endif
      p->occ   = 1.0;
      p->bval  = 20.0;
#ifdef __linux__
      if(p->insert[0] == '\0' || p->insert[0] == ' ')  /* none in the file */
#endif
      strcpy(p->insert," ");

      /* Allocate space for the next one */
      last = p;
      ALLOCNEXT(p,PDB);

      ch = getc(fp);
   }
   
   if(!last)                   /* no atom with a position: the first stays */
   {
      p->next = NULL;
      return(0);
   }
   free(p);
   last->next = NULL;

   return(0);
}

