/************************************************************************/
/**

   Program:    MoGLi
   \file       atomsel.c

   \version    V1.2.0
   \date       31.12.26
   \brief      MoGLi's atom selections, Render > Atom Selection

   \copyright  (c) Prof. Andrew C. R. Martin, 2026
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
   MoGLi's atom selections, Render > Atom Selection (the GTK
   build only; README.linux).

   A MoG or PDB file, when it is read, is kept as it always was (mol and
   NAtom, all its atoms, up to 8 bonds each), and three more versions
   are made from it with Convert's own atom selections (the ones in its
   window and -c, -b, -m), each its own atom array:

   CA atoms           C-alpha atoms, each bonded to the next residue's
   in the same chain
   N, CA, C atoms     the backbone, bonded by distance, C to next N
   N, CA, C, O atoms  the same with the carbonyl O

   Choosing one of the four ticks only points mol and NAtom at that
   version (the view goes with it: see Enter() and Leave()). They are
   for display: a file is always written from the full version
   (WriteCoords() asks lx_sel_full()), and the Modify items that change
   the molecule are greyed while a reduced version is shown. A reduced
   version is remade from the full one if that has changed (a torsion
   turned, a bond made, ...) since it was made, when it is next chosen.

   The versions are made by writing the molecule out (a MoG file, as
   Save does), making that a PDB file (UnConvert's code) and the PDB
   file a MoG file with the selection (Convert's), then reading that as
   Open does. Each reduced atom is matched to its full atom by name and
   position.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    14.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE
-  V1.1.0    31.12.26 LxSelectAtoms(), LxShowAtoms(): SELECT, HYDROGENS
                      and WATERS   By: CLAUDE
-  V1.2.0    31.12.26 LxAtomSelection(): the item ticked, for File >
                      Save   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"
#include "AmigaSupp.h"
#include "mog_convert.h"
#include "atomsel.h"

int ReadCoord(struct FileHandle *fp, int addcoords);
int WriteCoords(struct FileHandle *fh);
int MakeDispArray(void);
int RefreshDisplay(int flag);
static void Report(void);

#define NSEL 4
static const int   SelCode[NSEL] = {MC_ALL, MC_CA, MC_NCAC, MC_NCACO};
static const char *SelText[NSEL] = {"All atoms", "CA atoms",
                                    "N, CA, C atoms",
                                    "N, CA, C, O atoms"};

static ENTRY *Var[NSEL];          /* the reduced versions (1 to 3)     */
static int    NVar[NSEL],
             *Map[NSEL];          /* each atom's index in the full one */
static int    Active   = 0,       /* the version shown: 0 the full one */
              Want     = 0,       /* the one chosen, kept over loads   */
              Allowed  = FALSE,   /* this molecule has reduced ones    */
              Source   = TRUE,    /* the next read may have them       */
              Building = 0;
static ENTRY *Full     = NULL;    /* the full version, while reduced   */
static int    NFull    = 0;
/* the full version when they were made                                */
static unsigned long FullSum = 0;
static REAL  *Entry    = NULL,    /* reduced x,y,z on entry, and h     */
              EntryH   = 1.0;

/* The menu: Render > Atom Selection, its four ticks                   */
static struct IntuiText SelIText[NSEL+1], HIText;
static struct MenuItem  SelSub[NSEL], SelItem, HItem;

/* Render > Atom Selection > Hydrogens: when off, hydrogens (an atom
   name starting H, as Convert's -h tells them) are not drawn, labelled
   or picked, nor their bonds (an H has only one) drawn. Only the
   drawing changes (LX_HIDE() in mog.h: DrawIt(), DisplayLabels(),
   PickAtom(), WaitAndFindAtom(), the PostScript and HPGL plots)
*/
int LxShowH = TRUE;

/* Render > Waters: the same for waters, any atom of a residue named
   below
*/
static struct IntuiText WIText;
static struct MenuItem  WItem;
int LxShowWater = TRUE;

/************************************************************************/
/* Prototypes
*/
static unsigned long Sum(ENTRY *m, int n);
static void FreeVariants(void);
static void MenuState(void);
static void ReadVariant(char *file, ENTRY **out, int *n);
static int MakeMap(ENTRY *v, int n, int **out);
static void Build(void);
static int *BondColour(ENTRY *m, int a, int b);
static void Frame(REAL *p, int a, int b, int c, int flat, REAL f[3][3]);
static void ViewChange(REAL r[3][3], REAL t[3]);
static int Enter(int s);
static void Leave(void);
static char *ItemText(struct MenuItem *it);
static struct Menu *FindMenu(struct Menu *menus, const char *name,
                             int *num);

