/* WriteIFF(): src/routines/iff.c, compiled unmodified as
 * moglib_WriteIFF_hostorder() (renamed by a compile definition in
 * linux/CMakeLists.txt), followed by a byte-order fix of the file.
 *
 * IFF is big-endian. The EA writer (src/routines/ILBM/iffw.c) writes chunk
 * headers and the BMHD/CAMG structures straight from memory, so on a
 * little-endian host every multi-byte field comes out reversed: the file
 * starts "MROF" instead of "FORM". The original code is left as it is;
 * this walks the finished file once and rewrites each of those fields,
 * read in host order, as SDL_SwapBE16/SDL_SwapBE32 gives it: big-endian
 * on any host (on a big-endian one the file is already right and is
 * left alone). The CMAP (bytes) and BODY (byte rows of bitplanes)
 * chunks need nothing.
 *
 * The fix-up goes through the dos.library shim (Open/Read/Seek/Write),
 * so it sees the same file and path mapping as the writer did. */
#include <SDL_endian.h>
#include <proto/all.h>
#include "mylib:PDLib.h"

int moglib_WriteIFF_hostorder(struct Window *wind, struct Screen *scrn,
                              char *file, int flag);

/* A field as the writer stored it: host order */
static Uint32 host32(const UBYTE *p)
{
   Uint32 v;
   memcpy(&v, p, 4);
   return(v);
}

/* Host-order field to big-endian, in place */
static void be16(UBYTE *p)
{
   Uint16 v;
   memcpy(&v, p, 2);
   v = SDL_SwapBE16(v);
   memcpy(p, &v, 2);
}

static void be32(UBYTE *p)
{
   Uint32 v = SDL_SwapBE32(host32(p));
   memcpy(p, &v, 4);
}

#define ID_FORM_VALUE (((Uint32)'F'<<24) | ((Uint32)'O'<<16) | \
                       ((Uint32)'R'<<8) | (Uint32)'M')

/* Fix a host-order FORM in buf[0..len). Returns 1 if the buffer was
 * changed, 0 if it was already big-endian (nothing to do), -1 if it is
 * not a FORM this writer produces. */
int moglib_iff_fix_byteorder(UBYTE *buf, LONG len)
{
   /* BitMapHeader 16-bit fields: w, h, x, y, transparentColor,
    * pageWidth, pageHeight (bytes 8-11 and 14-15 are UBYTEs). */
   static const int bmhdWords[] = { 0, 2, 4, 6, 12, 16, 18 };
   LONG pos, end, ckSize;
   int  i;

   if(len < 12)                        return(-1);
   if(!memcmp(buf, "FORM", 4))         return(0);
   if(host32(buf) != ID_FORM_VALUE)    return(-1);

   end = 8 + (LONG)host32(buf+4);
   if(end > len)                       return(-1);
   be32(buf);                          /* FORM          */
   be32(buf+4);                        /* FORM size     */
   be32(buf+8);                        /* ILBM subtype  */

   for(pos=12; pos+8 <= end; pos += 8 + ckSize + (ckSize & 1))
   {
      UBYTE *ck = buf + pos;

      ckSize = (LONG)host32(ck+4);
      if(ckSize < 0 || pos + 8 + ckSize > end) return(-1);
      be32(ck);                        /* chunk ID      */
      be32(ck+4);                      /* chunk size    */

      if(!memcmp(ck, "BMHD", 4) && ckSize >= 20)
      {
         for(i=0; i<(int)(sizeof(bmhdWords)/sizeof(bmhdWords[0])); i++)
            be16(ck + 8 + bmhdWords[i]);
      }
      else if(!memcmp(ck, "CAMG", 4) && ckSize >= 4)
      {
         be32(ck + 8);
      }
   }
   return(1);
}

static int fix_file(char *file)
{
   BPTR   fh;
   LONG   len;
   UBYTE *buf;
   int    ok = 0;

   if(!(fh = Open(file, MODE_OLDFILE))) return(0);
   if(Seek(fh, 0, OFFSET_END) >= 0 &&
      (len = Seek(fh, 0, OFFSET_BEGINNING)) > 0 &&
      (buf = (UBYTE *)malloc((size_t)len)) != NULL)
   {
      if(Read(fh, buf, len) == len)
      {
         switch(moglib_iff_fix_byteorder(buf, len))
         {
         case 0:
            ok = 1;
            break;
         case 1:
            ok = (Seek(fh, 0, OFFSET_BEGINNING) >= 0 &&
                  Write(fh, (CONST_STRPTR)buf, len) == len);
            break;
         }
      }
      free(buf);
   }
   Close(fh);
   return(ok);
}

int WriteIFF(struct Window *wind, struct Screen *scrn, char *file, int flag)
{
   if(!moglib_WriteIFF_hostorder(wind, scrn, file, flag))
      return(0);
   if(!fix_file(file))
   {
      fprintf(stderr, "WriteIFF: could not fix the byte order of %s\n",
              file);
      return(0);
   }
   return(1);
}
