# Linux port of MoG: builds the ORIGINAL sources in ../src/MoG with a
# GTK3 interface from their #ifdef __linux__ blocks (target mog-gtk,
# written as ../bin/mog), and as they were against an AmigaOS shim and
# SDL2 (target mog, written as ../bin/mog.sdl). Its companions Convert,
# UnConvert and CPK are built the same two ways, as ../bin/convert,
# ../bin/unconvert, ../bin/cpk (GTK) and ../bin/*.sdl. Apart from those
# the build writes nothing outside its build directory, linux/build (see
# INSTALL.md):
#
#   cmake -S linux -B linux/build && cmake --build linux/build
#   ctest --test-dir linux/build
#
cmake_minimum_required(VERSION 3.18)   # file(ARCHIVE_EXTRACT)
project(MoGLinux C)

# compile_commands.json, for tools/check64.py (applies to targets created
# after this line, so it must come first).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The original sources (../src) and the Amiga distribution (../amiga),
# whose data the tests use
set(TOP_SRC_DIR       ${CMAKE_CURRENT_SOURCE_DIR}/../src)
set(AMIGA_DIR         ${CMAKE_CURRENT_SOURCE_DIR}/../amiga)
set(MOG_SRC_DIR       ${TOP_SRC_DIR}/MoG)
set(ROUTINES_DIR      ${TOP_SRC_DIR}/routines)
set(BIOPLIB_DIR       ${TOP_SRC_DIR}/bioplib)
set(CONVERT_SRC_DIR   ${TOP_SRC_DIR}/Convert)
set(UNCONVERT_SRC_DIR ${TOP_SRC_DIR}/Unconvert)
set(MAKEMOG_SRC_DIR   ${TOP_SRC_DIR}/Convert/small)
set(CPK_SRC_DIR       ${TOP_SRC_DIR}/cpk)
set(PLT_SRC_DIR       ${AMIGA_DIR}/PLT)
set(FF185_DIR    ${CMAKE_CURRENT_BINARY_DIR}/ff185)   # extracted IFF headers
set(SHIM_INC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shim/include)
set(SHIM_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shim/mylib)  # "mylib:*.h" stand-ins

option(MOG_BUILD_APP "Build the MoG executable" ON)

# The original sources include headers by AmigaDOS assign name, e.g.
# #include "mylib:amihelp.h", so the stand-ins in shim/mylib have colons in
# their file names. Make cannot take such paths as dependencies ("multiple
# target patterns"); GCC writes them unescaped into -MD depfiles, and
# CMake's depfile reader mangles a "\:" escape. So:
#   - GCC depfiles are switched off (CMAKE_DEPFILE_FLAGS_C);
#   - every build re-hashes all headers (shim, moglib wrappers, the
#     extracted IFF headers, rt/rt_compat.h and the other forced ones,
#     and the original ones in ../src and ../amiga/PLT) into a
#     colon-free stamp file, rewritten only
#     on a change;
#   - every object depends on that stamp, so editing any header
#     rebuilds everything (cheap for a project this size).
set(CMAKE_DEPFILE_FLAGS_C "")

set(SHIM_STAMP ${CMAKE_CURRENT_BINARY_DIR}/shim_headers.stamp)
add_custom_target(shim_headers_stamp
    COMMAND ${CMAKE_COMMAND}
            "-DHEADER_DIRS=${CMAKE_CURRENT_SOURCE_DIR}/shim|${CMAKE_CURRENT_SOURCE_DIR}/moglib|${CMAKE_CURRENT_SOURCE_DIR}/rt|${CMAKE_CURRENT_SOURCE_DIR}/plt|${CMAKE_CURRENT_SOURCE_DIR}/sdl|${CMAKE_CURRENT_SOURCE_DIR}/gtk|${MOG_SRC_DIR}|${ROUTINES_DIR}|${BIOPLIB_DIR}|${FF185_DIR}/include|${CONVERT_SRC_DIR}|${UNCONVERT_SRC_DIR}|${PLT_SRC_DIR}|${CPK_SRC_DIR}"
            -DSTAMP=${SHIM_STAMP}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shim_headers_stamp.cmake
    BYPRODUCTS ${SHIM_STAMP}
    COMMENT "Checking headers"
    VERBATIM)

function(shim_depends_on_headers target)
  add_dependencies(${target} shim_headers_stamp)
  get_target_property(_srcs ${target} SOURCES)
  set_source_files_properties(${_srcs} TARGET_DIRECTORY ${target}
      PROPERTIES OBJECT_DEPENDS ${SHIM_STAMP})