/************************************************************************/
/*>int LxIsWater(char *resnam)
   ---------------------------
*//**

   \param[in]     resnam   A residue name
   \return                 TRUE if it is a water's (HOH, WAT, ...)

   Is the residue a water?

-  31.12.26 Original   By: CLAUDE
*/
int LxIsWater(char *resnam)
{
   static const char *const water[] = {"HOH", "OH2", "OHH", "DOD", "OD2",
                                       "ODD", "WAT"};
   int i;
   for(i=0; i<(int)(sizeof(water)/sizeof(water[0])); i++)
      if(!strcmp(resnam,water[i])) return(TRUE);
   return(FALSE);
}
static unsigned         SelNum   = 0,  /* Atom Selection's menu number */
                        ModNum[8];  /* the Modify items greyed         */
static int              NMod     = 0,
                        HaveMenu = FALSE;

/************************************************************************/
/*>static unsigned long Sum(ENTRY *m, int n)
   -----------------------------------------
*//**

   \param[in]     m        The atoms
   \param[in]     n        The number of them
   \return                 The checksum

   A checksum of the full molecule's atoms, positions and bonds

-  31.12.26 Original   By: CLAUDE
*/
static unsigned long Sum(ENTRY *m, int n)
{
   unsigned long h = 2166136261UL;
   int           j, k;
#define MIX(v) (h = (h ^ (unsigned long)(v)) * 16777619UL)
   MIX(n);
   for(j=0; j<n; j++)
   {
      MIX(lround(m[j].truex * 1000.0));
      MIX(lround(m[j].truey * 1000.0));
      MIX(lround(m[j].truez * 1000.0));
      for(k=0; k<MAXLINK; k++) MIX(m[j].link[k] + 1000);
      for(k=0; m[j].atnam[k]; k++) MIX(m[j].atnam[k]);
      MIX(0);
   }
#undef MIX
   return(h);
}

/************************************************************************/
/*>static void FreeVariants(void)
   ------------------------------
*//**

   Frees the reduced versions.

-  31.12.26 Original   By: CLAUDE
*/
static void FreeVariants(void)
{
   int s;
   for(s=1; s<NSEL; s++)
   {
      free(Var[s]);
      free(Map[s]);
      Var[s]  = NULL;
      Map[s]  = NULL;
      NVar[s] = 0;
   }
}

/************************************************************************/
/*>static void MenuState(void)
   ---------------------------
*//**

   Menu state: the ticks, which selections can be chosen, and the Modify
   items, greyed while a reduced version is shown

-  31.12.26 Original   By: CLAUDE
*/
static void MenuState(void)
{
   int s, i;
   if(!HaveMenu) return;
   for(s=0; s<NSEL; s++)
   {
      lx_check(&SelSub[s], s == Active);
      lx_menu_enable(SelNum | ((unsigned)s << 11),
                     s == 0 || (Allowed && NVar[s] > 0));
   }
   for(i=0; i<NMod; i++) lx_menu_enable(ModNum[i], Active == 0);
   LxModifyMenus();      /* Move Group, Torsion: not CPK... (31.12.26) */
}

/************************************************************************/
/*>static void ReadVariant(char *file, ENTRY **out, int *n)
   --------------------------------------------------------
*//**

   \param[in]     file     The MoG file's name
   \param[out]    out      The atoms read (malloc()'d)
   \param[out]    n        The number of them

   Reads a MoG file as Open does, into its own array, leaving the
   molecule shown as it was

-  31.12.26 Original   By: CLAUDE
*/
static void ReadVariant(char *file, ENTRY **out, int *n)
{
   struct FileHandle *fh;
   ENTRY *smol   = mol;
   int    snatom = NAtom,
          sgroup = DoGroups;
   REAL   lim[6];

   *out = NULL;
   *n   = 0;
   if((fh = (struct FileHandle *)Open(file,MODE_OLDFILE)) == NULL)
      return;
   lim[0] = xmin; lim[1] = xmax; lim[2] = ymin;
   lim[3] = ymax; lim[4] = zmin; lim[5] = zmax;
   mol      = NULL;
   NAtom    = 0;
   DoGroups = FALSE;
   Building++;
   ReadCoord(fh,0);
   Building--;
   Close((BPTR)fh);
   if(NAtom > 0 && mol)
   {
      *out = mol;
      *n   = NAtom;
   }
   else
   {
      free(mol);
   }
   mol      = smol;
   NAtom    = snatom;
   DoGroups = sgroup;
   xmin = lim[0]; xmax = lim[1]; ymin = lim[2];
   ymax = lim[3]; zmin = lim[4]; zmax = lim[5];
}

