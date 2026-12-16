/* "mylib:cssr.h": the CSSR linked list, from the same library as
 * "mylib:pdb.h" (see there): BiopLib's with __linux__ (blReadCSSR()
 * returns the list it allocates), src/routines/cssr.h without. BiopLib has
 * no blWriteCSSR(): src/routines/WriteCSSR.c is used by both, built against
 * this header. The original headers have no include guards; this
 * wrapper adds one, shared by every alias of the header. */
#ifndef SHIM_REAL_CSSR_H
#define SHIM_REAL_CSSR_H
#include "mylib:pdb.h"
#ifndef __linux__
#include "../../../src/routines/cssr.h"
#endif                    /* (with __linux__, "mylib:pdb.h" includes it) */
#endif
