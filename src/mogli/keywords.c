/************************************************************************/
/**

   Program:    MoGLi
   \file       keywords.c

   \version    V1.11.0
   \date       01.01.27
   \brief      The keywords of mog.def, colour and macro files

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
   The commands of the preferences file, mog.def, colour files and
   macros: a keyword and its parameters a line (docs/macros.md lists
   them). In place of the Amiga's UserSource.c (SetupParser() and
   Interpret(); its User(), UserInit() and UserCleanup(), for code of
   the user's own linked into MoG, are no more), without the Amiga's
   PEN, LINK, 3DLOOK, HAM, EHB and NOLACE; with ROTATE, TRANSLATE,
   ZOOM, ANIMROTATE, ANIMTRANSLATE, ANIMZOOM, SLAB, ANIMSLAB, CLIP,
   ANIMCLIP,
   RESETVIEW, SHININESS, AMBIENTLIGHT, LIGHTPOSITION and SLEEP.

   SetupParser() makes keywords[], for parse(), with MAKEKEY(), as the
   Amiga's did; sActions[] says what each does. Each Lua macro's
   functions are made from keywords[] (luamacro.c), so a keyword added
   here is a Lua function with nothing more to do: give it a KW_
   number, a MAKEKEY() in SetupParser() (its name a name Lua can use),
   a line in sActions[], the code in one of the do...() functions,
   NCOMM in mog.h, and a line in docs/macros.md.

   A keyword with no parameters (DEPTHCUE) may be done "off" (in Lua,
   mog.depthcue(false)): sActions[]'s off says how (the keyword done
   in its place, KW_ON_OFF if its function takes on itself, or
   KW_ON_ONLY if it has no off).

**************************************************************************

   Usage:
   ======
   SetupParser() once; then Interpret(fh, setup) for a file, or
   LxRunKeyword() for one command parse() has read (or Lua has put in
   floatparam[] or strparam[]).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    28.12.26 Original, from UserSource.c's SetupParser() and
                      Interpret() (V1.07, 20.05.92, By: ACRM)
                      By: CLAUDE
-  V1.1.0    29.12.26 ANIMROTATE, ANIMTRANSLATE and ANIMZOOM say how
                      far, not how long; SLAB and ANIMSLAB
-  V1.1.1    29.12.26 Escape stops a macro file (Interpret())
-  V1.2.0    29.12.26 RESETVIEW
-  V1.3.0    29.12.26 SHININESS, AMBIENTLIGHT and LIGHTPOSITION
-  V1.4.0    29.12.26 WIRERADIUS and BACKBONERADIUS; STICKRADIUS
                      Ball and Stick's bonds alone   By: CLAUDE
-  V1.5.0    30.12.26 HIDELABELS and NOHIDELABELS   By: CLAUDE
-  V1.6.0    31.12.26 HELIXRADIUS, STRANDWIDTH, STRANDTHICK and
                      COILRADIUS: the cartoon's sizes   By: CLAUDE
-  V1.7.0    31.12.26 LOWERCOIL and NOLOWERCOIL   By: CLAUDE
-  V1.8.0    31.12.26 SLEEP   By: CLAUDE
-  V1.8.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -std=c11 -pedantic -Wall; conventional
                      #includes   By: CLAUDE
-  V1.9.0    31.12.26 Menus' and requesters' commands (keywords.h,
                      commands.c); CPK as a colour; a command's value
                      (LxCommandResult(), LxKeywordResult())
                      By: CLAUDE
-  V1.10.0   31.12.26 File > Load and Save's commands (SAVE, LOAD, VIEW,
                      ATOMXYZ, ATOMCOLOUR, BONDCOLOUR, ATOMDISPLAY); a
                      macro stopped at its first error
                      (LxKeywordStopOnError())   By: CLAUDE
-  V1.11.0   01.01.27 CLIP and ANIMCLIP   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <glib.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"
#include "myio.h"
#include "keywords.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_SLEEP_MIN 0.1            /* SLEEP's shortest (seconds)      */

/* What a keyword does (its name and parameters are keywords[]'s, from
   SetupParser()'s MAKEKEY()s): how it is done off, and the function
   that does it
*/
typedef struct
{
   int   off;
   int (*fn)(int key, int on, int setup);
}  LXACTION;

/************************************************************************/
/* Prototypes
*/
static void makeKeywords(void);
static int keywordError(const char *detail);
static int axisOf(const char *text);
static int numberOf(const char *text, double *value);
static int doPlot(int key, int on, int setup);
static int doDisplay(int key, int on, int setup);
static int doView(int key, int on, int setup);
static int doCartoon(int key, int on, int setup);
static int doSteps(int key, int on, int setup);
static int doLabels(int key, int on, int setup);
static int doColour(int key, int on, int setup);
static int doCPK(int key, int on, int setup);
static int doCPKColours(int key, int on, int setup);
static int doMove(int key, int on, int setup);
static int doAnimate(int key, int on, int setup);
static int doSlab(int key, int on, int setup);
static int doClip(int key, int on, int setup);
static int doResetView(int key, int on, int setup);
static int doLighting(int key, int on, int setup);
static int doSleep(int key, int on, int setup);

