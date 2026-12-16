/* Double buffering: a 64-bit-safe port of amiga/src/routines/DBuff.c V1.3
 * (A. C. R. Martin, SciTech Software, 1991-92).
 *
 * The original logic is kept step for step. The one functional change:
 * the original declares InitDBuff() with an implicit int return type and
 * ends with return((int)rport2), which truncates the pointer on LP64.
 * Here it returns struct RastPort *, matching the corrected declaration
 * in linux/shim/mylib/mylib:AmigaSupp.h.
 *
 * Mechanism: a second BitMap is allocated; SetView1()/SetView2() point
 * the screen's RasInfo at the shown or hidden bitmap, and SwapView()
 * rebuilds the display (MakeScreen + MrgCop). The SDL2 backend gives
 * those graphics calls their meaning. */
#include <proto/all.h>
#include <exec/memory.h>
#include "mylib:AmigaSupp.h"

static struct RasInfo *DB_rinfo = NULL;   /* Intuition-supplied rasinfo  */
static struct BitMap  *DB_bmap1 = NULL,   /* Intuition-supplied bitmap   */
                      *DB_bmap2 = NULL;   /* second bitmap               */
static struct View    *DB_view  = NULL;   /* Intuition View              */

struct RastPort *InitDBuff(struct GfxBase *GfxBase, struct Screen *screen,
                           int depth, struct Window *window)
{
   struct RastPort *rport1 = NULL,        /* Intuition-supplied rastport */
                   *rport2 = NULL;        /* new rastport                */
   struct ViewPort *vport  = NULL;
   int              j,
                    problem = 0;

   /* Bitmap, rastport, viewport, view and rasinfo supplied by Intuition */
   rport1   = window->RPort;
   DB_bmap1 = rport1->BitMap;
   vport    = &(screen->ViewPort);
   DB_view  = GfxBase->ActiView;
   DB_rinfo = vport->RasInfo;

   /* Allocate the second bitmap and its bitplanes */
   if(!(DB_bmap2 = (struct BitMap *)AllocMem(sizeof(struct BitMap),
                                             MEMF_PUBLIC|MEMF_CLEAR)))
   {
      printf("alloc bitmap failed\n");
      problem = 1;
      goto EXITING;
   }
   InitBitMap(DB_bmap2, depth, screen->Width, screen->Height);
   for(j=0; j<depth; j++)
   {
      if(!(DB_bmap2->Planes[j] = AllocRaster(screen->Width,
                                             screen->Height)))
      {
         printf("alloc raster failed\n");
         problem = 1;
         goto EXITING;
      }
   }

   /* A rastport for the new bitmap, to simplify drawing */
   if(!(rport2 = (struct RastPort *)AllocMem(sizeof(struct RastPort),
                                             MEMF_PUBLIC)))
   {
      printf("alloc rastport failed\n");
      problem = 1;
      goto EXITING;
   }
   InitRastPort(rport2);
   rport2->BitMap = DB_bmap2;
   SetRast(rport2, 0);

   /* Swap views back and forth to get the MakeScreen() out of the way */
   SetView2();
   MakeScreen(screen);
   MrgCop(DB_view);
   SetView1();
   MrgCop(DB_view);

EXITING:
   if(problem)
   {
      FreeDBuff(screen, depth, rport2);
      rport2 = NULL;
   }
   return(rport2);
}

int SetView1(void)
{
   if(DB_rinfo) DB_rinfo->BitMap = DB_bmap1;
   return(0);
}

int SetView2(void)
{
   if(DB_rinfo) DB_rinfo->BitMap = DB_bmap2;
   return(0);
}

int SwapView(struct Screen *scrn)
{
   MakeScreen(scrn);
   MrgCop(DB_view);
   return(0);
}

int FreeDBuff(struct Screen *screen, int depth, struct RastPort *rport2)
{
   int j;

   SetView1();
   MrgCop(DB_view);
   if(rport2) FreeMem(rport2, sizeof(struct RastPort));
   if(DB_bmap2)
   {
      for(j=0; j<depth; j++)
      {
         if(DB_bmap2->Planes[j])
            FreeRaster(DB_bmap2->Planes[j], screen->Width, screen->Height);
      }
      FreeMem(DB_bmap2, sizeof(struct BitMap));
      DB_bmap2 = NULL;
   }
   return(0);
}