endfunction()

# ---------------------------------------------------------------------
# Settings shared by EVERY target (shim, tests and the original MoG
# sources): shim include paths, forced amiga_compat.h, and warnings.
# -Wpointer-to-int-cast / -Wint-to-pointer-cast catch the 32-bit
# pointer/integer assumptions (BPTR, APTR, ULONG tag data) on LP64.
# ---------------------------------------------------------------------
add_library(amiga_compat INTERFACE)
target_include_directories(amiga_compat INTERFACE ${SHIM_INC_DIR} ${SHIM_LIB_DIR})
target_compile_options(amiga_compat INTERFACE
    "SHELL:-include ${SHIM_INC_DIR}/amiga_compat.h"
    # Exec lists are walked through overlaid Node/List pointers.
    -fno-strict-aliasing
    -Wall
    -Wpointer-to-int-cast
    -Wint-to-pointer-cast)

# ---------------------------------------------------------------------
# Dependencies: SDL2 (CMake config first, then pkg-config) and pthreads
# ---------------------------------------------------------------------
find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
  find_package(PkgConfig QUIET)
  if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 QUIET IMPORTED_TARGET sdl2)
    if(SDL2_FOUND)
      add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
    endif()
  endif()
endif()
if(NOT SDL2_FOUND)
  message(FATAL_ERROR
    "SDL2 development files not found "
    "(Fedora: sudo dnf install SDL2-devel).")
endif()
message(STATUS "Using SDL2 ${SDL2_VERSION}")
# SDL2's test library (part of SDL2-devel) provides the 8x8 text font.
if(TARGET SDL2::SDL2test)
  set(SDL2_TEST_LIB SDL2::SDL2test)
else()
  find_library(SDL2_TEST_LIB NAMES SDL2_test HINTS ${SDL2_LIBRARY_DIRS})
  if(NOT SDL2_TEST_LIB)
    message(FATAL_ERROR "SDL2 test library (libSDL2_test) not found")
  endif()
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# ---------------------------------------------------------------------
# AmigaOS shim: exec, dos, graphics and intuition on POSIX and SDL2.
# ---------------------------------------------------------------------
add_library(amigashim STATIC
    shim/src/shim_exec.c
    shim/src/shim_dos.c
    shim/src/shim_intuition.c
    shim/src/shim_gadgets.c
    shim/src/shim_asl.c
    shim/src/shim_menus.c
    shim/src/shim_graphics.c
    shim/src/shim_dospath.c
    shim/src/shim_sasc.c
    shim/src/shim_system.c
    shim/src/shim_timer.c
    shim/src/amiga_sdl.c)
target_include_directories(amigashim PRIVATE shim/src)
target_link_libraries(amigashim PUBLIC
    amiga_compat SDL2::SDL2 ${SDL2_TEST_LIB} Threads::Threads m)
# The shim itself uses GNU/POSIX extensions (renameat2, recursive mutex
# initialiser, program_invocation_short_name). Defined on the command
# line because amiga_compat.h is force-included before any source line.
target_compile_definitions(amigashim PRIVATE _GNU_SOURCE)
target_compile_options(amigashim PRIVATE -Wextra -Wno-unused-parameter)
# system() in the original code takes AmigaDOS command lines (SAS/C):
# route every call through shim_system.c's __wrap_system.
target_link_options(amigashim INTERFACE -Wl,--wrap=system)

# ---------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------
enable_testing()
add_executable(compat_test tests/compat_test.c)
target_link_libraries(compat_test PRIVATE amiga_compat m)
add_test(NAME compat_test COMMAND compat_test)

# graphics and intuition, on SDL's dummy video driver (no window shown)
add_executable(gfx_test tests/gfx_test.c)
target_include_directories(gfx_test PRIVATE shim/src)
target_link_libraries(gfx_test PRIVATE amigashim)
add_test(NAME gfx_test COMMAND gfx_test)
add_executable(intuition_test tests/intuition_test.c)
target_include_directories(intuition_test PRIVATE shim/src)
target_compile_definitions(intuition_test PRIVATE _GNU_SOURCE)
target_link_libraries(intuition_test PRIVATE amigashim)
add_test(NAME intuition_test COMMAND intuition_test)

add_executable(asl_test tests/asl_test.c)
target_include_directories(asl_test PRIVATE shim/src)
target_compile_definitions(asl_test PRIVATE _GNU_SOURCE)
target_link_libraries(asl_test PRIVATE amigashim)
add_test(NAME asl_test COMMAND asl_test)

