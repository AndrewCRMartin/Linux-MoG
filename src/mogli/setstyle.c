/************************************************************************/
/**

   Program:    MoGLi
   \file       setstyle.c

   \version    V2.3.0
   \date       01.01.27
   \brief      Render > Style and Colours: a style, atom selection
               and colour for chains, zones, residue types and atom
               types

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
   Render > Style and Colours (Set Style and Set Colours, before
   31.12.26) is a requester of Or or And (how its rows are combined),
   then rows for a chain, a zone (Res1-Res2, residue specifications
   as colzone.c takes them; one residue is a zone of itself), a
   residue type and an atom type (with a trailing * as a wildcard).
   Each field may be a comma-separated list ("N, CA, C", "L24-L30,
   L89-L97A"): any of its items (or). Each row has a Style
   (Wireframe, Ball and Stick or CPK; the Chain and Zone rows Cartoon
   and Worms too: cartoon.c) and, but for the Atom row, the Atoms to
   show (all, no waters, no hydrogens, a CA backbone, or N, CA, C, or
   N, CA, C, O), either of which may be left Unchanged; and a colour,
   used if its Set box is ticked (the Chain and Zone rows may have
   CPK colours, by atom type, in its place). With Or, Apply gives the
   atoms of each row filled in its style, selection and colour: the
   chain first, then the zone, the residue type and the atom type, so
   each may change part of the one before. With And, the atoms in
   every row filled in are given the top row's (Chain's); the other
   rows' Style, Atoms, Set and colour are greyed out. A zone that is
   not good (not residues, or Res1 and Res2 in different chains) is
   an error, and nothing is done. Under the rows, depth cueing's
   Dimming and Gradual dimming. Reset gives every atom Display As's
   style and the drawing colour, and shows them all again.

   An atom's style is its own (ENTRY's style) or, if it has none,
   Display As's (gDisplayAs); Display As takes every atom's own away
   (LxClearStyles()). Its selection (ENTRY's sel) hides it (ENTRY's
   hidden, in LX_HIDE(): not drawn, labelled or picked, nor its bonds)
   if it is not one of the atoms its Atoms keeps. A CA backbone's CA
   atoms are joined, each to the next CA in its chain if within
   LX_TRACE_MAX of it (LxTraceNext()), drawn as a bond.

**************************************************************************

   Usage:
   ======
   A script's entries (MOG_GTK_SCRIPT): Chain 0, its Style 1, Atoms 2
   and colour 3; Zone 4, 5, 6, 7; Type 8, 9, 10, 11; Atom 12, its Style
   13 and colour 14; Dimming 15. Toggles: Chain's Set 0 and CPK colours
   1, Zone's 2 and 3, Type's Set 4, Atom's Set 5, Gradual dimming 6.
   Choice 0 Or (0) or And (1); dialog 10 Reset. A Style or Atoms is
   set by its item's number:
   Style 0 Unchanged, 1 Wireframe, 2 Ball and Stick, 3 CPK, 4 Cartoon
   and 5 Worms (Chain and Zone); Atoms 0 Unchanged, 1 All, 2 No
   waters, 3 No hydrogens, 4 CA backbone, 5 N, CA, C, 6 N, CA, C, O.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    27.12.26 Original
-  V1.1.0    31.12.26 Cartoon (Zone and Chain); LxRawStyle()
                      By: CLAUDE
-  V1.2.0    31.12.26 Move Group and Torsion greyed out while any atom
                      shown is CPK or Cartoon (LxModifyAllowed(),
                      LxModifyMenus())   By: CLAUDE
-  V1.3.0    31.12.26 The whole Modify menu greyed out then
                      By: CLAUDE
-  V1.4.0    31.12.26 Cancel undoes Apply and Reset   By: CLAUDE
-  V1.5.0    31.12.26 Worms (Zone and Chain)   By: CLAUDE
-  V1.6.0    31.12.26 Rows Chain, Zone, Type, Atom; one Res1-Res2
                      field; lists in each field; Or and And; a zone's
                      chains checked; no Atoms in the Atom row
                      By: CLAUDE
-  V2.0.0    31.12.26 Render > Style and Colours: Set Colours' colours
                      (each row's, if Set; CPK colours for Chain and
                      Zone), Dimming and Gradual dimming here too
                      By: CLAUDE
-  V2.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V2.1.0    31.12.26 LxStyleCommand(), LxStyleReset(): the Style and
                      Colours commands   By: CLAUDE
-  V2.2.0    31.12.26 LxSetAtomStyle(): ATOMDISPLAY   By: CLAUDE
-  V2.3.0    01.01.27 Style's CPK is Spacefill   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_TRACE_MAX   4.2      /* A: most from one CA to the next     */
#define LX_TRACE_LOOK  200      /* atoms to look on for the next CA    */
#define LX_STYLE_ROWS  4        /* Chain, Zone, Type, Atom             */
#define LX_STYLE_BUFF  128      /* each text field's room              */
#define LX_STYLE_ITEMS 32       /* the most items in a field's list    */
#define LX_ROW_CHAIN   0        /* the rows, top to bottom             */
#define LX_ROW_ZONE    1
#define LX_ROW_TYPE    2
#define LX_ROW_ATOM    3
#define LX_COMBINE_OR  0        /* each row's atoms styled             */
#define LX_COMBINE_AND 1        /* the atoms in every row filled in    */

