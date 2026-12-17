   rm -rf linux/build
    cmake -S linux -B linux/build && cmake --build linux/build && ctest --test-dir linux/build




Implement the shim functions in shim/src using SDL2

cmake -S linux -B linux/build && cmake --build linux/build && ctest
--test-dir linux/build


Resume the session with
   claude --resume 57f9f136-050a-4b7a-bfc6-74a3f7d9f571

 Create a linux version (using #ifdef __linux__ blocks to indicate the changes) that uses Linux styling including full conversion to Linux windows, menus, popup requesters, etc. using GTK3

 Compile the new version as 'mog', placing it in the 'linux' directory

 create a top-level 'bin' directory and change the compile such that the full linux 'mog'
  executable is placed there instead. Ensure that the build of the SDL version placed its
  executable in the 'bin' directory and call the executable 'mog.sdl'

Modify the Convert, Unconvert and CPK programs in the same way so that they also are fully
  Linux-style programs with the build process placing the executables in the 'bin' directory
  and the SDL executable files in the same directory, but with the .sdl extension.

Add a sub-menu for CPK's export so that rather than just saying 'Save IFF' it has a submenu allowing IFF, PNG and JPG images to be generated.

Integrate the code for Convert and Unconvert into MoG. The new version should simply allow PDB and CSSR files to be read and written directly from the MoG 'Project' menu. Convert and Unconvert should still be available as standalone tools, but refactored as necessary to allow the relevant code to be shared with MoG.

move 'Import > PDB File' and 'Import > CSSR File' menu items into the 'Open' option (with   'Open > MoG' as a 3rd option). They should all use the Linux-style file chooser with filters   of .mog, .cssr, and (for PDB) .ent or .pdb. The file type filter should also allow any file. Do not include the PDB file options to select subsets of atoms - always import everything.

move 'File > Export > PDB File' and 'File > Export > CSSR File' menu items into the 'File > Save' and 'File > Save as' menu items (with 'File > Save / Save as' > MoG' as a 3rd option). They should all use the Linux-style file chooser with filters of .mog, .cssr, and (for PDB) .ent or .pdb




Retain the rotation, translation and scaling buttons on the panel at the right but add mouse movements as described in the following table:

-----------------------|----------------|----------------------|-----------------------
 Function              | Mouse movement | Mouse button pressed | Keyboard keys pressed 
-----------------------|----------------|----------------------|-----------------------
Rotate about Y axis    | left to right  | Left                 | None                  
Rotate about X axis    | up and down    | Left                 | None                  
Rotate about Z axis    | left to right  | Right                | Shift                 
Translate along X axis | left to right  | Right                | None                  
Translate along Y axis | up and down    | Right                | None                  
Translate along Z axis | up and down    | Left                 | Ctrl                  
Zoom                   | up and down    | Left                 | Shift                 
-----------------------|----------------|----------------------|-----------------------

# To rotate about the Y axis, move the mouse left and right with the left mouse button pressed.
# To rotate about the X axis, move the mouse up and down with the left mouse button pressed.
# To rotate about the Z axis, move the mouse left and right while holding down shift and pressing the right mouse button pressed.
# 
# To translate along the X axis, move the mouse left and right with the right mouse button pressed.
# To translate along the Y axis, move the mouse up and down with the right mouse button pressed.
# To translate along the Z axis, move the mouse up and down while holding down ctrl and pressing the left mouse button
# 
# To zoom, move the mouse up and down while holding down shift and pressing the left mouse button pressed.

The 'Translate along Z axis' is not working - it is behaving as if Ctrl was not pressed

It is working now

Double the window size on opening so that the complete right-hand side control panel can be seen

With the DISPLAY line removed from mog.def, the default MoG window is now much too large. I only wanted it to be twice the size of the previous default window.

The default should be 800 x 600

The shared code from 'Convert' is complaining about 'Too many connections!' 
change the check to "nconnect > MAXCON" instead of "nconnect >= MAXCON"

Change this in the original Amiga code as well


Modify the rotation, translation and scaling using mouse drags to work as described in the following table. Note that there are now multiple options for zoom:

-----------------------|----------------|----------------------|-----------------------
 Function              | Mouse movement | Mouse button pressed | Keyboard keys pressed 
-----------------------|----------------|----------------------|-----------------------
Rotate about Y axis    | left to right  | Left                 | None                  
Rotate about X axis    | up and down    | Left                 | None                  
Rotate about Z axis    | left to right  | Left                 | Shift                 
Translate along X axis | left to right  | Right                | None                  
Translate along Y axis | up and down    | Right                | None                  
Translate along Z axis | up and down    | Right                | Shift
Zoom                   | up and down    | Middle               | None
Zoom                   | None           | Middle Wheel Rotate  | None
Zoom                   | up and down    | Right                | Ctrl
-----------------------|----------------|----------------------|-----------------------

/export 2026-12-14-001742-please-commit.txt

Slow down the default animation speed when using the buttons in the right-hand panel. Add a
  'Project > Preferences' menu item that opens a window in which preferences can be set.
  Initially this should only include the animation speed which should be specified with a
  slider that goes from 2 frames per second (2fps) to 50fps. The default should be 10fps. We
  will move other options into that preferences window later.

In the shared conversion routines, any atoms with x,y or z coordinates > 9998.0 should be ignored.

Ensure that the tooltips over the buttons in the right hand panel disappear once you click on the buttons

That change didn't work for me - the tooltip stays while I am pressing the buttons.

It works now. Commit and push

Create a Linux icon to start MoG based on the .info file icon used for MoG, but make it more colourful and attractive. Size it appropriately for Linux with Desktop and taskbar size versions.

Note: install with icons with "linux/icons/install.sh [--desktop]" and
remove with "linux/icons/install.sh --uninstall"
Use Alt+F2 and type 'r' to reload Cinnamon if it isn't in the menu.

The changes to drop atoms with coordinates >9998.0 should be applied to all versions (including the original Amiga code) since it is a bugfix. In future, if I want a change applied to the original code, I will say BUGFIX at the start of my instruction.

Add the ability to load a file through the command line. The extension will specify the file type (.mog, .cssr, .pdb/.ent)

commit and push

Change the way 'Calculate > Distance', 'Calculate > Angle', and 'Calculate > Torsion' work such that they have mutually exclusive tick marks on the menu and remain active until clicked again.


Introduce a new .mog format. The first line will start with
   VERSION mog2
The new format will have 8 columns for connections between atoms rather than the current 4 columns. The .mog file parser will read the existing (version 1) file format as before and, for the new format will recognise the VERSION line and read the 8 connection columns instead of 4. The code that prints 'Too many connections' will need to handle 8 connections. When writing .mog files, the default will now be the new mog2 format, but the Convert utility will also allow the old format files to be written.

Commit and push

BUGFIX Fix the Save As crash with no molecule loaded.

Commit and push


Change the way data are loaded at file load time (but only for PDB and .mog files). Retain the current data-structure used for the internal representation (which now allows 8 connections), but also add variant structures that:
- Include and connect only CA atoms
- Include and connect only N, CA, C atoms
- Include and connect only N, CA, C, O atoms
These are the options that are included in the Convert program. The change will maintain all versions of the data.
Once that is done, add mutually exclusive menu options with check boxes:
'Display > Atom Selection > All atoms'
'Display > Atom Selection > CA atoms'
'Display > Atom Selection > N, CA, C atoms'
'Display > Atom Selection > N, CA, C, O atoms'
which that allows the user to switch between these representations simply by switching between the data structure used. When writing files, the full-data representation will always be written as these reduced versions are only used for display purposes.

Add a 'Display > Atom Selection > Hydrogens' menu option. This should be on by default, but when selected to switch it off, hydrogens will not be displayed. Since hydrogens only ever form one bond (or 'connection'), this can be done in the display code rather than by changing the data structures (i.e. if one of the atoms being connected is a hydrogen, just don't draw the connection). Code for identifying hydrogens is present in the Convert utility.

Add a 'Display > Waters' menu option. Like the Hydrogens option, this should be on by default, but when selected to switch it off, waters will not be displayed. As with hydrogens, the shold be handled in the display code. Waters can be identified using various residue names, so all of these should be excluded: HOH, OH2, OHH, DOD, OD2, ODD, WAT

Commit and push

BUGFIX Increase the maximum distance between atoms to create a connection to 1.9A

BUGFIX Modify the code that creates the connections between CA atoms so that the maximum distance is 5A.

Commit and push

Place any unused code and directories under a top-level ATTIC directory

For information I will move some other things around between the main code and the ATTIC later and commit them myself

Commit and push

Replace routines/ReadPDB.c and routines/NewReadPDB.c with bioplib/ReadPDB.c using any other dependencies that are present in the bioplib/ directory. Tell me if there are any other dependencies missing. This new version of ReadPDB() (which is called blReadPDB() ) returns the allocated PDB pointer for the linked list rather than taking the first allocated item as input.

2026-12-14-115358-please-commit.txt

=============================================================================
RESTARTING  16-Dec 01.00

Resume with claude --resume 57f9f136-050a-4b7a-bfc6-74a3f7d9f571

While you were away I have done some reorganization of the code.

I have put all of the 'ATTIC' content into a top-level 'amiga' directory and re-organized it.

The top-level directory 'Tutorial' has also been moved into 'amiga'

The top-level directory 'Distribution' has also been moved into 'amiga'

The top-level file 'Content.frag' has been moved into 'amiga/exe/Demo'

The top-level file PLT has been moved into 'amiga'

'mog.doc' has been renamed to 'amiga/README.md'

I have created a top-level directory called 'src' and put the following top level directories in there:
- 'current' is now 'src/MoG'
- 'Convert' is now 'src/Convert'
- 'UnConvert' is now 'src/Unconvert'
- 'routines' is now 'src/routines'
- 'ff185' is now 'src/ff185'
- 'bioplib' is now 'src/bioplib' (currently not tracked in Git)
- 'rt/current' is now 'src/cpk'

- 'src/MoG/*.pal' files have been moved to 'src/MoG/palettes'
- 'src/MoG/*.col' files have been moved to 'src/MoG/palettes'
- 'src/MoG/*test*.*' files have been moved to 'src/MoG/test'
- 'src/MoG/crap*' files have been moved to 'src/MoG/test'
- 'src/MoG/commands.doc' has been moved to 'docs/commands.md'

- 'src/rt/*test*.*' files have been moved to 'src/rt/test'
- 'src/rt/time.com' has been moved to 'src/rt/test'

- 'src/Convert/*test*.*' files have been moved to 'src/Convert/test'

Where applicable, '.info' files have also been moved

Remake the build process (for for both Linux/GTK and Linux/SDL versions) placing the 'CMakeFiles' directory in the 'linux/src'' directory). Create an INSTALL.md file in the 'linux' directory

I have changed the version number in the About requesters for both Amiga and Linux.


Add MOG_DATA as an environment variable that will be checked in preference to files in ~/.config/amiga/S/ , ~/.config/amiga/MOG/ and ~/.config/mog/ (i.e. check current directory first, then MOG_DATA (if set) then the .config directories. Automatically saved files (like ~/.config/mog/preferences) should be saved in MOG_DATA if set and ~/.config/mog/preferences if MOG_DATA is not set.

[AMIGA_ASSIGN_S and AMIGA_ASSIGN_MOG take priority over MOG_DATA]

As you did with ReadCSSR.c, Replace routines/WriteCSSR.c with bioplib/WrtCSSR.c using any other dependencies that are present in the bioplib/ directory. Tell me if there are any other dependencies missing. The WriteCSSR() function is replaced by blWriteCSSR()

Change the header line in the .mog version 2 format files to be 'VERSION 2.0'

Modify the .mog version 2 format to have additional columns for bval, occ, element and insert (all of which are read by the blReadPDB() function and stored in the PDB structure). Note that the chain field (currently the last field in .mog files) can be blank as can the insert field. When reading CSSR files or version 1 .mog files, none of these new fields will be populated. The equivalent changes will be needed in the data structures used within MoG.

'Space Fill > CPK Setup' doesn't need the 'Display' radio buttons under Linux. Add a 'Run' button to the 'Space Fill > CPK Setup' Requester, so that the user can press this rather than 'OK' to do the settings and generate the spacefilling image from the one place. Retain the separate 'Space Fill > Run CPK' menu item as well.

Add a menu item to generate PDF output as 'Project > Plot > PDF'

Make the PDF follow the colour scheme used on-screen

Change the ENTRY structure so that it contains a 2-character 'insert' field which should be read from the PDB 'insert' field in the Convert code.

Swap the insert and chain columns in the .mog file and note that both are optional

When an atom is clicked, the label should include the chain and insert if present.

If the chain name is numeric, the label should have a '.' after the chain label (e.g. "HIS 1.214A-CA")

Remove the 'Are you sure' requester when exiting the program from the menu or with Ctrl-Q. Retain it when the window close button is pressed.

Change the 'Colour > Set Colours' requester so that Zone: specifications take chain names (stored as 'chain' in the 'ENTRY' structure) and insert codes (stored as 'insert' in the 'ENTRY' structure) such that residue specifications can be given as (for example) '24' (when there is no chain label), 'L24', 1.24' (for numeric chain labels), 'L24B' or '1.24A'. These residue fields in the requester should be parsed using blParseRes() from ParseRes.c in bioplib.


Fix the problem with CPK colours not working unless colours have been changed.

commit and push

Rename the 'Do It!' button in the 'Set Colouring' requester to 'Apply' and swap the positions of the 'Close' and 'Apply' button. Also add a 'Reset' button that resets all colours to colour 1.

commit and push

Change the MoG logo to be in Black and the background grey rather than the current pale blue.

Swap the colours in the new logo, but make the grey paler so it is the same colour as the background of the right-hand panel

move the logo downwards so it aligns with the top of the status bar / bottom of the drawing window

Add a background region (the colour of the status bar and background of the right-hand panel) to the left of the drawing window. This should be 10 pixels wide.

commit and push

Remove the use of 16 different 'Pens' each with a colour set through a palette. Instead, 'Colour > Set Colours' should allow colours to be set directly choosing from the full palette of 16.7M colours.

commit and push

Add to the 'Colour > Set Colours' requester: 'Chain:' followed by a box to specify a chain name and a Colour palette button. This will apply a colour to a whole chain.

Add a CHAIN command to the defaults and colouring files.

Add to the 'Colour > Set Colours' requester: 'Background:' followed by a Colour palette button. This will set the background of the drawing window and will default to the current black. 

Change the 'Colour > Set Colours' requester's 'Close' button to 'OK' and get it to do an 'Apply' before it closes the requester.

Add a 'Cancel' button to the 'Colour > Set Colours' requester. This will exit the requester without making any of the changes.

commit and push

Add a new 'Colour > Colour By' menu item with subitems: 'Colour > Colour By > Chain' to set each chain to a different colour from the palette. Use the 7 colours at the middle of the palette requester (not the white or black colours). If all get used then cycle around them again.

Add 'Colour > Colour By > Residue' to set each residue type to a different Pen colour. The chosen colours should be:
- Ala Green
- Cys Yellow
- Asp Red
- Glu Red
- Phe Magenta
- Gly Bright Green
- His Light Blue
- Ile Brown
- Lys Blue
- Leu Brown
- Met Yellow
- Asn Orange
- Pro Light Green
- Gln Orange
- Arg Blue
- Ser Purple
- Thr Purple
- Val Brown
- Trp Magenta
- Tyr Pale Magenta

Add 'Colour > Colour By > Atom Type' to set each atom to a different Pen colour
- carbons should be set to white if the background is dark and black if the background (do not provide code to change this automatically if the background colour changes).
- nitrogens should be blue
- oxygens should be red
- sulphur should be yellow
- phosphorus should be magenta
- any other atom type should be green

Add a 'Dimming' slider to the 'Colour > Set Colours' requester. This will run from 0% to 100% and specifyies the amount by which background atoms should be dimmed. 0% would be the same as switching off 'Depth cue', 100% would always result in black. The initial position of the slider should be whatever is currently set.

Add a DIMMING setting to mog.def

commit and push

A rather bigger task: Split each 'bond' line half way. Thus, when colouring each line, each half will appear in the colour of the nearer atom.

Remove the LINK command and the 'Link:' options from the 'Colours > Set Colouring' requester.

commit and push

Tidy up the 'Colours > Set Colouring' requester. Make sure the text boxes line up vertically:
- atom type box with residue type, res1, atm1 and chain boxes
- res2 box with atm2
- All the colour setting boxes

Please put the "%" next to the number and make both the number and "%" sign black rather than grey. The horizontal spacing between the Res1 and Res2 boxes and between Res2 and the Colour selectors is now much too large.

The horizontal spacing is now fine, but the Reset/Apply/Cancel/OK buttons at the bottom are all to the right of the colour buttons (and dimming slider) rather than just sitting underneath the slider

commit and push

'Modify > Torsion' is not working as I can't rotate the group - instead the picture rotates. Keep using the mouse drags to move and rotate the whole structure. To the right-hand panel, add two rotation buttons titled 'Torsion' to rotate about the torsion angle. Normally these will be greyed out; they become active when in the Torsion mode.

While in Torsion mode, display the current torsion angle in the status bar at the bottom of the window, updating it as the torsion changes.

Change torsion rotation so it occurs in 1 degree steps at 2 fps. If the button has been held for more than 2 seconds change to 10 fps.

Two things: 1. After holding the button down for 5 seconds change to 20 degree steps. 2. There is a bug such that when torsions become active (and the moving group gets
  coloured to reflect that it is moving) a second chain also gets coloured in a different colour. The colours go back to normal when 'Modify > Torsions' is switched off

I selected 'Modify > Torsion' and then used the mouse wheel before selecting any atoms and got strange behaviour of the molecule disappearing and a torsion of NaN being displayed, but I can't reproduce it.

change the delay of 5 seconds for 20 degree steps to 10 seconds

commit and push

Stop the atom labels from disappearing when the molecule is rotating.

commit and push

While using the Modify mode, having deleted a bond and used the option to 'Kill Unlinked Atoms' I had a message saying 'corrupted size vs. prev_size' followed by a core dump. The core file is in linux/claude/core.2026121401

Apply the change as a BUGFIX

Remove the core file from the repository rewriting history

commit and push

BUGFIX change all K&R style function definitions to ANSI

commit and push

Add a 'Display > Recentre' menu item that centres on the centre of geometry of the structure

commit and push


Replace the logo in the right-hand panel with the one used for the Linux icon, but in black and white.

commit and push

Now for a big one. Create an OpenGL branch in which you change to OpenGL for the display, rotation, translation and scaling of a structure. Currently all maths for doing this is performed within the MoG software so those routines should become redundant for Linux with the hard work being done by OpenGL. Ideally only the part of the window that does the molecule rendering will be created with OpenGL. Use the GLFW library if necessary or if it makes the code much easier to understand.

commit and push

Remove all the old SDL and Amiga-Intuition code and expand all the __linux__ blocks so that this is now a Linux-only version.

commit and push

Saved as linux/claude/2026-12-17-000157-commit-and-push.txt
claude --resume 57f9f136-050a-4b7a-bfc6-74a3f7d9f571


=============================================================================
CURRENT

=============================================================================
TODO

Move everything in linux/ into src/

For 'Colour > Set Colouring; Zone, add a checkbox that allows CPK colouring (as used earlier in 'Colour > Colour By > Atom Type'

Change the 'Project' menu to be called 'File'

Cancel the 4-atom click for defining a torsion using escape.

Change the 'Display > Atom Selection' menu item to 'Display > Display As'
Add menu item 'Display > Display As > Ball and Stick' option
Add menu item 'Display > Display As > Wireframe' option
Add menu item 'Display > Display As > CPK' option

commit and push

BUGFIX Swap to using full version of BiopLib

commit and push

Add a new 'Display > Set Style' menu item that creates a requester similar to the 'Colours > Set Colours' on, but, instead of colours allows you to specify wireframe, ball-and-stick, CPK, CA-backbone, N/CA/C, N/CA/C/O for specified regions (zones). This would not allow changes to residue or atom types. Rather than the slider for dimming, provide a slider for line thickness that would affect wireframe, CA-backbone, N/CA/C, N/CA/C/O




Modify the 'Colour > Set Colours' requester to allow line thickness to be specified.

Add to the 'Display' menu, the following mutually exclusive sub-menu options:
- 'Display > Style > Wireframe' (default - the current display)
- 'Display > Style > Ball-and-stick' (in addition to the wireframe generates a 0.25A radius sphere at the location of each atom)
- 'Display > Style > Spacefill' (this generates sphere at each atom location with standard van der Waals radii. It should be possible to override these in the mog.def file).



Add a 'slabbing' option

Change MoG to read PDB files directly rather than writing a temporary .mog file

Remove the ENTRY structure and array (mol) and use the PDB linked list for everything. The additional fields used in ENTRY can be accomodated useing the PDB.extras field that can point to an additional EXTRAS structure used to store any additional information. The macro CREATEPDBEXTRAS() (in pdb.h) will allocate an EXTRAS structure for each item in the PDB linked list while the macro FREEPDBEXTRAS() (in pdb.h) will free those structures. pdb.h also supplies a PDBEXTRASPTR() macro for accessing fields in the EXTRAS structure

Remove global variables.

Provide a 'Project > Console' option with a tick mark that allows a console window to be opened (or closed when unticked). Currently this will be output only and will show the distances/angle/torsions from the 'Calculate' menu instead of launching a requester to do so.

commit and push