/************************************************************************/
/* Globals
*/
/* How each keyword is done off, and the function that does it         */
static const LXACTION sActions[KW_COUNT] =
{
   [KW_SIZE]          = { KW_ON_ONLY,    doPlot       },
   [KW_OFFSET]        = { KW_ON_ONLY,    doPlot       },
   [KW_EPSF]          = { KW_ON_OFF,     doPlot       },
   [KW_OUTLINE]       = { KW_NOOUTLINE,  doPlot       },
   [KW_NOOUTLINE]     = { KW_OUTLINE,    doPlot       },
   [KW_CONVERT]       = { KW_ON_ONLY,    doPlot       },
   [KW_ASPECT]        = { KW_ON_ONLY,    doDisplay    },
   [KW_DISPLAY]       = { KW_ON_ONLY,    doDisplay    },
   [KW_SHOWCOORDS]    = { KW_ON_OFF,     doDisplay    },
   [KW_DEPTHCUE]      = { KW_NODEPTHCUE, doDisplay    },
   [KW_NODEPTHCUE]    = { KW_DEPTHCUE,   doDisplay    },
   [KW_ROTSTEP]       = { KW_ON_ONLY,    doSteps      },
   [KW_TRANSSTEP]     = { KW_ON_ONLY,    doSteps      },
   [KW_MAGSTEP]       = { KW_ON_ONLY,    doSteps      },
   [KW_LABELSIZE]     = { KW_ON_ONLY,    doLabels     },
   [KW_LABELFONT]     = { KW_ON_ONLY,    doLabels     },
   [KW_ATOM]          = { KW_ON_ONLY,    doColour     },
   [KW_TYPE]          = { KW_ON_ONLY,    doColour     },
   [KW_ZONE]          = { KW_ON_ONLY,    doColour     },
   [KW_CHAIN]         = { KW_ON_ONLY,    doColour     },
   [KW_LABELPEN]      = { KW_ON_ONLY,    doColour     },
   [KW_BACKCOLOUR]    = { KW_ON_ONLY,    doColour     },
   [KW_COLOUR]        = { KW_ON_ONLY,    doColour     },
   [KW_PREVIEW]       = { KW_ON_ONLY,    doCPK        },
   [KW_SHADE]         = { KW_ON_ONLY,    doCPK        },
   [KW_RAYTRACE]      = { KW_ON_ONLY,    doCPK        },
   [KW_SHINY]         = { KW_MATT,       doCPK        },
   [KW_MATT]          = { KW_SHINY,      doCPK        },
   [KW_CPKSIZE]       = { KW_ON_ONLY,    doCPK        },
   [KW_BACKGROUND]    = { KW_ON_ONLY,    doCPKColours },
   [KW_AMBIENT]       = { KW_ON_ONLY,    doCPKColours },
   [KW_YOFFSET]       = { KW_ON_ONLY,    doCPK        },
   [KW_DISPOSE]       = { KW_NODISPOSE,  doCPK        },
   [KW_NODISPOSE]     = { KW_DISPOSE,    doCPK        },
   [KW_RENUMBER]      = { KW_NORENUMBER, doView       },
   [KW_NORENUMBER]    = { KW_RENUMBER,   doView       },
   [KW_MAXBOND]       = { KW_ON_ONLY,    doView       },
   [KW_DIMMING]       = { KW_ON_ONLY,    doView       },
   [KW_DIMSTYLE]      = { KW_ON_ONLY,    doView       },
   [KW_BALLRADIUS]    = { KW_ON_ONLY,    doView       },
   [KW_STICKRADIUS]   = { KW_ON_ONLY,    doView       },
   [KW_ANIMSPEED]     = { KW_ON_ONLY,    doView       },
   [KW_ROTATE]        = { KW_ON_ONLY,    doMove       },
   [KW_TRANSLATE]     = { KW_ON_ONLY,    doMove       },
   [KW_ZOOM]          = { KW_ON_ONLY,    doMove       },
   [KW_ANIMROTATE]    = { KW_ON_ONLY,    doAnimate    },
   [KW_ANIMTRANSLATE] = { KW_ON_ONLY,    doAnimate    },
   [KW_ANIMZOOM]      = { KW_ON_ONLY,    doAnimate    },
   [KW_SLAB]          = { KW_ON_ONLY,    doSlab       },
   [KW_ANIMSLAB]      = { KW_ON_ONLY,    doSlab       },
   [KW_CLIP]          = { KW_ON_ONLY,    doClip       },
   [KW_ANIMCLIP]      = { KW_ON_ONLY,    doClip       },
   [KW_RESETVIEW]     = { KW_ON_ONLY,    doResetView  },
   [KW_SHININESS]     = { KW_ON_ONLY,    doLighting   },
   [KW_AMBIENTLIGHT]  = { KW_ON_ONLY,    doLighting   },
   [KW_LIGHTPOSITION] = { KW_ON_ONLY,    doLighting   },
   [KW_WIRERADIUS]    = { KW_ON_ONLY,    doView       },
   [KW_BACKBONERADIUS] = { KW_ON_ONLY,   doView       },
   [KW_HIDELABELS]    = { KW_NOHIDELABELS, doLabels   },
   [KW_NOHIDELABELS]  = { KW_HIDELABELS, doLabels     },
   [KW_HELIXRADIUS]   = { KW_ON_ONLY,    doCartoon    },
   [KW_STRANDWIDTH]   = { KW_ON_ONLY,    doCartoon    },
   [KW_STRANDTHICK]   = { KW_ON_ONLY,    doCartoon    },
   [KW_COILRADIUS]    = { KW_ON_ONLY,    doCartoon    },
   [KW_LOWERCOIL]     = { KW_NOLOWERCOIL, doCartoon   },
   [KW_NOLOWERCOIL]   = { KW_LOWERCOIL,  doCartoon    },
   [KW_SLEEP]         = { KW_ON_ONLY,    doSleep      },
   /* The menus' and requesters' (commands.c; 31.12.26)                */
   [KW_OPENMOG]       = { KW_ON_ONLY,    LxCmdFile    },
   [KW_OPENPDB]       = { KW_ON_ONLY,    LxCmdFile    },
   [KW_OPENCSSR]      = { KW_ON_ONLY,    LxCmdFile    },
   [KW_ADDFRAGMENT]   = { KW_ON_ONLY,    LxCmdFile    },
   [KW_EXPORTPDB]     = { KW_ON_ONLY,    LxCmdFile    },
   [KW_EXPORTCSSR]    = { KW_ON_ONLY,    LxCmdFile    },
   [KW_RUN]           = { KW_ON_ONLY,    LxCmdFile    },
   [KW_QUIT]          = { KW_ON_ONLY,    LxCmdFile    },
   [KW_PLOT]          = { KW_ON_ONLY,    LxCmdPlot    },
   [KW_PAPER]         = { KW_ON_ONLY,    LxCmdPlot    },
   [KW_PAPERSIZE]     = { KW_ON_ONLY,    LxCmdPlot    },
   [KW_MARGIN]        = { KW_ON_ONLY,    LxCmdPlot    },
   [KW_PLOTFIT]       = { KW_NOPLOTFIT,  LxCmdPlot    },
   [KW_NOPLOTFIT]     = { KW_PLOTFIT,    LxCmdPlot    },
   [KW_ATOMOUTLINES]  = { KW_NOATOMOUTLINES, LxCmdPlot },
   [KW_NOATOMOUTLINES] = { KW_ATOMOUTLINES, LxCmdPlot },
   [KW_PLOTBACKGROUND] = { KW_NOPLOTBACKGROUND, LxCmdPlot },
   [KW_NOPLOTBACKGROUND] = { KW_PLOTBACKGROUND, LxCmdPlot },
   [KW_PNGSIZE]       = { KW_ON_ONLY,    LxCmdPlot    },
   [KW_LABELS]        = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_LABEL]         = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_UNLABEL]       = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_CENTRE]        = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_RECENTRE]      = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_ORIENTATE]     = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_SETVIEW]       = { KW_ON_ONLY,    LxCmdDisplay },
   [KW_RESULTSWINDOW] = { KW_NORESULTSWINDOW, LxCmdDisplay },
   [KW_NORESULTSWINDOW] = { KW_RESULTSWINDOW, LxCmdDisplay },
   [KW_SEQUENCEWINDOW] = { KW_NOSEQUENCEWINDOW, LxCmdDisplay },
   [KW_NOSEQUENCEWINDOW] = { KW_SEQUENCEWINDOW, LxCmdDisplay },
   [KW_DISTANCE]      = { KW_ON_ONLY,    LxCmdCalculate },
   [KW_ANGLE]         = { KW_ON_ONLY,    LxCmdCalculate },
   [KW_TORSION]       = { KW_ON_ONLY,    LxCmdCalculate },
   [KW_SHOWVIEW]      = { KW_ON_ONLY,    LxCmdCalculate },
   [KW_SETTORSION]    = { KW_ON_ONLY,    LxCmdModify  },
   [KW_MOVEGROUP]     = { KW_ON_ONLY,    LxCmdModify  },
   [KW_ENDGROUP]      = { KW_ON_ONLY,    LxCmdModify  },
   [KW_BOND]          = { KW_ON_ONLY,    LxCmdModify  },
   [KW_UNBOND]        = { KW_ON_ONLY,    LxCmdModify  },
   [KW_KILLUNLINKED]  = { KW_ON_ONLY,    LxCmdModify  },
   [KW_CHANGELABEL]   = { KW_ON_ONLY,    LxCmdModify  },
   [KW_DISPLAYAS]     = { KW_ON_ONLY,    LxCmdRender  },
   [KW_COLOURBY]      = { KW_ON_ONLY,    LxCmdRender  },
   [KW_CHAINSTYLE]    = { KW_ON_ONLY,    LxCmdStyle   },
   [KW_ZONESTYLE]     = { KW_ON_ONLY,    LxCmdStyle   },
   [KW_TYPESTYLE]     = { KW_ON_ONLY,    LxCmdStyle   },
   [KW_ATOMSTYLE]     = { KW_ON_ONLY,    LxCmdStyle   },
   [KW_STYLE]         = { KW_ON_ONLY,    LxCmdStyle   },
   [KW_RESETSTYLES]   = { KW_ON_ONLY,    LxCmdStyle   },
   [KW_SELECT]        = { KW_ON_ONLY,    LxCmdRender  },
   [KW_HYDROGENS]     = { KW_NOHYDROGENS, LxCmdRender },
   [KW_NOHYDROGENS]   = { KW_HYDROGENS,  LxCmdRender  },
   [KW_WATERS]        = { KW_NOWATERS,   LxCmdRender  },
   [KW_NOWATERS]      = { KW_WATERS,     LxCmdRender  },
   [KW_SURFACE]       = { KW_ON_ONLY,    LxCmdSurface },
   [KW_PROBE]         = { KW_ON_ONLY,    LxCmdSurface },
   [KW_TRANSPARENCY]  = { KW_ON_ONLY,    LxCmdSurface },
   [KW_SURFACECOLOUR] = { KW_ON_ONLY,    LxCmdSurface },
   [KW_SURFACEALL]    = { KW_NOSURFACEALL, LxCmdSurface },
   [KW_NOSURFACEALL]  = { KW_SURFACEALL, LxCmdSurface },
   [KW_SAVE]          = { KW_ON_ONLY,    LxCmdSession },
   [KW_LOAD]          = { KW_ON_ONLY,    LxCmdSession },
   [KW_VIEW]          = { KW_ON_ONLY,    LxCmdSession },
   [KW_ATOMXYZ]       = { KW_ON_ONLY,    LxCmdSession },
   [KW_ATOMCOLOUR]    = { KW_ON_ONLY,    LxCmdSession },
   [KW_BONDCOLOUR]    = { KW_ON_ONLY,    LxCmdSession },
   [KW_ATOMDISPLAY]   = { KW_ON_ONLY,    LxCmdSession }
};