/************************************************************************/
/*>static int MakeMap(ENTRY *v, int n, int **out)
   ----------------------------------------------
*//**

   \param[in]     v        The reduced version's atoms
   \param[in]     n        The number of them
   \param[out]    out      For each, its full atom's index in mol
                           (malloc()'d)
   \return                 TRUE if every atom has its full atom

   Each atom of v, its full atom (in mol): FALSE if one has none

-  31.12.26 Original   By: CLAUDE
*/
static int MakeMap(ENTRY *v, int n, int **out)
{
   int *m = (int *)malloc((n > 0 ? n : 1) * sizeof(int));
   int  i, j = 0, k, tries;

   *out = m;
   if(!m) return(FALSE);
   for(i=0; i<n; i++)
   {
      for(tries=0, k=j; tries<NAtom; tries++, k=(k+1)%NAtom)
      {
         if(fabs(mol[k].truex - v[i].truex) < 0.0015 &&
            fabs(mol[k].truey - v[i].truey) < 0.0015 &&
            fabs(mol[k].truez - v[i].truez) < 0.0015 &&
            !strcmp(mol[k].atnam,v[i].atnam))
            break;
      }
      if(tries == NAtom) return(FALSE);
      m[i] = k;
      j    = (k+1) % NAtom;
   }
   return(TRUE);
}

/************************************************************************/
/*>static void Build(void)
   -----------------------
*//**

   Makes the reduced versions of the full molecule (mol)

-  31.12.26 Original   By: CLAUDE
*/
static void Build(void)
{
   struct FileHandle *fh;
   char   all[SMALLBUFF], pdb[SMALLBUFF], sel[SMALLBUFF];
   int    s;

   FreeVariants();
   FullSum = Sum(mol,NAtom);
   if(!Allowed || NAtom == 0 || !mol) return;

   all[0] = pdb[0] = sel[0] = '\0';
   if(mc_temp_file(all,sizeof(all),".mog") &&
      mc_temp_file(pdb,sizeof(pdb),".pdb") &&
      mc_temp_file(sel,sizeof(sel),".mog") &&
      (fh = (struct FileHandle *)Open(all,MODE_NEWFILE)) != NULL)
   {
      WriteCoords(fh);
      Close((BPTR)fh);
      if(mc_from_mog(all,MC_PDB,pdb) == NULL)
      {
         for(s=1; s<NSEL; s++)
         {
            if(mc_to_mog(pdb,MC_PDB,SelCode[s],sel) != NULL) continue;
            ReadVariant(sel,&Var[s],&NVar[s]);
            if(NVar[s] && !MakeMap(Var[s],NVar[s],&Map[s]))
            {
               free(Var[s]);
               free(Map[s]);
               Var[s]  = NULL;
               Map[s]  = NULL;
               NVar[s] = 0;
            }
         }
      }
   }
   if(all[0]) remove(all);
   if(pdb[0]) remove(pdb);
   if(sel[0]) remove(sel);
}

/************************************************************************/
/*>static int *BondColour(ENTRY *m, int a, int b)
   ----------------------------------------------
*//**

   \param[in,out] m        The atoms
   \param[in]     a        The first atom's index
   \param[in]     b        The second's
   \return                 The bond's colour (to read or set), or NULL if
                           there is no bond

   The colour of the bond between atoms a and b of m (-1: no bond), and
   setting it

-  31.12.26 Original   By: CLAUDE
*/
static int *BondColour(ENTRY *m, int a, int b)
{
   int k;
   for(k=0; k<MAXLINK && m[a].link[k]; k++)
      if(m[a].link[k] == b-a) return(&m[a].colour[k]);
   for(k=0; k<MAXLINK && m[b].link[k]; k++)
      if(m[b].link[k] == a-b) return(&m[b].colour[k]);
   return(NULL);
}

