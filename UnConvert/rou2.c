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
#ifdef __linux__
#include "mog_convert.h"
#define LX_FAR(p) ((p)->x > MC_FAR || (p)->y > MC_FAR || (p)->z > MC_FAR)
#endif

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
      ReadMOGAsPDB(fpin,pdb);
      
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
         WritePDB(fpout,pdb);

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

      ReadMOGAsCSSR(fpin,cssr,&natom);
      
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
         WriteCSSR(fpout,cssr,"MOGFILE","CSSR structure created from MoG");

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

ReadMOGAsCSSR(FILE *fp,
              CSSR *cssr)
{
   CSSR  *p,
         *q,
         *last;
   int   ch,
         atnum,
         resnum,
         link[4],
         j,
         k,
         gotit;
   char  buffer[MAXBUFF],
         resnam[8],
         chain[8];

   /*** Record 1, number of atoms (ignored) ***/
   fgets(buffer,MAXBUFF,fp);

   /*** Record 2, min & max dimensions (ignored) ***/
   fgets(buffer,MAXBUFF,fp);

   
   /*** Remaining records, coordinate data ***/
   ch    = getc(fp);
   p     = cssr;
   atnum = 1;
#ifdef __linux__
   last  = NULL;
#endif
   while(!feof(fp) && ch != EOF)
   {
      ungetc(ch,fp);

      fgets(buffer,MAXBUFF,fp);
      terminate(buffer);
      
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
#ifdef __linux__
      /* Linux: leave out an atom with no position (x, y or z over
         MC_FAR); its number is kept, as the links count from it */
      if(LX_FAR(p))
      {
         atnum++;
         ch = getc(fp);
         continue;
      }
#endif

      /* Fix this... */
      padterm(p->atnam,4);
      
      /* Set all links to 0 */
      for(j=0; j<8; j++) p->link[j] = 0;
      
      /* Set the links */
      for(j=0; j<4; j++)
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
   
#ifdef __linux__
   if(!last)                   /* no atom with a position: the first stays */
   {
      p->next = NULL;
      return(0);
   }
#endif
   free(p);
   last->next = NULL;

#ifdef __linux__
   /* Number the atoms kept 1, 2, ... and their links to match, dropping
      links to atoms left out */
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
#endif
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

   /*** Record 1, number of atoms (ignored) ***/
   fgets(buffer,MAXBUFF,fp);

   /*** Record 2, min & max dimensions (ignored) ***/
   fgets(buffer,MAXBUFF,fp);

   
   /*** Remaining records, coordinate data ***/
   ch    = getc(fp);
   p     = pdb;
   atnum = 1;
#ifdef __linux__
   last  = NULL;
#endif
   while(!feof(fp) && ch != EOF)
   {
      ungetc(ch,fp);

      fgets(buffer,MAXBUFF,fp);
      terminate(buffer);
      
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
#ifdef __linux__
      /* Linux: leave out an atom with no position (x, y or z over
         MC_FAR) */
      if(LX_FAR(p))
      {
         ch = getc(fp);
         continue;
      }
#endif

      /* Fix these... */
      padterm(p->atnam,4);
      padterm(p->resnam,4);
      if(!strncmp(p->chain,"0",1)) strcpy(p->chain," ");
      
      /* Set the other bits */
      p->atnum = atnum++;
      strcpy(p->junk,"ATOM  ");
      p->occ   = 1.0;
      p->bval  = 20.0;
      strcpy(p->insert," ");

      /* Allocate space for the next one */
      last = p;
      ALLOCNEXT(p,PDB);

      ch = getc(fp);
   }
   
#ifdef __linux__
   if(!last)                   /* no atom with a position: the first stays */
   {
      p->next = NULL;
      return(0);
   }
#endif
   free(p);
   last->next = NULL;

   return(0);
}

