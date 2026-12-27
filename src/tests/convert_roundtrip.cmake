# Convert/UnConvert round trip, in quiet mode (no window):
#   src/Convert/test/test.pdb --convert -q -p--> test.mog --unconvert -q -p--> test.pdb
# The atom names, residues and coordinates must come back unchanged
# (PDB columns 13-54; UnConvert renumbers the atoms). Also checks that
# test.mog has the atom count and one record per atom.
# With -DMOGVER=2 (the GTK build), test.mog must be version 2 of the
# format, its first line "VERSION 2.0", and convert -o must write the
# old format, version 1, which has no VERSION line, and an insertion
# code goes to a last column of version 2 and back.
# Run with -DCONVERT=... -DUNCONVERT=... -DPDB=... -DWORK=... [-DMOGVER=2]
if(NOT DEFINED MOGVER)
  set(MOGVER 1)
endif()
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK}/in ${WORK}/out)
configure_file(${PDB} ${WORK}/in/test.pdb COPYONLY)

execute_process(COMMAND ${CONVERT} -q -p test.pdb WORKING_DIRECTORY ${WORK}/in
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
if(NOT rc EQUAL 0 OR NOT EXISTS ${WORK}/in/test.mog)
  message(FATAL_ERROR "convert -q -p test.pdb failed (${rc})")
endif()
file(STRINGS ${WORK}/in/test.mog mog)
list(GET mog 0 first)
if(MOGVER EQUAL 2)
  if(NOT first STREQUAL "VERSION 2.0")
    message(FATAL_ERROR "test.mog: first line '${first}', not VERSION 2.0")
  endif()
  list(REMOVE_AT mog 0)
elseif(first MATCHES "VERSION")
  message(FATAL_ERROR "test.mog: '${first}' in version 1")
endif()
list(LENGTH mog nlines)
list(GET mog 0 natom)
string(STRIP "${natom}" natom)
math(EXPR expect "${natom} + 2")
if(NOT natom EQUAL 119 OR NOT nlines EQUAL expect)
  message(FATAL_ERROR "test.mog: ${natom} atoms, ${nlines} lines")
endif()

if(MOGVER EQUAL 2)
  # convert -o: the old format, the same lines less the VERSION line and
  # the last 4 of the 8 connection columns (here all 0), and ending with
  # the chain ("0" for blank), not version 2's insertion code (column
  # 81) and chain (83)
  file(MAKE_DIRECTORY ${WORK}/old)
  configure_file(${PDB} ${WORK}/old/test.pdb COPYONLY)
  execute_process(COMMAND ${CONVERT} -q -o -p test.pdb
                  WORKING_DIRECTORY ${WORK}/old
                  RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
  file(STRINGS ${WORK}/old/test.mog old)
  set(cut "")
  foreach(l IN LISTS mog)
    string(LENGTH "${l}" len)
    if(len GREATER 64)
      string(SUBSTRING "${l}" 0 44 a)
      string(SUBSTRING "${l}" 64 15 b)
      string(SUBSTRING "${l}" 82 1 c)
      if(c STREQUAL " ")
        set(c "0")
      endif()
      set(l "${a}${b} ${c}")
    endif()
    list(APPEND cut "${l}")
  endforeach()
  if(NOT rc EQUAL 0 OR NOT old STREQUAL cut)
    message(FATAL_ERROR "convert -o -q -p test.pdb: not the old format (${rc})")
  endif()
endif()

configure_file(${WORK}/in/test.mog ${WORK}/out/test.mog COPYONLY)
execute_process(COMMAND ${UNCONVERT} -q -p test.mog WORKING_DIRECTORY ${WORK}/out
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
if(NOT rc EQUAL 0 OR NOT EXISTS ${WORK}/out/test.pdb)
  message(FATAL_ERROR "unconvert -q -p test.mog failed (${rc})")
endif()

function(atoms file out)
  file(STRINGS ${file} lines REGEX "^(ATOM|HETATM)")
  set(r "")
  foreach(l IN LISTS lines)
    string(SUBSTRING "${l}" 12 42 a)
    list(APPEND r "${a}")
  endforeach()
  set(${out} "${r}" PARENT_SCOPE)
endfunction()
atoms(${WORK}/in/test.pdb before)
atoms(${WORK}/out/test.pdb after)
list(LENGTH before n1)
list(LENGTH after n2)
if(NOT n1 EQUAL 119 OR NOT n2 EQUAL 119)
  message(FATAL_ERROR "atoms: ${n1} in, ${n2} back")
endif()
foreach(i RANGE 118)
  list(GET before ${i} a)
  list(GET after ${i} b)
  if(NOT a STREQUAL b)
    message(FATAL_ERROR "atom ${i} differs:\n  '${a}'\n  '${b}'")
  endif()
endforeach()
message(STATUS "round trip: 119 atoms identical")

if(MOGVER EQUAL 2)
  # Insertion codes: HIS 216 made 215A, so only its insertion code tells
  # it from GLY 215. Version 2 has it in column 81 (a space for the
  # rest; the chain, column 83, is blank here), and UnConvert gives it
  # back
  file(MAKE_DIRECTORY ${WORK}/ins/out)
  file(STRINGS ${PDB} lines)
  set(out "")
  foreach(l IN LISTS lines)
    if(l MATCHES "^(ATOM  |HETATM)")
      string(SUBSTRING "${l}" 22 4 rn)
      if(rn STREQUAL " 216")
        string(SUBSTRING "${l}" 0 22 a)
        string(SUBSTRING "${l}" 27 -1 b)
        set(l "${a} 215A${b}")
      endif()
    endif()
    string(APPEND out "${l}\n")
  endforeach()
  file(WRITE ${WORK}/ins/ins.pdb "${out}")
  execute_process(COMMAND ${CONVERT} -q -p ins.pdb WORKING_DIRECTORY ${WORK}/ins
                  RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
  file(STRINGS ${WORK}/ins/ins.mog withins REGEX "[0-9] A  $")
  file(STRINGS ${WORK}/ins/ins.mog his215a REGEX " HIS   215 A  $")
  list(LENGTH withins n1)
  list(LENGTH his215a n2)
  if(NOT rc EQUAL 0 OR NOT n1 EQUAL 10 OR NOT n2 EQUAL 10)
    message(FATAL_ERROR "ins.mog: ${n1} lines with an insertion code, "
                        "${n2} of HIS 215A, not 10 (${rc})")
  endif()
  configure_file(${WORK}/ins/ins.mog ${WORK}/ins/out/ins.mog COPYONLY)
  execute_process(COMMAND ${UNCONVERT} -q -p ins.mog
                  WORKING_DIRECTORY ${WORK}/ins/out
                  RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
  atoms(${WORK}/ins/ins.pdb before)
  atoms(${WORK}/ins/out/ins.pdb after)
  if(NOT rc EQUAL 0 OR NOT before STREQUAL after)
    message(FATAL_ERROR "insertion codes: not the same atoms back (${rc})")
  endif()
  message(STATUS "insertion codes: 215A there and back")
endif()
file(REMOVE_RECURSE ${WORK})
