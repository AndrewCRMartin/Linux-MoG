# Run with: cmake "-DHEADER_DIRS=<dir>|<dir>..." -DSTAMP=<file>
#                -P shim_headers_stamp.cmake
# Writes a hash of every header's name and contents (*.h, recursively, in
# each "|"-separated directory) to STAMP, touching STAMP only when the hash
# changes. Compiled objects depend on STAMP, which has no colon in its
# name, instead of on the headers themselves (some are colon-named).
string(REPLACE "|" ";" _dirs "${HEADER_DIRS}")
set(_hdrs "")
foreach(_d IN LISTS _dirs)
  file(GLOB_RECURSE _found "${_d}/*.h")
  list(APPEND _hdrs ${_found})
endforeach()
list(SORT _hdrs)
set(_all "")
foreach(_h IN LISTS _hdrs)
  file(SHA256 "${_h}" _sum)
  string(APPEND _all "${_h} ${_sum}\n")
endforeach()
string(SHA256 _hash "${_all}")
set(_old "")
if(EXISTS "${STAMP}")
  file(READ "${STAMP}" _old)
endif()
if(NOT _old STREQUAL _hash)
  file(WRITE "${STAMP}" "${_hash}")
endif()
