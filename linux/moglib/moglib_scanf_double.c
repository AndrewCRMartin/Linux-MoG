/* moglib_sscanf_double(): sscanf() for code written against the 1991
 * PDB/CSSR library headers, compiled here against the 1992-93 ones.
 *
 * In 1991 the PDB and CSSR structures held float coordinates (see
 * src/Convert/small/pdb.h and cssr.h, which are of that time), so UnConvert
 * reads them with "%f". In src/routines/pdb.h and cssr.h, which the library
 * here is built from, they are double; "%f" would store a float into the
 * first half of each double (on x86-64 a denormal, printed as 0.000).
 *
 * src/Unconvert/rou2.c is compiled with moglib_scanf_double.h forced in,
 * which defines sscanf as moglib_sscanf_double: each
 * float conversion with no length modifier (%f %e %g %E %G %a %A, not
 * %*f) becomes the double one (%lf ...); everything else is unchanged.
 * Every %f target in that file is a PDB or CSSR coordinate. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int moglib_sscanf_double(const char *str, const char *format, ...)
{
   char    local[256], *fmt = local;
   size_t  n = strlen(format), i, o = 0;
   va_list ap;
   int     r;

   if(2 * n + 1 > sizeof(local) && !(fmt = malloc(2 * n + 1)))
      return(EOF);
   for(i = 0; i < n; )
   {
      if(format[i] != '%') { fmt[o++] = format[i++]; continue; }
      fmt[o++] = format[i++];                       /* '%'            */
      if(i < n && format[i] == '%') { fmt[o++] = format[i++]; continue; }
      {
         int suppress = 0;
         if(i < n && format[i] == '*') { suppress = 1; fmt[o++] = format[i++]; }
         while(i < n && format[i] >= '0' && format[i] <= '9')
            fmt[o++] = format[i++];                 /* width          */
         if(i < n && strchr("hlLqjztm", format[i]))
            continue;                               /* has a length   */
         if(i < n && !suppress && strchr("feEgGaA", format[i]))
            fmt[o++] = 'l';
      }
   }
   fmt[o] = '\0';
   va_start(ap, format);
   r = vsscanf(str, fmt, ap);
   va_end(ap);
   if(fmt != local) free(fmt);
   return(r);
}
