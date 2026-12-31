# MoGLi for Linux: builds MoGLi (mogli) and its companions Convert,
# UnConvert and CPK with a GTK3 user interface, as ../bin/mogli,
# ../bin/convert, ../bin/unconvert and ../bin/cpk. The 1991-94 code
# still makes AmigaOS calls for files, memory and messages: a small
# compatibility layer (shim/) does them on Linux, and gtk/mog_gtk.h
# sends its user interface calls to the GTK layer (gtk/). Apart from the
# programs the build writes nothing outside its build directory,
# src/build (see INSTALL.md):
#
#   cmake -S src -B src/build && cmake --build src/build
#   ctest --test-dir src/build
#
cmake_minimum_required(VERSION 3.18)
project(MoGLinux C)

# All the code optimised (-O3), whatever the build type: Render >
# Surface's grid work takes seconds for a protein without (29.12.26)
add_compile_options(-O3)

# compile_commands.json, for tools/check64.py (applies to targets created
# after this line, so it must come first).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# The 1991-94 sources (here) and the sample data (../data), which the
# tests use
set(TOP_SRC_DIR       ${CMAKE_CURRENT_SOURCE_DIR})
set(DATA_DIR          ${CMAKE_CURRENT_SOURCE_DIR}/../data)
set(MOG_SRC_DIR       ${TOP_SRC_DIR}/mogli)
set(ROUTINES_DIR      ${TOP_SRC_DIR}/routines)
set(BIOPLIB_DIR       ${TOP_SRC_DIR}/bioplib)
set(CONVERT_SRC_DIR   ${TOP_SRC_DIR}/Convert)
set(UNCONVERT_SRC_DIR ${TOP_SRC_DIR}/Unconvert)
set(CPK_SRC_DIR       ${TOP_SRC_DIR}/cpk)
set(SHIM_INC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shim/include)
set(SHIM_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shim/mylib)  # "mylib:*.h" stand-ins
set(MOGLIB_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/moglib)

# MoGLi's own code includes src/routines' headers by name ("AmigaSupp.h",
# with ${ROUTINES_DIR} and ${MOGLIB_DIR} on the include path). Convert,
# UnConvert, mogconvert and src/cpk, left as they were, still include
# them by AmigaDOS assign name, e.g. #include "mylib:amihelp.h": for
# them only (original_sasc_code()), the stand-ins in shim/mylib, which
# have colons in their file names. Make cannot take such paths as dependencies ("multiple
# target patterns"); GCC writes them unescaped into -MD depfiles, and
# CMake's depfile reader mangles a "\:" escape. So:
#   - GCC depfiles are switched off (CMAKE_DEPFILE_FLAGS_C);
#   - every build re-hashes all headers (shim, moglib, gtk, rt and the
#     sources' own) into a colon-free stamp file, rewritten only on a
#     change;
#   - every object depends on that stamp, so editing any header
#     rebuilds everything (cheap for a project this size).
set(CMAKE_DEPFILE_FLAGS_C "")

