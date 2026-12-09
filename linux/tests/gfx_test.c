/* graphics.library on planar bitmaps: drawing, text, blits, colours. */
#include <proto/all.h>
#include <graphics/gfxmacros.h>
#include "shim_internal.h"

static int failures = 0, checks = 0;
#define CHECK(c) do { checks++; if(!(c)) { failures++; \
   printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while(0)

static int count_pen(struct BitMap *bm, int pen, int x0, int y0, int x1,
                     int y1)
{
   int x, y, n = 0;
   for(y = y0; y <= y1; y++)
      for(x = x0; x <= x1; x++)
         if(shim_bm_get(bm, x, y) == pen) n++;
   return(n);
}

int main(void)
{
   struct BitMap   bm, src;
   struct RastPort rp;
   struct ColorMap cm;
   UWORD  table[32], pal[4] = {0x000, 0xF00, 0x0F0, 0x00F};
   int    i;

   /* InitBitMap / AllocRaster: rows padded to whole 16-bit words */
   InitBitMap(&bm, 4, 70, 40);
   CHECK(bm.BytesPerRow == 10 && bm.Rows == 40 && bm.Depth == 4);
   for(i = 0; i < 4; i++) CHECK((bm.Planes[i] = AllocRaster(70, 40)) != NULL);

   InitRastPort(&rp);
   rp.BitMap = &bm;
   CHECK(rp.Mask == 0xFF && rp.DrawMode == JAM2);

   /* SetRast fills every plane according to the pen */
   SetRast(&rp, 5);
   CHECK(count_pen(&bm, 5, 0, 0, 79, 39) == 80 * 40);
   SetRast(&rp, 0);

   /* RectFill is inclusive and clipped to the bitmap */
   SetAPen(&rp, 9);
   RectFill(&rp, 2, 3, 5, 4);
   CHECK(count_pen(&bm, 9, 0, 0, 79, 39) == 4 * 2);
   CHECK(shim_bm_get(&bm, 2, 3) == 9 && shim_bm_get(&bm, 5, 4) == 9);
   RectFill(&rp, 75, 35, 200, 200);
   CHECK(count_pen(&bm, 9, 75, 35, 79, 39) == 25);

   /* Move/Draw: inclusive line, pen position follows */
   SetRast(&rp, 0);
   SetAPen(&rp, 3);
   Move(&rp, 0, 10);
   Draw(&rp, 9, 10);
   CHECK(count_pen(&bm, 3, 0, 10, 79, 10) == 10);
   CHECK(rp.cp_x == 9 && rp.cp_y == 10);
   Draw(&rp, 9, 19);
   CHECK(count_pen(&bm, 3, 9, 10, 9, 19) == 10);

   /* COMPLEMENT inverts the planes in Mask; twice restores */
   SetDrMd(&rp, COMPLEMENT);
   RectFill(&rp, 0, 10, 3, 10);
   CHECK(shim_bm_get(&bm, 0, 10) == (3 ^ 0xF));
   RectFill(&rp, 0, 10, 3, 10);
   CHECK(shim_bm_get(&bm, 0, 10) == 3);
   rp.Mask = 0x01;
   RectFill(&rp, 0, 10, 0, 10);
   CHECK(shim_bm_get(&bm, 0, 10) == 2);
   rp.Mask = 0xFF;

   /* Mask also limits pen writes */
   SetDrMd(&rp, JAM1);
   rp.Mask = 0x04;
   SetAPen(&rp, 0xF);
   RectFill(&rp, 30, 30, 30, 30);
   CHECK(shim_bm_get(&bm, 30, 30) == 4);
   rp.Mask = 0xFF;

   /* Text: JAM1 leaves the background, JAM2 fills it, glyphs are 8 wide */
   SetRast(&rp, 0);
   SetAPen(&rp, 2);
   SetBPen(&rp, 1);
   SetDrMd(&rp, JAM1);
   Move(&rp, 0, 6);                             /* baseline 6: top row 0 */
   Text(&rp, "A", 1);
   CHECK(rp.cp_x == 8);
   CHECK(count_pen(&bm, 2, 0, 0, 7, 7) > 6);
   CHECK(count_pen(&bm, 1, 0, 0, 7, 7) == 0);
   CHECK(count_pen(&bm, 2, 0, 8, 79, 39) == 0);  /* nothing below row 7 */
   SetDrMd(&rp, JAM2);
   Move(&rp, 8, 6);
   Text(&rp, " ", 1);
   CHECK(count_pen(&bm, 1, 8, 0, 15, 7) == 64);
   CHECK(shim_font_glyph(' ')[3] == 0 && shim_font_glyph('I')[3] != 0);

   /* BltBitMap minterms: copy, inverted copy, xor, clear; plane mask */
   InitBitMap(&src, 4, 16, 2);
   for(i = 0; i < 4; i++) src.Planes[i] = AllocRaster(16, 2);
   for(i = 0; i < 4; i++) memset(src.Planes[i], 0, 4);
   shim_bm_put(&src, 0, 0, 0xA, 0xFF);
   shim_bm_put(&src, 1, 0, 0x5, 0xFF);
   SetRast(&rp, 0);
   CHECK(BltBitMap(&src, 0, 0, &bm, 20, 20, 2, 1, 0xC0, 0xFF, NULL) == 4);
   CHECK(shim_bm_get(&bm, 20, 20) == 0xA && shim_bm_get(&bm, 21, 20) == 0x5);
   BltBitMap(&src, 0, 0, &bm, 20, 20, 2, 1, 0x60, 0xFF, NULL);      /* xor */
   CHECK(shim_bm_get(&bm, 20, 20) == 0 && shim_bm_get(&bm, 21, 20) == 0);
   BltBitMap(&src, 0, 0, &bm, 20, 20, 1, 1, 0x30, 0xFF, NULL);  /* not src */
   CHECK(shim_bm_get(&bm, 20, 20) == 0x5);
   BltBitMap(&src, 0, 0, &bm, 20, 20, 1, 1, 0xC0, 0x03, NULL);  /* planes */
   CHECK(shim_bm_get(&bm, 20, 20) == 0x6);
   BltBitMap(&src, 0, 0, &bm, 20, 20, 1, 1, 0x00, 0xFF, NULL);  /* clear */
   CHECK(shim_bm_get(&bm, 20, 20) == 0);
   /* overlapping blit within one bitmap */
   SetRast(&rp, 0);
   SetAPen(&rp, 7);
   RectFill(&rp, 0, 0, 3, 0);
   BltBitMap(&bm, 0, 0, &bm, 2, 0, 4, 1, 0xC0, 0xFF, NULL);
   CHECK(count_pen(&bm, 7, 0, 0, 79, 0) == 6);
   /* clipped at the destination edge */
   CHECK(BltBitMap(&src, 0, 0, &bm, 78, 39, 16, 2, 0xC0, 0xFF, NULL) == 4);

   /* Colours */
   memset(table, 0, sizeof(table));
   memset(&cm, 0, sizeof(cm));
   cm.Count = 32;
   cm.ColorTable = table;
   {
      struct ViewPort vp;
      memset(&vp, 0, sizeof(vp));
      vp.ColorMap = &cm;
      SetRGB4(&vp, 3, 1, 2, 3);
      CHECK(GetRGB4(&cm, 3) == 0x123);
      SetRGB4(&vp, 4, 0x1F, 0, 0);                  /* 4 bits per gun */
      CHECK(GetRGB4(&cm, 4) == 0xF00);
      LoadRGB4(&vp, pal, 4);
      CHECK(GetRGB4(&cm, 1) == 0xF00 && GetRGB4(&cm, 3) == 0x00F);
      CHECK(GetRGB4(&cm, 40) == (ULONG)-1);

      /* 8 bits per gun with LowColorBits (V39 layout) */
      {
         UWORD low[32];
         ULONG rgb[6], load[] = { (2UL << 16) | 5,
                                  0x12345678, 0x9ABCDEF0, 0x00000000,
                                  0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 0 };
         memset(low, 0, sizeof(low));
         cm.LowColorBits = low;
         cm.Type = COLORMAP_TYPE_V39;
         SetRGB32(&vp, 7, 0xABFFFFFF, 0x01000000, 0xFE000000);
         CHECK(GetRGB4(&cm, 7) == 0xA0F);                 /* high nibbles */
         CHECK(shim_cm_rgb24(&cm, 7) == 0xAB01FE);
         GetRGB32(&cm, 7, 1, rgb);
         CHECK(rgb[0] == 0xABABABAB && rgb[1] == 0x01010101 &&
               rgb[2] == 0xFEFEFEFE);
         SetRGB4(&vp, 8, 15, 0, 7);                   /* nibbles doubled */
         CHECK(shim_cm_rgb24(&cm, 8) == 0xFF0077);
         LoadRGB32(&vp, load);
         CHECK(shim_cm_rgb24(&cm, 5) == 0x129A00);
         CHECK(shim_cm_rgb24(&cm, 6) == 0xFF807F);
         GetRGB32(&cm, 5, 2, rgb);
         CHECK(rgb[3] == 0xFFFFFFFF && rgb[4] == 0x80808080);
         SetRGB32(&vp, 99, 0, 0, 0);                  /* out of range: no-op */
         cm.LowColorBits = NULL;
         CHECK(shim_cm_rgb24(&cm, 8) == 0xFF0077);    /* 12-bit fallback */
      }
   }

   /* WritePixel / ReadPixel */
   SetRast(&rp, 0);
   SetDrMd(&rp, JAM1);
   SetAPen(&rp, 6);
   CHECK(WritePixel(&rp, 12, 7) == 0 && ReadPixel(&rp, 12, 7) == 6);
   CHECK(WritePixel(&rp, 80, 7) == -1 && ReadPixel(&rp, 80, 7) == -1);
   CHECK(WritePixel(&rp, -1, 0) == -1 && ReadPixel(&rp, 0, 40) == -1);
   SetDrMd(&rp, COMPLEMENT);
   WritePixel(&rp, 12, 7);
   CHECK(ReadPixel(&rp, 12, 7) == (6 ^ 0xF));
   SetDrMd(&rp, JAM1);

   /* BltBitMapRastPort: minterm and Mask */
   SetRast(&rp, 0);
   BltBitMapRastPort(&src, 0, 0, &rp, 40, 5, 2, 1, 0xC0);
   CHECK(ReadPixel(&rp, 40, 5) == 0xA && ReadPixel(&rp, 41, 5) == 0x5);
   rp.Mask = 0x3;
   BltBitMapRastPort(&src, 0, 0, &rp, 40, 5, 2, 1, 0x30);    /* not src */
   CHECK(ReadPixel(&rp, 40, 5) == 0x9 && ReadPixel(&rp, 41, 5) == 0x6);
   rp.Mask = 0xFF;
   BltBitMapRastPort(&src, 0, 0, &rp, 79, 39, 16, 2, 0xC0);   /* clipped */
   CHECK(ReadPixel(&rp, 79, 39) == 0xA);

   /* Area fills: AreaCircle/AreaMove/AreaDraw collect, AreaEnd fills */
   {
      struct AreaInfo ai;
      struct TmpRas   tr;
      UWORD  abuf[50];                    /* 5 bytes per vector: 20 */
      UBYTE  tbuf[16];

      SetRast(&rp, 0);
      SetDrMd(&rp, JAM1);
      InitArea(&ai, abuf, 20);
      rp.AreaInfo = &ai;
      SetAPen(&rp, 3);
      CHECK(AreaCircle(&rp, 20, 20, 5) == 0 && ai.Count == 2);
      CHECK(AreaEnd(&rp) == -1 && ai.Count == 0);     /* no TmpRas */
      CHECK(count_pen(&bm, 3, 0, 0, 79, 39) == 0);
      CHECK(InitTmpRas(&tr, tbuf, sizeof(tbuf)) == &tr);
      rp.TmpRas = &tr;

      AreaCircle(&rp, 20, 20, 5);
      CHECK(AreaEnd(&rp) == 0 && ai.Count == 0);
      CHECK(count_pen(&bm, 3, 0, 0, 79, 39) == 89);   /* rows of 1..11 */
      CHECK(ReadPixel(&rp, 20, 20) == 3 && ReadPixel(&rp, 25, 20) == 3 &&
            ReadPixel(&rp, 26, 20) == 0 && ReadPixel(&rp, 20, 15) == 3 &&
            ReadPixel(&rp, 20, 14) == 0 && ReadPixel(&rp, 24, 24) == 0);

      SetRast(&rp, 0);                    /* two circles, even-odd: a ring */
      AreaCircle(&rp, 20, 20, 8);
      AreaCircle(&rp, 20, 20, 3);
      AreaEnd(&rp);
      CHECK(ReadPixel(&rp, 20, 20) == 0 && ReadPixel(&rp, 26, 20) == 3);

      SetRast(&rp, 0);                    /* a square, boundary included */
      CHECK(AreaMove(&rp, 40, 5) == 0);
      AreaDraw(&rp, 50, 5);
      AreaDraw(&rp, 50, 15);
      AreaDraw(&rp, 40, 15);
      AreaEnd(&rp);
      CHECK(count_pen(&bm, 3, 0, 0, 79, 39) == 11 * 11);

      SetRast(&rp, 0);                    /* a triangle, clipped */
      AreaMove(&rp, 70, 30);
      AreaDraw(&rp, 90, 30);
      AreaDraw(&rp, 70, 50);
      AreaEnd(&rp);
      CHECK(ReadPixel(&rp, 75, 35) == 3 && ReadPixel(&rp, 69, 35) == 0);

      for(i = 0; i < 20; i++) AreaDraw(&rp, i, 0);   /* the table is full */
      CHECK(AreaDraw(&rp, 1, 1) == -1 && AreaEllipse(&rp, 1, 1, 1, 1) == -1);
      rp.TmpRas = NULL;
      AreaEnd(&rp);
      CHECK(ai.Count == 0);
      rp.AreaInfo = NULL;
      CHECK(AreaMove(&rp, 1, 1) == -1 && AreaEnd(&rp) == -1);
   }

   /* Fine lines: Draw() also draws a thin line, 3 times finer, through
    * the pixel centres; other writes show the pixels plain again */
   {
      struct ShimFine *f;
      int X, Y, n;
      SetRast(&rp, 0);
      SetDrMd(&rp, JAM1);
      CHECK((f = shim_fine_attach(&bm, 3, 3, 1)) != NULL);
      CHECK(shim_fine_of(&bm) == f && f->w == 80 && f->h == 40);
#define FINE(X, Y) f->pix[(size_t)(Y) * f->w * 3 + (X)]
      SetAPen(&rp, 3);
      Move(&rp, 0, 0);
      Draw(&rp, 4, 0);
      CHECK(count_pen(&bm, 3, 0, 0, 79, 39) == 5);      /* as before */
      for(i = 0, n = 0; i < 5; i++) n += f->cell[i];
      CHECK(n == 5 && f->cell[5] == 0 && f->cell[80] == 0);
      for(X = 0, n = 0; X < 15; X++)
         for(Y = 0; Y < 3; Y++)
            if(FINE(X, Y) == 3) n++;
      CHECK(n == 13 && FINE(1, 1) == 3 && FINE(13, 1) == 3);
      CHECK(FINE(0, 1) == 0 && FINE(1, 0) == 0 && FINE(1, 2) == 0);

      RectFill(&rp, 2, 0, 2, 0);                       /* plain again */
      CHECK(f->cell[2] == 0 && f->cell[1] == 1 && f->cell[3] == 1);

      /* COMPLEMENT twice leaves both pictures as they were */
      SetDrMd(&rp, COMPLEMENT);
      Move(&rp, 10, 10);
      Draw(&rp, 20, 14);
      CHECK(count_pen(&bm, 0xF, 10, 10, 20, 14) == 11);
      CHECK(FINE(31, 31) == 0xF && FINE(61, 43) == 0xF);
      Move(&rp, 10, 10);
      Draw(&rp, 20, 14);
      CHECK(count_pen(&bm, 0, 10, 10, 20, 14) == 11 * 5);
      for(Y = 30, n = 0; Y < 45; Y++)
         for(X = 30; X < 63; X++)
            if(FINE(X, Y)) n++;
      CHECK(n == 0);
      SetDrMd(&rp, JAM2);

      /* A blit and SetRast show the pixels plain */
      CHECK(f->cell[10 * 80 + 10] == 1);
      BltBitMap(&src, 0, 0, &bm, 10, 10, 1, 1, 0xC0, 0xFF, NULL);
      CHECK(f->cell[10 * 80 + 10] == 0 && f->cell[14 * 80 + 20] == 1);
      SetRast(&rp, 0);
      for(i = 0, n = 0; i < 80 * 40; i++) n += f->cell[i];
      CHECK(n == 0);
#undef FINE
      shim_fine_detach(&bm);
      CHECK(shim_fine_of(&bm) == NULL);
      Move(&rp, 0, 0);
      Draw(&rp, 4, 0);                        /* the usual line again */
      CHECK(count_pen(&bm, 3, 0, 0, 79, 39) == 5);
   }

   /* TextLength: the fixed font */
   CHECK(TextLength(&rp, "abc", 3) == 3 * SHIM_FONT_W);

   for(i = 0; i < 4; i++) { FreeRaster(bm.Planes[i], 70, 40);
                            FreeRaster(src.Planes[i], 16, 2); }
   printf("gfx_test: %d checks, %d failed\n", checks, failures);
   return(failures != 0);
}