/************************************************************************/
/* Globals
*/
/* One row's choices: its Style and Atoms, each an item's number
   (0 Unchanged); its colour, TRUE if it is used (Set), and TRUE for
   CPK colours in its place
*/
typedef struct
{
   int style,
       sel,
       colour,
       set,
       cpk;
}  LXSTYLESPEC;

/* The requester's text fields (LX_ROW_CHAIN ...), kept from one Apply
   to the next only if not applied; its rows' choices and Or or And,
   kept from one Style and Colours to the next (the colours the
   drawing colour at first: sColoured); each row's first entry, its
   Set and CPK colours toggles (-1: none)
*/
static char        sText[LX_STYLE_ROWS][LX_STYLE_BUFF];
static LXSTYLESPEC sRows[LX_STYLE_ROWS];
static int         sCombine  = LX_COMBINE_OR,
                   sColoured = FALSE;
static const int   sFirst[LX_STYLE_ROWS] = {0, 4, 8, 12},
                   sSetOf[LX_STYLE_ROWS] = {0, 2, 4, 5},
                   sCpkOf[LX_STYLE_ROWS] = {1, 3, -1, -1};

/************************************************************************/
/* Prototypes
*/
int RefreshDisplay(int flag);
/* bioplib (src/bioplib/ParseRes.c; BOOL is a short)                   */
short blParseResSpec(char *spec, char *chain, int *resnum, char *insert);

static int  isNamed(int j, const char *const *names);
static int  selHides(int j, int sel);
static void resetStyles(void);
static void styleAtom(int j, const LXSTYLESPEC *spec);
static void upperCase(const char *in, char *out, int size);
static int  splitList(const char *text,
                      char items[LX_STYLE_ITEMS][LX_STYLE_BUFF]);
static int  splitZone(const char *item, char *res1, char *res2);
static const char *zoneError(const char *item);
static int  zonesGood(void);
static void markAtom(int j, void *data);
static void markName(const char *typed, int row, unsigned char *hit);
static void markChain(const char *typed, unsigned char *hit);
static int  markRow(int row, unsigned char *hit);
static int  applyStyles(void);
static int  colourEntry(int row);
static void rowsChanged(LxDialog *d, void *data);
static void addRows(LxDialog *d);
static LxDialog *styleDialog(int *dim, int *gradual);

/************************************************************************/
/*>int LxRawStyle(int j)
   ---------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 Its style as set: LX_WIREFRAME,
                           LX_BALLSTICK, LX_CPK, LX_CARTOON or
                           LX_WORMS

   Its own (Set Style), else Display As's.

-  27.12.26 Original (LxAtomStyle())   By: CLAUDE
-  31.12.26 LxRawStyle(): Cartoon too
-  31.12.26 Worms
*/
int LxRawStyle(int j)
{
   return(mol[j].style ? mol[j].style - 1 : gDisplayAs);
}

/************************************************************************/
/*>int LxAtomStyle(int j)
   ----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 How it is drawn as an atom: LX_WIREFRAME,
                           LX_BALLSTICK or LX_CPK

   Its style (LxRawStyle()), Cartoon and Worms taken as Wireframe: an
   amino acid's atoms are left out of the bonds and spheres where they
   are in the cartoon (LxIsCartoon()); others (a ligand, a water), and
   all during Move Group and Torsion, are drawn as Wireframe.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Cartoon as Wireframe
-  31.12.26 Worms too
*/
int LxAtomStyle(int j)
{
   int style = LxRawStyle(j);

   return((style == LX_CARTOON || style == LX_WORMS) ? LX_WIREFRAME
                                                      : style);
}

