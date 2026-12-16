/* The PDB/CSSR <-> MoG conversions shared by MoG, convert and unconvert:
 * see mog_convert.h. The work is done by Convert's and UnConvert's own
 * routines (WritePDBAsMOG, WriteCSSRAsMOG, ReadMOGAsPDB, ReadMOGAsCSSR)
 * with BiopLib's blReadPDB, blReadCSSR and blWritePDB (../../bioplib) and
 * the library's WriteCSSR (src/routines/WriteCSSR.c); this file only opens
 * and closes the files around them.
 *
 * Original-style code: built like the files it calls (amiga_compat.h
 * forced in, -fcommon).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "mylib:macros.h"
#include "mylib:pdb.h"
#include "mylib:cssr.h"
#include "mog_convert.h"

/* src/Convert/rou2.c */
int WritePDBAsMOG(FILE *fp, PDB *pdb, int natom, int select);
int WriteCSSRAsMOG(FILE *fp, CSSR *cssr, int natom, int select);
/* src/Unconvert/rou2.c */
int ReadMOGAsPDB(FILE *fp, PDB *pdb);
int ReadMOGAsCSSR(FILE *fp, CSSR *cssr);
/* src/routines/WriteCSSR.c (BiopLib declares only blWriteCSSR, which it
   does not have) */
int WriteCSSR(FILE *fp, CSSR *cssr, char *name, char *title);

/* The globals Convert's and UnConvert's routines use, which their
   main.c defines (with -fcommon, a program that has those main.c files
   uses theirs): the window for their messages, none here, and the
   selection, also passed to them */
struct Window;
struct Window *Window;
int            selection;
int            supress_rename;

const char *mc_to_mog(const char *infile, int type, int select,
                      const char *mogfile)
{
   FILE       *in, *out;
   const char *err = NULL;
   int         natom = 0;
   char        name[80], title[80];

   if(type == MC_CSSR && select != MC_NOH) select = MC_ALL;
   if(select < MC_ALL || select > MC_NCACO) select = MC_ALL;
   selection = select;
   if((in = fopen(infile, "r")) == NULL)
      return("Unable to open input file");
   if(type == MC_PDB)
   {
      PDB *pdb, *start = NULL;
      pdb = blReadPDB(in, &natom);       /* NULL if there are no atoms */
      if(!pdb) natom = 0;
      /* the atoms with a position (the others stay linked to pdb) */
      if(natom > 0) start = DropFarPDB(pdb, &natom, 1);
      if(natom <= 0 || !start)
         err = "No atoms read.";
      else if((out = fopen(mogfile, "w")) == NULL)
         err = "Unable to open output file";
      else
      {
         WritePDBAsMOG(out, start, natom, select);
         if(fclose(out)) err = "Unable to write output file";
      }
      if(pdb)
      {
         FREELIST(pdb, PDB);
      }
   }
   else
   {
      CSSR *cssr = blReadCSSR(in, &natom, name, title);
      if(!cssr)                         /* no atoms: an empty entry, as */
      {                                 /* the original ReadCSSR left   */
         cssr = (CSSR *)malloc(sizeof(CSSR));
         cssr->next = NULL;
         natom = 0;
      }
      /* only the atoms with a position */
      if(natom > 0)
      {
         CSSR *start = DropFarCSSR(cssr, &natom, 0);
         if(!start)
         {
            start = (CSSR *)malloc(sizeof(CSSR));
            start->next = NULL;
            natom = 0;
         }
         cssr = start;
      }
      /* WriteCSSRAsMOG() unlinks and frees the H atoms for MC_NOH, but
         uses the list's first entry after freeing it if that is an H:
         leading H's are dropped here first */
      if(natom > 0 && select == MC_NOH)
      {
         while(cssr && cssr->atnam[0] == 'H')
         {
            CSSR *h = cssr;
            cssr = cssr->next;
            free(h);
            natom--;
         }
         if(!cssr)
         {
            cssr = (CSSR *)malloc(sizeof(CSSR));
            cssr->next = NULL;
            natom = 0;
         }
      }
      if(natom <= 0)
         err = "No atoms read.";
      else if((out = fopen(mogfile, "w")) == NULL)
         err = "Unable to open output file";
      else
      {
         WriteCSSRAsMOG(out, cssr, natom, select);
         if(fclose(out)) err = "Unable to write output file";
      }
      if(natom > 0)
      {
         FREELIST(cssr, CSSR);
      }
      else
      {
         free(cssr);
      }
   }
   fclose(in);
   return(err);
}

const char *mc_from_mog(const char *mogfile, int type, const char *outfile)
{
   FILE       *in, *out;
   const char *err = NULL;
   char        buffer[160];

   if((in = fopen(mogfile, "r")) == NULL)
      return("Unable to open input file");
   /* UnConvert's readers need at least one atom, with a position */
   {
      int   n = 0;
      float x, y, z;
      char  ver[sizeof(buffer)];
      int   ok = fgets(buffer, sizeof(buffer), in) != NULL;
      /* version 2: "VERSION mog2" comes first */
      if(ok && !strncmp(buffer, "VERSION", 7))
      {
         ver[0] = '\0';
         sscanf(buffer + 7, "%s", ver);
         if(strcmp(ver, "mog2"))
         {
            fclose(in);
            return("Unknown MoG file version");
         }
         ok = fgets(buffer, sizeof(buffer), in) != NULL;
      }
      if(ok && atoi(buffer) > 0 &&
         fgets(buffer, sizeof(buffer), in))
         while(fgets(buffer, sizeof(buffer), in))
            if(sscanf(buffer, "%f%f%f", &x, &y, &z) == 3 &&
               x <= MC_FAR && y <= MC_FAR && z <= MC_FAR)
               n++;
      if(n == 0)
      {
         fclose(in);
         return("No atoms to write.");
      }
   }
   rewind(in);
   if((out = fopen(outfile, "w")) == NULL)
   {
      fclose(in);
      return("Unable to open output file");
   }
   if(type == MC_PDB)
   {
      PDB *pdb = (PDB *)malloc(sizeof(PDB));
      pdb->next = NULL;
      ReadMOGAsPDB(in, pdb);
      blWritePDB(out, pdb);
      FREELIST(pdb, PDB);
   }
   else
   {
      CSSR *cssr = (CSSR *)malloc(sizeof(CSSR));
      cssr->next = NULL;
      ReadMOGAsCSSR(in, cssr);
      WriteCSSR(out, cssr, "MOGFILE", "CSSR structure created from MoG");
      FREELIST(cssr, CSSR);
   }
   fclose(in);
   if(fclose(out)) err = "Unable to write output file";
   return(err);
}

int mc_temp_file(char *buf, int size, const char *ext)
{
   const char *dir = getenv("TMPDIR");
   int         fd;
   if(!dir || !*dir) dir = "/tmp";
   if(snprintf(buf, (size_t)size, "%s/mog-XXXXXX%s", dir, ext) >= size)
      return(0);
   if((fd = mkstemps(buf, (int)strlen(ext))) < 0) return(0);
   close(fd);
   return(1);
}
