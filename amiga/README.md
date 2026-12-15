


                       MM    MM        GGG
                       M M  M M       G   G
                       M  MM  M       G   
                       M      M  ooo  G  GG
                       M      M o   o G   G
                       M      M o   o G   G
                       M      M  ooo   GGG

                       ====================

Copyright Information
=====================

This software is protected by United Kingdom Copyright Law and
International Treaty provisions. You must therefore treat this software 
like a book with the exception that you are authorised to make two 
backup copies for the sole purpose of protecting your investment in this
software.

The software is licensed for use on one Amiga computer at any one time by
any number of people. Thus, you may freely move the software from one 
computer to another as long as there is no possibility of the software 
being used at one location while it is being used at another location. 
Just as a book may only be read by one person at a time (unless it is 
illegally photocopied....), this software may only be used by one 
person on a single computer at one time. If this software is in use on 
more than one computer at the same time, you are in breach of SciTech 
Software's copyright and of this license agreement. Consequently, you are 
breaking the law and forfeit the right to use this software.

Warranty
========

The physical diskette and documentation are warranted to be free from 
defects in materials and workmanship for thirty (30) days from the date 
of purchase. If a defect in the diskette or the documentation is notified 
within 30 days, SciTech Software will replace the defective diskette 
and/or documentation. Such warranty is limited to the replacement and 
shall not, in any event, encompass any other damages, including, but not 
limited to, loss of profit, special, incidental, consequential, or other 
claims.

The program and documentation is sold "as is" and without warranty as to 
performance, merchantability, or fitness for a particular purpose. In
particular, while every effort has been made to make the PostScript 
output of this program match the requirements of the PostScript and EPSF 
standards, no guarantee is made that the software will work with all 
PostScript software. If you identify any incompatibilities, you are 
encouraged to report them on the bug or enhancement request forms 
supplied.

This warranty does not affect your statutory rights.

Registration
============

Please complete and return the registration form at the back of this 
manual. Doing so will entitle you to updates to the software. Also 
supplied at the back of the manual and on the disk are Bug Report and 
Enhancement Request forms.

1. Introduction
===============

MoG is a full-featured molecular graphics program for the Commodore Amiga
(Amiga is a trademark of Commodore-Amiga, Inc.). The program is fully 
compatible with AmigaDOS V2.0, the enhanced chip set and the Amiga A3000.

Installation
------------
MoG is supplied on a single floppy disk and requires V1.3, or above, of 
the operating system. Ideally, the program should be run with V2.0 on a 
machine possessing a de-interlacing board, although it will run 
satisfactorily on other systems. MoG requires at least 1M byte of memory
and two disk drives, or a hard disk, are recommended.

A Floppy-Disk System

Before using MoG you should copy the disk provided and place the original 
in a safe place.

A Hard-Disk System

If you are working with a hard disk, you have two options, depending 
where you wish to place the MoG program.
o  If you double-click on the Install-HD icon, MoG will be installed in a 
   directory named DH0:MoG. If the DH0:MoG directory does not exist, it 
   will be created.
o  If you double-click on the Install-HD2 icon, MoG will be installed in 
   a directory named INSTALL:MoG. To use this option, you must assign 
   INSTALL: to a directory or disk into which you wish MoG to be placed. 
   Thus a command such as:
                  ASSIGN INSTALL: WORK:
   must be issued from a CLI. If the MoG subdirectory does not exist, it 
   will be created.

If you intend to run MoG from the CLI, you should add your new MoG 
directory to your path using the command:
                  PATH directory ADD
If you are using V1.3 of the AmigaDOS, you should place this command in 
your Startup-Sequence (in the S: directory). If you are using AmigaDOS 
V2.0 or above, it should be placed in S:User-Startup.

Running MoG
-----------
From the Workbench, MoG is run by double-clicking on its icon. A high 
resolution interlaced custom screen will be opened in which you will be 
able to display stick representations of molecules and manipulate them 
in real time. From a CLI, MoG is started by typing:
                  MoG 

2. Tutorial
===========

This tutorial will let you experiment with the features of MoG using 
datafiles supplied with the program.

