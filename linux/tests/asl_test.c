/* asl.library's file requester, with SDL's dummy video driver: the name
 * helpers (patterns, joining, parents, listing) directly, then whole
 * requests answered by an event script on a temporary directory:
 *   <tmp>/sub/x.mog, <tmp>/A.txt, <tmp>/b.mog, <tmp>/c.info, <tmp>/.hidden
 *
 * shim_asl.c is included so its static helpers can be called; the
 * library's own copy of it is then not linked in. */
#include "shim_asl.c"

static int failures = 0, checks = 0;
#define CHECK(c) do { checks++; if(!(c)) { failures++; \
   printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while(0)

static void touch(const char *dir, const char *name)
{
   char p[PATH_MAX];
   FILE *f;
   snprintf(p, sizeof(p), "%s/%s", dir, name);
   if((f = fopen(p, "w"))) fclose(f);
}

/* The requester at (0,0), 320x184 on a 640x200 screen: window borders
 * 4/11/4/2, so list rows from y 15 (9 high), Drawer at y 135, File at
 * y 149, buttons at y 164-177: OK x 10, Volumes ~122, Parent ~197,
 * Cancel x ~260-309. */
#define ROW(i)   (15 + (i) * 9 + 4)
#define BTN_Y    170
#define OK_X     20
#define PARENT_X 197
#define CANCEL_X 300

