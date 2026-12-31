#include <stdio.h>
#include "bioplib/pdb.h"
#include "bioplib/macros.h"

#define MAXATOM   48       /* Max atoms in a residue        */
#define CUTSQ     3.61     /* Cutoff^2 for bonds (1.9A)     */
#define CUTHSQ    1.5      /* Cutoff^2 for bonds to H       */
#define CACUTSQ   25.0     /* Cutoff^2 for CA-CA bonds (5A) */
#define FARCOORD  9998.0   /* Coordinates over this: no position */
#define NOPOSITION(p) ((p)->x > FARCOORD || (p)->y > FARCOORD || \
                       (p)->z > FARCOORD)

#define ACTIVE_ALL     0
#define ACTIVE_NOWAT   1
#define ACTIVE_NOH     2
#define ACTIVE_NOHWAT  3
#define ACTIVE_CA      4
#define ACTIVE_NCAC    5
#define ACTIVE_NCACO   6
#define N_ACTIVE_FLAGS 7

#define MAXLINKS       8

typedef struct
{
   REAL radius;
   PDB  *all_Plink[MAXLINKS],
        *noH_Plink[MAXLINKS],
        *Ca_Plink[MAXLINKS],
        *NCaC_Plink[MAXLINKS],
        *NCaCO_Plink[MAXLINKS];
   int  all_Link[MAXLINKS],
        noH_Link[MAXLINKS],
        Ca_Link[MAXLINKS],
        NCaC_Link[MAXLINKS],
        NCaCO_Link[MAXLINKS];
   int  N_All_link,
        N_noH_Link,
        N_Ca_Link,
        N_NCaC_Link,
        N_NCaCO_Link;
   int  colour[3];
   int  style;
   BOOL active[8];
   char secstr;
}  EXTRAS;

#define ISCA(z)       (!strncmp((z)->atnam_raw, " CA ", 4)
#define ISHYDROGEN(z) ((z)->atnam_raw[1] == 'H')

void getBounds(PDB *pdb, float *xmin, float *xmax,
                         float *ymin, float *ymax,
                         float *zmin, float *zmax)
{
   PDB *p;
   
   /* Get the bounds of the structure */
   *xmin = *xmax = pdb->x;
   *ymin = *ymax = pdb->y;
   *zmin = *zmax = pdb->z;
   for(p=pdb; p!=NULL; NEXT(p))
   {
      if(p->x < *xmin)      *xmin = p->x;
      else if(p->x > *xmax) *xmax = p->x;
      
      if(p->y < *ymin)      *ymin = p->y;
      else if(p->y > *ymax) *ymax = p->y;
      
      if(p->z < *zmin)      *zmin = p->z;
      else if(p->z > *zmax) *zmax = p->z;
   }
}

static BOOL pushLink(PDB *p, int active, PDB *q)
{
   int *nLinks = NULL;
   PDB *pLink  = NULL,
       *iLink  = NULL;

   switch(active)
   {
   case ACTIVE_ALL:
      nLinks = &(EXTRASPTR(p, EXTRAS).N_All_Link);
      pLink  = EXTRASPTR(p, EXTRAS).All_Plink;
      iLink  = EXTRASPTR(p, EXTRAS).All_Link;
      break;
   case ACTIVE_NOH:
      nLinks = &(EXTRASPTR(p, EXTRAS).N_noH_Link);
      pLink  = EXTRASPTR(p, EXTRAS).noH_Plink;
      iLink  = EXTRASPTR(p, EXTRAS).noH_Link;
      break;
   case ACTIVE_CA:
      nLinks = &(EXTRASPTR(p, EXTRAS).N_All_Link);
      pLink  = EXTRASPTR(p, EXTRAS).All_Plink;
      iLink  = EXTRASPTR(p, EXTRAS).All_Link;
      break;
   case ACTIVE_NCAC:
      nLinks = &(EXTRASPTR(p, EXTRAS).N_All_Link);
      pLink  = EXTRASPTR(p, EXTRAS).All_Plink;
      iLink  = EXTRASPTR(p, EXTRAS).All_Link;
      break;
   case ACTIVE_NCACO:
      nLinks = &(EXTRASPTR(p, EXTRAS).N_All_Link);
      pLink  = EXTRASPTR(p, EXTRAS).All_Plink;
      iLink  = EXTRASPTR(p, EXTRAS).All_Link;
      break;
   }

   if(*nLinks < MAXLINKS)
   {
      *pLink = q;
      *iLink = 0;
      for(r=p; r!=q; NEXT(r))
         (*iLink)++;

      return(TRUE);
   }

   return(FALSE);
}

