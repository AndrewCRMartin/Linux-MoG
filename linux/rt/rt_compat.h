/* Forced into every CPK (../src/cpk) source file, ahead of its own
 * includes, by CMakeLists.txt; the sources themselves are unchanged.
 *
 * proto/all.h  includes.h has no <proto/dos.h> or <proto/graphics.h>:
 *              SAS/C took the missing ones as returning int, which here
 *              would cut BPTRs and pointers to 32 bits.
 * struct observer, patch, sphere, world
 *              rou2_protos.h (from includes.h) names these in
 *              prototypes before cpk.h defines them. SAS/C took them as
 *              the later types; ISO C scopes each to its prototype, so
 *              SetUp() would not match. Declaring them here first gives
 *              them file scope.
 * fgets        rou2.c tests "(int)fgets(...) > 0". On the Amiga a buffer
 *              address is below 2^31; here its low 32 bits may be zero
 *              or look negative, ending the read early. rt_fgets()
 *              returns (char *)1 for a line, as the test only needs
 *              success; CPK uses fgets nowhere else.
 * parse        CPK's floatparam[] is float (cpk.h), as parse() took in
 *              1991; src/routines/parse.c, shared with MoGLi, now writes
 *              doubles, which would overrun it. rt_parse() (rt_parse.c)
 *              calls it with a double array and copies the values back.
 *              parse.h is included first, so its prototype keeps the
 *              real name. */
#ifndef RT_COMPAT_H
#define RT_COMPAT_H
#include <stdio.h>
#include <proto/all.h>

#include "mylib:parse.h"
int rt_parse(char *comline, int nkeys, KeyWd *keywords, float *floatparam,
             char **strparam);
#define parse rt_parse

struct observer;
struct patch;
struct sphere;
struct world;

static inline char *rt_fgets(char *buf, int n, FILE *fp)
{
   return(fgets(buf, n, fp) ? (char *)1 : NULL);
}
#define fgets(buf, n, fp) rt_fgets((buf), (n), (fp))
#endif