Getting Started
---------------
The method used to start the tutorial depends on whether you are using
a hard-disk or a floppy-disk and whether you wish to use the CLI or the 
Workbench to run the program.

CLI & HARD-DISK
Set your default directory to the samples sub-directory of the mog 
directory created by the installation procedure. For example, if you used 
the Install-HD script, issue the command:
                  CD DH0:MoG/samples
Alternatively, if you used the Install-HD2 script, issue the command:
                  CD INSTALL:MoG/samples
Now start the program with the command:
                  MoG

CLI & FLOPPY-DISK
Set your default directory to the samples sub-directory of the MoG disk:
                  CD MoG:samples

WORKBENCH
Open the MoG drawer and double-click on the MoG icon.



3. The Interface
================

This chapter will describe each of the functions available through the 
Intuition interface to MoG. The use of the gadgets which appear on the 
right hand side of the screen will be described first. The following 
sections will each describe one of the menus with menu items described 
in sub-sections.

Gadgets
-------

Project Menu
------------

Open

The Open menu item allows the user to read a .MOG format file. A file 
requester will appear from which the user may select the file to be 
displayed. If a file is chosen which does not have the .MOG extension, 
a requester will appear checking that the user really wants to load the 
file.

Save

This menu item enables the user to save a .MOG format file with any 
changes made to the structure using the modify menu. If no filename has 
been specified previously for saving the structure, MoG will display a 
file requester.

Save As

This menu item acts in the same way as Save, except that a file requester 
is always displayed.

Plot

Plot enables the user to save the current view of a molecule in one of 
three formats. The plot will be clipped in the same manner as the plot 
currently on the screen. The dimensions of the plot will default to 
having the same ratio as that of the screen; however you may over-ride 
this using the `Paper' menu item in which case clipping of the picture 
will be governed by the smaller dimension. 
IFF   The complete view of the screen is saved as a standard IFF ILBM 
      graphics file. This may then be imported into any painting program 
      to be modified at will or displayed using one of the many IFF file 
      viewers which are available. Note that the complete screen is 
      saved---including the images of the gadgets. To remove these from 
      the picture, it is simply necessary to use tha paletter requester 
      to set their colours to that of the background.
PostScript  PostScript files may be printed to a PostScript printer or 
      sent to any Preferences printer by suitable interpreter software 
      such as PixelScript. If the EPSF option in the Paper menu is set, 
      an EPSF file will be produced which may be imported into a 
      suitable desk-top publishing program.
HPGL  HPGL (Hewlett-Packard Graphics Language) is used by many pen 
      plotters. A public-domain utility called PLT: is also available 
      which acts as a standard Amiga device allowing HPGL files to be 
      printed on any Preferences printer.

Paper

Paper displays a requester in which you can set the size of the output 
plot and its offset from the bottom left hand corner of the paper. These 
dimensions are specified in inches. The default paper size and position 
places the plot at the top of a sheet of A4 paper with a suitable offset 
at the left to allow the paper to be bound. In addition there is a gadget 
for obtaining EPSF format output. When this gadget is selected, the 
Offset gadgets become ghosted. The program which imports the EPSF file 
will handle offsets and image size. If the size of text in the plot is 
important, however, the sizes specified in this requester should match 
the final graph size as closely as possible.

A small public domain utility named `epsf' is supplied in the MoG: 
directory for CLI users to scale and position EPSF files on a page and 
produce standard PostScript output.

Set Convert

The conversion utility to be used for creating .MOG format files may be 
specified here. The system default is for this to be the program 
`pdb2mog' though this may be over-ridden in the defaults file. For 
further details of file format conversion, see Chapter 6.

Convert

This displays a flie requester in which you specify the file to be 
converted to .MOG format. The conversion utility specified in 
`Set Convert' will then be run to create a file with the same name but 
with the extension .MOG.

Defaults

Read     Allows a new defaults file to be read. A file requester will 
         be displayed.
Write    Allows a defaults file to be written. A file requester will 
         be displayed.

About

This simply displays information about the program.

User

