/* Force-included into src/Unconvert/rou2.c (see moglib_scanf_double.c).
 * <stdio.h> comes first: glibc declares sscanf() with an asm label, so
 * the macro must only apply after that declaration. */
#ifndef MOGLIB_SCANF_DOUBLE_H
#define MOGLIB_SCANF_DOUBLE_H
#include <stdio.h>
int moglib_sscanf_double(const char *str, const char *format, ...);
#define sscanf moglib_sscanf_double
#endif
