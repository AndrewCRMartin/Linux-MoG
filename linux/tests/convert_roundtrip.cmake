# Convert/UnConvert round trip, in quiet mode (no window):
#   Convert/test.pdb --convert -q -p--> test.mog --unconvert -q -p--> test.pdb
# The atom names, residues and coordinates must come back unchanged
# (PDB columns 13-54; UnConvert renumbers the atoms). Also checks that
# test.mog has the atom count and one record per atom.
# Run with -DCONVERT=... -DUNCONVERT=... -DPDB=... -DWORK=...
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK}/in ${WORK}/out)
configure_file(${PDB} ${WORK}/in/test.pdb COPYONLY)

execute_process(COMMAND ${CONVERT} -q -p test.pdb WORKING_DIRECTORY ${WORK}/in
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
if(NOT rc EQUAL 0 OR NOT EXISTS ${WORK}/in/test.mog)
  message(FATAL_ERROR "convert -q -p test.pdb failed (${rc})")
endif()
file(STRINGS ${WORK}/in/test.mog mog)
list(LENGTH mog nlines)
list(GET mog 0 natom)
string(STRIP "${natom}" natom)
math(EXPR expect "${natom} + 2")
if(NOT natom EQUAL 119 OR NOT nlines EQUAL expect)
  message(FATAL_ERROR "test.mog: ${natom} atoms, ${nlines} lines")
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
file(REMOVE_RECURSE ${WORK})