This is implemented as a dummy routine, but allows you to interface your 
own code to MoG if you have purchased the object library.

Quit

Exits from the program. A requester is displayed first to ensure you 
really wish to leave MoG.


Display Menu
------------
This menu is used to control various aspects of the molecule's display.

Labels

Labels are displayed on the molecule when atoms are clicked. The 
sub-items in this menu allow these to be controlled.
Show Coordinates     When this menu item is checked, coordinates for the 
         atom will be displayed in a requester when an atom is clicked. 
         The user must then cancel the requester to continue.
Off      This menu option switches off all labels on atoms and may be 
         abbreviated with the key sequence Right-Amiga-L.
All Atoms   This menu item causes labels to be displayed on all atoms.

Depth Cue

Toggles the use of depth cueing. When depth cueing is on, only colours 
1--6 should be used for colouring. Colours 7--12 are then set to 
two-thirds brightness version of colours 1--6 to represent parts of the 
structure which are farther away. Note that if you change colours using 
the palette requester (see below), when depth cueing is on, the darker 
set of colours will not be reset automatically when colours 1--6 are 
altered. This is, in fact useful, since the brightness and colouring of 
the darker set of colours can be tailored to suit the individual's 
requirements. To reset the darker colour set to the darker version of 
colours 1--6, simply toggle depth cueing off and on again.

Step Size

A requester is diplayed where the step sizes for rotation, translation 
and magnification may be set. The rotation step is in degrees, 
translation is in the units in which the structure is read (normally 
Angstroms) and the magnification step is a multiplication factor.

Screen To Back

Sends the MoG screen to the back allowing the Workbench screen to be 
accessed.

Centre On Atom

Allows you to centre the display on an atom. The mouse pointer will 
change to an arrow with a 1 next to indicating you must click on one 
atom.


Calculate Menu
--------------
This menu allows you to perform various calculations on the structure.

Distance

The mouse pointer will change to an arrow with 2 next to it indictaing 
you must click on two atoms. When you click on the first atom, it will 
change to a 1. Once two atoms have been clicked, a requester will be 
displayed to show the distance between the two atoms.

Angle

This works in much the same way as the Distance item, except that 3 
atoms will be requested and the angle between the atoms will be 
displayed.

Torsion

This works in much the same way as the Distance item, except that 4 
atoms will be requested and the torsion angle between the atoms will 
be displayed.

View

This displays a requester with the view matrix of the current view of 
the structure. This may be used to set the view again (see below) or 
used in other programs to set the view of a structure.


Modify Menu
-----------
This menu allows you to make changes to the structure.

Torsion

The mouse pointer will change to an arrow with a 2 next to it indicating 
you must click on two atoms. These will define a torsion angle about 
which a portion of the structure may be rotated. Note that the order in 
which you click is important. The portion of the structure linked to the 
first atom will be held stationary, while the portion linked to the 
second atom will be rotated. These two groups of atoms (stationary and 
moving) will now be coloured differently. The two z-rotate gadgets now 
control the rotation about this torsion angle. All the other gadgets 
behave as normal allowing you to change the view of the structure. When 
you select this menu item again, the new torsion angle will be fixed and 
the colours will be restored to normal.

Move Group

Once you have isolated groups of atoms (using Break Bond, below) you may 
select this menu item and click on one of the groups. Each group will 
then take on a different colour and the group on which you clicked will 
now be controlled using the gadgets with the rest of the structure 
remaining stationary. Selecting this menu item again will restore the 
original colouring and the gadgets will once again cause manipulations 
to be applied to the whole structure.

Make Bond

The mouse pointer will change to an arrow with a 2 next to it indicating 
you must click on two atoms. A new bond will be formed between these 
atoms.

Break Bond

The mouse pointer will change to an arrow with a 2 next to it indicating 
you must click on two atoms. The bond between the two atoms will be 
broken.

Set View

A requester will appear in whcih you can enter a view matrix. Such a 
matrix may be obtained by using the View item in the Calculate menu.


