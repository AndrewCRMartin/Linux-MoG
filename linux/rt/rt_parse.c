/* parse() for CPK, whose numeric parameters are float: see rt_compat.h.
 * The shared parser (src/routines/parse.c, in moglib) fills doubles. */
#include <stdlib.h>
#include "mylib:parse.h"
#undef parse            /* rt_compat.h, forced in here too, renames it */

#define RT_MAXPARAM 64

int rt_parse(char *comline, int nkeys, KeyWd *keywords, float *floatparam,
             char **strparam)
{
   double d[RT_MAXPARAM];
   int    found, i;

   for(i = 0; i < nkeys; i++)          /* parse() writes at most nparam */
      if(!keywords[i].string && keywords[i].nparam > RT_MAXPARAM) abort();
   found = parse(comline, nkeys, keywords, d, strparam);
   if(found >= 0 && found < nkeys && !keywords[found].string)
      for(i = 0; i < keywords[found].nparam; i++)
         floatparam[i] = (float)d[i];
   return(found);
}
