/* terminate(): AMLib (Andrew C. R. Martin's Amiga library) has no
 * source in src/routines/, only the compiled amlib.lib and its
 * documentation, src/routines/amlib.doc:
 *
 *    terminate(string)
 *    Input/Output:   char  *string       A character string
 *    This routine terminates a string at the first '\n'
 *
 * MoGLi itself moved to the TERMINATE() macro (src/routines/macros.h) in 1992;
 * UnConvert still calls the function. This is that macro as a function.
 * The return type is int, as the callers (no prototype) assume. */
int terminate(char *string)
{
   int j;
   if(!string) return(0);
   for(j = 0; string[j]; j++)
   {
      if(string[j] == '\n')
      {
         string[j] = '\0';
         break;
      }
   }
   return(0);
}