/************************************************************************/
/*>static void Frame(REAL *p, int a, int b, int c, int flat,
                     REAL f[3][3])
   ---------------------------------------------------------
*//**

   \param[in]     p        The points (x, y, z each)
   \param[in]     a        The first point's index
   \param[in]     b        The second's
   \param[in]     c        The third's
   \param[in]     flat     Flag: a, b and c are in a line (any frame
                           about a to b)
   \param[out]    f        The frame

   An orthonormal frame from points a, b, c of p (x,y,z each)

-  31.12.26 Original   By: CLAUDE
*/
static void Frame(REAL *p, int a, int b, int c, int flat, REAL f[3][3])
{
   REAL u[3], w[3], l;
   int  i;

   for(i=0; i<3; i++) u[i] = p[3*b+i] - p[3*a+i];
   l = sqrt(u[0]*u[0] + u[1]*u[1] + u[2]*u[2]);
   for(i=0; i<3; i++) f[0][i] = u[i] / l;
   if(flat)  /* in a line: any perpendicular (the same for both)       */
   {
      i = (fabs(f[0][0]) < fabs(f[0][1]))
          ? (fabs(f[0][0]) < fabs(f[0][2]) ? 0 : 2)
          : (fabs(f[0][1]) < fabs(f[0][2]) ? 1 : 2);
      w[0] = w[1] = w[2] = 0.0;
      w[i] = 1.0;
   }
   else
   {
      for(i=0; i<3; i++) w[i] = p[3*c+i] - p[3*a+i];
   }
   l = w[0]*f[0][0] + w[1]*f[0][1] + w[2]*f[0][2];
   for(i=0; i<3; i++) w[i] -= l * f[0][i];
   l = sqrt(w[0]*w[0] + w[1]*w[1] + w[2]*w[2]);
   for(i=0; i<3; i++) f[1][i] = w[i] / l;
   f[2][0] = f[0][1]*f[1][2] - f[0][2]*f[1][1];
   f[2][1] = f[0][2]*f[1][0] - f[0][0]*f[1][2];
   f[2][2] = f[0][0]*f[1][1] - f[0][1]*f[1][0];
}

/************************************************************************/
/*>static void ViewChange(REAL r[3][3], REAL t[3])
   -----------------------------------------------
*//**

   \param[out]    r        The rotation
   \param[out]    t        The shift

   The rotation r and shift t that took the reduced atoms from where they
   were on entry (Entry) to where they are now (mol): the view has
   changed only by turning, moving and zooming the whole molecule

-  31.12.26 Original   By: CLAUDE
*/
static void ViewChange(REAL r[3][3], REAL t[3])
{
   REAL *now =
      (REAL *)malloc(3 * (NAtom > 0 ? NAtom : 1) * sizeof(REAL));
   REAL  fe[3][3], fn[3][3], d, best, v[3], u[3];
   int   i, j, k, b = 0, c = 0, flat;

   for(i=0; i<3; i++)
      for(j=0; j<3; j++) r[i][j] = (i == j);
   if(!now)
   {
      t[0] = t[1] = t[2] = 0.0;
      return;
   }
   for(i=0; i<NAtom; i++)
   {
      now[3*i]   = mol[i].x;
      now[3*i+1] = mol[i].y;
      now[3*i+2] = mol[i].z;
   }
   /* b: the atom farthest from atom 0; c: the farthest from that line */
   for(i=1, best=0.0; i<NAtom; i++)
   {
      for(k=0, d=0.0; k<3; k++)
         d += (Entry[3*i+k]-Entry[k]) * (Entry[3*i+k]-Entry[k]);
      if(d > best)
      {
         best = d;
         b = i;
      }
   }
   if(best > 1.0e-8)
   {
      for(k=0; k<3; k++) u[k] = Entry[3*b+k] - Entry[k];
      for(i=1, d=0.0, flat=TRUE; i<NAtom; i++)
      {
         REAL x;
         for(k=0; k<3; k++) v[k] = Entry[3*i+k] - Entry[k];
         x = (u[1]*v[2]-u[2]*v[1]) * (u[1]*v[2]-u[2]*v[1]) +
             (u[2]*v[0]-u[0]*v[2]) * (u[2]*v[0]-u[0]*v[2]) +
             (u[0]*v[1]-u[1]*v[0]) * (u[0]*v[1]-u[1]*v[0]);
         if(x > d)
         {
            d = x;
            c = i;
         }
      }
      flat = (d < 1.0e-6 * best * best);
      Frame(Entry,0,b,c,flat,fe);
      Frame(now,0,b,c,flat,fn);
      for(i=0; i<3; i++)
         for(j=0; j<3; j++)
            r[i][j] = fn[0][i]*fe[0][j] + fn[1][i]*fe[1][j] +
                      fn[2][i]*fe[2][j];
   }
   for(i=0; i<3; i++)
      t[i] = now[i] - (r[i][0]*Entry[0] + r[i][1]*Entry[1] +
                       r[i][2]*Entry[2]);
   free(now);
}

