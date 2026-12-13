# MoG's screen follows mog.def's DISPLAY (sdl/mog_display.c): within the
# Amiga's range as MoG always did (minimums, interlaced line counts);
# beyond it, the screen is DISPLAY / k, shown k times larger, k the
# largest keeping it at least 565 x 400 (or AMIGA_SCALE, set as "@k").
# Run with -DMOG=... -DWORK=...
set(cases "none:640 512" "640 200:640 400" "300 100:565 400"
          "724 566:724 566" "1000 700:1000 700" "1920 1080:960 540"
          "2560 1440:853 480" "5000 5000:625 625" "1920 1080@1:1920 1080"
          "1920 1080@3:640 400")
file(REMOVE_RECURSE ${WORK})
set(i 0)
foreach(c IN LISTS cases)
  string(REPLACE ":" ";" c "${c}")
  list(GET c 0 display)
  list(GET c 1 want)
  set(scale "")
  if(display MATCHES "^(.*)@([0-9]+)$")
    set(display "${CMAKE_MATCH_1}")
    set(scale "AMIGA_SCALE=${CMAKE_MATCH_2}")
  endif()
  set(dir ${WORK}/${i})
  file(MAKE_DIRECTORY ${dir})
  if(NOT display STREQUAL "none")
    file(WRITE ${dir}/mog.def "DISPLAY ${display}\n")
  endif()
  file(WRITE ${dir}/script.txt "idle\ndump ${dir}/s.ppm\nquit 0\n")
  execute_process(COMMAND ${CMAKE_COMMAND} -E env
                          SDL_VIDEODRIVER=dummy
                          AMIGA_ROOT=${WORK}/amiga
                          AMIGA_WBSIZE=640x256 ${scale}
                          AMIGA_EVENT_SCRIPT=${dir}/script.txt
                          ${MOG}
                  WORKING_DIRECTORY ${dir}
                  RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 20)
  if(NOT rc EQUAL 0 OR NOT EXISTS ${dir}/s.ppm)
    message(FATAL_ERROR "mog with DISPLAY ${display} failed (${rc})")
  endif()
  file(READ ${dir}/s.ppm head LIMIT 16)
  string(REGEX MATCH "^P6\n([0-9]+) ([0-9]+)\n" ok "${head}")
  set(got "${CMAKE_MATCH_1} ${CMAKE_MATCH_2}")
  if(NOT got STREQUAL want)
    message(FATAL_ERROR "DISPLAY ${display}: screen ${got}, want ${want}")
  endif()
  message(STATUS "DISPLAY ${display}: ${got}")
  math(EXPR i "${i} + 1")
endforeach()
file(REMOVE_RECURSE ${WORK})
