/* Tests for the POSIX dos.library (linux/shim/src/shim_dos.c,
 * shim_dospath.c) and the SAS/C getcd()/system() (shim_sasc.c,
 * shim_system.c). Works in a fresh temporary directory. */
#include <dirent.h>
#include <ftw.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <limits.h>
#include <time.h>
#include <unistd.h>
#include <proto/all.h>
#include <dos.h>
#include "shim_dos_internal.h"

static int failures = 0, checks = 0;

#define CHECK(cond, ...)                                      \
   do { checks++; if(!(cond)) { failures++;                   \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);  \
        fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } \
   } while(0)

static char tmp[256], launch_dir[PATH_MAX];

static void put_file(const char *path, const char *text)
{
   FILE *fp = fopen(path, "w");
   if(fp) { fputs(text, fp); fclose(fp); }
}

static int read_all(const char *amiga, char *buf, int size)
{
   BPTR h = Open(amiga, MODE_OLDFILE);
   LONG n;
   if(!h) return(-1);
   n = Read(h, buf, size - 1);
   Close(h);
   if(n >= 0) buf[n] = '\0';
   return((int)n);
}

static const char *hp(const char *amiga, int creating, int *kind)
{
   static char host[1024];
   *kind = shim_dos_hostpath(amiga, host, sizeof(host), creating);
   return(host);
}

/* ---------------------------------------------------------------- */
static void test_files(void)
{
   char buf[64];
   BPTR h;

   h = Open("Hello.TXT", MODE_NEWFILE);
   CHECK(h > 0 && h <= 64, "NEWFILE gives a small handle (%ld)", (long)h);
   /* 64-bit: handles survive the int/LONG the original code keeps them in */
   CHECK(h == (BPTR)(int)h && h == (BPTR)(LONG)h, "handle fits in 32 bits");
   CHECK(Write(h, "hello world", 11) == 11, "Write");
   CHECK(Seek(h, 0, OFFSET_CURRENT) == 11, "Seek returns the old position");
   CHECK(Seek(h, 0, OFFSET_BEGINNING) == 11, "Seek to start");
   CHECK(Read(h, buf, 5) == 5 && !memcmp(buf, "hello", 5), "Read");
   CHECK(Seek(h, 100, OFFSET_BEGINNING) == -1 && IoErr() == ERROR_SEEK_ERROR,
         "seek past the end is an error");
   CHECK(Seek(h, -1, OFFSET_END) == 5, "OFFSET_END");
   CHECK(Read(h, buf, 10) == 1 && buf[0] == 'd', "read to EOF");
   CHECK(Read(h, buf, 10) == 0, "EOF reads 0");
   CHECK(Close(h) == DOSTRUE, "Close");
   CHECK(Close(h) == DOSFALSE && IoErr() == ERROR_INVALID_LOCK,
         "double Close");
   CHECK(Read(h, buf, 1) == -1, "Read on a closed handle");

   CHECK(read_all("hello.txt", buf, sizeof(buf)) == 11 &&
         !strcmp(buf, "hello world"), "case-insensitive OLDFILE");

   h = Open("HELLO.txt", MODE_READWRITE);
   CHECK(h && Write(h, "J", 1) == 1, "READWRITE writes");
   Close(h);
   CHECK(read_all("hello.txt", buf, sizeof(buf)) == 11 &&
         !strcmp(buf, "Jello world"), "READWRITE does not truncate: %s", buf);

   h = Open("hello.txt", MODE_NEWFILE);
   Close(h);
   CHECK(read_all("hello.txt", buf, sizeof(buf)) == 0, "NEWFILE truncates");

   CHECK(Open("missing", MODE_OLDFILE) == 0 &&
         IoErr() == ERROR_OBJECT_NOT_FOUND, "missing file -> 205");
   CHECK(Open(".", MODE_OLDFILE) == 0 && IoErr() == ERROR_OBJECT_WRONG_TYPE,
         "a directory cannot be opened");
   CHECK(Open("x", 1234) == 0 && IoErr() == ERROR_ACTION_NOT_KNOWN,
         "bad mode");

   /* one character at a time, as src/routines/myio.c reads */
   put_file("lines", "ab\ncd\n");
   h = Open("lines", MODE_OLDFILE);
   {
      int  n = 0;
      char c, got[8];
      while(Read(h, &c, 1) == 1 && n < 7) got[n++] = c;
      got[n] = '\0';
      CHECK(!strcmp(got, "ab\ncd\n"), "byte-wise reads");
   }
   Close(h);

   CHECK(Rename("lines", "Lines2") == DOSTRUE, "Rename");
   put_file("other", "x");
   CHECK(Rename("other", "lines2") == DOSFALSE &&
         IoErr() == ERROR_OBJECT_EXISTS, "Rename never replaces");
   CHECK(DeleteFile("LINES2") == DOSTRUE && DeleteFile("lines2") == DOSFALSE,
         "DeleteFile");
   mkdir("emptydir", 0755);
   CHECK(DeleteFile("emptydir") == DOSTRUE, "DeleteFile on a directory");
}

