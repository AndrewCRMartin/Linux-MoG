/****************************************************************************

   Program:    MoGLi
   File:       FileIO.c
   
   Version:    V1.1
   Date:       08.02.91
   Function:   File IO routines
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
*****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   V1.0  25.09.91 First full working version
   V1.1  13.07.93 Clean compile under SAS/C V6.3

****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "includes.h"
#include "mog.h"

#include "mylib:AmigaSupp.h"
#include "mylib:MyIO.h"
#include "mylib:chresize.h"
#include "atomsel.h"            /* Render > Atom Selection (src/mogli) */
int fsscanf(char *buffer, char *format, ...);   /* bioplib              */

/* Version 2 of the MoG format is read in fixed columns (bioplib's
   fsscanf()): x, y, z 1-24, 8 links 25-64, atom name 66-69, residue
   name 71-74, residue number 75-79, and the optional insertion code
   (81) and chain (83)
*/
#define LX_MOG2_FORMAT \
   "%8lf%8lf%8lf%5d%5d%5d%5d%5d%5d%5d%5d%1x%4s%1x%4s%5d%1x%c%1x%c"

/* A fixed-width name less its trailing spaces */
static void LxTrim(char *s)
{
   int n = strlen(s);
   while(n > 0 && s[n-1] == ' ') s[--n] = '\0';
}

