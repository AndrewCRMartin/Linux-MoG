# cf (PLT's font compiler) must turn amiga/PLT/ascii.fnt and amiga/PLT/math-greek.fnt
# into byte-identical copies of the Amiga-built amiga/PLT/ascii and
# amiga/PLT/math-greek. Output goes to PLTDATA: (AMIGA_ASSIGN_PLTDATA).
# Run with -DCF=... -DSRC=<PLT dir> -DWORK=...
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK}/src ${WORK}/pltdata)
foreach(font ascii math-greek)
  configure_file(${SRC}/${font}.fnt ${WORK}/src/${font}.fnt COPYONLY)
  execute_process(COMMAND ${CMAKE_COMMAND} -E env
                          AMIGA_ASSIGN_PLTDATA=${WORK}/pltdata ${CF} ${font}
                  WORKING_DIRECTORY ${WORK}/src
                  RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 30)
  if(NOT rc EQUAL 0 OR NOT EXISTS ${WORK}/pltdata/${font})
    message(FATAL_ERROR "cf ${font} failed (${rc})")
  endif()
  file(SHA256 ${SRC}/${font} want)
  file(SHA256 ${WORK}/pltdata/${font} got)
  if(NOT want STREQUAL got)
    message(FATAL_ERROR "cf ${font}: output differs from PLT/${font}")
  endif()
  message(STATUS "cf ${font}: identical to PLT/${font}")
endforeach()
file(REMOVE_RECURSE ${WORK})
