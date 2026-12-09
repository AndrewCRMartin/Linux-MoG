# CPK renders ../rt/current/test.cpk (33 atoms, ray traced, HAM) with no
# window on the desktop; the event script waits until it is done, saves
# the screen and quits. The picture must be CPK's 320-pixel-wide screen
# (an "Error in command file" requester would be on the 640-wide
# Workbench) with more than 16 colours (only HAM can show that many on
# CPK's 6 planes).
# Run with -DCPK=... -DSRC=<rt/current> -DWORK=...
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK})
configure_file(${SRC}/test.cpk ${WORK}/test.cpk COPYONLY)
file(WRITE ${WORK}/script.txt "idle\ndump ${WORK}/cpk.ppm\nquit 0\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E env
                        SDL_VIDEODRIVER=dummy
                        AMIGA_ROOT=${WORK}/amiga
                        AMIGA_EVENT_SCRIPT=${WORK}/script.txt
                        ${CPK} test.cpk
                WORKING_DIRECTORY ${WORK}
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 50)
if(NOT rc EQUAL 0 OR NOT EXISTS ${WORK}/cpk.ppm)
  message(FATAL_ERROR "cpk test.cpk failed (${rc})")
endif()
file(READ ${WORK}/cpk.ppm head LIMIT 16)
string(REGEX MATCH "^P6\n([0-9]+) ([0-9]+)\n255\n" ok "${head}")
if(NOT ok OR NOT CMAKE_MATCH_1 EQUAL 320)
  message(FATAL_ERROR "cpk: not CPK's 320-wide screen: ${head}")
endif()
string(LENGTH "${ok}" hlen)
file(READ ${WORK}/cpk.ppm hex OFFSET ${hlen} HEX)
string(REGEX MATCHALL "......" px "${hex}")
list(REMOVE_DUPLICATES px)
list(LENGTH px ncolours)
if(ncolours LESS_EQUAL 16)
  message(FATAL_ERROR "cpk: only ${ncolours} colours: HAM not shown")
endif()
message(STATUS "cpk: ${CMAKE_MATCH_1}x${CMAKE_MATCH_2}, ${ncolours} colours")
file(REMOVE_RECURSE ${WORK})