/* ---------------------------------------------------------------- */
static void test_devices(void)
{
   char buf[16];
   BPTR h;
   int  kind;

   h = Open("NIL:", MODE_NEWFILE);
   CHECK(h && Write(h, "lost", 4) == 4 && Read(h, buf, 4) == 0, "NIL:");
   Close(h);

   unsetenv("AMIGA_ASSIGN_PRT");
   CHECK(Open("PRT:", MODE_NEWFILE) == 0 &&
         IoErr() == ERROR_DEVICE_NOT_MOUNTED, "PRT: is not mounted");

   hp("CON:10/10/600/100/MoG-Control", 0, &kind);
   CHECK(kind == SHIM_PATH_CONSOLE, "CON: window spec is the console");
   hp("*", 0, &kind);
   CHECK(kind == SHIM_PATH_CONSOLE, "* is the console");
   hp("nil:", 0, &kind);
   CHECK(kind == SHIM_PATH_NIL, "nil: in lower case");

   /* PLT: (the HP-GL plotter): to a named file, a command, a new file */
   {
      char  name[300];
      DIR  *d;
      struct dirent *e;
      int   found = 0;

      hp("plt:", 0, &kind);
      CHECK(kind == SHIM_PATH_PLT, "plt: is the plotter");
      CHECK(Open("PLT:", MODE_OLDFILE) == 0 &&
            IoErr() == ERROR_READ_PROTECTED, "PLT: cannot be read");

      setenv("AMIGA_PLT", "plot1.hpgl", 1);
      h = Open("PLT:", MODE_NEWFILE);
      CHECK(h && Write(h, "IN;SP1;", 7) == 7 && Close(h) == DOSTRUE, "PLT: to a file");
      CHECK(read_all("plot1.hpgl", buf, sizeof(buf)) == 7 &&
            !memcmp(buf, "IN;SP1;", 7), "PLT: file contents");

      setenv("AMIGA_PLT", "|cat > plot2.hpgl", 1);
      h = Open("PLT:", MODE_NEWFILE);
      CHECK(h && Write(h, "PU0,0;", 6) == 6 && Close(h) == DOSTRUE, "PLT: to a command");
      CHECK(read_all("plot2.hpgl", buf, sizeof(buf)) == 6 &&
            !memcmp(buf, "PU0,0;", 6), "PLT: command got the plot");

      setenv("AMIGA_PLT", "|exit 3", 1);
      h = Open("PLT:", MODE_NEWFILE);
      CHECK(h && Close(h) == DOSFALSE, "PLT: command failing fails Close");

      unsetenv("AMIGA_PLT");
      h = Open("PLT:", MODE_NEWFILE);
      CHECK(h && Write(h, "PD;", 3) == 3 && Close(h) == DOSTRUE, "PLT: to a new file");
      if((d = opendir(".")) != NULL)
      {
         while((e = readdir(d)) != NULL)
            if(!strncmp(e->d_name, "plot-", 5) && strstr(e->d_name, ".hpgl"))
            {
               snprintf(name, sizeof(name), "%s", e->d_name);
               found++;
            }
         closedir(d);
      }
      CHECK(found == 1 && read_all(name, buf, sizeof(buf)) == 3,
            "PLT: wrote one plot-*.hpgl");
   }
}

