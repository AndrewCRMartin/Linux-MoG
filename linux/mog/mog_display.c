/* mog.def DISPLAY sizes beyond the Amiga's.
 *
 * MoG reads "DISPLAY width height" from mog.def (current/UserSource.c)
 * and limits it to what a 1992 Amiga could show: width 565-724, height
 * 400-566 interlaced or 200-283 not (each display line counted once, so
 * "DISPLAY 640 200" is a 640x400 interlaced screen). Linux has no such
 * limit, so this lifts the upper ones, leaving the sources unchanged.
 *
 * MoG lays out its control panel, menus and requesters in screen pixels
 * with an 8-pixel font, so on a screen much bigger than an Amiga's they
 * would be too small to read. A DISPLAY above the Amiga's maximum is
 * therefore taken as the size of the window: MoG gets a screen k times
 * smaller, shown k times larger (whole pixels), so everything keeps its
 * Amiga proportions. k is the largest whole number that leaves the
 * screen at least MoG's minimum (565 x 400, 565 x 200 with NOLACE), e.g.
 * DISPLAY 1920 1080 -> a 960 x 540 screen at 2x. AMIGA_SCALE, if set,
 * gives k instead (AMIGA_SCALE=1: the full size, with Amiga-sized
 * text). The screen is at most 4096 x 4096 (the shim's largest).
 *
 * mog is linked with --wrap=Interpret. ReadDefaults() (main.c) hands
 * mog.def to Interpret(fh, 1) in UserSource.c, which applies the limits;
 * afterwards this reads the file's DISPLAY line again and, if it was
 * above the maximum, sets the screen size as MoG would have without the
 * limit (ScreenWidth; ScrWidth, the drawing area, = ScreenWidth - 100;
 * ScrHeight; and the halves) and tells the shim the window scale. Sizes
 * within the Amiga's range, the minimums and NOLACE behave exactly as
 * before; nothing changes without mog.def, and command files
 * (Interpret(fh, 0)) are not affected. Every buffer MoG sizes from the
 * screen is allocated at run time. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <proto/dos.h>

/* MoG's globals (current/mog.h) */
extern int ScreenWidth, ScrWidth, ScrHeight, HalfScrWidth, HalfScrHeight,
           DispOverride, Lace;

#define MOG_MAX_WIDTH         724
#define MOG_MAX_HEIGHT_LACE   566
#define MOG_MAX_HEIGHT        283
#define MOG_MIN_WIDTH         565
#define MOG_MIN_HEIGHT_LACE   400
#define MOG_MIN_HEIGHT        200
#define SHIM_MAX_SIZE        4096
#define SHIM_MAX_SCALE         16

void shim_display_set_scale(int scale);       /* shim/src/amiga_sdl.c */

int __real_Interpret(struct FileHandle *fh, int setup);
int __wrap_Interpret(struct FileHandle *fh, int setup);

/* The last DISPLAY line in the rest of the file, as parse() matches it:
 * the first word, any case, a prefix of DISPLAY long enough not to be
 * DISPOSE's ("DISPL"); then two numbers. */
static int find_display(BPTR fh, double *w, double *h)
{
   char  *text = NULL, *line, *next;
   size_t len = 0, cap = 0;
   LONG   n;
   int    found = 0;

   for(;;)
   {
      if(len + 4096 + 1 > cap)
      {
         char *t = realloc(text, cap = (cap ? cap * 2 : 8192));
         if(!t) { free(text); return(0); }
         text = t;
      }
      if((n = Read(fh, text + len, 4096)) <= 0) break;
      len += (size_t)n;
   }
   if(!text) return(0);
   text[len] = '\0';
   for(line = text; line && *line; line = next)
   {
      char   word[16];
      size_t k = 0;
      char  *p, *end;
      double a, b;

      if((next = strpbrk(line, "\r\n")) != NULL) *next++ = '\0';
      for(p = line; *p == ' ' || *p == '\t'; p++)
         ;
      while(*p && !isspace((unsigned char)*p) && k < sizeof(word) - 1)
         word[k++] = (char)toupper((unsigned char)*p++);
      word[k] = '\0';
      if(k < 5 || strncmp(word, "DISPLAY", k) || isgraph((unsigned char)*p))
         continue;
      a = strtod(p, &end);
      if(end == p) continue;
      p = end;
      b = strtod(p, &end);
      if(end == p) continue;
      *w = a; *h = b;
      found = 1;
   }
   free(text);
   return(found);
}

/* The window scale for a w x h DISPLAY: AMIGA_SCALE if set, else the
 * largest that keeps the screen at least MoG's minimum */
static int scale_for(int w, int h, int minh)
{
   const char *v = getenv("AMIGA_SCALE");
   char *end;
   long  n;
   int   kw, kh, k;

   if(v && *v)
   {
      n = strtol(v, &end, 10);
      if(!*end && n >= 1 && n <= SHIM_MAX_SCALE) return((int)n);
   }
   kw = w / MOG_MIN_WIDTH;
   kh = h / minh;
   k  = kw < kh ? kw : kh;
   return(k < 1 ? 1 : k > SHIM_MAX_SCALE ? SHIM_MAX_SCALE : k);
}

int __wrap_Interpret(struct FileHandle *fh, int setup)
{
   BPTR   f = (BPTR)fh;
   LONG   start = -1;
   int    ret, minh, k, sw, sh;
   double w, h;

   if(setup && f) start = Seek(f, 0, OFFSET_CURRENT);
   ret = __real_Interpret(fh, setup);
   if(!setup || start < 0 || !DispOverride) return(ret);
   if(Seek(f, start, OFFSET_BEGINNING) < 0 || !find_display(f, &w, &h))
      return(ret);
   if((int)w <= MOG_MAX_WIDTH &&
      (int)h <= (Lace ? MOG_MAX_HEIGHT_LACE : MOG_MAX_HEIGHT))
      return(ret);                     /* within the Amiga's: as it was */

   minh = Lace ? MOG_MIN_HEIGHT_LACE : MOG_MIN_HEIGHT;
   k    = scale_for((int)w, (int)h, minh);
   sw   = (int)w / k;
   sh   = (int)h / k;
   if(sw < MOG_MIN_WIDTH) sw = MOG_MIN_WIDTH;
   if(sh < minh)          sh = minh;
   if(sw > SHIM_MAX_SIZE) sw = SHIM_MAX_SIZE;
   if(sh > SHIM_MAX_SIZE) sh = SHIM_MAX_SIZE;

   ScreenWidth   = sw;
   ScrWidth      = ScreenWidth - 100;
   HalfScrWidth  = (int)(ScrWidth / 2.0);
   ScrHeight     = sh;
   HalfScrHeight = (int)(ScrHeight / 2.0);
   shim_display_set_scale(k);
   return(ret);
}