/************************************************************************/
/*>static int Enter(int s)
   -----------------------
*//**

   \param[in]     s        The reduced version (1 to NSEL-1)
   \return                 TRUE if it is shown

   Show reduced version s: its atoms take their full atoms' view, labels,
   colours and Set Style styles

-  31.12.26 Original   By: CLAUDE
*/
static int Enter(int s)
{
   ENTRY *v;
   int    i, k, n, *m, *c;

   if(Sum(mol,NAtom) != FullSum) Build();  /* the molecule changed     */
   if(!Allowed || NVar[s] == 0) return(FALSE);
   v = Var[s];
   n = NVar[s];
   m = Map[s];
   if((Entry = (REAL *)realloc(Entry, 3 * n * sizeof(REAL))) == NULL)
      return(FALSE);
   for(i=0; i<n; i++)
   {
      ENTRY *f = &mol[m[i]];
      v[i].x     = Entry[3*i]   = f->x;
      v[i].y     = Entry[3*i+1] = f->y;
      v[i].z     = Entry[3*i+2] = f->z;
      v[i].h     = f->h;
      v[i].dispx = f->dispx;
      v[i].dispy = f->dispy;
      v[i].label = f->label;
      v[i].atcol = f->atcol;
      v[i].ss    = f->ss;  /* DSSP's, from all the atoms (31.12.26)    */
      v[i].style  = f->style;           /* Render > Set Style          */
      v[i].sel    = f->sel;
      v[i].hidden = f->hidden;
      for(k=0; k<MAXLINK && v[i].link[k]; k++)
         if((c = BondColour(mol,m[i],m[i+v[i].link[k]])) != NULL)
            v[i].colour[k] = *c;
   }
   EntryH = v[0].h;
   for(i=0, k=0; i<n; i++)
      if(m[i] == centreatom)
      {
         k = i;
         break;
      }
   centreatom = k;
   Full   = mol;
   NFull  = NAtom;
   mol    = v;
   NAtom  = n;
   Active = s;
   return(TRUE);
}

/************************************************************************/
/*>static void Leave(void)
   -----------------------
*//**

   Back to the full version, in the view the reduced one had, with the
   labels, colours and Set Style styles set on it

-  31.12.26 Original   By: CLAUDE
*/
static void Leave(void)
{
   ENTRY *v = mol;
   int    n = NAtom, *m = Map[Active], i, j, k, *c;
   REAL   r[3][3], t[3], zoom, x, y, z;

   ViewChange(r,t);
   zoom = (EntryH != 0.0) ? v[0].h / EntryH : 1.0;
   for(j=0; j<NFull; j++)
   {
      x = Full[j].x; y = Full[j].y; z = Full[j].z;
      Full[j].x  = r[0][0]*x + r[0][1]*y + r[0][2]*z + t[0];
      Full[j].y  = r[1][0]*x + r[1][1]*y + r[1][2]*z + t[1];
      Full[j].z  = r[2][0]*x + r[2][1]*y + r[2][2]*z + t[2];
      Full[j].h *= zoom;
   }
   for(i=0; i<n; i++)
   {
      Full[m[i]].label  = v[i].label;
      Full[m[i]].atcol  = v[i].atcol;
      Full[m[i]].style  = v[i].style;   /* Render > Set Style          */
      Full[m[i]].sel    = v[i].sel;
      Full[m[i]].hidden = v[i].hidden;
      for(k=0; k<MAXLINK && v[i].link[k]; k++)
         if((c = BondColour(Full,m[i],m[i+v[i].link[k]])) != NULL)
            *c = v[i].colour[k];
   }
   centreatom = (centreatom >= 0 && centreatom < n) ? m[centreatom] : 0;
   mol    = Full;
   NAtom  = NFull;
   Full   = NULL;
   NFull  = 0;
   Active = 0;
   /* Calculate > View's arrays: room for all the atoms again          */
   if(fit_true)
      fit_true = (COOR *)realloc(fit_true, NAtom * sizeof(COOR));
   if(fit_disp)
      fit_disp = (COOR *)realloc(fit_disp, NAtom * sizeof(COOR));
}

