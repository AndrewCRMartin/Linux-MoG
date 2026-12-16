/* indexf() for CPK: src/routines/indexf.c, compiled with float arrays.
 *
 * CPK (1991) calls indexf(n, float *z, int *indx) to sort its spheres
 * back to front, with no prototype in scope: that was the interface
 * then (src/routines/maths.doc: "arrin *float"). src/routines/indexf.c was
 * later changed to take double * (V1.1, 01.06.92); given CPK's floats
 * it would read past them and sort garbage. Compiling the current file
 * (which also has V1.2's fix to the heapsort) with double meaning float
 * gives the interface CPK was written for. <math.h> is included first so
 * the redefinition reaches only indexf.c itself. */
#include <math.h>
#define double float
#include "../../src/routines/indexf.c"