int main(void)
{
   char   tmp[] = "/tmp/asl_test_XXXXXX", script[] = "/tmp/asl_script_XXXXXX";
   char   sub[PATH_MAX], buf[DIR_MAX_ASL];
   struct EntryList l;
   struct AslFR r0;
   struct Screen *scr;
   struct FileRequester *fr;
   FILE  *fp;
   int    fd;

   setenv("SDL_VIDEODRIVER", "dummy", 1);
   unsetenv("AMIGA_DISPLAY");
   if(!mkdtemp(tmp) || (fd = mkstemp(script)) < 0 || !(fp = fdopen(fd, "w")))
   {
      printf("FAIL: cannot make temp files\n");
      return(1);
   }
   snprintf(sub, sizeof(sub), "%s/sub", tmp);
   mkdir(sub, 0700);
   touch(sub, "x.mog");
   touch(tmp, "A.txt"); touch(tmp, "b.mog"); touch(tmp, "c.info");
   touch(tmp, ".hidden");

   /* ---- helpers ---- */
   CHECK(pat_match("#?", "anything") && pat_match("#?", ""));
   CHECK(pat_match("#?.mog", "H3CGEN.MOG") && !pat_match("#?.mog", "x.pdb"));
   CHECK(pat_match("a?c", "abc") && !pat_match("a?c", "ac"));
   CHECK(pat_match("*.pdb", "x.pdb") && pat_match("#xy", "xxxy") &&
         pat_match("#xy", "y") && !pat_match("#xy", "xay"));

   join(buf, sizeof(buf), "", "f");         CHECK(!strcmp(buf, "f"));
   join(buf, sizeof(buf), "MOG:", "f");     CHECK(!strcmp(buf, "MOG:f"));
   join(buf, sizeof(buf), "/", "f");        CHECK(!strcmp(buf, "/f"));
   join(buf, sizeof(buf), "a/b", "f");      CHECK(!strcmp(buf, "a/b/f"));

   parent_of("a/b", buf, sizeof(buf));      CHECK(!strcmp(buf, "a"));
   parent_of("a/b/", buf, sizeof(buf));     CHECK(!strcmp(buf, "a"));
   parent_of("MOG:x", buf, sizeof(buf));    CHECK(!strcmp(buf, "MOG:"));
   parent_of("MOG:x/y", buf, sizeof(buf));  CHECK(!strcmp(buf, "MOG:x"));
   parent_of("/x", buf, sizeof(buf));       CHECK(!strcmp(buf, "/"));
   parent_of("/", buf, sizeof(buf));        CHECK(!strcmp(buf, "/"));
   parent_of("data", buf, sizeof(buf));     CHECK(!strcmp(buf, ""));
   parent_of(sub, buf, sizeof(buf));        CHECK(!strcmp(buf, tmp));
   {
      char cwd[PATH_MAX], *s;
      if(getcwd(cwd, sizeof(cwd)) && (s = strrchr(cwd, '/')))
      {
         if(s == cwd) s[1] = '\0'; else *s = '\0';
         parent_of("", buf, sizeof(buf));
         CHECK(!strcmp(buf, cwd));
      }
   }

   memset(&l, 0, sizeof(l));
   memset(&r0, 0, sizeof(r0));
   scan(&r0, &l, tmp);                       /* drawers first, no .hidden */
   CHECK(l.n == 4 && l.e[0].dir && !strcmp(l.e[0].name, "sub") &&
         !strcmp(l.e[1].name, "A.txt") && !strcmp(l.e[2].name, "b.mog") &&
         !strcmp(l.e[3].name, "c.info"));
   r0.rejecticons = TRUE;
   scan(&r0, &l, tmp);
   CHECK(l.n == 3);
   r0.rejecticons = FALSE;
   r0.flags1 = FILF_PATGAD;
   strcpy(r0.pat, "#?.mog");
   scan(&r0, &l, tmp);                       /* pattern: files only       */
   CHECK(l.n == 2 && !strcmp(l.e[1].name, "b.mog"));
   r0.flags1 = 0;
   r0.flags2 = FIL1F_NOFILES;
   scan(&r0, &l, tmp);
   CHECK(l.n == 1 && l.e[0].dir);
   setenv("AMIGA_ASSIGN_TESTVOL", tmp, 1);
   scan_volumes(&l);
   {
      int i, vol = 0;
      for(i = 0; i < l.n; i++) if(!strcmp(l.e[i].name, "TESTVOL:")) vol = 1;
      CHECK(l.volumes && !strcmp(l.e[0].name, "/") && vol);
   }
   list_clear(&l);
   free(l.e);

   /* ---- allocation ---- */
   CHECK(AllocAslRequest(ASL_FontRequest, NULL) == NULL);
   fr = AllocAslRequestTags(ASL_FileRequest, ASL_Hail, (uintptr_t)"Test",
                            ASL_Dir, (uintptr_t)tmp, ASL_File, (uintptr_t)"",
                            ASL_LeftEdge, 0, ASL_TopEdge, 0,
                            ASL_Width, 320, ASL_Height, 184, TAG_DONE);
   CHECK(fr != NULL);
   if(!fr) return(1);
   CHECK(!strcmp((char *)fr->rf_Dir, tmp) && !strcmp((char *)fr->rf_Pat, "#?"));

   /* ---- requests, answered by the script ---- */
   fprintf(fp,
      "# 1: enter sub, pick x.mog, OK\n"
      "idle\nclick 50 %d\nidle\nclick 50 %d\nidle\nclick %d %d\n"
      "# 2: Cancel\n"
      "idle\nclick %d %d\n"
      "# 3: Parent, then Return\n"
      "idle\nclick %d %d\nidle\nkey return\n"
      "# 4: double-click b.mog\n"
      "idle\nclick 50 %d\nclick 50 %d\n",
      ROW(0), ROW(0), OK_X, BTN_Y, CANCEL_X, BTN_Y, PARENT_X, BTN_Y,
      ROW(2), ROW(2));
   fclose(fp);
   setenv("AMIGA_EVENT_SCRIPT", script, 1);
   {
      struct NewScreen ns = { 0, 0, 640, 200, 3, 0, 1, HIRES, CUSTOMSCREEN,
                              NULL, NULL, NULL, NULL };
      scr = OpenScreen(&ns);
   }
   CHECK(scr != NULL);
   if(!scr) return(1);

   CHECK(AslRequestTags(fr, ASLFR_Screen, (uintptr_t)scr, TAG_DONE) == TRUE);
   CHECK(!strcmp((char *)fr->rf_Dir, sub) && !strcmp((char *)fr->rf_File, "x.mog"));
   CHECK(fr->rf_LeftEdge == 0 && fr->rf_Width == 320 && fr->rf_Height == 184);

   CHECK(RequestFile(fr) == FALSE);                       /* unchanged */
   CHECK(!strcmp((char *)fr->rf_Dir, sub) && !strcmp((char *)fr->rf_File, "x.mog"));

   CHECK(AslRequest(fr, NULL) == TRUE);
   CHECK(!strcmp((char *)fr->rf_Dir, tmp) && !strcmp((char *)fr->rf_File, "x.mog"));

   CHECK(AslRequest(fr, NULL) == TRUE);
   CHECK(!strcmp((char *)fr->rf_Dir, tmp) && !strcmp((char *)fr->rf_File, "b.mog"));

   FreeFileRequest(fr);
   CloseScreen(scr);

   {
      static const char *names[] = { "sub/x.mog", "A.txt", "b.mog", "c.info",
                                     ".hidden" };
      size_t i;
      for(i = 0; i < sizeof(names) / sizeof(names[0]); i++)
      {
         snprintf(buf, sizeof(buf), "%s/%s", tmp, names[i]);
         unlink(buf);
      }
      rmdir(sub);
      rmdir(tmp);
      unlink(script);
   }
   printf("asl_test: %d checks, %d failed\n", checks, failures);
   return(failures != 0);
}
