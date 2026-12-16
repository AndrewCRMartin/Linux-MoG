/* Compiles src/routines/GetAFile/getfile.c (the Heath/Aegis file requester,
 * C. Heath, Microsmiths 1986, via Fish disk) unchanged.
 *
 * getfile.c calls its static helpers before defining them, so in ISO C
 * each call first declares the name with external linkage and the later
 * "static" definition contradicts it; the 1986 compilers accepted that,
 * GCC refuses it ("static declaration follows non-static declaration").
 * Declaring them static here, before the file, gives every later
 * declaration internal linkage (its own "extern char *dmore(), *dinit();"
 * included), which is what the author meant.
 *
 * getfile.c includes no prototypes (the 1986 compilers took every
 * undeclared function as returning int, which was pointer-sized on the
 * 68000). Here an undeclared AllocMem(), OpenWindow() or GetMsg() would
 * return a truncated 64-bit pointer, so the prototypes come first.
 *
 * 64-bit notes on the original (see linux/README, check64):
 *  - dmore() tests for the end of its 3000-byte buffer by comparing
 *    pointers cast to ULONG. Both sides lose the same high bits, so the
 *    test holds unless the buffer straddles a 4 GB boundary, in which
 *    case it reports "Directory Truncated!" early: never an overrun.
 *  - Directory entries are packed on 4-byte boundaries although they
 *    start with a pointer; x86-64 reads such pointers fine. */
#include <proto/all.h>

/* getfile.c declares "IMPORT struct Library *IntuitionBase;" (it only
 * reads lib_Version), which clashes with the struct IntuitionBase *
 * declaration in the prototypes. Its name for it is redirected to a
 * second declaration of the same object, of the type it expects. */
extern struct Library *getfile_IntuitionBase __asm__("IntuitionBase");
#define IntuitionBase getfile_IntuitionBase

static char *dmore(), *dinit();
static int   free_pdir(), alpha_lower(), cxxx(), rfnam(), notify();

#include "../../src/routines/GetAFile/getfile.c"
