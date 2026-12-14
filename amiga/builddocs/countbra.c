/* Counts number of { and } in a file
*/
#include <stdio.h>
main(int argc,
     char **argv)
{
   int opbra = 0,
       clbra = 0,
       ch;
   FILE *fp;

   if((fp=fopen(argv[1],"r"))==NULL)
   {
      printf("Unable to open file\n");
      exit(1);
   }
   
   for(ch = fgetc(fp); ch != EOF && !feof(fp); ch = fgetc(fp))
   {
      if(ch=='{') opbra++;
      if(ch=='}') clbra++;
   }
   
   printf("Open brackets: %d, Closed brackets: %d\n",opbra,clbra);
   
}
