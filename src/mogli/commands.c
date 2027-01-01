/************************************************************************/
/**

   Program:    MoGLi
   \file       commands.c

   \version    V1.3.0
   \date       01.01.27
   \brief      Macros' commands for the menus' and requesters' items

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
   The commands (keywords.c's sActions[]) that do in a macro what the
   menus' items and requesters do: File's (open, export, plot, quit),
   Display's (labels, centre, the view, its windows), Calculate's
   (distance, angle, torsion, view), Modify's (torsion, move group,
   bonds, labels), Render's (Display As, Colour By, Style and Colours,
   Atom Selection, Surface) and Macros > Run. Docs: docs/macros.md.

   Each is done as its item is, by the same code: a command is refused
   when its item is greyed out (LxMenuPathEnabled()), as in Move Group
   mode, and at start-up (but for the plot's settings). Where the item
   asks for a file, the command's file is taken (LxCommandFile());
   where it asks "Are you sure?", the command is (LxCommandYes()); where
   it waits for atoms to be clicked, the command's are taken
   (LxQueuePicks()). An atom is its residue (as ZONE takes it: 24, L24,
   1.24A) and its name: L24:CA. A chain's name keeps its case; a
   residue with no chain is one with no chain.

**************************************************************************

   Usage:
   ======
   LxCmdFile() ... LxCmdSurface(), from keywords.c's sActions[].

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE
-  V1.0.1    31.12.26 #n for an atom (File > Save's); an error's file
                      name up to 200 characters   By: CLAUDE
-  V1.1.0    01.01.27 The File menu's paths (LX_PATH_...)   By: CLAUDE
-  V1.2.0    01.01.27 DISPLAYAS CPK: Display As > Spacefill   By: CLAUDE
-  V1.3.0    01.01.27 OPENMOG: MoG File hidden   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <math.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"
#include "protos.h"
#include "keywords.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_CMD_MSG    280           /* an error's room                 */
#define LX_CMD_NAME   16            /* an atom's or residue's name     */
#define LX_CMD_SAME   0.01          /* degrees: SETTORSION's angle got */

/************************************************************************/
/* Globals
*/
/* bioplib (src/bioplib/ParseRes.c; BOOL is a short)                   */
short blParseResSpec(char *spec, char *chain, int *resnum, char *insert);

/* An error's text, for LxCommandError() to keep                       */
static char sMsg[LX_CMD_MSG];

/* The words commands take, in their items' order                      */
static const char *const sStyles[] = {"UNCHANGED", "WIREFRAME",
   "BALLSTICK", "CPK", "CARTOON", "WORMS", NULL};
static const char *const sSels[] = {"UNCHANGED", "ALL", "NOWATERS",
   "NOHYDROGENS", "CABACKBONE", "NCAC", "NCACO", NULL};
static const char *const sDisplayAs[] = {"Wireframe", "Ball and Stick",
   "Spacefill", "Cartoon", "Worms"};             /* Spacefill: was CPK */
static const char *const sColourBy[] = {"CHAIN", "RESIDUE", "ATOMTYPE",
   "SEQUENCE", NULL};
static const char *const sSelects[] = {"ALL", "CA", "NCAC", "NCACO",
   NULL};
static const char *const sSelItems[] = {"All atoms", "CA atoms",
   "N, CA, C atoms", "N, CA, C, O atoms"};
static const char *const sFormats[] = {"PNG", "PDF", "PSCOLOUR", "PSBW",
   "HPGL", NULL};
static const char *const sSurfaces[] = {"NONE", "VDW", "ACCESSIBLE",
   "CONNOLLY", NULL};
static const char *const sOrients[] = {"PORTRAIT", "LANDSCAPE", NULL};

/************************************************************************/
/* Prototypes
*/
int ImportStructure(int type);                  /* main.c              */
int ExportStructure(int type, int ask);

static int failWith(const char *what, const char *item);
static int wordOf(const char *text, const char *const *words);
static int ready(const char *path, int setup);
static int atomOf(const char *spec, int *atom);
static int atomsOf(int n, int *atoms);
static int withFile(const char *path, int setup, int mustExist);
static void fileDone(void);
static int plotSettings(int key);
static int displayAs(const char *text, int setup);
static int setTorsion(int setup);
static int endGroup(void);
static int moveGroup(int setup);
static int changeLabel(int setup);
static int styleWord(const char *text, const char *const *words,
                     const char *what, int *value);
static int styleRow(int key, int setup);
static int styleAnd(int setup);