# The POSIX exec.library and dos.library.
add_executable(exec_test tests/exec_test.c)
target_include_directories(exec_test PRIVATE shim/src)
target_link_libraries(exec_test PRIVATE amigashim)
add_test(NAME exec_test COMMAND exec_test)

add_executable(dos_test tests/dos_test.c)
target_include_directories(dos_test PRIVATE shim/src)
target_compile_definitions(dos_test PRIVATE _GNU_SOURCE)
target_link_libraries(dos_test PRIVATE amigashim)
add_test(NAME dos_test COMMAND dos_test)
add_executable(timer_test tests/timer_test.c)
target_link_libraries(timer_test PRIVATE amigashim)
add_test(NAME timer_test COMMAND timer_test)

# 64-bit truncation audit of every source in the build (tools/check64.py):
# pointer/int casts, 64->32-bit narrowing, and pointer- or BPTR-returning
# functions declared (or called undeclared) as returning int elsewhere.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  add_test(NAME check64
           COMMAND ${Python3_EXECUTABLE} -I
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/check64.py
                   ${CMAKE_CURRENT_BINARY_DIR})
endif()

# ---------------------------------------------------------------------
# Settings for the original 1991-93 SAS/C code (src/MoG, src/routines):
# implicit int and K&R declarations, so gnu89. FPU is deliberately left
# undefined (it selects the 68881 code paths).
# ---------------------------------------------------------------------
function(original_sasc_code target)
  set_target_properties(${target} PROPERTIES C_STANDARD 90 C_EXTENSIONS ON)
  target_compile_options(${target} PRIVATE -fcommon -Wno-implicit-int
                         -Wno-implicit-function-declaration)
endfunction()

