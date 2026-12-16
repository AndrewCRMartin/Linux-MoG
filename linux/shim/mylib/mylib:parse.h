/* "mylib:parse.h" -> src/routines/parse.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_PARSE_H
#define SHIM_REAL_PARSE_H
#include "../../../src/routines/parse.h"
#endif
