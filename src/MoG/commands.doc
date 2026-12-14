                                MoG
                                ===
                              
                          SciTech Software
                              
                           Copyright 1991


   ============================================================
   This software and documentation is exclusively licensed to
   Commodore (UK), Ltd. and its agents, for evaluation purposes
   only.
   ============================================================




                             ---oOo---



A. DEFAULTS FILE COMMANDS
=========================

The file mog.def is read from the current directory or from the
S: directory. If not present, hard-coded defaults are used; if
present, the file may contain any of the following commands.
These commands set defaults for the program. With the exception
of the ASPECT, DISPLAY, LABELSIZE, LABELFONT, LABELPEN and
DISPOSE commands all these options may be set within the program.

1. Display setup
----------------
ASPECT ratio      Controls the aspect ratio of the display
DISPLAY x y       Sets the dimensions of the screen (defaults
                  to the same size as the Workbench screen).

2. PostScript control
---------------------
SIZE x y          Sets the defualt size of the PostScript or
                  HPGL output
OFFSET x y        Sets the offset for the PostScript output
EPSF              Selects EPSF output as the default
OUTLINE           Draws an outline round the plot
NOOUTLINE         Doesn't draw an outline (default)
LABELSIZE size    Point size of labels
LABELFONT font    Font for labels

3. Display control
------------------
PEN pen r g b     Set colour of pen (Also used in .pal files
                  read and written by LOAD/SAVE PALETTE) 
SHOWCOORDS        Coordinates will be shown when an atom is
                  clicked
DEPTHCUE          Depth cueing on
NODEPTHCUE        Depth cueing off (default)
ROTSTEP step      Step size for rotations (in degrees)
TRANSSTEP step    Step size for translations (in cooridinate
                  units)
MAGSTEP step      Step size for magnifications
LABELPEN colour   Pen number for labels

4. Space Fill
-------------
PREVIEW           Select preview mode
SHADE             Select simple shading model
RAYTRACE          Select full raytracing
HAM               Select HAM screen
EHB               Select EHB screen
SHINY             Select shiny surface
MATT              Select matt surface
CPKSIZE FULL|HALF|QUARTER|EIGHTH   Select image size
BACKGROUND r g b  Set background colour
AMBIENT r g b     Set ambient light colour
YOFFSET yoff      Set offset of space fill screen from top
                  of screen
DISPOSE           Dispose of datafile used for space fill when
                  space fill is finished.   

5. Miscellaneous
----------------
CONVERT command   Command for performing conversions to .mog
                  format


B. COLOURING FILES
==================
The following commands are only used in colouring files. These
are read using the READ COLOURING FILE menu item.

ATOM atnam colour            Set colour of an atom
TYPE resnam colour           Set colour of a residue
ZONE resnum1 resnum2 colour  Set colour of a residue range
LINK atnam1 atnam2 colour    Set colour of the link between
                             two atoms


