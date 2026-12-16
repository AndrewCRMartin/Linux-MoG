/* End-to-end test of WriteIFF(): the original EA writer (src/routines/iff.c,
 * src/routines/ILBM/) plus the byte-order fix in linux/moglib/moglib_iff.c.
 *
 * A small two-plane screen is saved and the file is parsed back as a
 * big-endian IFF ILBM: chunk layout, BMHD, CAMG, CMAP, and the BODY
 * decompressed (ByteRun1) and compared with the bitplanes.
 *
 * File I/O goes through the shim's real dos.library (shim_dos.c). */
#include <unistd.h>
#include <proto/all.h>
#include "mylib:PDLib.h"

int moglib_iff_fix_byteorder(UBYTE *buf, LONG len);

/* Library bases: defined by the application (src/MoG/main.c) and used
 * by src/routines/ (e.g. STSAutoRequest.c, reached via ReqMessage). */
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase       *GfxBase       = NULL;

/* ---------------------------------------------------------------- */
/* Checks                                                            */
/* ---------------------------------------------------------------- */
static int failures = 0;

#define CHECK(cond, ...)                                      \
   do { if(!(cond)) { failures++;                             \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);  \
        fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } \
   } while(0)

static ULONG be32(const UBYTE *p)
{
   return((ULONG)p[0]<<24 | (ULONG)p[1]<<16 | (ULONG)p[2]<<8 | p[3]);
}

static UWORD be16(const UBYTE *p)
{
   return((UWORD)(p[0]<<8 | p[1]));
}

/* ByteRun1 (PackBits) decoder for one row; returns bytes consumed. */
static long unpack_row(const UBYTE *src, long avail, UBYTE *dst, int n)
{
   long used = 0;
   int  got  = 0, k;
   while(got < n && used < avail)
   {
      int c = (signed char)src[used++];
      if(c >= 0)
      {
         for(k = 0; k <= c && got < n && used < avail; k++)
            dst[got++] = src[used++];
      }
      else if(c != -128)
      {
         for(k = 0; k < 1 - c && got < n; k++) dst[got++] = src[used];
         used++;
      }
   }
   return(got == n ? used : -1);
}

#define WIDTH   48                 /* pixels                         */
#define BPR     (WIDTH / 8)        /* bytes per row                  */
#define HEIGHT  5
#define DEPTH   2

