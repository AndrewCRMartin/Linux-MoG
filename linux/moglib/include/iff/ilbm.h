/* Wrapper for <iff/ilbm.h> from Fish disk 185 (extracted from
 * ff185/ff_185.lha into the build tree by linux/CMakeLists.txt).
 *
 * src/routines/iff.c was written against an ilbm.h older than Fish 185's
 * ("09/88 - added CAMG, CCRT, and CRNG typedefs" in its history), so it
 * declares its own CamgChunk; two anonymous-struct typedefs with one
 * name are a conflict. Rename the header's copy. The two are the same
 * ({ ULONG ViewModes; }), and PutCAMG expands to sizeof(CamgChunk) only
 * where it is used, so it then picks up iff.c's own typedef. */
#ifndef MOGLIB_IFF_ILBM_WRAPPER_H
#define MOGLIB_IFF_ILBM_WRAPPER_H
#define CamgChunk ff185_CamgChunk
#include_next <iff/ilbm.h>
#undef  CamgChunk
#endif
