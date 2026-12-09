/* Wrapper for <iff/iff.h> from Fish disk 185 (extracted into the build
 * tree by linux/CMakeLists.txt).
 *
 * 64-bit fix: iff.h defines the "size not yet known" sentinel as
 *     #define szNotYetKnown 0x80000001L
 * meaning the 32-bit pattern 0x80000001. On LP64 that literal is a
 * positive 64-bit long (2147483649), while the LONG (32-bit) chunk sizes
 * and limits it is stored in hold -2147483647, so Known(size) is never
 * false and OpenWIFF()/StartWGroup() fail with CLIENT_ERROR. Redefine it
 * as the same bit pattern in a LONG. */
#ifndef MOGLIB_IFF_IFF_WRAPPER_H
#define MOGLIB_IFF_IFF_WRAPPER_H
#include_next <iff/iff.h>
#undef  szNotYetKnown
#define szNotYetKnown ((LONG)(-0x7FFFFFFFL))   /* 0x80000001 as a LONG */
#endif