static const char *sError = NULL;   /* the last command's error        */
static double      sResult = 0.0; /* its value (LxCommandResult())     */
static int         sHasResult = FALSE;
/* File > Load: a macro stopped at its first error
   (LxKeywordStopOnError()), and whether there has been one since
*/
static int         sStopOnError = FALSE,
                   sFailed      = FALSE;

/************************************************************************/
/*>static int keywordError(const char *detail)
   -------------------------------------------
*//**

   \param[in]     detail   What is wrong with a parameter (or NULL)
   \return                 FALSE, for a do...() function to return

   Keeps the error for LxRunKeyword() to show or LxKeywordError() to
   give.

-  28.12.26 Original   By: CLAUDE
*/
static int keywordError(const char *detail)
{
   sError = detail ? detail : "";
   return(FALSE);
}

/************************************************************************/
/*>int LxCommandError(const char *detail)
   --------------------------------------
*//**

   \param[in]     detail   What is wrong (or NULL), kept until the next
                           command: a string that lasts (static)
   \return                 FALSE, for a command's function to return

   keywordError(), for commands.c's commands.

-  31.12.26 Original   By: CLAUDE
*/
int LxCommandError(const char *detail)
{
   return(keywordError(detail));
}

/************************************************************************/
/*>void LxCommandResult(double value)
   ----------------------------------
*//**

   \param[in]     value    The command's value (DISTANCE's distance)

   Kept for Lua, whose function for the command returns it
   (LxKeywordResult()).

-  31.12.26 Original   By: CLAUDE
*/
void LxCommandResult(double value)
{
   sResult    = value;
   sHasResult = TRUE;
}

/************************************************************************/
/*>int LxKeywordResult(double *value)
   ----------------------------------
*//**

   \param[out]    value    The last command's value, if it gave one
   \return                 TRUE if it did (LxCommandResult())

-  31.12.26 Original   By: CLAUDE
*/
int LxKeywordResult(double *value)
{
   if(sHasResult) *value = sResult;
   return(sHasResult);
}

/************************************************************************/
/*>int LxKeywordStopOnError(int on)
   --------------------------------
*//**

   \param[in]     on       TRUE: a command's error stops the macro (and
                           any it runs within), after its message
   \return                 The setting before (to put back)

   For File > Load (session.c): a session file stops at its first error
   (a structure that is not there, say), rather than giving one for
   each line after. Set, from off, LxKeywordFailed() is FALSE again.

-  31.12.26 Original   By: CLAUDE
*/
int LxKeywordStopOnError(int on)
{
   int before = sStopOnError;

   if(on && !before) sFailed = FALSE;
   sStopOnError = on;
   return(before);
}

/************************************************************************/
/*>int LxKeywordFailed(void)
   -------------------------
*//**

   \return                 TRUE if a command has failed since
                           LxKeywordStopOnError() was set

-  31.12.26 Original   By: CLAUDE
*/
int LxKeywordFailed(void)
{
   return(sFailed);
}

/************************************************************************/
/*>static int axisOf(const char *text)
   -----------------------------------
*//**

   \param[in]     text     An axis: X, Y or Z, in either case
   \return                 'x', 'y' or 'z'; 0 if it is not one

-  28.12.26 Original   By: CLAUDE
*/
static int axisOf(const char *text)
{
   int axis = tolower((unsigned char)text[0]);

   if(text[0] == '\0' || text[1] != '\0') return(0);
   return((axis == 'x' || axis == 'y' || axis == 'z') ? axis : 0);
}

/************************************************************************/
/*>static int numberOf(const char *text, double *value)
   ----------------------------------------------------
*//**

   \param[in]     text     A number, as text
   \param[out]    value    It
   \return                 TRUE if text is a number and nothing else

-  28.12.26 Original   By: CLAUDE
*/
static int numberOf(const char *text, double *value)
{
   char *end;

   *value = strtod(text, &end);
   return(end != text && *end == '\0' && isfinite(*value));
}

