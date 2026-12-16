/* GetAFile(): amiga/src/routines/GetAFile.c (A. C. R. Martin), ported.
 *
 * As in the original: if asl.library is open (AslBase), its file
 * requester is used (the shim's, shim/src/shim_asl.c); if there is no
 * asl.library or the requester cannot be allocated, get_fname(), the
 * Heath/Aegis Intuition requester in src/routines/GetAFile/getfile.c (built
 * unchanged by moglib_getfile.c), is used instead. Then:
 *   1. trailing spaces are removed from the directory;
 *   2. fbuff = directory + "/" (unless the directory is empty or ends
 *      in ':') + file name.
 *
 * Why not the original file: its AslRequestTags() passes &tags as the
 * tag array, which relies on the 68000 putting varargs one after the
 * other on the stack; on x86-64 they arrive in registers. Here the tag
 * list is a real TagItem array passed to AslRequest().
 *
 * Linux paths are longer than Amiga ones, so the requesters work on
 * buffers of their own, and the results are copied back only if they
 * fit MoG's (SMALLBUFF, 101 bytes); if not, the user is told and the
 * call counts as Cancel. get_fname()'s drawer gadget holds 50
 * characters, so a directory inside the current directory is shown
 * relative to it ("" for the current directory itself). Also, a
 * directory ending in '/' (the Linux root) gets no second '/', which
 * AmigaDOS would read as "parent".
 *
 * Contract (docs/moglib.tex): on OK update fname and fdir, put the full
 * path in fbuff and return 1; on Cancel return 0.
 *
 * The original also points the process's pr_WindowPtr at Wind while
 * get_fname() is up, so DOS error requesters appear on MoG's screen. The
 * shim's DOS shows no such requesters, so that step is left out. */
#include <proto/all.h>
#include <proto/asl.h>
#include <unistd.h>
#include "mylib:AmigaSupp.h"

#define GETAFILE_MAX   100     /* MoG's buffers: SMALLBUFF - 1          */
#define NAME_ROOM      64      /* get_fname() copies 33 bytes into it   */
#define DIR_ROOM       4096    /* get_fname() appends names to it       */

char *get_fname();             /* src/routines/GetAFile/getfile.c           */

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
   int  j, asl_done = 0;
   size_t n;

   memset(name, 0, sizeof(name));
   memset(dir, 0, sizeof(dir));
   if(fname) strncpy(name, fname, NAME_ROOM - 1);
   if(fdir)  strncpy(dir, fdir, DIR_ROOM - 1);
   relative(dir);

   if(AslBase)
   {
      struct FileRequester *freq = AllocAslRequest(ASL_FileRequest, NULL);
      if(freq)
      {
         struct TagItem tags[6];
         BOOL ok;
         tags[0].ti_Tag = ASL_Hail;   tags[0].ti_Data = (uintptr_t)prompt;
         tags[1].ti_Tag = ASL_OKText; tags[1].ti_Data = (uintptr_t)"Select";
         tags[2].ti_Tag = ASL_Window; tags[2].ti_Data = (uintptr_t)Wind;
         tags[3].ti_Tag = ASL_Dir;    tags[3].ti_Data = (uintptr_t)dir;
         tags[4].ti_Tag = ASL_File;   tags[4].ti_Data = (uintptr_t)name;
         tags[5].ti_Tag = TAG_DONE;   tags[5].ti_Data = 0;
         ok = AslRequest(freq, tags);
         if(ok)
         {
            snprintf(dir, sizeof(dir), "%s", (char *)freq->rf_Dir);
            snprintf(name, sizeof(name), "%s", (char *)freq->rf_File);
         }
         FreeFileRequest(freq);
         if(!ok) return(0);
         asl_done = 1;
      }
   }
   if(!asl_done && !get_fname(Wind, Scr, prompt, name, dir))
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
