/* GetAFile(): routines/GetAFile.c (A. C. R. Martin) without its
 * asl.library half.
 *
 * The original tries asl.library's file requester first and falls back
 * on get_fname(), the Heath/Aegis Intuition requester in
 * routines/GetAFile/getfile.c (built unchanged by moglib_getfile.c).
 * asl.library is not provided (OpenLibrary() gives NULL), so the
 * original would always take the fallback; its asl code is also not
 * 64-bit safe (AslRequestTags() reads the varargs as an array on the 68k
 * stack). This version is that fallback, step for step:
 *   1. get_fname() shows the requester on the program's screen;
 *   2. trailing spaces are removed from the directory;
 *   3. fbuff = directory + "/" (unless the directory is empty or ends
 *      in ':') + file name.
 *
 * Linux paths are longer than Amiga ones, so the requester works on
 * buffers of its own, and the results are copied back only if they fit
 * MoG's (SMALLBUFF, 101 bytes); if not, the user is told and the call
 * counts as Cancel. The requester's drawer gadget holds 50 characters,
 * so a directory inside the current directory is shown relative to it
 * ("" for the current directory itself). Also, a directory ending in '/'
 * (the Linux root) gets no second '/', which AmigaDOS would read as
 * "parent".
 *
 * Contract (docs/moglib.tex): on OK update fname and fdir, put the full
 * path in fbuff and return 1; on Cancel return 0.
 *
 * The original also points the process's pr_WindowPtr at Wind while the
 * requester is up, so DOS error requesters appear on MoG's screen. The
 * shim's DOS shows no such requesters, so that step is left out. */
#include <proto/all.h>
#include <unistd.h>
#include "mylib:AmigaSupp.h"

#define GETAFILE_MAX   100     /* MoG's buffers: SMALLBUFF - 1          */
#define NAME_ROOM      64      /* get_fname() copies 33 bytes into it   */
#define DIR_ROOM       4096    /* get_fname() appends names to it       */

char *get_fname();             /* routines/GetAFile/getfile.c           */

/* "Name too long" on the requester's screen */
static void too_long(struct Window *Wind)
{
   static struct IntuiText body = { 0, 1, JAM2, 10, 10, NULL,
                                    (UBYTE *)"Name too long for MoG", NULL };
   static struct IntuiText ok   = { 0, 1, JAM2, 6, 3, NULL,
                                    (UBYTE *)"OK", NULL };
   AutoRequest(Wind, &body, NULL, &ok, 0, 0, 240, 60);
}

/* Make dir relative to the current directory where it lies inside it */
static void relative(char *dir)
{
   char   cwd[DIR_ROOM];
   size_t n;
   if(!getcwd(cwd, sizeof(cwd))) return;
   n = strlen(cwd);
   if(!strcmp(dir, cwd))
      dir[0] = '\0';
   else if(n > 1 && !strncmp(dir, cwd, n) && dir[n] == '/')
      memmove(dir, dir + n + 1, strlen(dir + n + 1) + 1);
}

int GetAFile(struct Library *AslBase, struct Window *Wind,
             struct Screen *Scr, char *prompt, char *fname, char *fdir,
             char *fbuff)
{
   char name[NAME_ROOM], dir[DIR_ROOM], full[DIR_ROOM + NAME_ROOM + 2];
   int  j;
   size_t n;

   (void)AslBase;
   memset(name, 0, sizeof(name));
   memset(dir, 0, sizeof(dir));
   if(fname) strncpy(name, fname, NAME_ROOM - 1);
   if(fdir)  strncpy(dir, fdir, DIR_ROOM - 1);
   relative(dir);

   if(!get_fname(Wind, Scr, prompt, name, dir))
      return(0);

   /* Kill any trailing spaces from the path */
   for(j = (int)strlen(dir) - 1; j >= 0 && dir[j] == ' '; j--)
      dir[j] = '\0';
   name[NAME_ROOM - 1] = '\0';

   n = strlen(dir);
   snprintf(full, sizeof(full), "%s%s%s", dir,
            (n && dir[n - 1] != ':' && dir[n - 1] != '/') ? "/" : "", name);
   if(strlen(name) > GETAFILE_MAX || n > GETAFILE_MAX ||
      strlen(full) > GETAFILE_MAX)
   {
      too_long(Wind);
      return(0);
   }
   strcpy(fname, name);
   strcpy(fdir, dir);
   strcpy(fbuff, full);
   return(1);
}