Colour Menu
-----------
The colour menu allows you to define various aspects of the colouring of 
a molecule. You may set the colours of all bonds linked to a particular 
atom type, all bonds in and linked to a particular residue types, all 
bonds in a range of residues, or of bonds between particular atom pairs. 
Commands tpo define the colouring may also be read from a file. This 
allows you, for example, to create files for colouring the backbone 
atoms of proteins differently from the sidechains. A palette requester 
allows you to alter the palette. Palettes may be saved to, or loaded 
from, files.

Set Colours

A requester will be displayed in which you can set colouring information 
for the molecule. The requester lets you set colours for four colouring 
classes based on residue type, atom type, residue range or a particular 
link between atoms. You can fill in data in more than one colouring 
class at the same time. The changes will be made when you click on the 
`Do It!' gadget. The colouring commands are cummulative i.e. their order 
is important. For example, if you specify a residue type is to be in 
pen 1, then that bonds between an N and a CA are to be in pen 2, you 
will get a differennt effect compared with specifying the bonds first 
and the residue type second. You may specify residue and atom names in 
upper or lower case; the colour is specified as a pen number. To use depth 
cueing, you should not use pen numbers greater than 6.

Read Colour File

This allows you to read a colouring file set up previously using the 
commands detailed below in Section 5.


Set Palette

Allows you to alter the palette. N.B. It is generally best to do this 
with depth cueing switched off. If not, the darker set of colours will 
not have been updated when you finish (unless you alter these as well). 
This does enable you to fine-tune the darker colour set. Switching depth 
cueing off and on again will reset the darker colour set automatically.

Save Palette

Produces a file requester enabling you to save a palette to a file.

Load Palette

Produces a file requester enabling you to reload a palette from a file. 
The commands to set the palette in this file may also be used in the 
mog.def file read on program startup.

Space Fill Menu
---------------
Space filled images are handles by  a separate program, CPK. This may be 
run completely separately. However, the Space Fill menu lets you set up 
parameters for CPK and run the program from within MoG.

CPK Setup

CPK Setup lets you define all the parameters for running CPK although 
only one light is allowed. The stand-alone CPK program lets you define 
as many lamps as you require. Four sets of mutual exclude gadgets are 
supplied:
Mode     The mode gadgets let you define the image type. Preview uses a 
         simple sphere stamping Painters' algorithm to generate a quick 
         space filled picture. This performs poorly when two bonded 
         atoms are looked at face on, such that they have similar 
         positions along the z-axis. Shade uses full shaded spheres and 
         correctly treats bonded atoms although atoms will not cast 
         shadows on one another. Ray Trace gives you full simple 
         ray-tracing with cast shadows. The latter options take a 
         considerable amount of time to run. MoG can be used to create 
         batch files for later processing by CPK. See Section *** for 
         more details.
Display  Sets the screen type to HAM or EHB for Shade and Ray Trace 
         modes.
Surface  Sets the surface type to Shiny or Matt for Rat Trace mode.
Size     Sets the image size to Full, Half, Quarter or Eighth screen.

The colour of the background may be set using values between 0.0 and 
1.0 for red, green and blue. Similarly, the ambient light level and 
colour may be set.

Finally the screen Y-offset may be set. This allows the space filled 
picture to be displayed low down on the screen so that the conventional 
stick view from MoG and the space filled picture may be viewed 
simultaneously.

Run CPK
-------
Run CPK (abbreviation Right-Amiga-F) causes a data file to be written 
and CPK to be run using these data. If the DISPOSE keyword has been 
specified in mog.def, the datafile will be erased when CPK has finished. 
If not, it will remain and may be modified to run CPK later. The image 
displayed by CPK is removed by clicking the right mouse button. If the 
image is still being rendered, a requester will be displayed asking if 
you wish to interrupt the rendering process.


4. The Defaults File
====================

The defaults file is read on program startup. MoG will first look in the
current directory and then in S: for a file called mog.def. If the file 
exists it will be read and the commands will be parsed. Defaults files 
may also be read and written from within MoG although commands which 
alter the display will only take effect when read from the mog.def file 
on startup. Most of the commands simply set defaults for parameters 
which may be set in the menus. Some commands, however, are only 
available in the Defaults file. These are shown in italics.

-------------------------------------------------------------------------
Screen      ASPECT ratio      Controls the aspect ratio of the display
            DISPLAY x y       Sets the dimensions of the screen (defaults
                              to the same size as the Workbench screen).
PostScript  SIZE x y          Sets the defualt size of the PostScript or
                              HPGL output 
            OFFSET x y        Sets the offset for the PostScript output
            EPSF              Selects EPSF output as the default
            OUTLINE           Draws an outline round the plot
            NOOUTLINE         Doesn't draw an outline (default)
            LABELSIZE size    Point size of labels
            LABELFONT font    Font for labels
Display     PEN pen r g b     Set colour of pen (Also used in .pal files
                              read and written by LOAD/SAVE PALETTE)
            SHOWCOORDS        Coordinates will be shown when an atom is
                              clicked
            DEPTHCUE          Depth cueing on
            NODEPTHCUE        Depth cueing off (default)
            ROTSTEP step      Step size for rotations (in degrees)
            TRANSSTEP step    Step size for translations (in coordinate
                              units)
            MAGSTEP step      Step size for magnifications
            LABELPEN colour   Pen number for labels
Space Fill  PREVIEW           Select preview mode
            SHADE             Select simple shading model
            RAYTRACE          Select full raytracing
            HAM               Select HAM screen
            EHB               Select EHB screen
            SHINY             Select shiny surface
            MATT              Select matt surface
            CPKSIZE FULL      Select image size
                    HALF
                    QUARTER
                    EIGHTH
            BACKGROUND r g b  Set background colour
            AMBIENT r g b     Set ambient light colour
            YOFFSET yoff      Set offset of space fill screen from top
                              of screen
            DISPOSE           Dispose of datafile used for space fill 
                              when space fill is finished.
Misc.       !                 Comment
            CONVERT command   Command for performing conversions to
                              .mog format
-------------------------------------------------------------------------


5. The Colouring File
=====================

The colouring file is read using the Read Colour File menu item from the
Colouring menu. Colour files may be set up to impose predefined sets of 
colouring on a molecule. The supplied example backbone.col will colour 
the backbone atoms differently from the sidechains of a protein or 
peptide.

The available commands are shown in the Table.

-------------------------------------------------------------------------
!                             Comment
ATOM atnam colour             Set colour of an atom
TYPE resnam colour            Set colour of a residue
ZONE resnum1 resnum2 colour   Set colour of a residue range
LINK atnam1 atnam2 colour     Set colour of the link between
                              two atoms
-------------------------------------------------------------------------

6. File Formats
===============

The Format Conversion Utilities
-------------------------------

The Format of the .MOG File
---------------------------


7. The CPK Program
==================

8. History of MoG
=================
The first version of MoG was written in 1986 when the graphics 
capabilities of the Amiga made it unique amongst personal computers. At 
this time, molecular graphics programs were rare on anything less that 
Evans and Sutherland vector graphics workstations and Silicon Graphics 
workstations costing tens or hundreds of times the price of the Amiga.

MoG was developed by Dr. Andrew Martin on an Amiga 3000/25/100 computer.

SciTech Software acknowledges the use of Charlie Heath's file requester 
and the palette requester from ProSuite by *******.

The following is quoted from the documentation accompanying the file
requester:

***	This material is copyright (c) 1986 by C. Heath of Microsmiths, 
Inc. Permission is granted to use these files in any way with the 
following exceptions:
1. The files shall not be posted on any telecommunications service,
   public or private, except for BIX until January 15, 1987.
2. The files may only be distributed in archive format, with no 
   modifications. If you make any improvements on the file requester 
   and would like to generally distribute them, please contact "cheath" 
   on BIX, or write to: Microsmiths Inc, PO Box 561, Cambridge, MA 02140
3. The requester may be used in any commercial product, but must be in
   object code format.  You are free to make modifications for use in 
   your product.  Permission is granted to Lattice, Inc, and to Manx, 
   Inc, to include the source files in archive format.

	Thank you, and enjoy.
   
		...cheath