/***************************************************************************/
/*>ReadCoord(struct FileHandle *fp, int addcoords)
   -----------------------------------------------
   Reads an AmigaDOS MoGLi coordinate file. If the addcoords flag is set, the
   original dataset will not be removed.
   19.05.92 ANSIfied
   08.12.92 Changed terminate() to use macro
*/
ReadCoord(struct FileHandle *fp,
          int               addcoords)
{
   int      j,
            count2,
            n=1,
            maxres=0,
            oldsize;
   char     buffer[SMALLBUFF];
   IOBUFF   iobuff;
   int      lxnlink = 4;     /* connection columns: 4, or 8 in mog2   */
   char     lxver[SMALLBUFF];
   char     lxins,           /* version 2's insertion code and chain  */
            lxchain;

   if (fp)
   {
      WaitPointer(DWindow);
      /* Linux: back to all the atoms, if fewer are shown */
      lx_sel_load_start(addcoords);
      
      /* If mol has already been allocated (i.e. this is a second call)
         free up the used memory if addcoords not set
      */
      if(mol && !addcoords)
      {
         free(mol);
         mol = NULL;
      }

      /* Initilaise i/o buffer */
      iobuff.firstcall = TRUE;

      j=0;

      /* Get the number of atoms and allocate space for them */
      oldsize = NAtom;
      mygetsbuff(fp,buffer,SMALLBUFF,&iobuff);
      TERMINATE(buffer);
      /* Linux: version 2 of the format starts with a line "VERSION 2.0"
         ("VERSION mog2" in files written before it was named so), and
         has 8 connection columns where version 1 (no VERSION line) has 4
      */
      if(!strncmp(buffer,"VERSION",7))
      {
         lxver[0] = '\0';
         sscanf(buffer+7,"%s",lxver);
         if(strcmp(lxver,"2.0") && strcmp(lxver,"mog2"))
         {
            ReqMessage(DWindow,"Unknown MoG file version",0);
            if(!mol) NAtom = 0;
            ClearPointerV2(DWindow);
            return(0);
         }
         lxnlink = 8;
         mygetsbuff(fp,buffer,SMALLBUFF,&iobuff);
         TERMINATE(buffer);
      }
      sscanf(buffer,"%d",&NAtom);

      if(!mol)
      {
         mol = (ENTRY *)malloc(NAtom * sizeof(ENTRY));
      }
      else if(addcoords) 
      {
         if(RenumFlag)
         {
            /* Find the max residue number */
            maxres = 0;
            for(j=0; j<oldsize; j++)
               if(mol[j].resnum > maxres) maxres = mol[j].resnum;
         }
         
         NAtom += oldsize;
         chresize((char **)&mol,
                  oldsize * sizeof(ENTRY),
                  NAtom   * sizeof(ENTRY));
         j = oldsize;
      }
      if(!mol) Die("allocating space for structure");
      /* Linux: the new atoms' fields clear, so their Display > Set
         Style is none: Display As's style, all shown (27.12.26 By:
         CLAUDE) */
      memset(&mol[j], 0, (size_t)(NAtom - j) * sizeof(ENTRY));

      /* Read limits of display */
      mygetsbuff(fp,buffer,SMALLBUFF,&iobuff);
      TERMINATE(buffer);

      if(addcoords)
      {
         REAL xmin1, xmax1,
               ymin1, ymax1,
               zmin1, zmax1;
               
         sscanf(buffer,"%lf%lf%lf%lf%lf%lf",&xmin1,&xmax1,&ymin1,&ymax1,&zmin1,&zmax1);
         
         xmin = MIN(xmin,xmin1);
         ymin = MIN(ymin,ymin1);
         zmin = MIN(zmin,zmin1);
         xmax = MAX(xmax,xmax1);
         ymax = MAX(ymax,ymax1);
         zmax = MAX(zmax,zmax1);
      }
      else
      {
         sscanf(buffer,"%lf%lf%lf%lf%lf%lf",&xmin,&xmax,&ymin,&ymax,&zmin,&zmax);
      }
    
      /* Read structure */
      while(mygetsbuff(fp,buffer,SMALLBUFF,&iobuff) > 0 && j <= NAtom)
      {
         if(j >= NAtom)
         {
            ReqMessage(DWindow,"Warning: File truncated",0);
            n=0;
            /* Go through the file and check for any links which are out
               of range and eliminate them.
            */
            for(j=0;j<NAtom;j++)
            {
               int offset,
                   k,l;

               for(k=0; k<MAXLINK && (offset = mol[j].link[k]); k++)
               {
                  if(j+offset >= NAtom)
                  {
                     mol[j].link[k] = 0;  /* Remove this link */
                     /* Move the rest of the links down in the array */
                     for(l=k+1; l<MAXLINK; l++)
                        mol[j].link[l-1] = mol[j].link[l];
                     mol[j].link[l-1] = 0;
                  }
               }
            }
            break;
         }
         if(strlen(buffer) < 10) break;
         TERMINATE(buffer);
         for(count2=0; count2<MAXLINK; count2++) mol[j].link[count2] = 0;
         mol[j].insert[0] = mol[j].insert[1] = '\0';
         if(lxnlink == 8)
         {
            /* In fixed columns: the insertion code and chain are
               optional (blank: "")
            */
            fsscanf(buffer,LX_MOG2_FORMAT,
               &(mol[j].truex),
               &(mol[j].truey),
               &(mol[j].truez),
               &(mol[j].link[0]),
               &(mol[j].link[1]),
               &(mol[j].link[2]),
               &(mol[j].link[3]),
               &(mol[j].link[4]),
               &(mol[j].link[5]),
               &(mol[j].link[6]),
               &(mol[j].link[7]),
                mol[j].atnam,
                mol[j].resnam,
               &(mol[j].resnum),
               &lxins,
               &lxchain);
            LxTrim(mol[j].atnam);
            LxTrim(mol[j].resnam);
            mol[j].insert[0] = (lxins   == ' ') ? '\0' : lxins;
            mol[j].chain[0]  = (lxchain == ' ') ? '\0' : lxchain;
            mol[j].chain[1]  = '\0';
         }
         else
         sscanf(buffer,"%lf%lf%lf%d%d%d%d%s%s%d%s",
            &(mol[j].truex),
            &(mol[j].truey),
            &(mol[j].truez),
            &(mol[j].link[0]),
            &(mol[j].link[1]),
            &(mol[j].link[2]),
            &(mol[j].link[3]),
             mol[j].atnam,
             mol[j].resnam,
            &(mol[j].resnum),
             mol[j].chain);
             
      /* Version 1 writes a blank chain as "0" */
      if(lxnlink != 8 && !strcmp(mol[j].chain,"0")) mol[j].chain[0] = '\0';
             
         /* Set default colour for all links */
         count2=0;
         while(count2<MAXLINK && mol[j].link[count2])
         {
            mol[j].colour[count2]=LxColour(gDrawColour); /* COLOUR (prefs.c) */
            count2++;
         }
         mol[j].atcol = LxColour(gDrawColour);
         mol[j].label = 0;
         
         if(RenumFlag) mol[j].resnum += maxres;
         
         j++;
      }

      if (NAtom != j)
      {
         /* Removed "Warning: File ended early" message from here */
         NAtom = j;
         n=0;
      }

      CheckUnlinked();
      
      if(DoGroups) MakeGroups();

      /* Linux: each residue's secondary structure, by DSSP, for
         Display As > Cartoon (dssp.c; 31.12.26 By: CLAUDE) */
      LxAssignSecondary();

      /* Linux: make the versions with fewer atoms (Atom Selection) */
      lx_sel_load_end();
      ClearPointerV2(DWindow);
   }
   else
   {
      ReqMessage(DWindow,"Unable to open file",0);
      n=0;
   }
   return(n);
}