# ---------------------------------------------------------------------
# moglib: MoG's support library (AmigaSupp, AMLib, Biop, PDLib, plotting)
# from ../src/routines, compiled unmodified, plus linux/moglib replacements
# for the parts that cannot run on 64-bit Linux (see linux/moglib/README):
#   DBuff.c, GetAFile.c, movewords.a (now in ../amiga/src/routines;
#   ClipDraw.a, also there, is covered by ClipDraw.c). GetAFile's Intuition requester, GetAFile/getfile.c, is
#   compiled unchanged through moglib/moglib_getfile.c.
# ---------------------------------------------------------------------
# The Electronic Arts IFF headers (iff/iff.h, ilbm.h, gio.h, packer.h,
# compiler.h) that src/routines/iff.c and src/routines/ILBM/ need come from
# Fish disk 185. They are extracted from the archive into the build
# tree (re-extracted if the archive changes); src/ff185 stays untouched.
set(FF185_ARCHIVE ${TOP_SRC_DIR}/ff185/ff_185.lha)
if(NOT EXISTS ${FF185_ARCHIVE})
  message(FATAL_ERROR "Fish disk 185 archive not found: ${FF185_ARCHIVE}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${FF185_ARCHIVE})
file(REMOVE_RECURSE ${FF185_DIR})
file(ARCHIVE_EXTRACT INPUT ${FF185_ARCHIVE} DESTINATION ${FF185_DIR}
     PATTERNS "include/iff/*")
if(NOT EXISTS ${FF185_DIR}/include/iff/ilbm.h)
  message(FATAL_ERROR "include/iff/ilbm.h not found in ${FF185_ARCHIVE}")
endif()
add_library(moglib STATIC
    ${ROUTINES_DIR}/angle.c
    ${ROUTINES_DIR}/Border3D.c
    ${ROUTINES_DIR}/chresize.c
    ${ROUTINES_DIR}/ClipDraw.c
    ${ROUTINES_DIR}/ColReq/color.c
    ${ROUTINES_DIR}/ColReq/colordat.c
    ${ROUTINES_DIR}/ColReq/hsl.c
    ${ROUTINES_DIR}/CSClip.c
    ${ROUTINES_DIR}/disptype.c
    ${ROUTINES_DIR}/fit.c
    ${ROUTINES_DIR}/GetAFile/safeclose.c
    ${ROUTINES_DIR}/gadgmenu.c
    ${ROUTINES_DIR}/general.c
    ${ROUTINES_DIR}/handlemenu.c
    ${ROUTINES_DIR}/hpgl.c
    ${ROUTINES_DIR}/iff.c
    ${ROUTINES_DIR}/ILBM/iffw.c
    ${ROUTINES_DIR}/ILBM/ilbmw.c
    ${ROUTINES_DIR}/ILBM/packer.c
    ${ROUTINES_DIR}/Make3D.c
    ${ROUTINES_DIR}/myio.c
    ${ROUTINES_DIR}/pad.c
    ${ROUTINES_DIR}/parse.c
    ${ROUTINES_DIR}/pointer.c
    ${ROUTINES_DIR}/PSRoutines.c
    ${ROUTINES_DIR}/STSAutoRequest.c
    ${ROUTINES_DIR}/text.c
    ${ROUTINES_DIR}/WaitForReq.c
    moglib/moglib_amlib.c
    moglib/moglib_dbuff.c
    moglib/moglib_getafile.c
    moglib/moglib_getfile.c
    moglib/moglib_iff.c
    moglib/moglib_movewords.c
    moglib/moglib_scanf_double.c)
# moglib/include (wrappers for iff/iff.h and iff/ilbm.h) must come before
# the extracted headers: each wrapper #include_next's the real one. SYSTEM keeps the
# 1988 headers' warnings (e.g. "#endif COMPILER_H") out of the log.
target_include_directories(moglib PRIVATE shim/src moglib/include)
target_include_directories(moglib SYSTEM PRIVATE ${FF185_DIR}/include)
# src/routines/GetAFile/safeclose.c (1986) includes no prototypes: give it
# them, so nothing is called as returning int.
set_source_files_properties(${ROUTINES_DIR}/GetAFile/safeclose.c PROPERTIES
    COMPILE_OPTIONS "-include;proto/all.h")
# src/routines/iff.c's WriteIFF writes host byte order; moglib_iff.c wraps
# it with the big-endian fix-up.
set_source_files_properties(${ROUTINES_DIR}/iff.c PROPERTIES
    COMPILE_DEFINITIONS WriteIFF=moglib_WriteIFF_hostorder)
target_link_libraries(moglib PUBLIC amigashim)
original_sasc_code(moglib)

# ---------------------------------------------------------------------
# PDB and CSSR files: read and written with BiopLib (../src/bioplib, only
# the files these need) by the GTK programs, whose code uses it in its
# #ifdef __linux__ blocks: blReadPDB(), blReadCSSR() and blReadCSSRasPDB()
# return the list they allocate; blWritePDB() and blWriteCSSR() write.
# The .sdl programs, the original code, keep the original library's
# ReadPDB(fp, pdb, natom) and the rest (mogpdborig). shim/mylib's
# "mylib:pdb.h" and "mylib:cssr.h" give each its own headers, by
# __linux__.
# ---------------------------------------------------------------------
add_library(bioplib STATIC
    ${BIOPLIB_DIR}/BuildConect.c
    ${BIOPLIB_DIR}/FindNextResidue.c
    ${BIOPLIB_DIR}/FindResidue.c
    ${BIOPLIB_DIR}/FreeStringList.c
    ${BIOPLIB_DIR}/GetPDBChainLabels.c
    ${BIOPLIB_DIR}/GetWord.c
    ${BIOPLIB_DIR}/IndexPDB.c
    ${BIOPLIB_DIR}/PDB2Seq.c
    ${BIOPLIB_DIR}/PDBHeaderInfo.c
    ${BIOPLIB_DIR}/ParseRes.c
    ${BIOPLIB_DIR}/ReadCSSR.c
    ${BIOPLIB_DIR}/ReadPDB.c
    ${BIOPLIB_DIR}/StoreString.c
    ${BIOPLIB_DIR}/WritePDB.c
    ${BIOPLIB_DIR}/WrtCSSR.c
    ${BIOPLIB_DIR}/array2.c
    ${BIOPLIB_DIR}/chindex.c
    ${BIOPLIB_DIR}/fsscanf.c
    ${BIOPLIB_DIR}/hash.c
    ${BIOPLIB_DIR}/invert33.c
    ${BIOPLIB_DIR}/padterm.c
    ${BIOPLIB_DIR}/prime.c
    ${BIOPLIB_DIR}/strcatalloc.c
    ${BIOPLIB_DIR}/stringcat.c
    ${BIOPLIB_DIR}/stringutil.c
    ${BIOPLIB_DIR}/throne.c
)
# BiopLib's old names (deprecated.h) are the original library's names
# with other arguments: left out
target_compile_definitions(bioplib PUBLIC NODEPRECATION)
target_link_libraries(bioplib PUBLIC m)

add_library(mogpdborig STATIC
    ${ROUTINES_DIR}/ReadCSSR.c
    ${ROUTINES_DIR}/ReadPDB.c
    ${ROUTINES_DIR}/WriteCSSR.c
    ${ROUTINES_DIR}/WritePDB.c)
target_compile_options(mogpdborig PRIVATE -U__linux__)
target_link_libraries(mogpdborig PUBLIC moglib amigashim)
original_sasc_code(mogpdborig)

# WriteIFF end to end: the original EA writer plus the byte-order fix.
add_executable(iff_test tests/iff_test.c)
target_link_libraries(iff_test PRIVATE moglib)
add_test(NAME iff_test COMMAND iff_test)

# ---------------------------------------------------------------------
# MoG itself (src/MoG main build; its unbuilt variants nodebug, demo,
# CoPro and libversion are in ../amiga/src/MoG).
# ---------------------------------------------------------------------
# Both MoGs go in the top-level bin directory
set(MOG_BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../bin)
set(MOG_SOURCES
    ${MOG_SRC_DIR}/main.c
    ${MOG_SRC_DIR}/interface.c
    ${MOG_SRC_DIR}/gadgets.c
    ${MOG_SRC_DIR}/rou1.c
    ${MOG_SRC_DIR}/rou2a.c
    ${MOG_SRC_DIR}/rou2b.c
    ${MOG_SRC_DIR}/rou3.c
    ${MOG_SRC_DIR}/FileIO.c
    ${MOG_SRC_DIR}/UserSource.c)
if(MOG_BUILD_APP)
  add_executable(mog ${MOG_SOURCES} sdl/mog_display.c)
  # The Amiga MoG on the shim: bin/mog.sdl
  set_target_properties(mog PROPERTIES
      OUTPUT_NAME mog.sdl
      RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
  target_link_libraries(mog PRIVATE moglib amigashim)
  original_sasc_code(mog)
  # This is the Amiga MoG on the shim: its sources' #ifdef __linux__
  # blocks are the GTK version's (mog-gtk, below), so leave them out.
  target_compile_options(mog PRIVATE -U__linux__)
  # mog.def DISPLAY beyond the Amiga's 724x566: see sdl/mog_display.c
  target_link_options(mog PRIVATE "LINKER:--wrap=Interpret")
  add_test(NAME mog_display
           COMMAND ${CMAKE_COMMAND}
                   -DMOG=$<TARGET_FILE:mog>
                   -DWORK=${CMAKE_CURRENT_BINARY_DIR}/mog_display
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_display.cmake)
endif()

# ---------------------------------------------------------------------
# mog-gtk: MoG with a GTK3 user interface, from the same sources with
# their #ifdef __linux__ blocks (src/MoG/includes.h brings in
# gtk/mog_gtk.h, which sends the Amiga UI calls to gtk/mog_gtk.c). It
# still uses the shim's exec and dos (files, assigns, system()) and
# moglib, but no Intuition screen, window or graphics.
# ---------------------------------------------------------------------
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(GTK3 QUIET IMPORTED_TARGET gtk+-3.0)
endif()
if(MOG_BUILD_APP AND GTK3_FOUND)
  message(STATUS "Using GTK ${GTK3_VERSION}: building mog-gtk")
  # The GTK layer is ordinary Linux C: no forced amiga_compat.h
  # gtk/mog_gl.c: MoG's display with OpenGL (a GtkGLArea, through
  # libepoxy, as GTK itself uses), where there is OpenGL
  pkg_check_modules(EPOXY REQUIRED IMPORTED_TARGET epoxy)
  add_library(moggtk STATIC gtk/mog_gtk.c gtk/mog_gl.c)
  target_include_directories(moggtk PRIVATE ${SHIM_INC_DIR} PUBLIC gtk)
  target_compile_options(moggtk PRIVATE -Wall -Wextra)
  target_link_libraries(moggtk PUBLIC PkgConfig::GTK3 PkgConfig::EPOXY m)

  # mog/atomsel.c: Display > Atom Selection, mog/pdfplot.c: Project >
  # Plot > PDF, mog/atomlabel.c: atom labels with chain and insertion
  # code, mog/colzone.c: Set Colours' zones by residue specification,
  # mog/colour.c: colours without pens, mog/recentre.c: Display >
  # Recentre, and mog/glview.c: the view with OpenGL, hooked from
  # #ifdef __linux__
  # blocks in FileIO.c, rou1.c, rou2a.c, rou2b.c, UserSource.c and main.c
  add_executable(mog-gtk ${MOG_SOURCES} mog/atomsel.c mog/pdfplot.c
                 mog/atomlabel.c mog/colzone.c mog/colour.c
                 mog/recentre.c mog/glview.c)
  target_include_directories(mog-gtk PRIVATE mog ${MOG_SRC_DIR})
  # The Linux MoG: bin/mog
  set_target_properties(mog-gtk PROPERTIES
      OUTPUT_NAME mog
      RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
  target_link_libraries(mog-gtk PRIVATE moggtk moglib amigashim)
  original_sasc_code(mog-gtk)
  # Only the GTK layer may draw: check no Intuition or graphics.library
  # call is left in the program
  add_test(NAME mog_gtk_no_amiga_ui
           COMMAND ${CMAKE_COMMAND}
                   -DPROG=$<TARGET_FILE:mog-gtk>
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_gtk_no_amiga_ui.cmake)
  # End to end on GTK's broadway backend (in memory, no desktop window):
  # menus, dialogs, buttons, picking atoms, plots, saving, quitting
  add_test(NAME mog_gtk
           COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_gtk.sh
                   $<TARGET_FILE:mog-gtk>
                   ${AMIGA_DIR}/Distribution/FragLib/naphthalene.mog
                   ${CMAKE_CURRENT_BINARY_DIR}/mog_gtk)
  set_tests_properties(mog_gtk PROPERTIES SKIP_RETURN_CODE 77)
  # The OpenGL display against MoG's own drawing (MOG_GL=0), on a
  # headless Xvnc with Mesa's OpenGL: views, pictures, labels, depth
  # cue, picking, torsion, Move Group and saving
  add_test(NAME mog_gl
           COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_gl.sh
                   $<TARGET_FILE:mog-gtk>
                   ${AMIGA_DIR}/Distribution/FragLib/butane.mog
                   ${CMAKE_CURRENT_BINARY_DIR}/mog_gl)
  set_tests_properties(mog_gl PROPERTIES SKIP_RETURN_CODE 77)
elseif(MOG_BUILD_APP)
  message(STATUS "GTK3 not found (Fedora: sudo dnf install gtk3-devel): "
                 "not building mog-gtk")
endif()

# ---------------------------------------------------------------------
# Convert (PDB/CSSR -> MoG) and UnConvert (MoG -> PDB), the companion
# programs: built from ../src/Convert and ../src/Unconvert unchanged, on
# the same shim and moglib as MoG; and makemog (../src/Convert/small, the same as
# ../amiga/exe/Distribution/MakeMoG), the command-line converter distributed as
# example source, which has its own 1991 PDB/CSSR readers and so links
# the shim only. (amiga/src/Convert/new is a later copy of Convert with only
# its library list changed, and is not built.)
# ---------------------------------------------------------------------
if(MOG_BUILD_APP)
  add_executable(convert
      ${CONVERT_SRC_DIR}/main.c
      ${CONVERT_SRC_DIR}/interface.c
      ${CONVERT_SRC_DIR}/rou1.c
      ${CONVERT_SRC_DIR}/rou2.c)
  target_link_libraries(convert PRIVATE mogpdborig moglib amigashim)
  original_sasc_code(convert)
  # The Amiga program on the shim, bin/convert.sdl: its #ifdef __linux__
  # blocks are the GTK version's (convert-gtk)
  set_target_properties(convert PROPERTIES
      OUTPUT_NAME convert.sdl
      RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
  target_compile_options(convert PRIVATE -U__linux__)

  add_executable(makemog
      ${MAKEMOG_SRC_DIR}/main.c
      ${MAKEMOG_SRC_DIR}/makemog.c
      ${MAKEMOG_SRC_DIR}/readpdb.c
      ${MAKEMOG_SRC_DIR}/readcssr.c)
  target_link_libraries(makemog PRIVATE amigashim)
  original_sasc_code(makemog)
  # makemog.h includes no prototypes: an undeclared OpenLibrary() would
  # return a truncated 64-bit pointer. And readcssr.c takes PI from SAS/C's
  # <math.h> (glibc has only M_PI); src/routines/macros.h defines its own PI
  # for MoG, so it is defined here for this file only.
  target_compile_options(makemog PRIVATE "SHELL:-include proto/all.h")
  set_source_files_properties(${MAKEMOG_SRC_DIR}/readcssr.c PROPERTIES
      COMPILE_DEFINITIONS "PI=3.14159265358979323846")
  add_test(NAME makemog_same
           COMMAND ${CMAKE_COMMAND}
                   -DCONVERT=$<TARGET_FILE:convert>
                   -DMAKEMOG=$<TARGET_FILE:makemog>
                   -DSRC=${CONVERT_SRC_DIR}/test
                   -DWORK=${CMAKE_CURRENT_BINARY_DIR}/makemog_same
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/makemog_same.cmake)

  add_executable(unconvert
      ${UNCONVERT_SRC_DIR}/main.c
      ${UNCONVERT_SRC_DIR}/interface.c
      ${UNCONVERT_SRC_DIR}/rou1.c
      ${UNCONVERT_SRC_DIR}/rou2.c)
  target_link_libraries(unconvert PRIVATE mogpdborig moglib amigashim)
  original_sasc_code(unconvert)
  # The Amiga program on the shim, bin/unconvert.sdl: its #ifdef __linux__
  # blocks are the GTK version's (unconvert-gtk)
  set_target_properties(unconvert PROPERTIES
      OUTPUT_NAME unconvert.sdl
      RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
  target_compile_options(unconvert PRIVATE -U__linux__)
  # Written when the PDB/CSSR coordinates were float, so it reads them
  # with "%f"; in the library here they are double (see
  # moglib/moglib_scanf_double.c).
  set_source_files_properties(${UNCONVERT_SRC_DIR}/rou2.c PROPERTIES
      COMPILE_OPTIONS
      "-include;${CMAKE_CURRENT_SOURCE_DIR}/moglib/moglib_scanf_double.h")

  add_test(NAME convert_roundtrip
           COMMAND ${CMAKE_COMMAND}
                   -DCONVERT=$<TARGET_FILE:convert>
                   -DUNCONVERT=$<TARGET_FILE:unconvert>
                   -DPDB=${CONVERT_SRC_DIR}/test/test.pdb
                   -DWORK=${CMAKE_CURRENT_BINARY_DIR}/convert_roundtrip
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/convert_roundtrip.cmake)
endif()

# ---------------------------------------------------------------------
# CPK (../src/cpk): SciTech's space-filling (CPK) molecule renderer,
# on the same shim and moglib as MoG. (Its variants nodebug and CoPro,
# header copies and makefiles for other compiler options, are in
# ../amiga/src/rt.)
# ---------------------------------------------------------------------
if(MOG_BUILD_APP)
  add_executable(cpk
      ${CPK_SRC_DIR}/main.c
      ${CPK_SRC_DIR}/interface.c
      ${CPK_SRC_DIR}/rou1.c
      ${CPK_SRC_DIR}/rou2.c
      ${CPK_SRC_DIR}/rt.c
      rt/rt_indexf.c
      rt/rt_parse.c)
  target_link_libraries(cpk PRIVATE mogpdborig moglib amigashim)
  original_sasc_code(cpk)
  target_compile_options(cpk PRIVATE
      -include ${CMAKE_CURRENT_SOURCE_DIR}/rt/rt_compat.h)
  # The Amiga program on the shim, bin/cpk.sdl (cpk-gtk is bin/cpk)
  set_target_properties(cpk PROPERTIES
      OUTPUT_NAME cpk.sdl
      RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
  target_compile_options(cpk PRIVATE -U__linux__)
  add_test(NAME cpk_render
           COMMAND ${CMAKE_COMMAND}
                   -DCPK=$<TARGET_FILE:cpk>
                   -DSRC=${CPK_SRC_DIR}/test
                   -DWORK=${CMAKE_CURRENT_BINARY_DIR}/cpk_render
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cpk_render.cmake)
endif()

# ---------------------------------------------------------------------
# convert-gtk, unconvert-gtk, cpk-gtk: the companions with the GTK3
# interface, from their #ifdef __linux__ blocks, as bin/convert,
# bin/unconvert and bin/cpk. Convert and UnConvert are a dialog (or,
# with -q, no window at all); CPK a window of menus and settings, with
# its picture in a window of its own in full colour.
# ---------------------------------------------------------------------
if(MOG_BUILD_APP AND GTK3_FOUND)
  # mogconvert: the conversions themselves, Convert's and UnConvert's
  # rou2.c (PDB2MOG, WritePDBAsMOG, ..., MOG2PDB, ReadMOGAsPDB, ...),
  # shared by convert, unconvert and MoG (Project > Open, Save, Save As),
  # with convert/mog_convert.c, the file-to-file interface MoG uses.
  # (Unconvert/rou2.c's moglib_scanf_double.h, set above, applies here.)
  add_library(mogconvert STATIC
      ${CONVERT_SRC_DIR}/rou2.c
      ${UNCONVERT_SRC_DIR}/rou2.c
      convert/mog_convert.c)
  target_include_directories(mogconvert PUBLIC convert)
  target_link_libraries(mogconvert PUBLIC moggtk bioplib moglib amigashim)
  original_sasc_code(mogconvert)

  add_executable(convert-gtk
      ${CONVERT_SRC_DIR}/main.c
      ${CONVERT_SRC_DIR}/interface.c
      ${CONVERT_SRC_DIR}/rou1.c)
  add_executable(unconvert-gtk
      ${UNCONVERT_SRC_DIR}/main.c
      ${UNCONVERT_SRC_DIR}/interface.c
      ${UNCONVERT_SRC_DIR}/rou1.c)
  target_link_libraries(convert-gtk   PRIVATE mogconvert)
  target_link_libraries(unconvert-gtk PRIVATE mogconvert)
  # MoG reads and writes PDB and CSSR files with them
  target_link_libraries(mog-gtk PRIVATE mogconvert)
  add_executable(cpk-gtk
      ${CPK_SRC_DIR}/main.c
      ${CPK_SRC_DIR}/interface.c
      ${CPK_SRC_DIR}/rou1.c
      ${CPK_SRC_DIR}/rou2.c
      ${CPK_SRC_DIR}/rt.c
      rt/rt_indexf.c
      rt/rt_parse.c)
  target_compile_options(cpk-gtk PRIVATE
      -include ${CMAKE_CURRENT_SOURCE_DIR}/rt/rt_compat.h)
  foreach(_p convert unconvert cpk)
    set_target_properties(${_p}-gtk PROPERTIES
        OUTPUT_NAME ${_p}
        RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
    target_link_libraries(${_p}-gtk PRIVATE moggtk bioplib moglib amigashim)
    original_sasc_code(${_p}-gtk)
    add_test(NAME ${_p}_gtk_no_amiga_ui
             COMMAND ${CMAKE_COMMAND}
                     -DPROG=$<TARGET_FILE:${_p}-gtk>
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_gtk_no_amiga_ui.cmake)
  endforeach()

  # Quiet mode (-q) has no window: the same round trip as the SDL pair
  add_test(NAME convert_gtk_roundtrip
           COMMAND ${CMAKE_COMMAND}
                   -DCONVERT=$<TARGET_FILE:convert-gtk>
                   -DUNCONVERT=$<TARGET_FILE:unconvert-gtk>
                   -DPDB=${CONVERT_SRC_DIR}/test/test.pdb
                   -DMOGVER=2
                   -DWORK=${CMAKE_CURRENT_BINARY_DIR}/convert_gtk_roundtrip
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/convert_roundtrip.cmake)
  # End to end on broadway: the Convert and UnConvert dialogs, CPK's
  # menus, requesters, preview, render and saving
  add_test(NAME companions_gtk
           COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/companions_gtk.sh
                   ${MOG_BIN_DIR}
                   ${CONVERT_SRC_DIR}/test/test.pdb
                   ${CMAKE_CURRENT_BINARY_DIR}/companions_gtk)
  set_tests_properties(companions_gtk PROPERTIES SKIP_RETURN_CODE 77)
endif()

# ---------------------------------------------------------------------
# PLT: (../amiga/PLT), the HP-GL plotter handler distributed with MoG, is a
# 68000 binary with no source; the shim's PLT: device stands in for it
# (shim_dos.c, AMIGA_PLT). Its font compiler, cf.c, is built unchanged
# through plt/plt_cf.c, writing the same big-endian font files.
# ---------------------------------------------------------------------
add_executable(cf plt/plt_cf.c)
target_include_directories(cf PRIVATE shim/src)
target_link_libraries(cf PRIVATE amigashim)
original_sasc_code(cf)
add_test(NAME plt_cf
         COMMAND ${CMAKE_COMMAND}
                 -DCF=$<TARGET_FILE:cf>
                 -DSRC=${PLT_SRC_DIR}
                 -DWORK=${CMAKE_CURRENT_BINARY_DIR}/plt_cf
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/plt_cf.cmake)

foreach(_t compat_test gfx_test intuition_test asl_test exec_test dos_test timer_test iff_test amigashim moglib mog moggtk mog-gtk convert unconvert makemog cf cpk convert-gtk unconvert-gtk cpk-gtk mogconvert)
  if(TARGET ${_t})
    shim_depends_on_headers(${_t})
  endif()
endforeach()

# No test may open a window on the desktop or wait for a person, or use
# the user's MoG data directory (MOG_DATA, empty is unset).
get_property(_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${_tests} PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;MOG_DATA="
    TIMEOUT 60)
# mog_gtk runs MoG some 100 times (each dialog, menu and colour; two
# under valgrind, where there is one): longer
if(TEST mog_gtk)
  set_tests_properties(mog_gtk PROPERTIES TIMEOUT 300)
endif()
if(TEST mog_gl)
  set_tests_properties(mog_gl PROPERTIES TIMEOUT 180)
endif()