/************************************************************************/
/*>static int failWith(const char *what, const char *item)
   -------------------------------------------------------
*//**

   \param[in]     what     What is wrong
   \param[in]     item     The parameter it is about (or NULL)
   \return                 FALSE (LxCommandError())

   The command's error, "what: item", kept in sMsg.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 An item (a file's name) up to 200 characters   By: CLAUDE
*/
static int failWith(const char *what, const char *item)
{
   if(item) snprintf(sMsg, sizeof(sMsg), "%s: %.200s", what, item);
   else     snprintf(sMsg, sizeof(sMsg), "%s", what);
   return(LxCommandError(sMsg));
}

/************************************************************************/
/*>static int wordOf(const char *text, const char *const *words)
   -------------------------------------------------------------
*//**

   \param[in]     text     A parameter
   \param[in]     words    The words it may be (NULL at the end)
   \return                 Its number in words (any case); -1 if none

-  31.12.26 Original   By: CLAUDE
*/
static int wordOf(const char *text, const char *const *words)
{
   int i;

   for(i = 0; words[i]; i++)
   {
      if(!strcasecmp(text, words[i])) return(i);
   }
   return(-1);
}

/************************************************************************/
/*>static int ready(const char *path, int setup)
   ---------------------------------------------
*//**

   \param[in]     path     The command's menu item ("Modify/Make Bond")
   \param[in]     setup    TRUE at start-up
   \return                 TRUE if it can be done now: not at start-up,
                           and the item can be chosen; else FALSE (the
                           command's error)

   Then the view given to the atoms first, as a menu item has it
   (LxGLBake()).

-  31.12.26 Original   By: CLAUDE
*/
static int ready(const char *path, int setup)
{
   if(setup) return(failWith("only in a macro", NULL));
   if(!LxMenuPathEnabled(path))
      return(failWith("cannot be done now (greyed out)", path));
   LxGLBake();
   return(TRUE);
}

/************************************************************************/
/*>static int atomOf(const char *spec, int *atom)
   ----------------------------------------------
*//**

   \param[in]     spec     An atom: its residue and name, L24:CA (a
                           residue as ZONE takes it: 24, L24, 1.24A);
                           or #n, the nth atom shown (File > Save's)
   \param[out]    atom     It (index into mol[])
   \return                 FALSE (the command's error) if there is no
                           such atom in the atoms shown now

   The chain as given (its case kept; none, none); the atom's name in
   any case.

-  31.12.26 Original   By: CLAUDE
-  31.12.26 #n   By: CLAUDE
*/
static int atomOf(const char *spec, int *atom)
{
   char  residue[SMALLBUFF], chain[SMALLBUFF], insert[SMALLBUFF],
         name[LX_CMD_NAME], *colon, *end;
   int   number, j, k;

   if(spec[0] == '#')                      /* #n: the nth atom shown   */
   {
      number = (int)strtol(spec + 1, &end, 10);
      if(end == spec + 1 || *end || number < 1 || number > NAtom)
         return(failWith("no such atom", spec));
      *atom = number - 1;
      return(TRUE);
   }

   snprintf(residue, sizeof(residue), "%s", spec);
   if((colon = strchr(residue, ':')) == NULL || !colon[1] ||
      strlen(colon + 1) >= sizeof(name))
      return(failWith("an atom is residue:name (L24:CA)", spec));
   *colon = '\0';
   for(k = 0; colon[k + 1]; k++)
      name[k] = (char)toupper((unsigned char)colon[k + 1]);
   name[k] = '\0';
   if(!strpbrk(residue, "0123456789") ||
      !blParseResSpec(residue, chain, &number, insert))
      return(failWith("not a residue (24, L24, 1.24, L24B)", spec));
   if(chain[0] == ' ') chain[0] = '\0'; /* none                        */
   for(j = 0; j < NAtom; j++)
   {
      if(mol[j].resnum == number && !strcmp(mol[j].chain, chain) &&
         (mol[j].insert[0] ? mol[j].insert[0] : ' ') == insert[0] &&
         !strcmp(mol[j].atnam, name))
      {
         *atom = j;
         return(TRUE);
      }
   }
   return(failWith("no such atom", spec));
}

/************************************************************************/
/*>static int atomsOf(int n, int *atoms)
   -------------------------------------
*//**

   \param[in]     n        How many atoms: the first n parameters
   \param[out]    atoms    They (indices into mol[])
   \return                 FALSE (the command's error) if one is not an
                           atom, or one is given twice

-  31.12.26 Original   By: CLAUDE
*/
static int atomsOf(int n, int *atoms)
{
   int i, k;

   for(i = 0; i < n; i++)
   {
      if(!atomOf(strparam[i], &atoms[i])) return(FALSE);
      for(k = 0; k < i; k++)
      {
         if(atoms[k] == atoms[i])
            return(failWith("an atom given twice", strparam[i]));
      }
   }
   return(TRUE);
}

