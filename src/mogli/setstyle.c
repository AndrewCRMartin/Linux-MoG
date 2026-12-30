/************************************************************************/
/**

   Program:    MoGLi
   \file       setstyle.c

   \version    V1.5.0
   \date       31.12.26
   \brief      Render > Set Style: a style and atom selection for
               atom types, residue types, zones and chains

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
   Render > Set Style is a requester laid out as Render > Set Colours
   is: rows for an atom type (with a trailing * as a wildcard), a
   residue type, a zone (Res1 to Res2, residue specifications as Set
   Colours' Zone takes them: colzone.c) and a chain. Each row has, in
   place of a colour, a Style (Wireframe, Ball and Stick or CPK; the
   Zone and Chain rows Cartoon too, 31.12.26: cartoon.c) and
   the Atoms to show (all, no waters, no hydrogens, a CA backbone, or
   N, CA, C, or N, CA, C, O), either of which may be left Unchanged.
   Apply gives the atoms of each row filled in their style and
   selection: the chain first, then the zone, the residue type and the
   atom type, as Set Colours does, so each may change part of the one
   before. Reset gives every atom Display As's style and shows them all
   again.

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
   A script's entries (MOG_GTK_SCRIPT): Atom 0, its Style 1 and Atoms 2;
   Type 3, 4, 5; Zone 6 and 7, 8, 9; Chain 10, 11, 12. A Style or Atoms
   is set by its item's number: Style 0 Unchanged, 1 Wireframe, 2 Ball
   and Stick, 3 CPK, 4 Cartoon (Zone and Chain); Atoms 0 Unchanged,
   1 All, 2 No waters, 3 No hydrogens, 4 CA backbone, 5 N, CA, C, 6 N,
   CA, C, O.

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

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_TRACE_MAX   4.2      /* A: most from one CA to the next */
#define LX_TRACE_LOOK  200      /* atoms to look on for the next CA*/
#define LX_STYLE_ROWS  4        /* Atom, Type, Zone, Chain         */
#define LX_STYLE_BUFF  8        /* each text field's room          */

/************************************************************************/
/* Globals
*/
/* One row's choices: its Style and Atoms, each an item's number
   (0 Unchanged) */
typedef struct
{
   int style,
       sel;
}  LXSTYLESPEC;

/* The requester's text fields, kept from one Apply to the next only
   if not applied, and its rows' choices, kept from one Set Style to
   the next */
static char sAtomType[LX_STYLE_BUFF],
            sResType[LX_STYLE_BUFF],
            sRes1[LX_STYLE_BUFF],
            sRes2[LX_STYLE_BUFF],
            sChain[LX_STYLE_BUFF];
static LXSTYLESPEC sRows[LX_STYLE_ROWS];

/************************************************************************/
/* Prototypes
*/
int RefreshDisplay(int flag);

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

   Set Style's Reset: every atom Display As's style, and shown.

-  27.12.26 Original   By: CLAUDE
*/
static void resetStyles(void)
{
   int j;

   for(j = 0; j < NAtom; j++)
   {
      mol[j].style  = 0;
      mol[j].sel    = LX_SEL_ALL;
      mol[j].hidden = FALSE;
   }
}