set(SHIM_STAMP ${CMAKE_CURRENT_BINARY_DIR}/shim_headers.stamp)
add_custom_target(shim_headers_stamp
    COMMAND ${CMAKE_COMMAND}
            "-DHEADER_DIRS=${CMAKE_CURRENT_SOURCE_DIR}/shim|${CMAKE_CURRENT_SOURCE_DIR}/moglib|${CMAKE_CURRENT_SOURCE_DIR}/rt|${CMAKE_CURRENT_SOURCE_DIR}/gtk|${CMAKE_CURRENT_SOURCE_DIR}/mogconvert|${MOG_SRC_DIR}|${ROUTINES_DIR}|${BIOPLIB_DIR}|${CONVERT_SRC_DIR}|${UNCONVERT_SRC_DIR}|${CPK_SRC_DIR}"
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
# Settings shared by the shim, its tests and MoGLi's sources: shim include
# paths, forced amiga_compat.h, and warnings. -Wpointer-to-int-cast /
# -Wint-to-pointer-cast catch the 32-bit pointer/integer assumptions
# (BPTR, APTR, ULONG tag data) on LP64.
# ---------------------------------------------------------------------
add_library(amiga_compat INTERFACE)
target_include_directories(amiga_compat INTERFACE ${SHIM_INC_DIR})
target_compile_options(amiga_compat INTERFACE
    "SHELL:-include ${SHIM_INC_DIR}/amiga_compat.h"
    # Exec lists are walked through overlaid Node/List pointers.
    -fno-strict-aliasing
    -Wall
    -Wpointer-to-int-cast
    -Wint-to-pointer-cast)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
message(STATUS "Using GTK ${GTK3_VERSION}")

# ---------------------------------------------------------------------
# The C standard and warnings for all of MoGLi's own code (all but
# BiopLib, Convert, UnConvert, src/cpk and src/rt): ISO C90 (-std=c90, as -ansi) with -Wall
# and -pedantic, the POSIX and BSD functions declared (_DEFAULT_SOURCE).
# A file that needs C11 (designated initialisers, a string longer than
# C90 allows) has it from mog_c11() (31.12.26); Convert, UnConvert and
# CPK are left as they were (original_sasc_code()). COMMON: the 1991-94
# SAS/C code, whose headers define its globals (-fcommon). FPU is
# deliberately left undefined (it selects the 68881 code paths).
# ---------------------------------------------------------------------
function(mog_c_code target)
  set_target_properties(${target} PROPERTIES C_STANDARD 90
                        C_EXTENSIONS OFF)
  target_compile_options(${target} PRIVATE -Wall -pedantic)
  target_compile_definitions(${target} PRIVATE _DEFAULT_SOURCE)
  if(ARGV1 STREQUAL "COMMON")
    target_compile_options(${target} PRIVATE -fcommon)
  endif()
endfunction()

function(mog_c11)
  set_source_files_properties(${ARGV} PROPERTIES COMPILE_OPTIONS
                              -std=c11)
endfunction()

# Convert, UnConvert (with mogconvert, their conversions) and src/cpk
# (SciTech's CPK, to be replaced) as they were: SAS/C's implicit int
# and undeclared functions, so gnu89, without -pedantic
function(original_sasc_code target)
  set_target_properties(${target} PROPERTIES C_STANDARD 90 C_EXTENSIONS ON)
  target_compile_options(${target} PRIVATE -fcommon -Wno-implicit-int
                         -Wno-implicit-function-declaration)
  target_include_directories(${target} PRIVATE ${SHIM_LIB_DIR})
endfunction()

# ---------------------------------------------------------------------
# The AmigaOS compatibility layer: exec (memory, lists, messages, tasks),
# dos (files, AmigaDOS names and assigns), the timer, SAS/C's library
# extras and system(), on POSIX.
# ---------------------------------------------------------------------
add_library(amigashim STATIC
    shim/src/shim_exec.c
    shim/src/shim_dos.c
    shim/src/shim_dospath.c
    shim/src/shim_sasc.c
    shim/src/shim_system.c
    shim/src/shim_timer.c)
target_include_directories(amigashim PRIVATE shim/src)
target_link_libraries(amigashim PUBLIC amiga_compat Threads::Threads m)
# The shim itself uses GNU/POSIX extensions (renameat2, recursive mutex
# initialiser, program_invocation_short_name). Defined on the command
# line because amiga_compat.h is force-included before any source line.
target_compile_definitions(amigashim PRIVATE _GNU_SOURCE)
target_compile_options(amigashim PRIVATE -Wextra -Wno-unused-parameter)
mog_c_code(amigashim)
# system() in MoGLi's code takes AmigaDOS command lines (SAS/C): route
# every call through shim_system.c's __wrap_system.
target_link_options(amigashim INTERFACE -Wl,--wrap=system)

# ---------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------
enable_testing()
add_executable(compat_test tests/compat_test.c)
target_link_libraries(compat_test PRIVATE amiga_compat m)
target_include_directories(compat_test PRIVATE ${ROUTINES_DIR})
add_test(NAME compat_test COMMAND compat_test)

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
foreach(_t compat_test exec_test dos_test timer_test)
  mog_c_code(${_t})
endforeach()
# C11: their CHECK(cond, format, ...) (a variadic macro)
mog_c11(tests/exec_test.c tests/dos_test.c)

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
# moglib: MoGLi's support routines (src/routines): maths, parsing, text
# input, PostScript and HP-GL plotting, plus src/moglib's replacement
# for AMLib and the "%f"-into-double scanf for UnConvert.
# ---------------------------------------------------------------------
add_library(moglib STATIC
    ${ROUTINES_DIR}/angle.c
    ${ROUTINES_DIR}/chresize.c
    ${ROUTINES_DIR}/CSClip.c
    ${ROUTINES_DIR}/fit.c
    ${ROUTINES_DIR}/general.c
    ${ROUTINES_DIR}/hpgl.c
    ${ROUTINES_DIR}/myio.c
    ${ROUTINES_DIR}/pad.c
    ${ROUTINES_DIR}/parse.c
    ${ROUTINES_DIR}/PSRoutines.c
    moglib/moglib_amlib.c
    moglib/moglib_scanf_double.c)
target_include_directories(moglib PRIVATE shim/src ${ROUTINES_DIR})
target_link_libraries(moglib PUBLIC amigashim)
mog_c_code(moglib COMMON)

# ---------------------------------------------------------------------
# PDB and CSSR files: read and written with BiopLib (bioplib, only
# the files these need): blReadPDB(), blReadCSSR() and blReadCSSRasPDB()
# return the list they allocate; blWritePDB() and blWriteCSSR() write.
# (moglib/moglib_pdb.h brings in its headers; for Convert and the
# others, shim/mylib's "mylib:pdb.h" and "mylib:cssr.h".)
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
    ${BIOPLIB_DIR}/array3.c
    ${BIOPLIB_DIR}/phi.c
    ${BIOPLIB_DIR}/secstr.c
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

# ---------------------------------------------------------------------
# The GTK layer (gtk/mog_gtk.c: windows, menus, dialogs, the display and
# drawing; gtk/mog_gl.c: the display with OpenGL, a GtkGLArea through
# libepoxy, as GTK itself uses; gtk/mog_print.c: File > Print, GTK's
# print dialog, gtk+-unix-print-3.0). Ordinary Linux C: no forced
# amiga_compat.h.
# ---------------------------------------------------------------------
pkg_check_modules(EPOXY REQUIRED IMPORTED_TARGET epoxy)
pkg_check_modules(GTKPRINT REQUIRED IMPORTED_TARGET gtk+-unix-print-3.0)
add_library(moggtk STATIC gtk/mog_gtk.c gtk/mog_gl.c gtk/mog_print.c
            gtk/mog_seq.c)
target_include_directories(moggtk PRIVATE ${SHIM_INC_DIR} PUBLIC gtk)
target_compile_options(moggtk PRIVATE -Wextra)
mog_c_code(moggtk)
# C11: mog_gl.c's shaders, each a string longer than C90 allows
mog_c11(gtk/mog_gl.c)
target_link_libraries(moggtk PUBLIC PkgConfig::GTK3 PkgConfig::EPOXY
                      PkgConfig::GTKPRINT m)

# mogconvert: the conversions themselves, Convert's and UnConvert's
# rou2.c (PDB2MOG, WritePDBAsMOG, ..., MOG2PDB, ReadMOGAsPDB, ...),
# shared by convert, unconvert and MoGLi (File > Open, Export, Export As),
# with mogconvert/mog_convert.c, the file-to-file interface MoGLi uses.
# UnConvert's rou2.c was written when the PDB/CSSR coordinates were
# float, so it reads them with "%f"; in the library here they are
# double (see moglib/moglib_scanf_double.c).
set_source_files_properties(${UNCONVERT_SRC_DIR}/rou2.c PROPERTIES
    COMPILE_OPTIONS
    "-include;${CMAKE_CURRENT_SOURCE_DIR}/moglib/moglib_scanf_double.h")
add_library(mogconvert STATIC
    ${CONVERT_SRC_DIR}/rou2.c
    ${UNCONVERT_SRC_DIR}/rou2.c
    mogconvert/mog_convert.c)
target_include_directories(mogconvert PUBLIC mogconvert)
target_link_libraries(mogconvert PUBLIC moggtk bioplib moglib amigashim)
original_sasc_code(mogconvert)

# All the programs go in the top-level bin directory
set(MOG_BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../bin)

# ---------------------------------------------------------------------
# MoGLi: bin/mogli, from src/mogli: the 1991-94 sources, whose
# includes.h brings in gtk/mog_gtk.h, which sends the user interface
# calls to the GTK layer, and the Linux additions: Render > Atom
# Selection (atomsel.c), File > Plot's PDF (pdfplot.c), File > Plot's
# requester and File > Print (plot.c), atom labels
# with chain and insertion code (atomlabel.c), Set Colours' zones by
# residue specification (colzone.c), colours without pens (colour.c),
# Display > Labels > Style (labelstyle.c), Ray Trace > Setup
# (raytrace.c), File > Preferences and
# the preferences file (prefs.c), the Macros menu (macros.c), Lua
# macros (luamacro.c),
# Display > Recentre
# (recentre.c), Render > Set Style (setstyle.c), the atoms kept for
# a requester's Cancel (atomsave.c), Display > Orientate
# (orientate.c), Render > Surface
# (surface.c), the panel's Slab (slab.c), Render > Spacefill Style
# (lighting.c) and the view with OpenGL (glview.c).
# ---------------------------------------------------------------------
add_executable(mogli
    ${MOG_SRC_DIR}/main.c
    ${MOG_SRC_DIR}/interface.c
    ${MOG_SRC_DIR}/gadgets.c
    ${MOG_SRC_DIR}/rou1.c
    ${MOG_SRC_DIR}/rou2a.c
    ${MOG_SRC_DIR}/rou2b.c
    ${MOG_SRC_DIR}/rou3.c
    ${MOG_SRC_DIR}/FileIO.c
    ${MOG_SRC_DIR}/keywords.c
    ${MOG_SRC_DIR}/commands.c
    ${MOG_SRC_DIR}/session.c
    ${MOG_SRC_DIR}/atomsel.c
    ${MOG_SRC_DIR}/pdfplot.c
    ${MOG_SRC_DIR}/atomlabel.c
    ${MOG_SRC_DIR}/sequence.c
    ${MOG_SRC_DIR}/colourseq.c
    ${MOG_SRC_DIR}/secstruc.c
    ${MOG_SRC_DIR}/cartoon.c
    ${MOG_SRC_DIR}/colzone.c
    ${MOG_SRC_DIR}/colour.c
    ${MOG_SRC_DIR}/labelstyle.c
    ${MOG_SRC_DIR}/raytrace.c
    ${MOG_SRC_DIR}/plot.c
    ${MOG_SRC_DIR}/prefs.c
    ${MOG_SRC_DIR}/macros.c
    ${MOG_SRC_DIR}/luamacro.c
    ${MOG_SRC_DIR}/recentre.c
    ${MOG_SRC_DIR}/ballstick.c
    ${MOG_SRC_DIR}/setstyle.c
    ${MOG_SRC_DIR}/atomsave.c
    ${MOG_SRC_DIR}/orientate.c
    ${MOG_SRC_DIR}/psballs.c
    ${MOG_SRC_DIR}/surface.c
    ${MOG_SRC_DIR}/slab.c
    ${MOG_SRC_DIR}/lighting.c
    ${MOG_SRC_DIR}/glview.c)
target_include_directories(mogli PRIVATE ${MOG_SRC_DIR} ${ROUTINES_DIR}
                           ${MOGLIB_DIR})
# Lua macros (luamacro.c)
pkg_check_modules(LUA REQUIRED IMPORTED_TARGET lua)
target_link_libraries(mogli PRIVATE PkgConfig::LUA)
# zlib: the PDF and PostScript plots' pictures (pdfplot.c, 31.12.26)
find_package(ZLIB REQUIRED)
target_link_libraries(mogli PRIVATE ZLIB::ZLIB)
# C11: keywords.c's table by keyword (designated initialisers)
mog_c11(${MOG_SRC_DIR}/keywords.c)

# ---------------------------------------------------------------------
# Convert (PDB/CSSR -> MoG) and UnConvert (MoG -> PDB): a dialog, or with
# -q no window at all. CPK (SciTech's space-filling renderer): a window
# of menus and settings, its picture in a window of its own.
# ---------------------------------------------------------------------
add_executable(convert
    ${CONVERT_SRC_DIR}/main.c
    ${CONVERT_SRC_DIR}/interface.c
    ${CONVERT_SRC_DIR}/rou1.c)
add_executable(unconvert
    ${UNCONVERT_SRC_DIR}/main.c
    ${UNCONVERT_SRC_DIR}/interface.c
    ${UNCONVERT_SRC_DIR}/rou1.c)
add_executable(cpk
    ${CPK_SRC_DIR}/main.c
    ${CPK_SRC_DIR}/interface.c
    ${CPK_SRC_DIR}/rou1.c
    ${CPK_SRC_DIR}/rou2.c
    ${CPK_SRC_DIR}/rt.c
    rt/rt_indexf.c
    rt/rt_parse.c)
target_compile_options(cpk PRIVATE
    -include ${CMAKE_CURRENT_SOURCE_DIR}/rt/rt_compat.h)

foreach(_p mogli convert unconvert cpk)
  set_target_properties(${_p} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY ${MOG_BIN_DIR})
  target_link_libraries(${_p} PRIVATE mogconvert moggtk bioplib moglib amigashim)
  if(_p STREQUAL "mogli")
    mog_c_code(${_p} COMMON)
  else()
    original_sasc_code(${_p})
  endif()
endforeach()

# End to end on a headless X server with OpenGL (tests/xvnc.sh; no desktop
# window):
# menus, dialogs, buttons, picking atoms, plots, saving, quitting
add_test(NAME mog_gtk
         COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_gtk.sh
                 $<TARGET_FILE:mogli>
                 ${DATA_DIR}/FragLib/naphthalene.mog
                 ${CMAKE_CURRENT_BINARY_DIR}/mog_gtk)
set_tests_properties(mog_gtk PROPERTIES SKIP_RETURN_CODE 77)
# The OpenGL display, on a headless Xvnc with Mesa's OpenGL: views,
# torsion and Move Group against MoGLi's own maths (tests/gl/), pictures,
# labels, depth cue, Display As's spheres, picking, saving, and a
# message without OpenGL
add_test(NAME mog_gl
         COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/mog_gl.sh
                 $<TARGET_FILE:mogli>
                 ${DATA_DIR}/FragLib/butane.mog
                 ${CMAKE_CURRENT_BINARY_DIR}/mog_gl)
set_tests_properties(mog_gl PROPERTIES SKIP_RETURN_CODE 77)
# Quiet mode (-q) has no window: PDB -> MoG -> PDB
add_test(NAME convert_roundtrip
         COMMAND ${CMAKE_COMMAND}
                 -DCONVERT=$<TARGET_FILE:convert>
                 -DUNCONVERT=$<TARGET_FILE:unconvert>
                 -DPDB=${CONVERT_SRC_DIR}/test/test.pdb
                 -DMOGVER=2
                 -DWORK=${CMAKE_CURRENT_BINARY_DIR}/convert_roundtrip
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/convert_roundtrip.cmake)
# End to end on a headless X server: the Convert and UnConvert dialogs, CPK's
# menus, requesters, preview, render and saving
add_test(NAME companions_gtk
         COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/companions_gtk.sh
                 ${MOG_BIN_DIR}
                 ${CONVERT_SRC_DIR}/test/test.pdb
                 ${CMAKE_CURRENT_BINARY_DIR}/companions_gtk)
set_tests_properties(companions_gtk PROPERTIES SKIP_RETURN_CODE 77)

foreach(_t compat_test exec_test dos_test timer_test amigashim moglib moggtk mogconvert mogli convert unconvert cpk)
  shim_depends_on_headers(${_t})
endforeach()

# No test may open a window on the desktop or wait for a person, or use
# the user's MoGLi data directory (MOG_DATA, empty is unset).
get_property(_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${_tests} PROPERTIES
    ENVIRONMENT "MOG_DATA="
    TIMEOUT 60)
# mog_gtk runs MoGLi some 100 times (each dialog, menu and colour; two
# under valgrind, where there is one, slow with Mesa's OpenGL): longer
set_tests_properties(mog_gtk PROPERTIES TIMEOUT 900)
set_tests_properties(mog_gl PROPERTIES TIMEOUT 180)