/************************************************************************/
/*>static int withFile(const char *path, int setup, int mustExist)
   ---------------------------------------------------------------
*//**

   \param[in]     path     The command's menu item
   \param[in]     setup    TRUE at start-up
   \param[in]     mustExist  TRUE: the file (strparam[0]) is read
   \return                 TRUE if ready (the next file chooser takes
                           the file, a question is answered OK); FALSE
                           (the command's error) if not

   fileDone() after the item's code.

-  31.12.26 Original   By: CLAUDE
*/
static int withFile(const char *path, int setup, int mustExist)
{
   FILE *fp;

   if(!ready(path, setup)) return(FALSE);
   if(mustExist)
   {
      if((fp = fopen(strparam[0], "r")) == NULL)
         return(failWith("no such file", strparam[0]));
      fclose(fp);
   }
   LxCommandFile(strparam[0]);
   LxCommandYes(TRUE);
   return(TRUE);
}

/************************************************************************/
/*>static void fileDone(void)
   --------------------------
*//**

   The command's file and answers gone: the next chooser and question
   are shown.

-  31.12.26 Original   By: CLAUDE
*/
static void fileDone(void)
{
   LxCommandFile(NULL);
   LxCommandYes(FALSE);
}

/************************************************************************/
/*>int LxCmdFile(int key, int on, int setup)
   -----------------------------------------
*//**

   \param[in]     key      OPENMOG, OPENPDB, OPENCSSR, ADDFRAGMENT,
                           EXPORTPDB, EXPORTCSSR, RUN or QUIT
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   File > Open Coordinates', Modify > Add Fragment, File > Export
   Coordinates > Save As's, Macros > Run and File > Quit, with the
   file given.

-  31.12.26 Original   By: CLAUDE
-  01.01.27 The File menu's paths LX_PATH_OPEN, LX_PATH_SAVEAS
            By: CLAUDE
*/
int LxCmdFile(int key, int on, int setup)
{
   (void)on;
   switch(key)
   {
   case KW_OPENMOG:
               /* MoG File hidden (01.01.27): Open Coordinates checked */
      if(!withFile(LX_PATH_OPEN, setup, TRUE)) return(FALSE);
      OpenFile(NULL);
      break;
   case KW_OPENPDB:
   case KW_OPENCSSR:
      if(!withFile(key == KW_OPENPDB ? LX_PATH_OPEN "/PDB File"
                                     : LX_PATH_OPEN "/CSSR File",
                   setup, TRUE))
         return(FALSE);
      ImportStructure(key == KW_OPENPDB ? 0 : 1);
      break;
   case KW_ADDFRAGMENT:
      if(!withFile("Modify/Add Fragment", setup, TRUE)) return(FALSE);
      AddFile(NULL);
      break;
   case KW_EXPORTPDB:
   case KW_EXPORTCSSR:
      if(!withFile(key == KW_EXPORTPDB ? LX_PATH_SAVEAS "/PDB File"
                                       : LX_PATH_SAVEAS "/CSSR File",
                   setup, FALSE))
         return(FALSE);
      ExportStructure(key == KW_EXPORTPDB ? 0 : 1, TRUE);
      break;
   case KW_RUN:
      if(!withFile("Macros/Run", setup, TRUE)) return(FALSE);
      fileDone();
      if(!LxRunMacro(strparam[0]))
         return(failWith("macros run within macros too deep",
                         strparam[0]));
      return(TRUE);
   default:                                         /* QUIT            */
      if(!ready("File/Quit", setup)) return(FALSE);
      QuitProgram(NULL);
      break;
   }
   fileDone();
   return(TRUE);
}

