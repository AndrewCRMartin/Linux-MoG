/* movewords(): C version of amiga/src/routines/movewords.a (68000 assembler, from
 * ILBM2C, Fish disk 173, public domain, Tim Kemp).
 *
 * The assembler copies WordsPerPlane 16-bit words from `in` to `out`
 * (move.w in a dbra loop, with swap to handle counts above 65535).
 * MoG uses it to copy planar image data (UWORD arrays written out by
 * ILBM2C) into AllocRaster() planes. A plane is a run of bytes with the
 * leftmost pixel in bit 7 of the first byte, which on the 68000 is the
 * high byte of each word. So each word is stored high byte first here,
 * whatever the host byte order (a plain memcpy would swap the two
 * 8-pixel halves of every word on x86): SDL_SwapBE16. */
#include <string.h>
#include <SDL_endian.h>
#include <exec/types.h>
#include "mylib:AmigaSupp.h"

int movewords(UWORD *in, unsigned char *out, ULONG WordsPerPlane)
{
   ULONG i;
   for(i = 0; i < WordsPerPlane; i++)
   {
      Uint16 w = SDL_SwapBE16(in[i]);
      memcpy(out + 2 * i, &w, 2);
   }
   return(0);
}