/* ---------------------------------------------------------------- */
static void test_paths(void)
{
   char  dir[1024], buf[64];
   const char *p;
   int   kind;
   BPTR  h;

   CHECK(!strcmp(hp("a//b", 0, &kind), "a/../b"), "a//b -> %s", hp("a//b", 0, &kind));
   CHECK(!strcmp(hp("dir/", 0, &kind), "dir"), "trailing / -> %s", hp("dir/", 0, &kind));
   CHECK(!strcmp(hp("/usr/bin", 0, &kind), "/usr/bin"), "host absolute");
   CHECK(!strcmp(hp(":etc", 0, &kind), "/etc"), "volume root");

   setenv("AMIGA_ASSIGN_Q", "/nonexistent/q", 1);
   p = hp("q:/y", 1, &kind);
   CHECK(!strcmp(p, "/nonexistent/q/../y"), "q:/y -> %s", p);

   setenv("TMPDIR", tmp, 1);
   snprintf(dir, sizeof(dir), "%s/x", tmp);
   CHECK(!strcmp(hp("T:x", 1, &kind), dir), "T: is $TMPDIR");
   CHECK(!strcmp(hp("ram:x", 1, &kind), dir), "RAM: is $TMPDIR");

   /* Multi-directory assign */
   snprintf(dir, sizeof(dir), "%s/a", tmp);  mkdir(dir, 0755);
   snprintf(dir, sizeof(dir), "%s/b", tmp);  mkdir(dir, 0755);
   put_file("b/only_in_b", "B");
   snprintf(dir, sizeof(dir), "%s/a:%s/b", tmp, tmp);
   setenv("AMIGA_ASSIGN_TESTDIR", dir, 1);
   CHECK(read_all("testdir:only_in_b", buf, sizeof(buf)) == 1, "found in 2nd dir");
   h = Open("TestDir:new", MODE_NEWFILE);
   CHECK(h != 0, "create through an assign");
   Close(h);
   CHECK(access("a/new", F_OK) == 0, "created in the first directory");

   /* AMIGA_ROOT default for S: */
   snprintf(dir, sizeof(dir), "%s/root", tmp); mkdir(dir, 0755);
   setenv("AMIGA_ROOT", dir, 1);
   unsetenv("AMIGA_ASSIGN_S");
   mkdir("root/s", 0755);
   put_file("root/s/mog.def", "defaults");
   CHECK(read_all("S:MoG.def", buf, sizeof(buf)) == 8, "s:mog.def via AMIGA_ROOT");

   /* MOG_DATA: S: and MOG: look there first, then as before; other
      assigns do not; new files go there */
   snprintf(dir, sizeof(dir), "%s/data", tmp); mkdir(dir, 0755);
   setenv("MOG_DATA", dir, 1);
   CHECK(read_all("S:MoG.def", buf, sizeof(buf)) == 8,
         "s:mog.def from AMIGA_ROOT when not in MOG_DATA");
   put_file("data/mog.def", "mine");
   CHECK(read_all("S:MoG.def", buf, sizeof(buf)) == 4,
         "s:mog.def from MOG_DATA first");
   put_file("data/cpk", "C");
   CHECK(read_all("mog:cpk", buf, sizeof(buf)) == 1, "mog:cpk from MOG_DATA");
   mkdir("root/other", 0755);
   CHECK(read_all("other:cpk", buf, sizeof(buf)) < 0,
         "other assigns do not look in MOG_DATA");
   h = Open("S:new.def", MODE_NEWFILE);
   CHECK(h != 0, "create through S:");
   Close(h);
   CHECK(access("data/new.def", F_OK) == 0, "created in MOG_DATA");
   setenv("AMIGA_ASSIGN_S", "root/s", 1);
   CHECK(read_all("S:MoG.def", buf, sizeof(buf)) == 8,
         "AMIGA_ASSIGN_S overrides MOG_DATA");
   unsetenv("AMIGA_ASSIGN_S");
   unsetenv("MOG_DATA");

   /* PROGDIR: */
   p = hp("PROGDIR:dos_test", 0, &kind);
   CHECK(access(p, X_OK) == 0, "PROGDIR: is the executable's directory (%s)", p);
}