/************************************************************************/
/*>static int plotSettings(int key)
   --------------------------------
*//**

   \param[in]     key      PAPER, PAPERSIZE, MARGIN, PLOTFIT,
                           NOPLOTFIT, ATOMOUTLINES, NOATOMOUTLINES,
                           PLOTBACKGROUND, NOPLOTBACKGROUND or PNGSIZE
   \return                 FALSE (the command's error) if a parameter
                           is not right

   File > Plot's settings, for the next plot (the requester's or
   PLOT's).

-  31.12.26 Original   By: CLAUDE
*/
static int plotSettings(int key)
{
   int landscape;

   switch(key)
   {
   case KW_PAPER:
      if((landscape = wordOf(strparam[1], sOrients)) < 0)
         return(failWith("PORTRAIT or LANDSCAPE", strparam[1]));
      if(!LxPlotPaper(strparam[0], landscape))
         return(failWith("A3, A4, A5, B4, B5, Letter, Legal or Tabloid",
                         strparam[0]));
      break;
   case KW_PAPERSIZE:
      if(floatparam[0] <= 0.0 || floatparam[1] <= 0.0)
         return(failWith("a size must be more than 0", NULL));
      LxPlotPaperSize(floatparam[0], floatparam[1]);
      break;
   case KW_MARGIN:
      if(floatparam[0] < 0.0)
         return(failWith("a margin must be 0 or more", NULL));
      LxPlotMargin(floatparam[0]);
      break;
   case KW_PNGSIZE:
      if(!LxPlotPngSize((int)floatparam[0], (int)floatparam[1]))
         return(failWith("pixels must be 1 to 10000 each way (or 0 0)",
                         NULL));
      break;
   default:
      if(key == KW_PLOTFIT || key == KW_NOPLOTFIT)
         gPlotFit = (key == KW_PLOTFIT);
      else if(key == KW_ATOMOUTLINES || key == KW_NOATOMOUTLINES)
         gPlotAtomOutlines = (key == KW_ATOMOUTLINES);
      else
         gPlotBackground = (key == KW_PLOTBACKGROUND);
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdPlot(int key, int on, int setup)
   -----------------------------------------
*//**

   \param[in]     key      PLOT, or a setting (plotSettings())
   \param[in]     on       Unused (off is the keyword's pair)
   \param[in]     setup    TRUE at start-up (PLOT: an error)
   \return                 FALSE for an error

   File > Plot: PLOT format file (PNG, PDF, PSCOLOUR, PSBW or HPGL),
   with the settings as they are; the settings at start-up too.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdPlot(int key, int on, int setup)
{
   int format;

   (void)on;
   if(key != KW_PLOT) return(plotSettings(key));
   if((format = wordOf(strparam[0], sFormats)) < 0)
      return(failWith("PNG, PDF, PSCOLOUR, PSBW or HPGL", strparam[0]));
   strcpy(strparam[0], strparam[1]);                /* the file        */
   if(!withFile("File/Plot", setup, FALSE)) return(FALSE);
   LxPlotCommand(format);
   fileDone();
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdDisplay(int key, int on, int setup)
   --------------------------------------------
*//**

   \param[in]     key      LABELS, LABEL, UNLABEL, CENTRE, RECENTRE,
                           ORIENTATE, SETVIEW, RESULTSWINDOW,
                           NORESULTSWINDOW, SEQUENCEWINDOW or
                           NOSEQUENCEWINDOW
   \param[in]     on       Unused (off is the keyword's pair)
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   The Display menu's items: Labels > All Atoms, All residues and Off
   (LABELS ALL, RESIDUES or OFF); an atom's label on or off, as a click
   does; Centre on atom; Recentre; Orientate; Set View (its matrix,
   row by row); Window > Results and Sequence.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdDisplay(int key, int on, int setup)
{
   static const char *const labels[] = {"ALL", "RESIDUES", "OFF", NULL};
   static const char *const paths[] = {"Display/Labels/All Atoms",
      "Display/Labels/All residues", "Display/Labels/Off"};
   REAL matrix[3][3];
   int  which, atom, k;

   (void)on;
   switch(key)
   {
   case KW_LABELS:
      if((which = wordOf(strparam[0], labels)) < 0)
         return(failWith("ALL, RESIDUES or OFF", strparam[0]));
      if(!ready(paths[which], setup)) return(FALSE);
      if(which == 0)      LabAllAtoms(NULL);
      else if(which == 1) LxLabelResidues();
      else                LabelsOff(NULL);
      break;
   case KW_LABEL:
   case KW_UNLABEL:
      if(setup) return(failWith("only in a macro", NULL));
      if(!atomOf(strparam[0], &atom)) return(FALSE);
      mol[atom].label = (key == KW_LABEL);
      RefreshDisplay(TRUE);                /* erased: a label gone     */
      break;
   case KW_CENTRE:
      if(!ready("Display/Centre on atom", setup) ||
         !atomOf(strparam[0], &atom))
         return(FALSE);
      LxQueuePicks(1, &atom);
      CentreAtom(NULL);
      LxQueuePicks(0, NULL);
      break;
   case KW_RECENTRE:
      if(!ready("Display/Recentre", setup)) return(FALSE);
      LxRecentre();
      break;
   case KW_ORIENTATE:
      if(!ready("Display/Orientate", setup)) return(FALSE);
      LxOrientate();
      break;
   case KW_SETVIEW:
      if(!ready("Display/Set View", setup)) return(FALSE);
      for(k = 0; k < 9; k++) matrix[k / 3][k % 3] = floatparam[k];
      if(NAtom) ApplyMatrix(matrix);
      RefreshDisplay(0);
      break;
   case KW_RESULTSWINDOW:
   case KW_SEQUENCEWINDOW:
      if(!ready(key == KW_RESULTSWINDOW ? "Display/Window/Results"
                                        : "Display/Window/Sequence",
                setup))
         return(FALSE);
      if(key == KW_RESULTSWINDOW) LxPopoutResults();
      else                        LxSequenceWindow();
      break;
   default:                                 /* the windows closed      */
      if(setup) return(failWith("only in a macro", NULL));
      if(key == KW_NORESULTSWINDOW) LxResultsClose();
      else                          LxSequenceClose();
      LxMenuTickFor(key == KW_NORESULTSWINDOW ? LxPopoutResults
                                              : LxSequenceWindow,
                    FALSE);
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdCalculate(int key, int on, int setup)
   ----------------------------------------------
*//**

   \param[in]     key      DISTANCE, ANGLE, TORSION or SHOWVIEW
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   Calculate > Distance, Angle and Torsion of the atoms given (in the
   results, as the items show them; and Lua's function returns it:
   LxCommandResult()); Calculate > View.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdCalculate(int key, int on, int setup)
{
   static const char *const paths[] = {"Calculate/Distance",
      "Calculate/Angle", "Calculate/Torsion"};
   int atoms[4], n;

   (void)on;
   if(key == KW_SHOWVIEW)
   {
      if(!ready("Calculate/View", setup)) return(FALSE);
      CalcView(NULL);
      return(TRUE);
   }
   n = (key == KW_DISTANCE) ? 2 : (key == KW_ANGLE) ? 3 : 4;
   if(!ready(paths[n - 2], setup) || !atomsOf(n, atoms))
      return(FALSE);
   LxCommandResult(LxMeasureAtoms(n, atoms, TRUE));
   return(TRUE);
}

/************************************************************************/
/*>static int moveGroup(int setup)
   -------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   MOVEGROUP atom: Modify > Move Group, the group of the atom given,
   until ENDGROUP; ROTATE, TRANSLATE and the like move it meanwhile.

-  31.12.26 Original   By: CLAUDE
*/
static int moveGroup(int setup)
{
   int atom;

   if(!ready("Modify/Move Group", setup) ||
      !atomOf(strparam[0], &atom))
      return(FALSE);
   lx_check(&MenuGroup, TRUE);                 /* as chosen: ticked    */
   LxQueuePicks(1, &atom);
   MoveAtoms(NULL);
   LxQueuePicks(0, NULL);
   if(!DoGroups) return(failWith("not in Move Group mode", NULL));
   return(TRUE);
}

/************************************************************************/
/*>static int endGroup(void)
   -------------------------
*//**

   \return                 FALSE (the command's error) if in neither
                           mode

   ENDGROUP: Move Group or Torsion mode ended, as unticking the item.

-  31.12.26 Original   By: CLAUDE
*/
static int endGroup(void)
{
   if(DoGroups)
   {
      Uncheck(&MenuGroup);
      MoveAtoms(NULL);
   }
   else if(DoTorsion)
   {
      Uncheck(&MenuTorsion);
      SetTor(NULL);
   }
   else
   {
      return(failWith("not in Move Group or Torsion mode", NULL));
   }
   return(TRUE);
}

/************************************************************************/
/*>static int setTorsion(int setup)
   --------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   SETTORSION a b c d degrees: Modify > Torsion, its four atoms the
   ones given (the atoms beyond c turned, about b-c), the torsion
   turned until a-b-c-d is the angle given (-180 to 180), then
   Torsion mode ended. Lua's function returns the angle it is.

-  31.12.26 Original   By: CLAUDE
*/
static int setTorsion(int setup)
{
   int   atoms[4];
   REAL  keep = rotstep;
   double want, delta, now;
   char  *end;

   if(!ready("Modify/Torsion", setup) || !atomsOf(4, atoms))
      return(FALSE);
   want = strtod(strparam[4], &end);
   if(end == strparam[4] || *end)
      return(failWith("an angle is a number", strparam[4]));
   lx_check(&MenuTorsion, TRUE);               /* as chosen: ticked    */
   LxQueuePicks(4, atoms);
   SetTor(NULL);
   LxQueuePicks(0, NULL);
   if(!DoTorsion) return(failWith("no torsion about these atoms", NULL));
   now   = LxMeasureAtoms(4, atoms, FALSE);
   delta = fmod(want - now + 540.0, 360.0) - 180.0;  /* -180 to 180    */
   rotstep = delta; /* SpinTor()'s step                                */
   SpinTor(1);
   SpinTorTrue(1);
   now = LxMeasureAtoms(4, atoms, FALSE);
   if(fabs(fmod(want - now + 540.0, 360.0) - 180.0) > LX_CMD_SAME)
   {
      rotstep = -2.0 * delta;               /* it went the other way   */
      SpinTor(1);
      SpinTorTrue(1);
      now = LxMeasureAtoms(4, atoms, FALSE);
   }
   rotstep = keep;
   endGroup();
   LxCommandResult(now);
   return(TRUE);
}

/************************************************************************/
/*>static int changeLabel(int setup)
   ---------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   CHANGELABEL atom name residue number chain: Modify > Change Label,
   the atom given labelled as given (its case kept; chain - for none).

-  31.12.26 Original   By: CLAUDE
*/
static int changeLabel(int setup)
{
   int  atom, number;
   char *end;

   if(!ready("Modify/Change Label", setup) ||
      !atomOf(strparam[0], &atom))
      return(FALSE);
   number = (int)strtol(strparam[3], &end, 10);
   if(end == strparam[3] || *end)
      return(failWith("a residue number is a whole number",
                      strparam[3]));
   if(strlen(strparam[1]) > 4 || strlen(strparam[2]) > 4)
      return(failWith("a name is 4 characters at most", NULL));
   if(strlen(strparam[4]) != 1)
      return(failWith("a chain is one character (- for none)",
                      strparam[4]));
   strcpy(mol[atom].atnam,  strparam[1]);
   strcpy(mol[atom].resnam, strparam[2]);
   mol[atom].resnum   = number;
   mol[atom].chain[0] = (strparam[4][0] == '-') ? '\0' : strparam[4][0];
   mol[atom].chain[1] = '\0';
   RefreshDisplay(1);
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdModify(int key, int on, int setup)
   -------------------------------------------
*//**

   \param[in]     key      SETTORSION, MOVEGROUP, ENDGROUP, BOND,
                           UNBOND, KILLUNLINKED or CHANGELABEL
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   The Modify menu's items, with the atoms given: Torsion, Move Group
   (and its end), Make Bond, Break Bond, Kill Unlinked (without asking)
   and Change Label.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdModify(int key, int on, int setup)
{
   int atoms[2];

   (void)on;
   switch(key)
   {
   case KW_SETTORSION:
      return(setTorsion(setup));
   case KW_MOVEGROUP:
      return(moveGroup(setup));
   case KW_ENDGROUP:
      if(setup) return(failWith("only in a macro", NULL));
      return(endGroup());
   case KW_CHANGELABEL:
      return(changeLabel(setup));
   case KW_KILLUNLINKED:
      if(!ready("Modify/Kill Unlinked", setup)) return(FALSE);
      LxCommandYes(TRUE);
      KillUnlinked(NULL);
      LxCommandYes(FALSE);
      return(TRUE);
   default:                                   /* BOND, UNBOND          */
      if(!ready(key == KW_BOND ? "Modify/Make Bond"
                               : "Modify/Break Bond", setup) ||
         !atomsOf(2, atoms))
         return(FALSE);
      LxCommandYes(TRUE);                     /* a long bond: made     */
      LxQueuePicks(2, atoms);
      if(key == KW_BOND) BondMake(NULL);
      else               BondBreak(NULL);
      LxQueuePicks(0, NULL);
      LxCommandYes(FALSE);
      return(TRUE);
   }
}

/************************************************************************/
/*>static int displayAs(const char *text, int setup)
   -------------------------------------------------
*//**

   \param[in]     text     WIREFRAME, BALLSTICK, CPK, CARTOON or WORMS
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   DISPLAYAS: Render > Display As's item (CPK: Spacefill).

-  31.12.26 Original   By: CLAUDE
-  01.01.27 Display As > CPK is Spacefill   By: CLAUDE
*/
static int displayAs(const char *text, int setup)
{
   static void (*const fns[])(void) = {LxWireframe, LxBallAndStick,
                                       LxCPK, LxCartoon, LxWorms};
   char path[64];
   int  which = wordOf(text, sStyles) - 1;

   if(which < 0)
      return(failWith("WIREFRAME, BALLSTICK, CPK, CARTOON or WORMS",
                      text));
   snprintf(path, sizeof(path), "Render/Display As/%s",
            sDisplayAs[which]);
   if(!ready(path, setup)) return(FALSE);
   fns[which]();
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdRender(int key, int on, int setup)
   -------------------------------------------
*//**

   \param[in]     key      DISPLAYAS, COLOURBY, SELECT, HYDROGENS,
                           NOHYDROGENS, WATERS or NOWATERS
   \param[in]     on       Unused (off is the keyword's pair)
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   The Render menu's items: Display As, Colour By (CHAIN, RESIDUE,
   ATOMTYPE or SEQUENCE), Atom Selection (ALL, CA, NCAC or NCACO),
   Atom Selection > Hydrogens and Waters.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdRender(int key, int on, int setup)
{
   static void (*const colourBy[])(void) = {LxColourByChain,
      LxColourByResidue, LxColourByAtomType, LxColourBySequence};
   static const char *const colourItems[] = {"Chain", "Residue",
      "Atom Type", "Sequence"};
   char path[64];
   int  which;

   (void)on;
   switch(key)
   {
   case KW_DISPLAYAS:
      return(displayAs(strparam[0], setup));
   case KW_COLOURBY:
      if((which = wordOf(strparam[0], sColourBy)) < 0)
         return(failWith("CHAIN, RESIDUE, ATOMTYPE or SEQUENCE",
                         strparam[0]));
      snprintf(path, sizeof(path), "Render/Colour By/%s",
               colourItems[which]);
      if(!ready(path, setup)) return(FALSE);
      colourBy[which]();
      break;
   case KW_SELECT:
      if((which = wordOf(strparam[0], sSelects)) < 0)
         return(failWith("ALL, CA, NCAC or NCACO", strparam[0]));
      snprintf(path, sizeof(path), "Render/Atom Selection/%s",
               sSelItems[which]);
      if(!ready(path, setup)) return(FALSE);
      LxSelectAtoms(which);
      break;
   case KW_HYDROGENS:
   case KW_NOHYDROGENS:
      if(!ready("Render/Atom Selection/Hydrogens", setup)) return(FALSE);
      LxShowAtoms(FALSE, key == KW_HYDROGENS);
      break;
   default:                                   /* WATERS, NOWATERS      */
      if(!ready("Render/Waters", setup)) return(FALSE);
      LxShowAtoms(TRUE, key == KW_WATERS);
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int styleWord(const char *text, const char *const *words,
                        const char *what, int *value)
   ----------------------------------------------------------------
*//**

   \param[in]     text     A Style or Atoms parameter
   \param[in]     words    sStyles or sSels
   \param[in]     what     The words, for the error
   \param[out]    value    Its item's number (0 UNCHANGED)
   \return                 FALSE (the command's error) if not one

-  31.12.26 Original   By: CLAUDE
*/
static int styleWord(const char *text, const char *const *words,
                     const char *what, int *value)
{
   if((*value = wordOf(text, words)) < 0) return(failWith(what, text));
   return(TRUE);
}

/************************************************************************/
/*>static int styleRow(int key, int setup)
   ---------------------------------------
*//**

   \param[in]     key      CHAINSTYLE, ZONESTYLE, TYPESTYLE or
                           ATOMSTYLE
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   One row of Style and Colours, applied: its text (a list too:
   "L24-L30,L40"), Style and (but for ATOMSTYLE) Atoms; its colour
   unchanged (ATOM, TYPE, ZONE and CHAIN colour them).

-  31.12.26 Original   By: CLAUDE
*/
static int styleRow(int key, int setup)
{
   const char *text[4] = {NULL, NULL, NULL, NULL}, *error;
   LXSTYLECMD  cmd;
   int         row = key - KW_CHAINSTYLE;

   if(!ready("Render/Style and Colours", setup) ||
      !styleWord(strparam[1], sStyles, "UNCHANGED, WIREFRAME, "
                 "BALLSTICK, CPK, CARTOON or WORMS", &cmd.style))
      return(FALSE);
   cmd.sel = 0;
   if(key != KW_ATOMSTYLE &&
      !styleWord(strparam[2], sSels, "UNCHANGED, ALL, NOWATERS, "
                 "NOHYDROGENS, CABACKBONE, NCAC or NCACO", &cmd.sel))
      return(FALSE);
   if(cmd.style > LX_CPK + 1 && key != KW_CHAINSTYLE &&
      key != KW_ZONESTYLE)
      return(failWith("CARTOON and WORMS are for chains and zones",
                      NULL));
   cmd.colour = 0;
   cmd.set    = FALSE;
   cmd.cpk    = FALSE;
   text[row]  = strparam[0];
   if((error = LxStyleCommand(text, FALSE, &cmd)) != NULL)
      return(failWith(error, NULL));
   return(TRUE);
}

/************************************************************************/
/*>static int styleAnd(int setup)
   ------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   STYLE chain zone type atom style atoms colour: Style and Colours
   with And, the atoms in every row given (- for an empty row) given
   the Style, Atoms and colour (#RRGGBB, CPK or - for unchanged).

-  31.12.26 Original   By: CLAUDE
*/
static int styleAnd(int setup)
{
   const char *text[4], *error;
   LXSTYLECMD  cmd;
   int         row, any = FALSE;

   if(!ready("Render/Style and Colours", setup) ||
      !styleWord(strparam[4], sStyles, "UNCHANGED, WIREFRAME, "
                 "BALLSTICK, CPK, CARTOON or WORMS", &cmd.style) ||
      !styleWord(strparam[5], sSels, "UNCHANGED, ALL, NOWATERS, "
                 "NOHYDROGENS, CABACKBONE, NCAC or NCACO", &cmd.sel))
      return(FALSE);
   for(row = 0; row < 4; row++)
   {
      text[row] = strcmp(strparam[row], "-") ? strparam[row] : NULL;
      if(text[row]) any = TRUE;
   }
   if(!any) return(failWith("no chain, zone, type or atom given", NULL));
   cmd.set = strcmp(strparam[6], "-") != 0;
   cmd.cpk = !strcasecmp(strparam[6], "CPK");
   cmd.colour = 0;
   if(cmd.set && !cmd.cpk && !LxParseColour(strparam[6], &cmd.colour))
      return(failWith("a colour is #RRGGBB, CPK or -", strparam[6]));
   if((error = LxStyleCommand(text, TRUE, &cmd)) != NULL)
      return(failWith(error, NULL));
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdStyle(int key, int on, int setup)
   ------------------------------------------
*//**

   \param[in]     key      CHAINSTYLE, ZONESTYLE, TYPESTYLE, ATOMSTYLE,
                           STYLE or RESETSTYLES
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   Render > Style and Colours: a row applied (Or), all four (And), or
   Reset.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdStyle(int key, int on, int setup)
{
   (void)on;
   if(key == KW_STYLE) return(styleAnd(setup));
   if(key != KW_RESETSTYLES) return(styleRow(key, setup));
   if(!ready("Render/Style and Colours", setup)) return(FALSE);
   LxStyleReset();
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdSurface(int key, int on, int setup)
   --------------------------------------------
*//**

   \param[in]     key      SURFACE, PROBE, TRANSPARENCY, SURFACECOLOUR,
                           SURFACEALL or NOSURFACEALL
   \param[in]     on       Unused (off is the keyword's pair)
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   Render > Surface's requester, one setting changed and applied: the
   surface (NONE, VDW, ACCESSIBLE or CONNOLLY), the probe's radius
   (A), the transparency (%), the colour (#RRGGBB, or ATOMS: Colour by
   the atoms) and All atoms.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdSurface(int key, int on, int setup)
{
   LXSURFSET   set;
   const char *error;

   (void)on;
   if(!ready("Render/Surface", setup)) return(FALSE);
   LxSurfaceGet(&set);
   switch(key)
   {
   case KW_SURFACE:
      if((set.type = wordOf(strparam[0], sSurfaces)) < 0)
         return(failWith("NONE, VDW, ACCESSIBLE or CONNOLLY",
                         strparam[0]));
      break;
   case KW_PROBE:
      set.probe = floatparam[0];
      break;
   case KW_TRANSPARENCY:
      set.clear = (int)floor(floatparam[0] + 0.5);
      if(floatparam[0] < 0.0 || floatparam[0] > 100.0) set.clear = -1;
      break;
   case KW_SURFACECOLOUR:
      set.byAtom = !strcasecmp(strparam[0], "ATOMS");
      if(!set.byAtom && !LxParseColour(strparam[0], &set.colour))
         return(failWith("a colour is #RRGGBB or ATOMS", strparam[0]));
      break;
   default:
      set.all = (key == KW_SURFACEALL);
      break;
   }
   if((error = LxSurfaceSet(&set)) != NULL)
      return(failWith(error, NULL));
   return(TRUE);
}