/***************************************************************************/
/*>WriteCoords(struct FileHandle *fh)
   ----------------------------------
   Writes coordinates to an AmigaDOS file.
   19.05.92 ANSIfied
*/
WriteCoords(struct FileHandle *fh)
{
   int j;
   char buffer[SMALLBUFF];
   /* Linux: always all the atoms, whichever Atom Selection is shown */
   ENTRY *lxmol   = mol;
   int    lxnatom = NAtom;
   lx_sel_full(&mol,&NAtom);

   /* Find min's and max's */
   xmin = xmax = mol[0].truex;
   ymin = ymax = mol[0].truey;
   zmin = zmax = mol[0].truez;

   for(j=1;j<NAtom;j++)
   {
      xmin = MIN(xmin,mol[j].truex);
      xmax = MAX(xmax,mol[j].truex);
      ymin = MIN(ymin,mol[j].truey);
      ymax = MAX(ymax,mol[j].truey);
      zmin = MIN(zmin,mol[j].truez);
      zmax = MAX(zmax,mol[j].truez);
   }
   /* Linux: version 2 of the format (see ReadCoord()) */
   myputs(fh,"VERSION 2.0\n");
   sprintf(buffer,"%5d\n",NAtom); myputs(fh,buffer);
   sprintf(buffer,"%8.3lf%8.3lf%8.3lf%8.3lf%8.3lf%8.3lf\n",
           xmin,xmax,ymin,ymax,zmin,zmax); myputs(fh,buffer);
   for(j=0;j<NAtom;j++)
   {
      /* In fixed columns: the optional insertion code (column 81) and
         chain (83), each a space when blank */
      sprintf(buffer,"%8.3lf%8.3lf%8.3lf%5d%5d%5d%5d%5d%5d%5d%5d %-4s %-4s%5d %c %c\n",
              mol[j].truex,mol[j].truey,mol[j].truez,
              mol[j].link[0],mol[j].link[1],mol[j].link[2],mol[j].link[3],
              mol[j].link[4],mol[j].link[5],mol[j].link[6],mol[j].link[7],
              mol[j].atnam,mol[j].resnam,mol[j].resnum,
              mol[j].insert[0] ? mol[j].insert[0] : ' ',
              mol[j].chain[0]  ? mol[j].chain[0]  : ' ');
      myputs(fh,buffer);
      continue;
      sprintf(buffer,"%8.3lf%8.3lf%8.3lf%5d%5d%5d%5d %-4s %-4s%5d %1s\n",
              mol[j].truex,mol[j].truey,mol[j].truez,
              mol[j].link[0],mol[j].link[1],mol[j].link[2],mol[j].link[3],
              mol[j].atnam,mol[j].resnam,mol[j].resnum,mol[j].chain);
      myputs(fh,buffer);
   }

   mol   = lxmol;
   NAtom = lxnatom;
   return(0);
}
