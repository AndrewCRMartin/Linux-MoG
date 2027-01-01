/************************************************************************/
/**

   Program:    MoGLi
   \file       keywords.h

   \version    V1.2.0
   \date       01.01.27
   \brief      The commands' numbers, for keywords.c and commands.c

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
   Each command's number (KW_...): its place in keywords[] and
   keywords.c's sActions[]. The commands for the menus' and
   requesters' items are done in commands.c, the rest in keywords.c.

**************************************************************************

   Usage:
   ======
   A new command: a KW_ number here (before KW_COUNT), a MAKEKEY() and
   an sActions[] line in keywords.c, NCOMM in mog.h and a line in
   docs/macros.md.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original (keywords.c's enum), with the menus'
                      and requesters' commands   By: CLAUDE
-  V1.1.0    31.12.26 File > Load and Save's commands;
                      LxKeywordStopOnError(), LxKeywordFailed(),
                      LxCmdSession()   By: CLAUDE
-  V1.2.0    01.01.27 KW_CLIP, KW_ANIMCLIP   By: CLAUDE

*************************************************************************/
#ifndef MOGLI_KEYWORDS_H
#define MOGLI_KEYWORDS_H

/************************************************************************/
/* Defines and macros
*/
/* The keywords' numbers: their places in keywords[] and sActions[]    */
enum
{
   KW_SIZE, KW_OFFSET, KW_EPSF, KW_OUTLINE, KW_NOOUTLINE, KW_CONVERT,
   KW_ASPECT, KW_DISPLAY, KW_SHOWCOORDS, KW_DEPTHCUE, KW_NODEPTHCUE,
   KW_ROTSTEP, KW_TRANSSTEP, KW_MAGSTEP, KW_LABELSIZE, KW_LABELFONT,
   KW_ATOM, KW_TYPE, KW_ZONE, KW_CHAIN, KW_LABELPEN, KW_BACKCOLOUR,
   KW_COLOUR, KW_PREVIEW, KW_SHADE, KW_RAYTRACE, KW_SHINY, KW_MATT,
   KW_CPKSIZE, KW_BACKGROUND, KW_AMBIENT, KW_YOFFSET, KW_DISPOSE,
   KW_NODISPOSE, KW_RENUMBER, KW_NORENUMBER, KW_MAXBOND, KW_DIMMING,
   KW_DIMSTYLE, KW_BALLRADIUS, KW_STICKRADIUS, KW_ANIMSPEED, KW_ROTATE,
   KW_TRANSLATE, KW_ZOOM, KW_ANIMROTATE, KW_ANIMTRANSLATE, KW_ANIMZOOM,
   KW_SLAB, KW_ANIMSLAB, KW_RESETVIEW, KW_SHININESS, KW_AMBIENTLIGHT,
   KW_LIGHTPOSITION, KW_WIRERADIUS, KW_BACKBONERADIUS, KW_HIDELABELS,
   KW_NOHIDELABELS, KW_HELIXRADIUS, KW_STRANDWIDTH, KW_STRANDTHICK,
   KW_COILRADIUS, KW_LOWERCOIL, KW_NOLOWERCOIL, KW_SLEEP,
   KW_CLIP, KW_ANIMCLIP,                              /* 01.01.27      */
   /* The menus' and requesters' (commands.c; 31.12.26)                */
   KW_OPENMOG, KW_OPENPDB, KW_OPENCSSR, KW_ADDFRAGMENT, KW_EXPORTPDB,
   KW_EXPORTCSSR, KW_RUN, KW_QUIT,
   KW_PLOT, KW_PAPER, KW_PAPERSIZE, KW_MARGIN, KW_PLOTFIT,
   KW_NOPLOTFIT, KW_ATOMOUTLINES, KW_NOATOMOUTLINES, KW_PLOTBACKGROUND,
   KW_NOPLOTBACKGROUND, KW_PNGSIZE,
   KW_LABELS, KW_LABEL, KW_UNLABEL, KW_CENTRE, KW_RECENTRE,
   KW_ORIENTATE, KW_SETVIEW, KW_RESULTSWINDOW, KW_NORESULTSWINDOW,
   KW_SEQUENCEWINDOW, KW_NOSEQUENCEWINDOW,
   KW_DISTANCE, KW_ANGLE, KW_TORSION, KW_SHOWVIEW,
   KW_SETTORSION, KW_MOVEGROUP, KW_ENDGROUP, KW_BOND, KW_UNBOND,
   KW_KILLUNLINKED, KW_CHANGELABEL,
   KW_DISPLAYAS, KW_COLOURBY, KW_CHAINSTYLE, KW_ZONESTYLE,
   KW_TYPESTYLE, KW_ATOMSTYLE, KW_STYLE, KW_RESETSTYLES, KW_SELECT,
   KW_HYDROGENS, KW_NOHYDROGENS, KW_WATERS, KW_NOWATERS,
   KW_SURFACE, KW_PROBE, KW_TRANSPARENCY, KW_SURFACECOLOUR,
   KW_SURFACEALL, KW_NOSURFACEALL,
   /* File > Load and Save, and what a session file does (session.c;
      31.12.26)
   */
   KW_SAVE, KW_LOAD, KW_VIEW, KW_ATOMXYZ, KW_ATOMCOLOUR, KW_BONDCOLOUR,
   KW_ATOMDISPLAY,
   KW_COUNT
};

#define KW_ON_ONLY  (-1)            /* no off: an error                */
#define KW_ON_OFF   (-2)            /* its function takes on           */

/************************************************************************/
/* Prototypes
*/
/* keywords.c: a command's error (FALSE, for its function to return),
   and its value (a measurement: Lua's result)
*/
int  LxCommandError(const char *detail);
void LxCommandResult(double value);
int  LxKeywordResult(double *value);
/* keywords.c: a macro stopped at its first error (File > Load), and
   whether one has been met since; the setting before is returned
*/
int  LxKeywordStopOnError(int on);
int  LxKeywordFailed(void);

/* commands.c: the menus' and requesters' commands, as sActions[]
   calls them
*/
int  LxCmdFile(int key, int on, int setup);
int  LxCmdPlot(int key, int on, int setup);
int  LxCmdDisplay(int key, int on, int setup);
int  LxCmdCalculate(int key, int on, int setup);
int  LxCmdModify(int key, int on, int setup);
int  LxCmdRender(int key, int on, int setup);
int  LxCmdStyle(int key, int on, int setup);
int  LxCmdSurface(int key, int on, int setup);

/* session.c: SAVE, LOAD, VIEW, ATOMXYZ, ATOMCOLOUR, BONDCOLOUR and
   ATOMDISPLAY
*/
int  LxCmdSession(int key, int on, int setup);

#endif