void setLinks(PDB *pdb, int active)
{
   PDB *p, *q, *res, *nextRes=NULL;

   for(p=pdb; p!=NULL; NEXT(p))
   {
      EXTRASPTR(p, EXTRAS)->N_All_link   = 0;
      EXTRASPTR(p, EXTRAS)->N_Ca_Link    = 0;
      EXTRASPTR(p, EXTRAS)->N_NCaC_Link  = 0;
      EXTRASPTR(p, EXTRAS)->N_NCaCO_Link = 0;
   }
   
   if(active == ACTIVE_ALL)
   {
      for(res=pdb; res!=NULL; res=nextRes)
      {
         nextRes = blFindNextResidue(res);
         
         /* Links within a residue */
         for(p=res; p!=nextRes; NEXT(p))
         {
            for(q=p->next; q!=nextRes; NEXT(q))
            {
               if(DISTSQ(p, q) < CUTSQ)
               {
                  pushLink(p, ACTIVE_ALL, q);
                  if(!ISHYDROGEN(p) && !ISHYDROGEN(q))
                     pushLink(p, ACTIVE_NOH, q);
               }
            }
         }
      }
   }
}


void setActive(PDB *pdb)
{
   PDB *p;
   
   for(p=pdb; p!=NULL; NEXT(p))
   {
      /* Set all flags to FALSE */
      for(i=0; i<N_ACTIVE_FLAGS; i++)
         PDBEXTRASPTR(p, EXTRAS)->active[i] = FALSE;

      /* Set the all-atoms active flag to true for everything                 */
      PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_ALL] = TRUE;

      /* Set the no-wat active for everything but water                       */
      if(!ISWATER(p))
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NOWAT]  = TRUE;

      /* Set the no-hydrogen active for everything but hydrogen               */
      if(!ISHYDROGEN(p))
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NOH]  = TRUE;

      /* Set the no-hydrogen,no-water active for everything but hydrogen and
         water
      */
      if(!ISWATER(p) && !ISHYDROGEN(p))
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NOHWAT]  = TRUE;
         
      if(!ISCA(p))
      {
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_CA]     = TRUE;
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCAC]   = TRUE;
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCACO]  = TRUE;
      }
      
      if(!strcmp(p->atnam, "N   "))
      {
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCAC]   = TRUE;
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCACO]  = TRUE;
      }
      
      if(!strcmp(p->atnam, "C   "))
      {
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCAC]   = TRUE;
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCACO]  = TRUE;
      }
      
      if(!strcmp(p->atnam, "O   "))
      {
         PDBEXTRASPTR(p, EXTRAS)->active[ACTIVE_NCACO]  = TRUE;
      }
   }
}


PDB *ReadPDBFile(char *fileName, float *xmin, float *xmax,
                                 float *ymin, float *ymax,
                                 float *zmin, float *zmax)
{
   FILE *fp    = NULL;
   PDB  *pdb   = NULL;
   int  nAtoms = 0;
   if((fp = fopen(filename, "r"))!=NULL)
   {
      if((pdb=ReadPDB(fp, *nAtoms))!=NULL)
      {
         getBounds(pdb, xmin, xmax, ymin, ymax, zmin, zmax);

         /* Initialize the PDBEXTRAS */
         CREATEPDBEXTRAS(pdb, EXTRAS);

         /* Initialize the active flags */
         setActive(pdb);

         /* Set links for each type */
         setLinks(pdb, ACTIVE_ALL);
         setLinks(pdb, ACTIVE_NOH);
         setLinks(pdb, ACTIVE_CA);
         setLinks(pdb, ACTIVE_NCAC);
         setLinks(pdb, ACTIVE_NCACO);
      }
      fclose(fp);
   }
   return(pdb);
}

