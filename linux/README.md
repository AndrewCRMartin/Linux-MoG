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



TODO


Integrate the code for Convert and Unconvert into MoG. The new version should simply allow PDB and CSSR files to be read and written directly from the MoG 'Project' menu. The GUI for Convert and Unconvert




Remove the rotation and scaling buttons from the screen and replace them with mouse movements as described in the following table:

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

Create a Linux icon to start MoG based on the icon used for AMPlot