/************************************************************************/
/*>int LxSelFullView(ENTRY **full, int *nFull, const int **map,
                     REAL rot[3][3], REAL shift[3])
   ------------------------------------------------------------
*//**

   \param[out]    full     The whole molecule (its atoms where they
                           were when the reduced version was chosen)
   \param[out]    nFull    Its atoms
   \param[out]    map      Each shown atom's index in full[]
   \param[out]    rot      The turn and ...
   \param[out]    shift    ... shift that put full[]'s atoms where the
                           shown ones are now (rot x + shift)

eturn                 TRUE if a reduced version is shown (else
                           nothing is set)

   The whole molecule, in the view the reduced version shown has now
   (ViewChange()): Render > Surface's all-atom surface (surface.c).

-  29.12.26 Original   By: CLAUDE
*/
int LxSelFullView(ENTRY **full, int *nFull, const int **map,
                  REAL rot[3][3], REAL shift[3])
{
   if(!Active || Full == NULL) return(FALSE);
   *full  = Full;
   *nFull = NFull;
   *map   = Map[Active];
   ViewChange(rot, shift);
   return(TRUE);
}

/************************************************************************/
/*>int LxAtomSelReduced(void)
   --------------------------
*//**

   \return                 TRUE if Render > Atom Selection shows CA,
                           N CA C or N CA C O atoms alone

   For a CA backbone's bonds' radius (LxStickRadius(), ballstick.c).

-  29.12.26 Original   By: CLAUDE
*/
int LxAtomSelReduced(void)
{
   return(Active != 0);
}

/************************************************************************/
/*>int LxAtomSelection(void)
   -------------------------
*//**

   \return                 Render > Atom Selection's item ticked: 0 All
                           atoms, 1 CA atoms, 2 N, CA, C atoms, 3 N, CA,
                           C, O atoms (as LxSelectAtoms() takes them)

   For File > Save (session.c).

-  31.12.26 Original   By: CLAUDE
*/
int LxAtomSelection(void)
{
   return(Active);
}

/************************************************************************/
/*>void lx_sel_load_start(int addcoords)
   -------------------------------------
*//**

   \param[in]     addcoords Flag: the file adds to the atoms there (else
                            it replaces them)

   ReadCoord() (FileIO.c) calls this at the start of a read: the full
   version back in mol (for Add, with the reduced one's view), and the
   reduced versions freed.

-  31.12.26 Original   By: CLAUDE
*/
void lx_sel_load_start(int addcoords)
{
   if(Building) return;
   if(Active)
   {
      if(addcoords)
      {
         Leave();
      }
      else             /* the file replaces it: just the full one back */
      {
         mol    = Full;
         NAtom  = NFull;
         Full   = NULL;
         Active = 0;
      }
   }
   FreeVariants();
   MenuState();
}

/************************************************************************/
/*>void lx_sel_load_end(void)
   --------------------------
*//**

   ReadCoord() calls this at the end of a read: the reduced versions made
   from the molecule read (unless lx_sel_source() said not), and the one
   chosen before shown.

-  31.12.26 Original   By: CLAUDE
*/
void lx_sel_load_end(void)
{
   int j;

   if(Building) return;
   Allowed = Source;
   Source  = TRUE;
   if(NAtom > 0 && mol)
   {
      /* a view to start from (the caller scales it: DoInitialScaling())
      */
      for(j=0; j<NAtom; j++)
      {
         mol[j].x = mol[j].truex;
         mol[j].y = mol[j].truey;
         mol[j].z = mol[j].truez;
         mol[j].h = 1.0;
      }
      Build();
      if(Want) Enter(Want);
      Report();
   }
   MenuState();
}

/************************************************************************/
/*>void lx_sel_source(int variants)
   --------------------------------
*//**

   \param[in]     variants Flag: make the reduced versions (TRUE for MoG
                           and PDB files, FALSE for CSSR files)

   Whether the next read makes the reduced versions.

-  31.12.26 Original   By: CLAUDE
*/
void lx_sel_source(int variants)
{
   Source = variants;
}

/************************************************************************/
/*>void lx_sel_full(ENTRY **m, int *n)
   -----------------------------------
*//**

   \param[out]    m        The whole molecule's atoms (mol, if it is
                           shown)
   \param[out]    n        The number of them

   The whole molecule, in whichever version is shown: for WriteCoords().
   m and n are left as they are if the full version is shown.

-  31.12.26 Original   By: CLAUDE
*/
void lx_sel_full(ENTRY **m, int *n)
{
   if(Active)
   {
      *m = Full;
      *n = NFull;
   }
}

