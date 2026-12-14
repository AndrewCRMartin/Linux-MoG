/***************************************************************************

   Program:    MoG V1.10
   File:       menus.c
   
   Version:    V0.1
   Date:       03.03.92
   Function:   Build menus for MoG using STSLib
   
   Copyright:  1992
   Author:     Dr. Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============
   Builds all the menu and menuitem structures for MoG

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/
#ifdef FPU
#include <m68881.h>
#endif

/* Amiga system includes */
#include "includes.h"

/* STSLib include */
#include <sts/stslib.h>

struct  MenuItem        *pMenuShowCoords  = NULL,
                        *pMenuDepthCue    = NULL,
                        *pMenuGroup       = NULL,
                        *pMenuTorsion     = NULL;
                  
#define MenuShowCoords  (*pMenuShowCoords)
#define MenuDepthCue    (*pMenuDepthCue)
#define MenuGroup       (*pMenuGroup)
#define MenuTorsion     (*pMenuTorsion)

/***************************************************************************/
struct Menu *BuildMoGMenus(struct Screen *scrn)
{
   struct Menu       *Project       = NULL,
                     *Display       = NULL,
                     *Calculate     = NULL,
                     *Modify        = NULL,
                     *Colour        = NULL,
                     *SpaceFill     = NULL;
   struct MenuItem   *MenuPlot      = NULL,
                     *MenuDefaults  = NULL,
                     *MenuLabels    = NULL;
               
/*** Main menus ***/
   Project     = BuildMenu(scrn, NULL,       "Project");
   Display     = BuildMenu(scrn, Project,    "Display");
   Calculate   = BuildMenu(scrn, Display,    "Calculate");
   Modify      = BuildMenu(scrn, Calculate,  "Modify");
   Colour      = BuildMenu(scrn, Modify,     "Colour");
   SpaceFill   = BuildMenu(scrn, Colour,     "Space Fill");
   
/*** Project MenuItems ***/
   BuildMenuItem(scrn,0,(APTR)Project,"Open...",               'O', 0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Add Fragment...",       '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Save",                  'S', 0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Save As...",            '\0',0,0,0,1);
   MenuPlot = 
   BuildMenuItem(scrn,0,(APTR)Project,"Plot              »",   '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Paper...",              '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Set Convert...",        '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Convert...",            '\0',0,0,0,1);
   MenuDefaults = 
   BuildMenuItem(scrn,0,(APTR)Project,"Defaults          »",   '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"About...",              '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"User",                  '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Project,"Quit...",               'Q', 0,0,0,1);
   /* Plot subitems */
   BuildMenuItem(scrn,1,(APTR)MenuPlot,"IFF...",               'I' ,0,0,0,1);
   BuildMenuItem(scrn,1,(APTR)MenuPlot,"PostScript...",        'P' ,0,0,0,1);
   BuildMenuItem(scrn,1,(APTR)MenuPlot,"HPGL...",              'G' ,0,0,0,1);
   /* Defaults subitems */
   BuildMenuItem(scrn,1,(APTR)MenuDefaults,"Read...",          'R' ,0,0,0,1);
   BuildMenuItem(scrn,1,(APTR)MenuDefaults,"Write...",         'W' ,0,0,0,1);
   
/*** Display MenuItems ***/
   MenuLabels   = 
   BuildMenuItem(scrn,0,(APTR)Display,"Labels             »",  '\0',0,0,1,1);
   pMenuDepthCue = 
   BuildMenuItem(scrn,0,(APTR)Display,"Depth Cue",             '\0',0,0,2,1);
   BuildMenuItem(scrn,0,(APTR)Display,"Step Size...",          '\0',0,0,1,1);
   BuildMenuItem(scrn,0,(APTR)Display,"Screen To Back",        'B', 0,0,1,1);
   BuildMenuItem(scrn,0,(APTR)Display,"Centre on Atom",        '\0',0,0,1,1);
   /* Labels subitems */
   pMenuShowCoords =
   BuildMenuItem(scrn,1,(APTR)MenuLabels,"Show Coordinates",   '\0',0,0,2,1);
   BuildMenuItem(scrn,1,(APTR)MenuLabels,"All Atoms",          '\0',0,0,1,1);
   BuildMenuItem(scrn,1,(APTR)MenuLabels,"Off",                'L' ,0,0,1,1);

/*** Calculate MenuItems ***/
   BuildMenuItem(scrn,0,(APTR)Calculate,"Distance",            'D' ,0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Calculate,"Angle",               'A' ,0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Calculate,"Torsion",             'T' ,0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Calculate,"View",                '\0',0,0,0,1);

/*** Modify MenuItems ***/
   pMenuTorsion = 
   BuildMenuItem(scrn,0,(APTR)Modify,"Torsion",                '\0',0,0,2,1);
   pMenuGroup   = 
   BuildMenuItem(scrn,0,(APTR)Modify,"Move Group",             'M' ,0,0,2,1);
   BuildMenuItem(scrn,0,(APTR)Modify,"Make Bond",              '\0',0,0,1,1);
   BuildMenuItem(scrn,0,(APTR)Modify,"Break Bond",             '\0',0,0,1,1);
   BuildMenuItem(scrn,0,(APTR)Modify,"Set View...",            '\0',0,0,1,1);
   BuildMenuItem(scrn,0,(APTR)Modify,"Kill Unlinked",          '\0',0,0,1,1);
   BuildMenuItem(scrn,0,(APTR)Modify,"Change Label...",        '\0',0,0,1,1);
                  
/*** Colour MenuItems ***/
   BuildMenuItem(scrn,0,(APTR)Colour,"Set Colours...",         'C', 0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Colour,"Read Colour File...    ",'\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Colour,"Set Palette...",         '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Colour,"Save Palette...",        '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)Colour,"Load Palette...",        '\0',0,0,0,1);

/*** Space Fill MenuItems ***/
   BuildMenuItem(scrn,0,(APTR)SpaceFill,"CPK Setup...    ",    '\0',0,0,0,1);
   BuildMenuItem(scrn,0,(APTR)SpaceFill,"Run CPK",             'F' ,0,0,0,1);
   
   return(Project);
}