/************************************************************************/
/*>static void styleAtom(int j, void *data)
   ----------------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[in]     data     Its row's choices (LXSTYLESPEC)

   Gives atom j its row's Style and Atoms, unless Unchanged.

-  27.12.26 Original   By: CLAUDE
*/
static void styleAtom(int j, void *data)
{
   LXSTYLESPEC *spec = (LXSTYLESPEC *)data;

   if(spec->style)
   {
      mol[j].style = spec->style;          /* LX_WIREFRAME + 1 ...   */
   }
   if(spec->sel)
   {
      mol[j].sel    = spec->sel - 1;       /* LX_SEL_ALL ...         */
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
/*>static void styleByName(const char *typed, int residue,
                           LXSTYLESPEC *spec)
   -------------------------------------------------------
*//**

   \param[in]     typed    An atom type or residue type, as typed
   \param[in]     residue  TRUE: a residue type, its first 3 letters
                           compared (as SetResColour() does); FALSE: an
                           atom type, all of it, or up to a * (as
                           SetAtomColour() does)
   \param[in]     spec     The row's choices

   Set Style's Atom and Type rows: each atom of that type styled.

-  27.12.26 Original   By: CLAUDE
*/
static void styleByName(const char *typed, int residue,
                        LXSTYLESPEC *spec)
{
   char  name[LX_STYLE_BUFF],
        *star;
   int   len, j;

   upperCase(typed, name, (int)sizeof(name));
   if(residue)
   {
      len = 3;
   }
   else
   {
      len = ((star = strchr(name, '*')) != NULL) ? (int)(star - name)
                                                 : 4;
      if(len == 0) return;                 /* "*": none, as before   */
   }
   for(j = 0; j < NAtom; j++)
   {
      if(!strncmp(residue ? mol[j].resnam : mol[j].atnam, name,
                  (size_t)len))
         styleAtom(j, spec);
   }
}

/************************************************************************/
/*>static int styleChain(const char *typed, LXSTYLESPEC *spec)
   -----------------------------------------------------------
*//**

   \param[in]     typed    A chain's name, as typed
   \param[in]     spec     The row's choices
   \return                 FALSE, and a message, if it has no atoms

   Set Style's Chain row: each atom of the chain styled.

-  27.12.26 Original   By: CLAUDE
*/
static int styleChain(const char *typed, LXSTYLESPEC *spec)
{
   char name[LX_STYLE_BUFF],
        msg[64];
   int  j, n = 0;

   LxChainName(typed, name, (int)sizeof(name));
   for(j = 0; j < NAtom; j++)
   {
      if(strcmp(mol[j].chain, name)) continue;
      styleAtom(j, spec);
      n++;
   }
   if(n == 0)
   {
      snprintf(msg, sizeof(msg), "Chain: no atoms in chain %.40s",
               name);
      ReqMessage(DWindow, msg, 0);
   }
   return(n > 0);
}

/************************************************************************/
/*>static void styleZone(LXSTYLESPEC *spec)
   ----------------------------------------
*//**

   \param[in]     spec     The Zone row's choices

   Set Style's Zone row: each atom from Res1 to Res2 styled, or a
   message if they are not residues or are in different chains.

-  27.12.26 Original   By: CLAUDE
*/
static void styleZone(LXSTYLESPEC *spec)
{
   switch(LxZoneForEach(sRes1, sRes2, styleAtom, spec))
   {
   case 1:
      ReqMessage(DWindow, "Zone: not a residue (24, L24, 1.24, L24B)",
                 0);
      break;
   case 2:
      ReqMessage(DWindow, "Zone: Res1 and Res2 are in different chains",
                 0);
      break;
   }
}

/************************************************************************/
/*>static void applyStyles(void)
   -----------------------------
*//**

   Set Style's Apply: each row filled in, the widest first (chain,
   zone, residue type, atom type), so each may change part of the one
   before; then the text fields emptied.

-  27.12.26 Original   By: CLAUDE
*/
static void applyStyles(void)
{
   if(strlen(sChain))
      styleChain(sChain, &sRows[3]);
   if(strlen(sRes1) && strlen(sRes2))
      styleZone(&sRows[2]);
   if(strlen(sResType))
      styleByName(sResType, TRUE, &sRows[1]);
   if(strlen(sAtomType))
      styleByName(sAtomType, FALSE, &sRows[0]);
   sAtomType[0] = sResType[0] = sRes1[0] = sRes2[0] = sChain[0] = '\0';
}

/************************************************************************/
/*>static LxDialog *styleDialog(void)
   ----------------------------------
*//**

   \return                 Set Style's requester

   Its rows, as Set Colours' are laid out, each with a Style and Atoms
   list in place of a colour; and its Reset and Apply buttons.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Cartoon in the Zone and Chain rows
-  31.12.26 Worms in them too
*/
static LxDialog *styleDialog(void)
{
   static const char *const styles[] = {"Unchanged", "Wireframe",
                                        "Ball and Stick", "CPK", NULL},
                     *const cartoon[] = {"Unchanged", "Wireframe",
                                         "Ball and Stick", "CPK",
                                         "Cartoon", "Worms", NULL},
                     *const atoms[]  = {"Unchanged", "All",
                                        "No waters", "No hydrogens",
                                        "CA backbone", "N, CA, C",
                                        "N, CA, C, O", NULL},
                     *const *const items[2] = {styles, atoms},
                     *const *const wider[2] = {cartoon, atoms},
                     *const lists[2]    = {"Style", "Atoms"},
                     *const atNames[1]  = {"Atom Type"},
                     *const tyNames[1]  = {"Residue Type"},
                     *const zoNames[2]  = {"Res1", "Res2"},
                     *const chNames[1]  = {"Chain"};
   static const int size1[1] = {LX_STYLE_BUFF},
                    size2[2] = {LX_STYLE_BUFF, LX_STYLE_BUFF};
   void     *atom[1]  = {sAtomType},
            *type[1]  = {sResType},
            *zone[2]  = {sRes1, sRes2},
            *chain[1] = {sChain};
   int      *v[LX_STYLE_ROWS][2];
   LxDialog *d;
   int       r;

   for(r = 0; r < LX_STYLE_ROWS; r++)
   {
      v[r][0] = &sRows[r].style;
      v[r][1] = &sRows[r].sel;
   }
   d = lx_dialog_new("Set Style",
                     "Enter the data and choose the style and atoms "
                     "shown, then click \xe2\x80\x98" "Apply"
                     "\xe2\x80\x99 to make the changes, or "
                     "\xe2\x80\x98" "OK" "\xe2\x80\x99 to make them "
                     "and close (\xe2\x80\x98" "Cancel" "\xe2\x80\x99 "
                     "closes without making them).");
   LxDialogEntriesChoices(d, "Atom:", 1, atom, size1, atNames, 2, lists,
                          items, v[0]);
   LxDialogEntriesChoices(d, "Type:", 1, type, size1, tyNames, 2, lists,
                          items, v[1]);
   LxDialogEntriesChoices(d, "Zone:", 2, zone, size2, zoNames, 2, lists,
                          wider, v[2]);
   LxDialogEntriesChoices(d, "Chain:", 1, chain, size1, chNames, 2,
                          lists, wider, v[3]);
   lx_dialog_button(d, "_Reset", LX_USER);
   lx_dialog_button(d, "_Apply", LX_APPLY);
   return(d);
}

/************************************************************************/
/*>void LxSetStyle(void)
   ---------------------
*//**

   Render > Set Style: its requester, until OK or Cancel. Apply (and
   OK) styles what its rows give, Reset gives every atom Display As's
   style and shows them all; the display redrawn after each. Cancel
   puts the atoms' styles, and the rows' choices, back as they were
   when it was opened, though Apply or Reset has been pressed.

-  27.12.26 Original   By: CLAUDE
-  31.12.26 Cancel undoes Apply and Reset
*/
void LxSetStyle(void)
{
   LXSTYLESPEC rows[LX_STYLE_ROWS];
   ENTRY      *saved = LxAtomsSave();     /* for Cancel                */
   LxDialog   *d;
   int         r;

   memcpy(rows, sRows, sizeof(rows));
   sAtomType[0] = sResType[0] = sRes1[0] = sRes2[0] = sChain[0] = '\0';
   d = styleDialog();
   while((r = lx_dialog_run(d, "_OK", NULL)) != LX_CANCEL)
   {
      if(r == LX_USER)
      {
         resetStyles();
      }
      else
      {
         applyStyles();
         lx_dialog_reload(d);
      }
      RefreshDisplay(TRUE);
      if(r == LX_OK) break;
   }
   lx_dialog_free(d);
   if(r == LX_CANCEL)                      /* as it was before         */
   {
      LxAtomsRestore(saved, LX_SAVE_STYLES);
      memcpy(sRows, rows, sizeof(rows));
      RefreshDisplay(TRUE);
   }
   else
   {
      LxAtomsFree(saved);
   }
   RefreshDisplay(0);
}