/************************************************************************/
/*>static int doPlot(int key, int on, int setup)
   ---------------------------------------------
*//**

   \param[in]     key      SIZE, OFFSET, EPSF, OUTLINE, NOOUTLINE or
                           CONVERT
   \param[in]     on       FALSE: EPSF off
   \param[in]     setup    Unused
   \return                 TRUE

   The plots' (File > Plot's) settings.

-  28.12.26 Original (from Interpret())   By: CLAUDE
*/
static int doPlot(int key, int on, int setup)
{
   (void)setup;
   switch(key)
   {
   case KW_SIZE:
      PSOverride = TRUE;
      gPlotFit   = FALSE;                  /* as given, not fitted     */
      PSxpicsize = floatparam[0];
      PSypicsize = floatparam[1];
      break;
   case KW_OFFSET:
      gPlotFit  = FALSE;
      PSxoffset = floatparam[0];
      PSyoffset = floatparam[1];
      break;
   case KW_EPSF:
      EPSF = on;
      break;
   case KW_OUTLINE:
   case KW_NOOUTLINE:
      boxit = (key == KW_OUTLINE);
      break;
   case KW_CONVERT:
      strncpy(ConvertCommand, strparam[0], SMALLBUFF - 1);
      ConvertCommand[SMALLBUFF - 1] = '\0';
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doDisplay(int key, int on, int setup)
   ------------------------------------------------
*//**

   \param[in]     key      ASPECT, DISPLAY, SHOWCOORDS, DEPTHCUE or
                           NODEPTHCUE
   \param[in]     on       FALSE: SHOWCOORDS off
   \param[in]     setup    TRUE at start-up: ASPECT and DISPLAY are
                           only then; the menus are not yet ticked
   \return                 TRUE

-  28.12.26 Original (from Interpret())   By: CLAUDE
*/
static int doDisplay(int key, int on, int setup)
{
   switch(key)
   {
   case KW_ASPECT:
      if(setup) Aspect = floatparam[0];
      break;
   case KW_DISPLAY:
      if(!setup) break;
      DispOverride = TRUE;
      ScreenWidth  = (int)floatparam[0];
      if(ScreenWidth < 300) ScreenWidth = 300;  /* room to draw        */
      ScrWidth     = ScreenWidth - 100;
      HalfScrWidth = ScrWidth / 2.0;
      ScrHeight    = (int)floatparam[1];
      break;
   case KW_SHOWCOORDS:
      showcoords = on;
      if(!setup)
      {
         if(on) Check(&MenuShowCoords);
         else   Uncheck(&MenuShowCoords);
      }
      break;
   case KW_DEPTHCUE:
   case KW_NODEPTHCUE:
      DepthCueFlag = (key == KW_DEPTHCUE);
      if(setup) break;
      if(DepthCueFlag)
      {
         Check(&MenuDepthCue);
         SetDCColours(MyScreen);
      }
      else
      {
         Uncheck(&MenuDepthCue);
         ResetDCColours(MyScreen);
      }
      RefreshDisplay(0);
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doView(int key, int on, int setup)
   ---------------------------------------------
*//**

   \param[in]     key      RENUMBER, NORENUMBER, MAXBOND, DIMMING,
                           DIMSTYLE, BALLRADIUS, STICKRADIUS,
                           WIRERADIUS, BACKBONERADIUS or ANIMSPEED
   \param[in]     on       Unused (off is the keyword's pair)
   \param[in]     setup    TRUE at start-up: nothing is redrawn
   \return                 TRUE

-  28.12.26 Original (from Interpret())   By: CLAUDE
-  29.12.26 WIRERADIUS and BACKBONERADIUS; STICKRADIUS Ball and
            Stick's alone
*/
static int doView(int key, int on, int setup)
{
   (void)on;
   switch(key)
   {
   case KW_RENUMBER:
   case KW_NORENUMBER:
      RenumFlag = (key == KW_RENUMBER);
      break;
   case KW_MAXBOND:
      MaxLen = floatparam[0];
      break;
   case KW_DIMMING:
      LxDimming = (int)(floatparam[0] + 0.5);
      if(LxDimming < 0)   LxDimming = 0;
      if(LxDimming > 100) LxDimming = 100;
      break;
   case KW_DIMSTYLE:                       /* GRADUAL or STEP          */
      gGradualDim = (toupper((unsigned char)strparam[0][0]) == 'G');
      if(!setup) RefreshDisplay(0);
      break;
   case KW_BALLRADIUS:
      LxSetBallRadius(floatparam[0]);
      if(!setup) LxSizesChanged();
      break;
   case KW_STICKRADIUS:
   case KW_WIRERADIUS:
   case KW_BACKBONERADIUS:
      LxSetStickRadius((key == KW_STICKRADIUS) ? LX_STICK_BALL :
                       (key == KW_WIRERADIUS)  ? LX_STICK_WIRE :
                                                 LX_STICK_TRACE,
                       floatparam[0]);
      if(!setup) LxSizesChanged();
      break;
   case KW_ANIMSPEED:
      LxSetAnimSpeed((int)(floatparam[0] + 0.5));
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doCartoon(int key, int on, int setup)
   ------------------------------------------------
*//**

   \param[in]     key      HELIXRADIUS, STRANDWIDTH, STRANDTHICK,
                           COILRADIUS, LOWERCOIL or NOLOWERCOIL
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up: nothing is redrawn
   \return                 TRUE

   One of the cartoon's sizes (A; Render > Settings' Cartoon), the
   others kept, each kept to its range (LxSetCartoonSizes()); or
   LOWERCOIL (NOLOWERCOIL): BiopLib's lower case e, h, g and b as
   coil (or not; LxSetLowerCaseCoil()).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 LOWERCOIL and NOLOWERCOIL
*/
static int doCartoon(int key, int on, int setup)
{
   double helix = gHelixRadius,
          width = gStrandWidth,
          thick = gStrandThick,
          coil  = gCoilRadius;

   (void)on;
   if(key == KW_LOWERCOIL || key == KW_NOLOWERCOIL)
   {
      LxSetLowerCaseCoil(key == KW_LOWERCOIL);
      if(!setup) RefreshDisplay(TRUE);
      return(TRUE);
   }
   switch(key)
   {
   case KW_HELIXRADIUS: helix = floatparam[0]; break;
   case KW_STRANDWIDTH: width = floatparam[0]; break;
   case KW_STRANDTHICK: thick = floatparam[0]; break;
   case KW_COILRADIUS:  coil  = floatparam[0]; break;
   }
   LxSetCartoonSizes(helix, width, thick, coil);
   if(!setup) LxSizesChanged();
   return(TRUE);
}

/************************************************************************/
/*>static int doSteps(int key, int on, int setup)
   ----------------------------------------------
*//**

   \param[in]     key      ROTSTEP, TRANSSTEP or MAGSTEP
   \param[in]     on       Unused
   \param[in]     setup    Unused
   \return                 TRUE

   The panel buttons' steps: degrees, Angstroms, and a factor.

-  28.12.26 Original (from Interpret())   By: CLAUDE
*/
static int doSteps(int key, int on, int setup)
{
   (void)on; (void)setup;
   switch(key)
   {
   case KW_ROTSTEP:
      rotstep = floatparam[0];
      sinxrot = sinyrot = sinzrot = sin(PI * rotstep / 180.0);
      cosxrot = cosyrot = coszrot = cos(PI * rotstep / 180.0);
      break;
   case KW_TRANSSTEP:
      transstep = floatparam[0];
      break;
   case KW_MAGSTEP:
      magstep = floatparam[0];
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doLabels(int key, int on, int setup)
   -----------------------------------------------
*//**

   \param[in]     key      LABELSIZE, LABELFONT, HIDELABELS or
                           NOHIDELABELS
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up: nothing is redrawn
   \return                 TRUE

   HIDELABELS: each atom's label hidden while the atom is (as Display
   > Labels > Style's "Hide labels of hidden atoms"); NOHIDELABELS:
   all drawn over everything.

-  28.12.26 Original (from Interpret())   By: CLAUDE
-  30.12.26 HIDELABELS and NOHIDELABELS
*/
static int doLabels(int key, int on, int setup)
{
   (void)on;
   if(key == KW_LABELSIZE)
   {
      labelsize = (int)floatparam[0];
   }
   else if(key == KW_HIDELABELS || key == KW_NOHIDELABELS)
   {
      gLabelHide = (key == KW_HIDELABELS);
      if(!setup) RefreshDisplay(TRUE);
   }
   else
   {
      strncpy(labelfont, strparam[0], sizeof(labelfont) - 1);
      labelfont[sizeof(labelfont) - 1] = '\0';
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doColour(int key, int on, int setup)
   -----------------------------------------------
*//**

   \param[in]     key      ATOM, TYPE, ZONE, CHAIN, LABELPEN,
                           BACKCOLOUR or COLOUR
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up: nothing is redrawn
   \return                 FALSE if the colour (#RRGGBB) or ZONE's
                           residues are not right

   Colours: the last parameter a colour, #RRGGBB (or, for ATOM, TYPE,
   ZONE and CHAIN, CPK: each atom its element's, as Style and Colours'
   CPK colours); ZONE's residues are residue specifications (24, L24,
   1.24A: colzone.c).

-  28.12.26 Original (from Interpret())   By: CLAUDE
-  31.12.26 CPK   By: CLAUDE
*/
static int doColour(int key, int on, int setup)
{
   int colour,
       last = (key == KW_ZONE) ? 2 :
              (key == KW_ATOM || key == KW_TYPE ||
               key == KW_CHAIN) ? 1 : 0;

   (void)on;
   if(last > 0 && !g_ascii_strcasecmp(strparam[last], "CPK"))
      colour = LX_ATOMTYPE;
   else if(!LxParseColour(strparam[last], &colour))
      return(keywordError(last > 0 ? "a colour is #RRGGBB or CPK"
                                   : "a colour is #RRGGBB"));
   switch(key)
   {
   case KW_ATOM:  SetAtomColour(strparam[0], colour);           break;
   case KW_TYPE:  SetResColour(strparam[0], colour);            break;
   case KW_CHAIN: LxChainColour(strparam[0], colour);           break;
   case KW_ZONE:
      if(LxZoneColour(strparam[0], strparam[1], colour))
         return(keywordError("the residues are not right"));
      break;
   case KW_LABELPEN:  labelpen    = colour;                     break;
   case KW_COLOUR:    gDrawColour = colour;                     break;
   case KW_BACKCOLOUR:
      LxBackground = colour;
      if(!setup) RefreshDisplay(TRUE);       /* erased in it           */
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doCPK(int key, int on, int setup)
   --------------------------------------------
*//**

   \param[in]     key      PREVIEW, SHADE, RAYTRACE, SHINY, MATT,
                           CPKSIZE, YOFFSET, DISPOSE or NODISPOSE
   \param[in]     on       Unused (off is the keyword's pair)
   \param[in]     setup    Unused
   \return                 TRUE

   Space Fill's (CPK's) settings. (CPK is to be replaced, and these
   with it.)

-  28.12.26 Original (from Interpret())   By: CLAUDE
*/
static int doCPK(int key, int on, int setup)
{
   (void)on; (void)setup;
   switch(key)
   {
   case KW_PREVIEW:  CPKMode    = 1;                            break;
   case KW_SHADE:    CPKMode    = 2;                            break;
   case KW_RAYTRACE: CPKMode    = 3;                            break;
   case KW_SHINY:    CPKSurface = 1;                            break;
   case KW_MATT:     CPKSurface = 2;                            break;
   case KW_YOFFSET:  CPKYoff    = (int)floatparam[0];           break;
   case KW_DISPOSE:
   case KW_NODISPOSE:
      CPKDispose = (key == KW_DISPOSE);
      break;
   case KW_CPKSIZE:                        /* FULL HALF QUARTER EIGHTH */
      switch(toupper((unsigned char)strparam[0][0]))
      {
      case 'H': CPKSize = 2;                                    break;
      case 'Q': CPKSize = 4;                                    break;
      case 'E': CPKSize = 8;                                    break;
      default:  CPKSize = 1;                                    break;
      }
      break;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doCPKColours(int key, int on, int setup)
   ---------------------------------------------------
*//**

   \param[in]     key      BACKGROUND or AMBIENT
   \param[in]     on       Unused
   \param[in]     setup    Unused
   \return                 TRUE

   CPK's background and ambient light: red, green and blue from 0 to
   1.

-  28.12.26 Original (from Interpret())   By: CLAUDE
*/
static int doCPKColours(int key, int on, int setup)
{
   REAL *rgb = (key == KW_BACKGROUND) ? CPKBack : CPKAmb;
   int   i;

   (void)on; (void)setup;
   for(i = 0; i < 3; i++)
   {
      rgb[i] = floatparam[i];
      if(rgb[i] < 0.0) rgb[i] = 0.0;
      if(rgb[i] > 1.0) rgb[i] = 1.0;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int doMove(int key, int on, int setup)
   ---------------------------------------------
*//**

   \param[in]     key      ROTATE (axis, degrees), TRANSLATE (axis,
                           Angstroms) or ZOOM (percent bigger;
                           negative smaller)
   \param[in]     on       Unused
   \param[in]     setup    Unused (with no molecule, nothing moves)
   \return                 FALSE if a parameter is not right

   Turns, moves or zooms the molecule (the group, in Move Group mode)
   at once, by as much as is given.

-  28.12.26 Original   By: CLAUDE
*/
static int doMove(int key, int on, int setup)
{
   double value;
   int    axis = 0;

   (void)on; (void)setup;
   if(key == KW_ZOOM)
   {
      value = floatparam[0];
      if(value <= -100.0)
         return(keywordError("the percentage must be above -100"));
      LxKeyZoom(1.0 + value / 100.0);
      return(TRUE);
   }
   if((axis = axisOf(strparam[0])) == 0)
      return(keywordError("the axis must be X, Y or Z"));
   if(!numberOf(strparam[1], &value))
      return(keywordError(key == KW_ROTATE
                          ? "the angle must be a number"
                          : "the step must be a number"));
   if(key == KW_ROTATE) LxKeyRotate(axis, value);
   else                 LxKeyTranslate(axis, value);
   return(TRUE);
}

/************************************************************************/
/*>static int doAnimate(int key, int on, int setup)
   ------------------------------------------------
*//**

   \param[in]     key      ANIMROTATE (axis, degrees), ANIMTRANSLATE
                           (axis, Angstroms) or ANIMZOOM (IN or OUT,
                           how many times bigger or smaller)
   \param[in]     on       Unused
   \param[in]     setup    Unused (with no molecule, nothing moves)
   \return                 FALSE if a parameter is not right

   As ROTATE, TRANSLATE and ZOOM, but frame by frame at the
   animation's speed (LxKeyAnimate(), main.c): ANIMZOOM IN 2 ends
   twice as big, OUT 2 half the size.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 How far, not how long (seconds)
*/
static int doAnimate(int key, int on, int setup)
{
   double amount;
   int    axis = 0;

   (void)on; (void)setup;
   if(key == KW_ANIMZOOM)
   {
      if(!g_ascii_strcasecmp(strparam[0], "IN"))       axis = 'i';
      else if(!g_ascii_strcasecmp(strparam[0], "OUT")) axis = 'o';
      else return(keywordError("IN or OUT expected"));
   }
   else if((axis = axisOf(strparam[0])) == 0)
   {
      return(keywordError("the axis must be X, Y or Z"));
   }
   if(!numberOf(strparam[1], &amount))
      return(keywordError(key == KW_ANIMROTATE
                          ? "the angle must be a number" :
                          key == KW_ANIMTRANSLATE
                          ? "the step must be a number"
                          : "the scale must be a number"));
   if(key == KW_ANIMZOOM)
   {
      if(amount <= 0.0)
         return(keywordError("the scale must be above 0"));
      LxKeyAnimate('z', 0, axis == 'i' ? amount : 1.0 / amount);
      return(TRUE);
   }
   LxKeyAnimate(key == KW_ANIMROTATE ? 'r' : 't', axis, amount);
   return(TRUE);
}

/************************************************************************/
/*>static int doSleep(int key, int on, int setup)
   ----------------------------------------------
*//**

   \param[in]     key      SLEEP (seconds, 0.1 or more)
   \param[in]     on       Unused
   \param[in]     setup    Unused
   \return                 FALSE if the time is under 0.1 seconds

   Waits that long (LxSleep(), mog_gtk.c); in a macro, Escape stops
   the wait, and the macro.

-  31.12.26 Original   By: CLAUDE
*/
static int doSleep(int key, int on, int setup)
{
   (void)key; (void)on; (void)setup;
   if(floatparam[0] < LX_SLEEP_MIN - 1.0e-9)
      return(keywordError("the time must be 0.1 seconds or more"));
   LxSleep(floatparam[0]);
   return(TRUE);
}

/************************************************************************/
/*>static int doSlab(int key, int on, int setup)
   ---------------------------------------------
*//**

   \param[in]     key      SLAB or ANIMSLAB (the depth: A each way
                           from the display's centre; 0 for none)
   \param[in]     on       Unused
   \param[in]     setup    Unused
   \return                 FALSE if the depth is negative

   The panel's Slab: SLAB at once, ANIMSLAB frame by frame at the
   animation's speed (LxKeySlab(), slab.c).

-  29.12.26 Original   By: CLAUDE
*/
static int doSlab(int key, int on, int setup)
{
   (void)on; (void)setup;
   if(floatparam[0] < 0.0)
      return(keywordError("the depth must be 0 (none) or more"));
   LxKeySlab(floatparam[0], key == KW_ANIMSLAB);
   return(TRUE);
}

/************************************************************************/
/*>static int doClip(int key, int on, int setup)
   ---------------------------------------------
*//**

   \param[in]     key      CLIP or ANIMCLIP (the width and height: A
                           each way from the display's centre, across
                           and up; 0 for none)
   \param[in]     on       Unused
   \param[in]     setup    Unused
   \return                 FALSE if either is negative

   The panel's Clip: CLIP at once, ANIMCLIP frame by frame at the
   animation's speed (LxKeyClip(), slab.c).

-  01.01.27 Original   By: CLAUDE
*/
static int doClip(int key, int on, int setup)
{
   (void)on; (void)setup;
   if(floatparam[0] < 0.0 || floatparam[1] < 0.0)
      return(keywordError("the width and height must be 0 (none) or "
                          "more"));
   LxKeyClip(floatparam[0], floatparam[1], key == KW_ANIMCLIP);
   return(TRUE);
}

/************************************************************************/
/*>static int doResetView(int key, int on, int setup)
   --------------------------------------------------
*//**

   \param[in]     key      RESETVIEW
   \param[in]     on       Unused
   \param[in]     setup    Unused (with no molecule, nothing is done)
   \return                 FALSE in Move Group or Torsion mode

   Display > Reset View: the view as when the molecule was read
   (LxResetViewKey(), recentre.c); the styles and colours as they are.

-  29.12.26 Original   By: CLAUDE
*/
static int doResetView(int key, int on, int setup)
{
   (void)key; (void)on; (void)setup;
   if(!LxResetViewKey())
      return(keywordError("not while in Move Group or Torsion mode"));
   return(TRUE);
}

/************************************************************************/
/*>static int doLighting(int key, int on, int setup)
   -------------------------------------------------
*//**

   \param[in]     key      SHININESS (%), AMBIENTLIGHT (%) or
                           LIGHTPOSITION (degrees right, then up)
   \param[in]     on       Unused
   \param[in]     setup    Unused
   \return                 FALSE if a value is out of its range

   Render > Spacefill Style's settings (LxSetLighting(), lighting.c):
   the percentages 0 to 100, the angles -90 to 90.

-  29.12.26 Original   By: CLAUDE
*/
static int doLighting(int key, int on, int setup)
{
   int shine, ambient, lr, ud;

   (void)on; (void)setup;
   LxGetLighting(&shine, &ambient, &lr, &ud);
   if(key == KW_LIGHTPOSITION)
   {
      if(fabs(floatparam[0]) > LX_LIGHT_MAX ||
         fabs(floatparam[1]) > LX_LIGHT_MAX)
         return(keywordError("each angle must be -90 to 90"));
      LxSetLighting(shine, ambient, floatparam[0], floatparam[1]);
      return(TRUE);
   }
   if(floatparam[0] < 0.0 || floatparam[0] > 100.0)
      return(keywordError("the percentage must be 0 to 100"));
   if(key == KW_SHININESS)
      LxSetLighting(floatparam[0], ambient, lr, ud);
   else
      LxSetLighting(shine, floatparam[0], lr, ud);
   return(TRUE);
}

/************************************************************************/
/*>int SetupParser(void)
   ---------------------
*//**

   \return                 0

   The parse()'s string parameters' room, and the keywords for parse()
   (makeKeywords()).

-  20.05.92 Original (UserSource.c)   By: ACRM
-  28.12.26 The keywords by makeKeywords()   By: CLAUDE
*/
int SetupParser(void)
{
   int i;

   if(KW_COUNT != NCOMM) Die("NCOMM (mog.h) is not the keywords'");
   for(i = 0; i < MAXSTRPARAM; i++)
   {
      if((strparam[i] = (char *)malloc(SMALLBUFF)) == NULL)
         Die("allocating strings");
   }
   makeKeywords();
   return(0);
}

/************************************************************************/
/*>static void makeKeywords(void)
   ------------------------------
*//**

   The keywords for parse(), keywords[]: each one's name, whether it
   takes strings or numbers, and how many.

-  20.05.92 Original (UserSource.c's SetupParser())   By: ACRM
-  28.12.26 KW_ numbers; no PEN, LINK, 3DLOOK, HAM, EHB or NOLACE;
            ROTATE ... ANIMZOOM   By: CLAUDE
-  29.12.26 SLAB and ANIMSLAB
-  01.01.27 CLIP and ANIMCLIP   By: CLAUDE
-  29.12.26 RESETVIEW
-  29.12.26 SHININESS, AMBIENTLIGHT and LIGHTPOSITION
-  31.12.26 The menus' and requesters' commands (commands.c)
            By: CLAUDE
*/
static void makeKeywords(void)
{
/***********************
>>>>> Each keyword: a KW_ number, a MAKEKEY() here, a line in     <<<<<
>>>>> sActions[], NCOMM in mog.h and a line in docs/macros.md.    <<<<<
>>>>> Its Lua function (luamacro.c) is made from keywords[].      <<<<<
**********************
*/
   MAKEKEY(keywords[KW_SIZE],          "SIZE",           NUMBER,2);
   MAKEKEY(keywords[KW_OFFSET],        "OFFSET",         NUMBER,2);
   MAKEKEY(keywords[KW_EPSF],          "EPSF",           NUMBER,0);
   MAKEKEY(keywords[KW_OUTLINE],       "OUTLINE",        NUMBER,0);
   MAKEKEY(keywords[KW_NOOUTLINE],     "NOOUTLINE",      NUMBER,0);
   MAKEKEY(keywords[KW_CONVERT],       "CONVERT",        STRING,1);
   MAKEKEY(keywords[KW_ASPECT],        "ASPECT",         NUMBER,1);
   MAKEKEY(keywords[KW_DISPLAY],       "DISPLAY",        NUMBER,2);
   MAKEKEY(keywords[KW_SHOWCOORDS],    "SHOWCOORDS",     NUMBER,0);
   MAKEKEY(keywords[KW_DEPTHCUE],      "DEPTHCUE",       NUMBER,0);
   MAKEKEY(keywords[KW_NODEPTHCUE],    "NODEPTHCUE",     NUMBER,0);
   MAKEKEY(keywords[KW_ROTSTEP],       "ROTSTEP",        NUMBER,1);
   MAKEKEY(keywords[KW_TRANSSTEP],     "TRANSSTEP",      NUMBER,1);
   MAKEKEY(keywords[KW_MAGSTEP],       "MAGSTEP",        NUMBER,1);
   MAKEKEY(keywords[KW_LABELSIZE],     "LABELSIZE",      NUMBER,1);
   MAKEKEY(keywords[KW_LABELFONT],     "LABELFONT",      STRING,1);
   MAKEKEY(keywords[KW_ATOM],          "ATOM",           STRING,2);
   MAKEKEY(keywords[KW_TYPE],          "TYPE",           STRING,2);
   MAKEKEY(keywords[KW_ZONE],          "ZONE",           STRING,3);
   MAKEKEY(keywords[KW_CHAIN],         "CHAIN",          STRING,2);
   MAKEKEY(keywords[KW_LABELPEN],      "LABELPEN",       STRING,1);
   MAKEKEY(keywords[KW_BACKCOLOUR],    "BACKCOLOUR",     STRING,1);
   MAKEKEY(keywords[KW_COLOUR],        "COLOUR",         STRING,1);
   MAKEKEY(keywords[KW_PREVIEW],       "PREVIEW",        NUMBER,0);
   MAKEKEY(keywords[KW_SHADE],         "SHADE",          NUMBER,0);
   MAKEKEY(keywords[KW_RAYTRACE],      "RAYTRACE",       NUMBER,0);
   MAKEKEY(keywords[KW_SHINY],         "SHINY",          NUMBER,0);
   MAKEKEY(keywords[KW_MATT],          "MATT",           NUMBER,0);
   MAKEKEY(keywords[KW_CPKSIZE],       "CPKSIZE",        STRING,1);
   MAKEKEY(keywords[KW_BACKGROUND],    "BACKGROUND",     NUMBER,3);
   MAKEKEY(keywords[KW_AMBIENT],       "AMBIENT",        NUMBER,3);
   MAKEKEY(keywords[KW_YOFFSET],       "YOFFSET",        NUMBER,1);
   MAKEKEY(keywords[KW_DISPOSE],       "DISPOSE",        NUMBER,0);
   MAKEKEY(keywords[KW_NODISPOSE],     "NODISPOSE",      NUMBER,0);
   MAKEKEY(keywords[KW_RENUMBER],      "RENUMBER",       NUMBER,0);
   MAKEKEY(keywords[KW_NORENUMBER],    "NORENUMBER",     NUMBER,0);
   MAKEKEY(keywords[KW_MAXBOND],       "MAXBOND",        NUMBER,1);
   MAKEKEY(keywords[KW_DIMMING],       "DIMMING",        NUMBER,1);
   MAKEKEY(keywords[KW_DIMSTYLE],      "DIMSTYLE",       STRING,1);
   MAKEKEY(keywords[KW_BALLRADIUS],    "BALLRADIUS",     NUMBER,1);
   MAKEKEY(keywords[KW_STICKRADIUS],   "STICKRADIUS",    NUMBER,1);
   MAKEKEY(keywords[KW_ANIMSPEED],     "ANIMSPEED",      NUMBER,1);
   MAKEKEY(keywords[KW_ROTATE],        "ROTATE",         STRING,2);
   MAKEKEY(keywords[KW_TRANSLATE],     "TRANSLATE",      STRING,2);
   MAKEKEY(keywords[KW_ZOOM],          "ZOOM",           NUMBER,1);
   MAKEKEY(keywords[KW_ANIMROTATE],    "ANIMROTATE",     STRING,2);
   MAKEKEY(keywords[KW_ANIMTRANSLATE], "ANIMTRANSLATE",  STRING,2);
   MAKEKEY(keywords[KW_ANIMZOOM],      "ANIMZOOM",       STRING,2);
   MAKEKEY(keywords[KW_SLAB],          "SLAB",           NUMBER,1);
   MAKEKEY(keywords[KW_ANIMSLAB],      "ANIMSLAB",       NUMBER,1);
   MAKEKEY(keywords[KW_CLIP],          "CLIP",           NUMBER,2);
   MAKEKEY(keywords[KW_ANIMCLIP],      "ANIMCLIP",       NUMBER,2);
   MAKEKEY(keywords[KW_RESETVIEW],     "RESETVIEW",      NUMBER,0);
   MAKEKEY(keywords[KW_SHININESS],     "SHININESS",      NUMBER,1);
   MAKEKEY(keywords[KW_AMBIENTLIGHT],  "AMBIENTLIGHT",   NUMBER,1);
   MAKEKEY(keywords[KW_LIGHTPOSITION], "LIGHTPOSITION",  NUMBER,2);
   MAKEKEY(keywords[KW_WIRERADIUS],    "WIRERADIUS",     NUMBER,1);
   MAKEKEY(keywords[KW_BACKBONERADIUS],"BACKBONERADIUS", NUMBER,1);
   MAKEKEY(keywords[KW_HIDELABELS],    "HIDELABELS",     NUMBER,0);
   MAKEKEY(keywords[KW_NOHIDELABELS],  "NOHIDELABELS",   NUMBER,0);
   MAKEKEY(keywords[KW_HELIXRADIUS],   "HELIXRADIUS",    NUMBER,1);
   MAKEKEY(keywords[KW_STRANDWIDTH],   "STRANDWIDTH",    NUMBER,1);
   MAKEKEY(keywords[KW_STRANDTHICK],   "STRANDTHICK",    NUMBER,1);
   MAKEKEY(keywords[KW_COILRADIUS],    "COILRADIUS",     NUMBER,1);
   MAKEKEY(keywords[KW_LOWERCOIL],     "LOWERCOIL",      NUMBER,0);
   MAKEKEY(keywords[KW_NOLOWERCOIL],   "NOLOWERCOIL",    NUMBER,0);
   MAKEKEY(keywords[KW_SLEEP],         "SLEEP",          NUMBER,1);
   /* The menus' and requesters' (commands.c; 31.12.26)                */
   MAKEKEY(keywords[KW_OPENMOG],       "OPENMOG",        STRING,1);
   MAKEKEY(keywords[KW_OPENPDB],       "OPENPDB",        STRING,1);
   MAKEKEY(keywords[KW_OPENCSSR],      "OPENCSSR",       STRING,1);
   MAKEKEY(keywords[KW_ADDFRAGMENT],   "ADDFRAGMENT",    STRING,1);
   MAKEKEY(keywords[KW_EXPORTPDB],     "EXPORTPDB",      STRING,1);
   MAKEKEY(keywords[KW_EXPORTCSSR],    "EXPORTCSSR",     STRING,1);
   MAKEKEY(keywords[KW_RUN],           "RUN",            STRING,1);
   MAKEKEY(keywords[KW_QUIT],          "QUIT",           NUMBER,0);
   MAKEKEY(keywords[KW_PLOT],          "PLOT",           STRING,2);
   MAKEKEY(keywords[KW_PAPER],         "PAPER",          STRING,2);
   MAKEKEY(keywords[KW_PAPERSIZE],     "PAPERSIZE",      NUMBER,2);
   MAKEKEY(keywords[KW_MARGIN],        "MARGIN",         NUMBER,1);
   MAKEKEY(keywords[KW_PLOTFIT],       "PLOTFIT",        NUMBER,0);
   MAKEKEY(keywords[KW_NOPLOTFIT],     "NOPLOTFIT",      NUMBER,0);
   MAKEKEY(keywords[KW_ATOMOUTLINES],  "ATOMOUTLINES",   NUMBER,0);
   MAKEKEY(keywords[KW_NOATOMOUTLINES], "NOATOMOUTLINES", NUMBER,0);
   MAKEKEY(keywords[KW_PLOTBACKGROUND], "PLOTBACKGROUND", NUMBER,0);
   MAKEKEY(keywords[KW_NOPLOTBACKGROUND], "NOPLOTBACKGROUND",NUMBER,0);
   MAKEKEY(keywords[KW_PNGSIZE],       "PNGSIZE",        NUMBER,2);
   MAKEKEY(keywords[KW_LABELS],        "LABELS",         STRING,1);
   MAKEKEY(keywords[KW_LABEL],         "LABEL",          STRING,1);
   MAKEKEY(keywords[KW_UNLABEL],       "UNLABEL",        STRING,1);
   MAKEKEY(keywords[KW_CENTRE],        "CENTRE",         STRING,1);
   MAKEKEY(keywords[KW_RECENTRE],      "RECENTRE",       NUMBER,0);
   MAKEKEY(keywords[KW_ORIENTATE],     "ORIENTATE",      NUMBER,0);
   MAKEKEY(keywords[KW_SETVIEW],       "SETVIEW",        NUMBER,9);
   MAKEKEY(keywords[KW_RESULTSWINDOW], "RESULTSWINDOW",  NUMBER,0);
   MAKEKEY(keywords[KW_NORESULTSWINDOW], "NORESULTSWINDOW",NUMBER,0);
   MAKEKEY(keywords[KW_SEQUENCEWINDOW], "SEQUENCEWINDOW", NUMBER,0);
   MAKEKEY(keywords[KW_NOSEQUENCEWINDOW], "NOSEQUENCEWINDOW",NUMBER,0);
   MAKEKEY(keywords[KW_DISTANCE],      "DISTANCE",       STRING,2);
   MAKEKEY(keywords[KW_ANGLE],         "ANGLE",          STRING,3);
   MAKEKEY(keywords[KW_TORSION],       "TORSION",        STRING,4);
   MAKEKEY(keywords[KW_SHOWVIEW],      "SHOWVIEW",       NUMBER,0);
   MAKEKEY(keywords[KW_SETTORSION],    "SETTORSION",     STRING,5);
   MAKEKEY(keywords[KW_MOVEGROUP],     "MOVEGROUP",      STRING,1);
   MAKEKEY(keywords[KW_ENDGROUP],      "ENDGROUP",       NUMBER,0);
   MAKEKEY(keywords[KW_BOND],          "BOND",           STRING,2);
   MAKEKEY(keywords[KW_UNBOND],        "UNBOND",         STRING,2);
   MAKEKEY(keywords[KW_KILLUNLINKED],  "KILLUNLINKED",   NUMBER,0);
   MAKEKEY(keywords[KW_CHANGELABEL],   "CHANGELABEL",    STRING,5);
   MAKEKEY(keywords[KW_DISPLAYAS],     "DISPLAYAS",      STRING,1);
   MAKEKEY(keywords[KW_COLOURBY],      "COLOURBY",       STRING,1);
   MAKEKEY(keywords[KW_CHAINSTYLE],    "CHAINSTYLE",     STRING,3);
   MAKEKEY(keywords[KW_ZONESTYLE],     "ZONESTYLE",      STRING,3);
   MAKEKEY(keywords[KW_TYPESTYLE],     "TYPESTYLE",      STRING,3);
   MAKEKEY(keywords[KW_ATOMSTYLE],     "ATOMSTYLE",      STRING,2);
   MAKEKEY(keywords[KW_STYLE],         "STYLE",          STRING,7);
   MAKEKEY(keywords[KW_RESETSTYLES],   "RESETSTYLES",    NUMBER,0);
   MAKEKEY(keywords[KW_SELECT],        "SELECT",         STRING,1);
   MAKEKEY(keywords[KW_HYDROGENS],     "HYDROGENS",      NUMBER,0);
   MAKEKEY(keywords[KW_NOHYDROGENS],   "NOHYDROGENS",    NUMBER,0);
   MAKEKEY(keywords[KW_WATERS],        "WATERS",         NUMBER,0);
   MAKEKEY(keywords[KW_NOWATERS],      "NOWATERS",       NUMBER,0);
   MAKEKEY(keywords[KW_SURFACE],       "SURFACE",        STRING,1);
   MAKEKEY(keywords[KW_PROBE],         "PROBE",          NUMBER,1);
   MAKEKEY(keywords[KW_TRANSPARENCY],  "TRANSPARENCY",   NUMBER,1);
   MAKEKEY(keywords[KW_SURFACECOLOUR], "SURFACECOLOUR",  STRING,1);
   MAKEKEY(keywords[KW_SURFACEALL],    "SURFACEALL",     NUMBER,0);
   MAKEKEY(keywords[KW_NOSURFACEALL],  "NOSURFACEALL",   NUMBER,0);
   MAKEKEY(keywords[KW_SAVE],          "SAVE",           STRING,1);
   MAKEKEY(keywords[KW_LOAD],          "LOAD",           STRING,1);
   MAKEKEY(keywords[KW_VIEW],          "VIEW",           NUMBER,13);
   MAKEKEY(keywords[KW_ATOMXYZ],       "ATOMXYZ",        NUMBER,4);
   MAKEKEY(keywords[KW_ATOMCOLOUR],    "ATOMCOLOUR",     STRING,3);
   MAKEKEY(keywords[KW_BONDCOLOUR],    "BONDCOLOUR",     STRING,3);
   MAKEKEY(keywords[KW_ATOMDISPLAY],   "ATOMDISPLAY",    STRING,4);
}

/************************************************************************/
/*>int LxRunKeyword(int key, int on, int setup, int tell)
   ------------------------------------------------------
*//**

   \param[in]     key      A keyword's number in keywords[] (parse()'s
                           answer: PARSE_ERRC, PARSE_ERRP or
                           PARSE_COMMENT too), its parameters in
                           floatparam[] or strparam[]
   \param[in]     on       FALSE: a keyword with no parameters off
                           (its pair, as NODEPTHCUE for DEPTHCUE)
   \param[in]     setup    TRUE for the preferences file and mog.def
                           at start-up (ASPECT and DISPLAY only then)
   \param[in]     tell     TRUE: an error is shown
   \return                 FALSE for an error (LxKeywordError() says
                           what)

   Does one command.

-  28.12.26 Original (from UserSource.c's Interpret())   By: CLAUDE
-  31.12.26 The last command's value cleared (LxKeywordResult())
            By: CLAUDE
-  31.12.26 An error stops the macro, for File > Load
            (LxKeywordStopOnError())   By: CLAUDE
*/
int LxRunKeyword(int key, int on, int setup, int tell)
{
   int done = TRUE;

   sError     = NULL;
   sHasResult = FALSE;
   if(key == PARSE_COMMENT) return(TRUE);
   if(key < 0 || key >= KW_COUNT)
   {
      sError = (key == PARSE_ERRP) ? "" : NULL;
      done   = FALSE;
   }
   else
   {
      if(!on && keywords[key].nparam == 0 &&
         sActions[key].off >= 0)
      {
         key = sActions[key].off;
         on  = TRUE;
      }
      if(!on && sActions[key].off == KW_ON_ONLY)
         done = keywordError("it cannot be off");
      else
         done = sActions[key].fn(key, on, setup);
   }
   if(!done && sStopOnError) sFailed = TRUE;
   if(!done && tell)
   {
      if(sError && sError[0])
         ReqMessage2(DWindow, "Error in command file parameter",
                     sError, 0);
      else if(sError)
         ReqMessage(DWindow, "Error in command file parameter", 0);
      else
         ReqMessage(DWindow, "Error in command file", 0);
      RefreshDisplay(0);
   }
   /* File > Load: a command file stopped (a Lua macro stops itself,
      at the error it is given)
   */
   if(!done && sStopOnError && tell) LxMacroAbort();
   return(done);
}

/************************************************************************/
/*>const char *LxKeywordError(void)
   --------------------------------
*//**

   \return                 The last LxRunKeyword()'s error: what is
                           wrong with a parameter ("" if not said),
                           or NULL for a command that is not known

-  28.12.26 Original   By: CLAUDE
*/
const char *LxKeywordError(void)
{
   return(sError);
}

/************************************************************************/
/*>int Interpret(struct FileHandle *fh, int setup)
   -----------------------------------------------
*//**

   \param[in]     fh       An open preferences, defaults, colour or
                           macro file
   \param[in]     setup    TRUE for the preferences file and mog.def
                           at start-up: errors are not shown
   \return                 0

   Does the file's commands, a line each; for a macro, until Escape
   stops it (LxMacroStopped(), mog_gtk.c).

-  19.05.92 Original (UserSource.c)   By: ACRM
-  28.12.26 Each command by LxRunKeyword()   By: CLAUDE
-  29.12.26 Escape stops a macro   By: CLAUDE
*/
int Interpret(struct FileHandle *fh, int setup)
{
   char buffer[LARGEBUFF];
   int  key;

   while(!LxMacroStopped() && mygets(fh, buffer, LARGEBUFF - 1) > 0)
   {
      TERMINATE(buffer);
      key = parse(buffer, NCOMM, keywords, floatparam, strparam);
      LxRunKeyword(key, TRUE, setup, !setup);
   }
   if(setup && DispOverride)           /* mog.def's DISPLAY: a minimum */
   {
      if(ScrHeight < 200) ScrHeight = 200;
      HalfScrHeight = ScrHeight / 2.0;
   }
   return(0);
}