/************************************************************************/
/*>static int isNamed(int j, const char *const *names)
   ---------------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     names    Atom names, NULL after the last
   \return                 TRUE if atom j has one of them

-  27.12.26 Original   By: CLAUDE
*/
static int isNamed(int j, const char *const *names)
{
   for(; *names; names++)
   {
      if(!strcmp(mol[j].atnam, *names)) return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>static int selHides(int j, int sel)
   -----------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     sel      A selection: LX_SEL_ALL ... LX_SEL_NCACO
   \return                 TRUE if sel does not show atom j

   Hydrogens are atoms whose names start with H, and waters residues
   so named (LxIsWater()), as Render > Atom Selection has them.

-  27.12.26 Original   By: CLAUDE
*/
static int selHides(int j, int sel)
{
   static const char *const ca[]    = {"CA", NULL},
                     *const ncac[]  = {"N", "CA", "C", NULL},
                     *const ncaco[] = {"N", "CA", "C", "O", NULL};

   switch(sel)
   {
   case LX_SEL_NOWATER:
      return(LxIsWater(mol[j].resnam));
   case LX_SEL_NOH:
      return(mol[j].atnam[0] == 'H');
   case LX_SEL_CA:
      return(!isNamed(j, ca));
   case LX_SEL_NCAC:
      return(!isNamed(j, ncac));
   case LX_SEL_NCACO:
      return(!isNamed(j, ncaco));
   }
   return(FALSE);
}

/************************************************************************/
/*>int LxTraceNext(int j)
   ----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 The CA that atom j, a CA, is joined to in a
                           CA backbone; -1 if none

   The next CA after j in its chain, if either is in a CA backbone (Set
   Style's Atoms), both are shown, and they are no more than
   LX_TRACE_MAX apart (consecutive residues).

-  27.12.26 Original   By: CLAUDE
*/
int LxTraceNext(int j)
{
   static const char *const ca[] = {"CA", NULL};
   int    i;
   double dx, dy, dz;

   if(!isNamed(j, ca)) return(-1);
   for(i = j + 1; i < NAtom && i <= j + LX_TRACE_LOOK; i++)
   {
      if(strcmp(mol[i].chain, mol[j].chain)) return(-1);
      if(isNamed(i, ca)) break;
   }
   if(i >= NAtom || i > j + LX_TRACE_LOOK) return(-1);
   if(mol[j].sel != LX_SEL_CA && mol[i].sel != LX_SEL_CA) return(-1);
   if(LX_HIDE(j) || LX_HIDE(i)) return(-1);
   dx = mol[i].truex - mol[j].truex;
   dy = mol[i].truey - mol[j].truey;
   dz = mol[i].truez - mol[j].truez;
   if(dx * dx + dy * dy + dz * dz > LX_TRACE_MAX * LX_TRACE_MAX)
      return(-1);
   return(i);
}

/************************************************************************/
/*>int LxAnyStyled(void)
   ---------------------
*//**

   \return                 TRUE if any atom shown is Ball and Stick or
                           CPK, or joined in a CA backbone

   For the plots: FALSE, all Wireframe, is drawn as it always was.

-  27.12.26 Original   By: CLAUDE
*/
int LxAnyStyled(void)
{
   int j;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      if(LxAtomStyle(j) != LX_WIREFRAME || LxTraceNext(j) >= 0)
         return(TRUE);
   }
   return(FALSE);
}

/************************************************************************/
/*>int LxModifyAllowed(void)
   -------------------------
*//**

   \return                 TRUE if the Modify menu may be used: every
                           atom shown is Wireframe or Ball and Stick

   They are drawn only as bonds and balls: not CPK or a cartoon (a
   surface is hidden while they are on: surface.c).

-  31.12.26 Original   By: CLAUDE
*/
int LxModifyAllowed(void)
{
   int j, style;

   for(j = 0; j < NAtom; j++)
   {
      if(LX_HIDE(j)) continue;
      style = LxRawStyle(j);
      if(style == LX_CPK || style == LX_CARTOON || style == LX_WORMS)
         return(FALSE);
   }
   return(TRUE);
}

/************************************************************************/
/*>void LxModifyMenus(void)
   ------------------------
*//**

   The whole Modify menu greyed out if it may not be used
   (LxModifyAllowed()), else not; Move Group and Torsion greyed out
   too while Render > Atom Selection shows fewer atoms. Left as they
   are during Move Group or Torsion (GroupMenusOff() and GroupMenusOn()
   look after them then).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 The whole menu
*/
void LxModifyMenus(void)
{
   int on;

   if(DoGroups || DoTorsion) return;
   on = LxModifyAllowed();
   lx_menu_enable((unsigned)MenuNumModify, on);
   on = on && !LxAtomSelReduced();
   lx_menu_enable((unsigned)MenuNumMoveGroup, on);
   lx_menu_enable((unsigned)MenuNumTorsion,   on);
}

/************************************************************************/
/*>void LxClearStyles(void)
   ------------------------
*//**

   Every atom's own style taken away: each Display As's (Display As
   does this). What each shows (its selection) stays.

-  27.12.26 Original   By: CLAUDE
*/
void LxClearStyles(void)
{
   int j;

   for(j = 0; j < NAtom; j++)
   {
      mol[j].style = 0;
   }
}

/************************************************************************/
/*>static void resetStyles(void)
   -----------------------------
*//**

   Reset: every atom Display As's style, shown, and in the drawing
   colour, with its bonds (as Set Colours' Reset made them).

-  27.12.26 Original   By: CLAUDE
-  31.12.26 The drawing colour too
*/
static void resetStyles(void)
{
   int j, k;

   for(j = 0; j < NAtom; j++)
   {
      mol[j].style  = 0;
      mol[j].sel    = LX_SEL_ALL;
      mol[j].hidden = FALSE;
      mol[j].atcol  = LxColour(gDrawColour);
      for(k = 0; k < MAXLINK; k++)
         mol[j].colour[k] = LxColour(gDrawColour);
   }
}

/************************************************************************/
/*>static void styleAtom(int j, const LXSTYLESPEC *spec)
   -----------------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     spec     Its row's choices

   Gives atom j its row's Style and Atoms, unless Unchanged, and its
   colour (or its own CPK colour), with its bonds, if Set.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 The colour too
*/
static void styleAtom(int j, const LXSTYLESPEC *spec)
{
   int k;

   if(spec->set)
   {
      mol[j].atcol = spec->cpk ? LxAtomTypeColour(j) : spec->colour;
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = mol[j].atcol;
   }
   if(spec->style)
   {
      mol[j].style = spec->style;          /* LX_WIREFRAME + 1 ...     */
   }
   if(spec->sel)
   {
      mol[j].sel    = spec->sel - 1;       /* LX_SEL_ALL ...           */
      mol[j].hidden = selHides(j, mol[j].sel);
   }
}

/************************************************************************/
/*>static void upperCase(const char *in, char *out, int size)
   ----------------------------------------------------------
*//**

   \param[in]     in       A name as typed
   \param[out]    out      It in capitals, without spaces around it
   \param[in]     size     The room in out

-  27.12.26 Original   By: CLAUDE
*/
static void upperCase(const char *in, char *out, int size)
{
   int k;

   LxChainName(in, out, size);
   for(k = 0; out[k]; k++)
   {
      out[k] = (char)toupper((unsigned char)out[k]);
   }
}

/************************************************************************/
/*>static int splitList(const char *text,
                        char items[LX_STYLE_ITEMS][LX_STYLE_BUFF])
   ---------------------------------------------------------------
*//**

   \param[in]     text     A row's text field: a comma-separated list
                           ("N,CA,C", "Lys, Arg")
   \param[out]    items    Each item, without spaces around it
   \return                 How many (empty items left out; at most
                           LX_STYLE_ITEMS)

-  31.12.26 Original   By: CLAUDE
*/
static int splitList(const char *text,
                     char items[LX_STYLE_ITEMS][LX_STYLE_BUFF])
{
   const char *from = text, *comma;
   int         n = 0;
   size_t      len;

   while(n < LX_STYLE_ITEMS)
   {
      comma = strchr(from, ',');
      len   = comma ? (size_t)(comma - from) : strlen(from);
      if(len >= LX_STYLE_BUFF) len = LX_STYLE_BUFF - 1;
      memcpy(items[n], from, len);
      items[n][len] = '\0';
      LxChainName(items[n], items[n], LX_STYLE_BUFF); /* trimmed       */
      if(items[n][0]) n++;
      if(!comma) break;
      from = comma + 1;
   }
   return(n);
}

/************************************************************************/
/*>static int splitZone(const char *item, char *res1, char *res2)
   ---------------------------------------------------------------
*//**

   \param[in]     item     A zone, as typed: "L24-L30", or one residue
                           ("L24", the same as "L24-L24")
   \param[out]    res1     Its first residue
   \param[out]    res2     Its last
   \return                 FALSE if either is empty

   The '-' between them is the first after a digit, or after an
   insertion code following a digit ("L24A-L30"), so that a residue
   number may be negative ("L-3-L5").

-  31.12.26 Original   By: CLAUDE
*/
static int splitZone(const char *item, char *res1, char *res2)
{
   const char *dash = NULL;
   int         k;

   for(k = 1; item[k] && !dash; k++)
   {
      if(item[k] != '-') continue;
      if(isdigit((unsigned char)item[k - 1]) ||
         (k > 1 && isalpha((unsigned char)item[k - 1]) &&
          isdigit((unsigned char)item[k - 2])))
         dash = item + k;
   }
   if(!dash)
   {
      LxChainName(item, res1, LX_STYLE_BUFF);
      strcpy(res2, res1);
   }
   else
   {
      snprintf(res1, LX_STYLE_BUFF, "%.*s", (int)(dash - item), item);
      LxChainName(res1, res1, LX_STYLE_BUFF);
      LxChainName(dash + 1, res2, LX_STYLE_BUFF);
   }
   return(res1[0] && res2[0]);
}

/************************************************************************/
/*>static const char *zoneError(const char *item)
   ----------------------------------------------
*//**

   \param[in]     item     A zone, as typed
   \return                 NULL if it is good, else what is wrong:
                           Res1 or Res2 not a residue specification,
                           or their chains not the same (none in both
                           is the same)

-  31.12.26 Original   By: CLAUDE
*/
static const char *zoneError(const char *item)
{
   char res[2][LX_STYLE_BUFF], chain[2][LX_STYLE_BUFF],
        insert[2][LX_STYLE_BUFF];
   int  number, k;

   if(!splitZone(item, res[0], res[1]))
      return("is not Res1-Res2");
   for(k = 0; k < 2; k++)
   {
      chain[k][0] = '\0';
      if(!strpbrk(res[k], "0123456789") ||           /* "Q": no number */
         !blParseResSpec(res[k], chain[k], &number, insert[k]))
         return("is not a residue (24, L24, 1.24, L24B)");
   }
   if(strcmp(chain[0], chain[1]))
      return("has Res1 and Res2 in different chains");
   return(NULL);
}

/************************************************************************/
/*>static int zonesGood(void)
   --------------------------
*//**

   \return                 TRUE if every zone in the Zone row is good
                           (zoneError()); else FALSE, and an error
                           requester saying which is not

-  31.12.26 Original   By: CLAUDE
*/
static int zonesGood(void)
{
   char        items[LX_STYLE_ITEMS][LX_STYLE_BUFF], msg[160];
   const char *error;
   int         n, i;

   n = splitList(sText[LX_ROW_ZONE], items);
   for(i = 0; i < n; i++)
   {
      if((error = zoneError(items[i])) != NULL)
      {
         snprintf(msg, sizeof(msg), "Zone %.60s %.60s", items[i],
                  error);
         ReqMessage(DWindow, msg, 0);
         return(FALSE);
      }
   }
   return(TRUE);
}

/************************************************************************/
/*>static void markAtom(int j, void *data)
   ---------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in,out] data     The row's marks (unsigned char[NAtom])

   For LxZoneForEach(): atom j is in a zone.

-  31.12.26 Original   By: CLAUDE
*/
static void markAtom(int j, void *data)
{
   ((unsigned char *)data)[j] = 1;
}

/************************************************************************/
/*>static void markName(const char *typed, int row, unsigned char *hit)
   --------------------------------------------------------------------
*//**

   \param[in]     typed    An item of the Atom or Type row
   \param[in]     row      LX_ROW_ATOM: an atom type, all of it, or up
                           to a * (as SetAtomColour() does);
                           LX_ROW_TYPE: a residue type, its first 3
                           letters (as SetResColour() does)
   \param[in,out] hit      Each atom of that type marked

-  27.12.26 Original (styleByName())   By: CLAUDE
-  31.12.26 Marks, not styles
*/
static void markName(const char *typed, int row, unsigned char *hit)
{
   char  name[LX_STYLE_BUFF],
        *star;
   int   len, j;

   upperCase(typed, name, (int)sizeof(name));
   if(row == LX_ROW_TYPE)
   {
      len = 3;
   }
   else
   {
      len = ((star = strchr(name, '*')) != NULL) ? (int)(star - name)
                                                 : 4;
      if(len == 0) return;                /* "*": none, as before      */
   }
   for(j = 0; j < NAtom; j++)
   {
      if(!strncmp(row == LX_ROW_TYPE ? mol[j].resnam : mol[j].atnam,
                  name, (size_t)len))
         hit[j] = 1;
   }
}

/************************************************************************/
/*>static void markChain(const char *typed, unsigned char *hit)
   ------------------------------------------------------------
*//**

   \param[in]     typed    An item of the Chain row
   \param[in,out] hit      Each atom of the chain marked

   A message if the chain has no atoms.

-  27.12.26 Original (styleChain())   By: CLAUDE
-  31.12.26 Marks, not styles
*/
static void markChain(const char *typed, unsigned char *hit)
{
   char name[LX_STYLE_BUFF],
        msg[LX_STYLE_BUFF];
   int  j, n = 0;

   LxChainName(typed, name, (int)sizeof(name));
   for(j = 0; j < NAtom; j++)
   {
      if(strcmp(mol[j].chain, name)) continue;
      hit[j] = 1;
      n++;
   }
   if(n == 0)
   {
      snprintf(msg, sizeof(msg), "Chain: no atoms in chain %.60s",
               name);
      ReqMessage(DWindow, msg, 0);
   }
}

/************************************************************************/
/*>static int markRow(int row, unsigned char *hit)
   -----------------------------------------------
*//**

   \param[in]     row      LX_ROW_CHAIN ... LX_ROW_ATOM
   \param[out]    hit      Each atom marked 1 if it is one of the row's
                           items (any of them: they are or'ed), else 0
   \return                 FALSE if the row is empty

-  31.12.26 Original   By: CLAUDE
*/
static int markRow(int row, unsigned char *hit)
{
   char items[LX_STYLE_ITEMS][LX_STYLE_BUFF],
        res1[LX_STYLE_BUFF], res2[LX_STYLE_BUFF];
   int  n, i;

   memset(hit, 0, (size_t)NAtom);
   if((n = splitList(sText[row], items)) == 0) return(FALSE);
   for(i = 0; i < n; i++)
   {
      switch(row)
      {
      case LX_ROW_CHAIN:
         markChain(items[i], hit);
         break;
      case LX_ROW_ZONE:                    /* good: zonesGood()        */
         splitZone(items[i], res1, res2);
         LxZoneForEach(res1, res2, markAtom, hit);
         break;
      default:
         markName(items[i], row, hit);
         break;
      }
   }
   return(TRUE);
}

/************************************************************************/
/*>static int applyStyles(void)
   ----------------------------
*//**

   \return                 FALSE (nothing done) if a zone is not good:
                           an error requester (zonesGood())

   Style and Colours' Apply. Or: each row filled in, the widest first
   (chain, zone, residue type, atom type), so each may change part of
   the one before, its atoms given its Style, Atoms and colour. And:
   the atoms in every row filled in given the top row's (Chain's).
   Then the text fields emptied.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Lists in each row; Or or And
-  31.12.26 Colours
*/
static int applyStyles(void)
{
   unsigned char *hit[LX_STYLE_ROWS];
   int            filled[LX_STYLE_ROWS], row, j, all;

   if(!zonesGood()) return(FALSE);
   for(row = 0; row < LX_STYLE_ROWS; row++)
   {
      if((hit[row] = (unsigned char *)malloc((size_t)NAtom + 1)) == NULL)
      {
         while(row--) free(hit[row]);
         return(TRUE);
      }
      filled[row] = markRow(row, hit[row]);
   }
   for(j = 0; j < NAtom; j++)
   {
      if(sCombine == LX_COMBINE_AND)
      {
         for(all = FALSE, row = 0; row < LX_STYLE_ROWS; row++)
         {
            if(!filled[row]) continue;
            if(!(all = hit[row][j])) break;
         }
         if(all) styleAtom(j, &sRows[LX_ROW_CHAIN]);
      }
      else
      {
         for(row = 0; row < LX_STYLE_ROWS; row++)
            if(filled[row] && hit[row][j]) styleAtom(j, &sRows[row]);
      }
   }
   for(row = 0; row < LX_STYLE_ROWS; row++)
   {
      free(hit[row]);
      sText[row][0] = '\0';
   }
   return(TRUE);
}

/************************************************************************/
/*>static int colourEntry(int row)
   -------------------------------
*//**

   \param[in]     row      LX_ROW_CHAIN ... LX_ROW_ATOM
   \return                 Its colour button's entry number (after its
                           text field and lists: the Atom row has one)

-  31.12.26 Original   By: CLAUDE
*/
static int colourEntry(int row)
{
   return(sFirst[row] + (row == LX_ROW_ATOM ? 2 : 3));
}

/************************************************************************/
/*>static void rowsChanged(LxDialog *d, void *data)
   ------------------------------------------------
*//**

   \param[in,out] d        Style and Colours' requester
   \param[in]     data     Unused

   With And, the Style, Atoms, Set, colour and CPK colours of every
   row but the top (Chain's) greyed out (the top row's are used). A
   row's colour is greyed out unless Set is ticked, or while CPK
   colours is; CPK colours unless Set is.

-  31.12.26 Original (combineChanged())   By: CLAUDE
-  31.12.26 The colours, Set and CPK colours
*/
static void rowsChanged(LxDialog *d, void *data)
{
   int any = (LxDialogChoiceValue(d, 0) != LX_COMBINE_AND),
       row, on, set, cpk;

   (void)data;
   for(row = 0; row < LX_STYLE_ROWS; row++)
   {
      on  = (row == LX_ROW_CHAIN || any);
      set = on && LxDialogToggleActive(d, sSetOf[row]);
      cpk = sCpkOf[row] >= 0 && LxDialogToggleActive(d, sCpkOf[row]);
      LxDialogEntriesSensitive(d, sFirst[row] + 1, colourEntry(row) - 1,
                               on);
      LxDialogToggleSensitive(d, sSetOf[row], on);
      LxDialogEntriesSensitive(d, colourEntry(row), colourEntry(row),
                               set && !cpk);
      if(sCpkOf[row] >= 0) LxDialogToggleSensitive(d, sCpkOf[row], set);
   }
}

/************************************************************************/
/*>static void addRows(LxDialog *d)
   --------------------------------
*//**

   \param[in,out] d        Style and Colours' requester

   Its rows (Chain, Zone, Type, Atom), each a text field, a Style and
   Atoms list (the Atom row a Style alone), Set and a colour; CPK
   colours under the Chain and Zone rows' colours.

-  31.12.26 Original (from styleDialog())   By: CLAUDE
-  01.01.27 Style's CPK is Spacefill   By: CLAUDE
*/
static void addRows(LxDialog *d)
{
   static const char *const styles[] = {"Unchanged", "Wireframe",
                                        "Ball and Stick", "Spacefill",
                                        NULL},
                     *const cartoon[] = {"Unchanged", "Wireframe",
                                         "Ball and Stick", "Spacefill",
                                         "Cartoon", "Worms", NULL},
                     *const atoms[]  = {"Unchanged", "All",
                                        "No waters", "No hydrogens",
                                        "CA backbone", "N, CA, C",
                                        "N, CA, C, O", NULL},
                     *const *const items[2] = {styles, atoms},
                     *const *const wider[2] = {cartoon, atoms},
                     *const names[LX_STYLE_ROWS][1] =
                        {{"Chain"}, {"Res1-Res2"}, {"Residue Type"},
                         {"Atom Type"}},
                     *const labels[LX_STYLE_ROWS] =
                        {"Chain:", "Zone:", "Type:", "Atom:"};
   static const int size[1] = {LX_STYLE_BUFF};
   void            *buf[1];
   int             *v[2];
   int              r;

   for(r = 0; r < LX_STYLE_ROWS; r++)
   {
      v[0]   = &sRows[r].style;
      v[1]   = &sRows[r].sel;
      buf[0] = sText[r];
      LxDialogEntriesChoicesColour(d, labels[r], 1, buf, size,
                                   names[r],
                                   r == LX_ROW_ATOM ? 1 : 2,
                                   r <= LX_ROW_ZONE ? wider : items,
                                   v, &sRows[r].set,
                                   &sRows[r].colour);
      if(sCpkOf[r] >= 0)
         LxDialogToggleRight(d, "CPK colours (by atom type)",
                             &sRows[r].cpk, -1, -1);
   }
}

/************************************************************************/
/*>static LxDialog *styleDialog(int *dim, int *gradual)
   ----------------------------------------------------
*//**

   \param[in,out] dim      Dimming (%), its slider's
   \param[in,out] gradual  Gradual dimming, its check box's
   \return                 Style and Colours' requester

   Or and And (how the rows are combined), the columns' headings
   beside them, its rows (addRows()), Dimming and Gradual dimming;
   Reset at the bottom left and Apply.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Cartoon in the Zone and Chain rows
-  31.12.26 Worms in them too
-  31.12.26 Chain first; one zone field; lists; Or and And
-  31.12.26 Style and Colours: Set Colours' colours and dimming
*/
static LxDialog *styleDialog(int *dim, int *gradual)
{
   static const char *const combine[2] = {"Or", "And"},
                     *const heads[4]   = {"Style", "Atoms", "Set",
                                          "Colour"};
   static const int values[2] = {LX_COMBINE_OR, LX_COMBINE_AND};
   LxDialog        *d;

   d = lx_dialog_new("Style and Colours",
                     "Enter the data and choose the style, atoms "
                     "shown and colour (if Set is ticked), then "
                     "click \xe2\x80\x98" "Apply" "\xe2\x80\x99 to "
                     "make the changes, or \xe2\x80\x98" "OK"
                     "\xe2\x80\x99 to make them and close "
                     "(\xe2\x80\x98" "Cancel" "\xe2\x80\x99 closes "
                     "without making them). Each field may be a list "
                     "(N, CA, C); Or styles each row's atoms, And the "
                     "atoms in all of them.");
   lx_dialog_choice(d, "Rows:", &sCombine, 2, combine, values);
   LxDialogColumnHeads(d, 4, heads);
   addRows(d);
   LxDialogScaleToggle(d, "Dimming:", dim, 0, 100, "%",
                       "Gradual dimming", gradual);
   LxDialogButtonLeft(d, "_Reset", LX_USER);
   lx_dialog_button(d, "_Apply", LX_APPLY);
   LxDialogOnChange(d, rowsChanged, NULL);
   return(d);
}

/************************************************************************/
/*>void LxSetStyle(void)
   ---------------------
*//**

   Render > Style and Colours: its requester, until OK or Cancel.
   Apply (and OK) styles and colours what its rows give (a zone that
   is not good is an error, and the requester stays open) and sets the
   dimming; Reset gives every atom Display As's style and the drawing
   colour and shows them all; the display redrawn after each. Cancel
   puts the atoms' styles and colours, the rows' choices, Or or And
   and the dimming back as they were when it was opened, though Apply
   or Reset has been pressed.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Cancel undoes Apply and Reset
-  31.12.26 A zone not good keeps the requester open
-  31.12.26 Style and Colours: the colours and dimming
*/
void LxSetStyle(void)
{
   LXSTYLESPEC rows[LX_STYLE_ROWS];
   ENTRY      *saved;
   LxDialog   *d;
   int         r, row,
               combine = sCombine,
               dim     = LxDimming,
               gradual = gGradualDim,
               dimWas  = LxDimming,          /* for Cancel             */
               gradWas = gGradualDim;

   if(!sColoured)                         /* the drawing colour, first */
   {
      for(row = 0; row < LX_STYLE_ROWS; row++)
         sRows[row].colour = LxColour(gDrawColour);
      sColoured = TRUE;
   }
   saved = LxAtomsSave();                 /* for Cancel                */
   memcpy(rows, sRows, sizeof(rows));
   for(row = 0; row < LX_STYLE_ROWS; row++)
      sText[row][0] = '\0';
   sRows[LX_ROW_ATOM].sel = 0;             /* no Atoms in the Atom row */
   d = styleDialog(&dim, &gradual);
   while((r = lx_dialog_run(d, "_OK", NULL)) != LX_CANCEL)
   {
      if(r == LX_USER)
      {
         resetStyles();
      }
      else
      {
         if(!applyStyles()) continue;      /* an error: open again     */
         lx_dialog_reload(d);
      }
      LxDimming   = dim;
      gGradualDim = gradual;
      RefreshDisplay(TRUE);
      if(r == LX_OK) break;
   }
   lx_dialog_free(d);
   if(r == LX_CANCEL)                      /* as it was before         */
   {
      LxAtomsRestore(saved, LX_SAVE_STYLES | LX_SAVE_COLOURS);
      memcpy(sRows, rows, sizeof(rows));
      sCombine    = combine;
      LxDimming   = dimWas;
      gGradualDim = gradWas;
      RefreshDisplay(TRUE);
   }
   else
   {
      LxAtomsFree(saved);
   }
   RefreshDisplay(0);
}

/************************************************************************/
/*>const char *LxStyleCommand(const char *const text[4], int combine,
                              const LXSTYLECMD *cmd)
   -----------------------------------------------------------------
*//**

   \param[in]     text     The rows' text, as typed in the requester
                           (Chain, Zone, Type, Atom; NULL or "" for an
                           empty row): lists too ("N,CA,C")
   \param[in]     combine  FALSE: Or; TRUE: And
   \param[in]     cmd      The Style, Atoms and colour given the atoms
                           (for Or, each row filled in; for And, those
                           in every one)
   \return                 NULL if done; else what is wrong (nothing
                           done)

   A macro's CHAINSTYLE, ZONESTYLE, TYPESTYLE, ATOMSTYLE and STYLE
   (commands.c): Style and Colours' Apply (applyStyles()), the
   requester's own rows and Or or And as they were after it.

-  31.12.26 Original   By: CLAUDE
*/
const char *LxStyleCommand(const char *const text[4], int combine,
                           const LXSTYLECMD *cmd)
{
   static char  error[LX_STYLE_BUFF + 64];
   char         keepText[LX_STYLE_ROWS][LX_STYLE_BUFF],
                items[LX_STYLE_ITEMS][LX_STYLE_BUFF];
   LXSTYLESPEC  keepRows[LX_STYLE_ROWS];
   const char  *wrong;
   int          keepCombine = sCombine, row, n, i;

   memcpy(keepText, sText, sizeof(keepText));
   memcpy(keepRows, sRows, sizeof(keepRows));
   for(row = 0; row < LX_STYLE_ROWS; row++)
   {
      snprintf(sText[row], LX_STYLE_BUFF, "%s",
               text[row] ? text[row] : "");
      sRows[row].style  = cmd->style;
      sRows[row].sel    = (row == LX_ROW_ATOM) ? 0 : cmd->sel;
      sRows[row].colour = cmd->colour;
      sRows[row].set    = cmd->set;
      sRows[row].cpk    = cmd->cpk;
   }
   n = splitList(sText[LX_ROW_ZONE], items);
   for(i = 0, wrong = NULL; i < n && !wrong; i++)
   {
      if((wrong = zoneError(items[i])) != NULL)
      {
         snprintf(error, sizeof(error), "zone %.60s %s", items[i],
                  wrong);
         wrong = error;
      }
   }
   if(!wrong)
   {
      sCombine = combine ? LX_COMBINE_AND : LX_COMBINE_OR;
      applyStyles();
   }
   memcpy(sText, keepText, sizeof(keepText));
   memcpy(sRows, keepRows, sizeof(keepRows));
   sCombine = keepCombine;
   if(!wrong) RefreshDisplay(TRUE);
   return(wrong);
}

/************************************************************************/
/*>void LxStyleReset(void)
   -----------------------
*//**

   A macro's RESETSTYLES (commands.c): Style and Colours' Reset, every
   atom Display As's style, shown, and in the drawing colour.

-  31.12.26 Original   By: CLAUDE
*/
void LxStyleReset(void)
{
   resetStyles();
   RefreshDisplay(TRUE);
}

/************************************************************************/
/*>void LxSetAtomStyle(int j, int style, int sel)
   ----------------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     style    Its style: 0 Display As's, else LX_WIREFRAME
                           + 1 ... LX_WORMS + 1
   \param[in]     sel      Its Atoms: LX_SEL_ALL ... LX_SEL_NCACO

   An atom's Style and Colours style and Atoms set as they were saved
   (ATOMDISPLAY: File > Save, session.c), hidden if its Atoms hide it.

-  31.12.26 Original   By: CLAUDE
*/
void LxSetAtomStyle(int j, int style, int sel)
{
   mol[j].style  = style;
   mol[j].sel    = sel;
   mol[j].hidden = selHides(j, sel);
}