/************************************************************************/
/*>static char *ItemText(struct MenuItem *it)
   ------------------------------------------
*//**

   \param[in]     it       The menu item
   \return                 Its text, less leading and trailing spaces (a
                           static buffer)

   A menu item's text.

-  31.12.26 Original   By: CLAUDE
*/
static char *ItemText(struct MenuItem *it)
{
   static char buf[64];
   struct IntuiText *t = (it->Flags & ITEMTEXT) ?
                         (struct IntuiText *)it->ItemFill : NULL;
   char  *s = (t && t->IText) ? (char *)t->IText : "";
   int    i;
   while(*s == ' ') s++;
   for(i=0; s[i] && i < (int)sizeof(buf)-1; i++) buf[i] = s[i];
   while(i > 0 && buf[i-1] == ' ') i--;
   buf[i] = '\0';
   return(buf);
}

/************************************************************************/
/*>static struct Menu *FindMenu(struct Menu *menus, const char *name,
                                int *num)
   ------------------------------------------------------------------
*//**

   \param[in]     menus    The menus
   \param[in]     name     A menu's name (or the start of it)
   \param[out]    num      Its number
   \return                 The menu, or NULL if there is none of that
                           name

   Finds a menu by its name.

-  31.12.26 Original   By: CLAUDE
*/
static struct Menu *FindMenu(struct Menu *menus, const char *name,
                             int *num)
{
   struct Menu *m;
   int          n;
   for(m=menus, n=0; m; m=m->NextMenu, n++)
   {
      char *s = (char *)m->MenuName;
      while(*s == ' ') s++;
      if(!strncmp(s,name,strlen(name)))
      {
         *num = n;
         return(m);
      }
   }
   return(NULL);
}

/************************************************************************/
/*>void lx_sel_menus(struct Menu *menus)
   -------------------------------------
*//**

   \param[in]     menus    The menus (before they are built)

   Adds Render > Atom Selection, Hydrogens and Waters to MoGLi's menus,
   and notes the Modify items to grey while a reduced version is shown.

-  31.12.26 Original   By: CLAUDE
*/
void lx_sel_menus(struct Menu *menus)
{
   static const char *const modify[] = {"Torsion", "Move Group",
                                        "Make Bond", "Break Bond",
                                        "Kill Unlinked", "Change Label"};
   struct Menu     *m, *r;
   struct MenuItem *it, **last;
   int              mn, rn, in, s, i;

   if(HaveMenu || (r = FindMenu(menus,"Render",&rn)) == NULL) return;
   for(s=0; s<=NSEL; s++)
   {
      SelIText[s].FrontPen = 0;
      SelIText[s].BackPen  = 1;
      SelIText[s].DrawMode = JAM1;
      SelIText[s].IText    = (STRPTR)(s < NSEL ? SelText[s]
                                                : "Atom Selection");
   }
   for(s=0; s<NSEL; s++)
   {
      SelSub[s].NextItem = (s < NSEL-1) ? &SelSub[s+1] : &HItem;
      SelSub[s].Flags    = ITEMTEXT | ITEMENABLED | HIGHCOMP | CHECKIT |
                           (s == 0 ? CHECKED : 0);
      SelSub[s].ItemFill = (APTR)&SelIText[s];
      SelSub[s].NextSelect = MENUNULL;
   }
   HIText.FrontPen    = 0;
   HIText.BackPen     = 1;
   HIText.DrawMode    = JAM1;
   HIText.IText       = (STRPTR)"Hydrogens";
   HItem.Flags        = ITEMTEXT | ITEMENABLED | HIGHCOMP | CHECKIT |
                        MENUTOGGLE | (LxShowH ? CHECKED : 0);
   HItem.ItemFill     = (APTR)&HIText;
   HItem.NextSelect   = MENUNULL;
   WIText.FrontPen    = 0;
   WIText.BackPen     = 1;
   WIText.DrawMode    = JAM1;
   WIText.IText       = (STRPTR)"Waters";
   WItem.Flags        = ITEMTEXT | ITEMENABLED | HIGHCOMP | CHECKIT |
                        MENUTOGGLE | (LxShowWater ? CHECKED : 0);
   WItem.ItemFill     = (APTR)&WIText;
   WItem.NextSelect   = MENUNULL;
   SelItem.Flags      = ITEMTEXT | ITEMENABLED | HIGHCOMP;
   SelItem.ItemFill   = (APTR)&SelIText[NSEL];
   SelItem.SubItem    = &SelSub[0];
   SelItem.NextSelect = MENUNULL;
   /* Atom Selection then Waters at the end of Render, so no other
      item's number changes (28.12.26 By: CLAUDE)
   */
   SelItem.NextItem = &WItem;
   for(last=&r->FirstItem, in=0; *last; last=&(*last)->NextItem) in++;
   *last  = &SelItem;
   SelNum = (unsigned)rn | ((unsigned)in << 5);

   if((m = FindMenu(menus,"Modify",&mn)) != NULL)
      for(it=m->FirstItem, in=0; it; it=it->NextItem, in++)
         for(i=0; i<(int)(sizeof(modify)/sizeof(modify[0])); i++)
            if(!strcmp(ItemText(it),modify[i]) && NMod < 8)
               ModNum[NMod++] = (unsigned)mn | ((unsigned)in << 5) |
                                (NOSUB << 11);
   HaveMenu = TRUE;
}