/* ---------------------------------------------------------------- */
static void test_commands(void)
{
   char  buf[64], *cmd;
   BPTR  out;
   time_t t0;

   setenv("AMIGA_ASSIGN_MOG", "/opt/mog", 1);
   cmd = shim_dos_hostcommand("mog:cpk >nil: file.dat \"S:my file\"");
   {
      char expect[512];
      snprintf(expect, sizeof(expect),
               "'/opt/mog/cpk' >'/dev/null' file.dat '%s/root/s/my file'", tmp);
      CHECK(cmd && !strcmp(cmd, expect), "command: %s", cmd ? cmd : "(null)");
   }
   free(cmd);
   cmd = shim_dos_hostcommand("echo http://x.org it's");
   CHECK(cmd && !strcmp(cmd, "echo http://x.org it's"), "untouched: %s", cmd);
   free(cmd);

   /* system() is wrapped: Amiga names work and the exit code comes back */
   put_file("a/run.sh", "#!/bin/sh\necho ran > \"$1\"\nexit 3\n");
   chmod("a/run.sh", 0755);
   CHECK(system("testdir:run.sh t:out.txt") == 3, "system() exit code");
   CHECK(read_all("t:out.txt", buf, sizeof(buf)) == 4 && !strcmp(buf, "ran\n"),
         "system() ran the assign's command");
   CHECK(system("echo hidden >nil:") == 0, "redirect to nil:");

   /* Execute() with an output handle */
   out = Open("exec.out", MODE_NEWFILE);
   CHECK(Execute("echo hi", 0, out) == DOSTRUE, "Execute");
   Close(out);
   CHECK(read_all("exec.out", buf, sizeof(buf)) == 3 && !strcmp(buf, "hi\n"),
         "Execute output");

   t0 = time(NULL);
   {
      struct timespec a, b;
      clock_gettime(CLOCK_MONOTONIC, &a);
      Delay(10);                                 /* 10 ticks = 200 ms */
      clock_gettime(CLOCK_MONOTONIC, &b);
      CHECK((b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000
            >= 195, "Delay(10) waits 200 ms");
   }
   (void)t0;
}

/* ---------------------------------------------------------------- */
static void test_locks(void)
{
   struct FileInfoBlock fib;
   BPTR   l, l2, f, old;
   char   names[256] = "", buf[64], cwd[PATH_MAX];
   int    n = 0, dirs = 0, alpha_size = -1;
   struct tm tm;
   struct timespec times[2];

   mkdir("Dir", 0755);
   put_file("Dir/Alpha", "abc");
   put_file("Dir/beta.TXT", "");
   mkdir("Dir/Sub", 0755);

   l = Lock("dir", SHARED_LOCK);
   CHECK(l >= 0x4000 && l == (BPTR)(LONG)l, "Lock gives a small lock handle (%ld)",
         (long)l);
   CHECK(Examine(l, &fib) == DOSTRUE && !strcmp(fib.fib_FileName, "Dir") &&
         fib.fib_DirEntryType == ST_USERDIR, "Examine dir: %s %ld",
         fib.fib_FileName, (long)fib.fib_DirEntryType);
   while(ExNext(l, &fib))
   {
      n++;
      strcat(names, fib.fib_FileName); strcat(names, " ");
      if(fib.fib_DirEntryType > 0) dirs++;
      if(!strcmp(fib.fib_FileName, "Alpha")) alpha_size = fib.fib_Size;
   }
   CHECK(n == 3 && dirs == 1 && alpha_size == 3, "ExNext: %s", names);
   CHECK(strstr(names, "Alpha ") && strstr(names, "beta.TXT ") &&
         strstr(names, "Sub "), "names: %s", names);
   CHECK(IoErr() == ERROR_NO_MORE_ENTRIES, "end of directory");
   n = 0;
   Examine(l, &fib);
   while(ExNext(l, &fib)) n++;
   CHECK(n == 3, "Examine restarts the scan");

   /* AmigaDOS lock conflicts */
   CHECK(Lock("DIR", EXCLUSIVE_LOCK) == 0 && IoErr() == ERROR_OBJECT_IN_USE,
         "no exclusive lock on a locked object");
   l2 = DupLock(l);
   CHECK(l2 && l2 != l, "DupLock");
   UnLock(l2);
   UnLock(l);
   l = Lock("Dir", EXCLUSIVE_LOCK);
   CHECK(l != 0, "exclusive lock on an unlocked object");
   CHECK(Lock("Dir", SHARED_LOCK) == 0 && IoErr() == ERROR_OBJECT_IN_USE,
         "no shared lock on an exclusively locked object");
   CHECK(DupLock(l) == 0, "an exclusive lock cannot be duplicated");
   UnLock(l);

   CHECK(Lock("nothing", SHARED_LOCK) == 0 &&
         IoErr() == ERROR_OBJECT_NOT_FOUND, "Lock on a missing object");
   CHECK(Lock("NIL:", SHARED_LOCK) == 0, "NIL: cannot be locked");
   UnLock(1);
   CHECK(IoErr() == ERROR_INVALID_LOCK, "a file handle is not a lock");

   /* A file: size, protection, date */
   chmod("Dir/Alpha", 0640);
   memset(&tm, 0, sizeof(tm));
   tm.tm_year = 78; tm.tm_mon = 0; tm.tm_mday = 2;   /* 2 Jan 1978 */
   tm.tm_min = 1;  tm.tm_sec = 1; tm.tm_isdst = -1;
   times[0].tv_sec = times[1].tv_sec = mktime(&tm);
   times[0].tv_nsec = times[1].tv_nsec = 0;
   utimensat(AT_FDCWD, "Dir/Alpha", times, 0);
   l = Lock("DIR/ALPHA", SHARED_LOCK);
   CHECK(l && Examine(l, &fib) && fib.fib_DirEntryType == ST_FILE &&
         fib.fib_Size == 3 && !strcmp(fib.fib_FileName, "Alpha"),
         "Examine file");
   CHECK((fib.fib_Protection & (FIBF_READ|FIBF_WRITE|FIBF_EXECUTE|FIBF_DELETE))
         == FIBF_EXECUTE, "owner rwd- (active low): %lx", (long)fib.fib_Protection);
   CHECK((fib.fib_Protection & 0xFF00) == FIBF_GRP_READ,
         "group r, other none (active high): %lx", (long)fib.fib_Protection);
   CHECK(fib.fib_Date.ds_Days == 1 && fib.fib_Date.ds_Minute == 1 &&
         fib.fib_Date.ds_Tick == 50, "DateStamp %ld/%ld/%ld",
         (long)fib.fib_Date.ds_Days, (long)fib.fib_Date.ds_Minute,
         (long)fib.fib_Date.ds_Tick);
   CHECK(ExNext(l, &fib) == DOSFALSE, "ExNext on a file lock");
   UnLock(l);

   /* CurrentDir */
   l = Lock("dir/sub//", SHARED_LOCK);                 /* = Dir */
   CHECK(l != 0, "lock with a parent component");
   old = CurrentDir(l);
   CHECK(old == 0, "the first CurrentDir returns lock 0");
   CHECK(read_all("alpha", buf, sizeof(buf)) == 3, "relative to CurrentDir");
   CHECK(getcwd(cwd, sizeof(cwd)) && strlen(cwd) > 4 &&
         !strcmp(cwd + strlen(cwd) - 4, "/Dir"), "cwd %s", cwd);
   CHECK(CurrentDir(old) == l, "CurrentDir returns the previous lock");
   /* lock 0 is the directory the program was started in */
   CHECK(getcwd(cwd, sizeof(cwd)) && !strcmp(cwd, launch_dir),
         "CurrentDir(0) is the launch directory: %s", cwd);
   CHECK(Examine(0, &fib) && fib.fib_DirEntryType > 0, "Examine(0)");
   UnLock(l);
   if(chdir(tmp)) perror("chdir");               /* back to the test dir */

   /* Case-insensitive like FFS (international) */
   put_file("\xc3\x84rger.txt", "x");                   /* "Ärger.txt" */
   CHECK(read_all("\xc3\xa4RGER.TXT", buf, sizeof(buf)) == 1,
         "Latin-1 letters fold (\xc3\xa4 = \xc3\x84)");
   put_file("dup", "lower"); put_file("DUP", "UPPER");
   CHECK(read_all("dup", buf, sizeof(buf)) == 5 && !strcmp(buf, "lower"),
         "an exact match wins");
   CHECK(read_all("Dup", buf, sizeof(buf)) == 5 && !strcmp(buf, "UPPER"),
         "otherwise the smallest name: %s", buf);
   f = Open("NewCase", MODE_NEWFILE); Close(f);
   f = Open("NEWCASE", MODE_NEWFILE); Close(f);
   CHECK(access("NEWCASE", F_OK) != 0, "NEWFILE reuses the existing name");
   CHECK(Rename("newcase", "NEWCASE") == DOSTRUE &&
         access("NEWCASE", F_OK) == 0 && access("NewCase", F_OK) != 0,
         "Rename may change only the case");
}

/* ---------------------------------------------------------------- */
static void test_getcd(void)
{
   char path[101], cwd[512];
   CHECK(getcd(0, path) == 0, "getcd");
   if(getcwd(cwd, sizeof(cwd)) && strlen(cwd) <= 100)
      CHECK(!strcmp(path, cwd), "getcd = %s", path);
   else
      CHECK(path[0] == '\0', "long cwd gives \"\"");
}

static int rm_entry(const char *p, const struct stat *s, int f, struct FTW *w)
{
   (void)s; (void)f; (void)w;
   return(remove(p));
}

int main(void)
{
   const char *base = getenv("TMPDIR");
   if(!getcwd(launch_dir, sizeof(launch_dir))) launch_dir[0] = '\0';
   snprintf(tmp, sizeof(tmp), "%s/dos_test.XXXXXX", base && *base ? base : "/tmp");
   if(!mkdtemp(tmp) || chdir(tmp)) { perror("dos_test: temp dir"); return(1); }

   test_files();
   test_devices();
   test_paths();
   test_commands();
   test_getcd();
   test_locks();

   if(chdir("/") == 0) nftw(tmp, rm_entry, 16, FTW_DEPTH | FTW_PHYS);
   printf("dos_test: %d checks, %d failed\n", checks, failures);
   return(failures != 0);
}