int main(void)
{
   static UBYTE     planes[DEPTH][BPR * HEIGHT];
   static UWORD     colours[1 << DEPTH] = { 0x0F00, 0x00F0, 0x000F, 0x0ABC };
   struct BitMap    bm;
   struct RasInfo   ri;
   struct ColorMap  cm;
   struct Screen    scr;
   char             name[64];
   UBYTE           *buf, *p, *end, *bmhd = NULL, *camg = NULL, *cmap = NULL,
                   *body = NULL;
   ULONG            bodySize = 0;
   long             len;
   FILE            *fp;
   int              i, r, pl;

   /* A test image with both repeated runs and literal bytes */
   for(pl = 0; pl < DEPTH; pl++)
      for(i = 0; i < BPR * HEIGHT; i++)
         planes[pl][i] = (UBYTE)((i % BPR) < 3 ? 0xA5 + pl : i * 37 + pl);

   memset(&bm, 0, sizeof(bm));
   bm.BytesPerRow = BPR;
   bm.Rows        = HEIGHT;
   bm.Depth       = DEPTH;
   for(pl = 0; pl < DEPTH; pl++) bm.Planes[pl] = planes[pl];

   memset(&ri,  0, sizeof(ri));   ri.BitMap = &bm;
   memset(&cm,  0, sizeof(cm));   cm.Count = 1 << DEPTH;
   cm.ColorTable = colours;
   memset(&scr, 0, sizeof(scr));
   scr.Width  = WIDTH;
   scr.Height = HEIGHT;
   scr.ViewPort.RasInfo  = &ri;
   scr.ViewPort.ColorMap = &cm;
   scr.ViewPort.Modes    = 0x8004;            /* HIRES | LACE */

   snprintf(name, sizeof(name), "iff_test_%ld.ilbm", (long)getpid());
   CHECK(WriteIFF(NULL, &scr, name, FALSE) == 1, "WriteIFF failed");

   /* Read the file back */
   if(!(fp = fopen(name, "rb"))) { fprintf(stderr, "no output file\n"); return(1); }
   fseek(fp, 0, SEEK_END); len = ftell(fp); rewind(fp);
   buf = malloc((size_t)len);
   CHECK(buf && fread(buf, 1, (size_t)len, fp) == (size_t)len, "read back");
   fclose(fp);
   remove(name);

   /* FORM ILBM header */
   CHECK(len >= 12 && !memcmp(buf, "FORM", 4), "file does not start FORM");
   CHECK(be32(buf + 4) == (ULONG)(len - 8), "FORM size %lu, file %ld",
         (unsigned long)be32(buf + 4), len);
   CHECK(!memcmp(buf + 8, "ILBM", 4), "subtype is not ILBM");

   /* Walk the chunks */
   for(p = buf + 12, end = buf + len; p + 8 <= end; )
   {
      ULONG sz = be32(p + 4);
      CHECK(p + 8 + sz <= end, "chunk %.4s overruns the FORM", (char *)p);
      if(p + 8 + sz > end) break;
      if(!memcmp(p, "BMHD", 4)) { bmhd = p + 8; CHECK(sz == 20, "BMHD size %lu", (unsigned long)sz); }
      if(!memcmp(p, "CAMG", 4)) { camg = p + 8; CHECK(sz == 4,  "CAMG size %lu", (unsigned long)sz); }
      if(!memcmp(p, "CMAP", 4)) { cmap = p + 8; CHECK(sz == 3 << DEPTH, "CMAP size %lu", (unsigned long)sz); }
      if(!memcmp(p, "BODY", 4)) { body = p + 8; bodySize = sz; }
      p += 8 + sz + (sz & 1);
   }
   CHECK(bmhd && camg && cmap && body, "missing chunk(s)");
   if(!(bmhd && camg && cmap && body)) return(1);

   /* BMHD: w, h, nPlanes, masking, compression */
   CHECK(be16(bmhd)     == WIDTH,  "BMHD w = %u",  be16(bmhd));
   CHECK(be16(bmhd + 2) == HEIGHT, "BMHD h = %u",  be16(bmhd + 2));
   CHECK(bmhd[8]        == DEPTH,  "BMHD nPlanes = %u", bmhd[8]);
   CHECK(bmhd[9]        == 0,      "BMHD masking = %u", bmhd[9]);
   CHECK(bmhd[10]       == 1,      "BMHD compression = %u", bmhd[10]);

   /* CAMG */
   CHECK(be32(camg) == 0x8004, "CAMG = 0x%lx", (unsigned long)be32(camg));

   /* CMAP: 0x0RGB -> R0 G0 B0 */
   for(i = 0; i < 1 << DEPTH; i++)
   {
      CHECK(cmap[3*i]   == ((colours[i] >> 4) & 0xF0) &&
            cmap[3*i+1] == ( colours[i]       & 0xF0) &&
            cmap[3*i+2] == ((colours[i] << 4) & 0xF0),
            "CMAP entry %d = %02x %02x %02x", i, cmap[3*i], cmap[3*i+1], cmap[3*i+2]);
   }

   /* BODY: rows interleaved by plane, each row ByteRun1-packed */
   {
      UBYTE row[BPR];
      long  at = 0, used;
      for(r = 0; r < HEIGHT; r++)
         for(pl = 0; pl < DEPTH; pl++)
         {
            used = unpack_row(body + at, (long)bodySize - at, row, BPR);
            CHECK(used > 0, "BODY row %d plane %d does not unpack", r, pl);
            if(used <= 0) goto DONE;
            at += used;
            CHECK(!memcmp(row, planes[pl] + r * BPR, BPR),
                  "BODY row %d plane %d differs", r, pl);
         }
      CHECK(at == (long)bodySize, "BODY has %ld bytes left over",
            (long)bodySize - at);
   }
DONE:
   /* The fix-up must leave a correct (big-endian) file alone */
   CHECK(moglib_iff_fix_byteorder(buf, (LONG)len) == 0,
         "fix-up changed an already big-endian file");

   free(buf);
   printf("iff_test: %s\n", failures ? "FAILED" : "ok");
   return(failures != 0);
}