/************************************************************************/
/*>static void Report(void)
   ------------------------
*//**

   For test scripts (MOG_GTK_SCRIPT): the version shown, its atoms and
   bonds

-  31.12.26 Original   By: CLAUDE
*/
static void Report(void)
{
   int j, k, nb = 0;
   if(!getenv("MOG_GTK_SCRIPT")) return;
   for(j=0; j<NAtom; j++)
      for(k=0; k<MAXLINK && mol[j].link[k]; k++) nb++;
   printf("SELECTION: %s, %d atoms, %d bonds\n",SelText[Active],NAtom,
          nb);
   fflush(stdout);
}

/************************************************************************/
/*>int lx_sel_menu(void *item)
   ---------------------------
*//**

   \param[in]     item     The menu item chosen
   \return                 TRUE if it was one of Atom Selection's,
                           Hydrogens or Waters

   A menu item chosen: Atom Selection's shows the version chosen;
   Hydrogens and Waters show or hide them.

-  31.12.26 Original   By: CLAUDE
*/
int lx_sel_menu(void *item)
{
   int s;
   if(item == (void *)&HItem || item == (void *)&WItem)
   {
      LxShowH     = (HItem.Flags & CHECKED) != 0;
      LxShowWater = (WItem.Flags & CHECKED) != 0;
      RefreshDisplay(1);
      return(TRUE);
   }
   for(s=0; s<NSEL; s++)
      if(item == (void *)&SelSub[s]) break;
   if(s == NSEL) return(FALSE);

   if(s != Active)
   {
      if(DoGroups || DoTorsion)
      {
         ReqMessage(DWindow,"Finish Move Group or Torsion first.",0);
      }
      else
      {
         if(Active) Leave();
         if(s) Enter(s);
         Want = Active;
         MakeDispArray();
         RefreshDisplay(1);
         Report();
      }
   }
   MenuState();
   return(TRUE);
}

/************************************************************************/
/*>void LxSelectAtoms(int s)
   -------------------------
*//**

   \param[in]     s        Render > Atom Selection's item: 0 All atoms,
                           1 CA atoms, 2 N, CA, C atoms, 3 N, CA, C, O
                           atoms

   A macro's SELECT (commands.c), as choosing the item: ticked, and
   that version of the molecule shown (lx_sel_menu()). The command has
   checked that the item can be chosen.

-  31.12.26 Original   By: CLAUDE
*/
void LxSelectAtoms(int s)
{
   if(s < 0 || s >= NSEL) return;
   lx_sel_menu((void *)&SelSub[s]);
}

/************************************************************************/
/*>void LxShowAtoms(int waters, int on)
   ------------------------------------
*//**

   \param[in]     waters   TRUE: Render > Waters; FALSE: Render > Atom
                           Selection > Hydrogens
   \param[in]     on       Shown (ticked) or hidden

   A macro's HYDROGENS, NOHYDROGENS, WATERS and NOWATERS (commands.c),
   as ticking or unticking the item (lx_sel_menu()).

-  31.12.26 Original   By: CLAUDE
*/
void LxShowAtoms(int waters, int on)
{
   struct MenuItem *item = waters ? &WItem : &HItem;

   lx_check(item, on);
   lx_sel_menu((void *)item);
}
