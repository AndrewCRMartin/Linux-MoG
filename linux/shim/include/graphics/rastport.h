/* Shim <graphics/rastport.h>: drawing context. */
#ifndef GRAPHICS_RASTPORT_H
#define GRAPHICS_RASTPORT_H
#include <graphics/gfx.h>
#include <graphics/text.h>

/* Draw modes for SetDrMd() and IntuiText/Border DrawMode */
#define JAM1        0
#define JAM2        1
#define COMPLEMENT  2
#define INVERSVID   4

struct Layer;           /* opaque */
struct TmpRas;
struct AreaInfo;
struct GelsInfo;

struct RastPort {
   struct Layer    *Layer;
   struct BitMap   *BitMap;     /* MoG reads rp->BitMap for BltBitMap */
   UWORD           *AreaPtrn;
   struct TmpRas   *TmpRas;
   struct AreaInfo *AreaInfo;
   struct GelsInfo *GelsInfo;
   UBYTE            Mask;
   BYTE             FgPen;      /* set by SetAPen() */
   BYTE             BgPen;      /* set by SetBPen() */
   BYTE             AOlPen;
   BYTE             DrawMode;   /* set by SetDrMd() */
   BYTE             AreaPtSz;
   BYTE             linpatcnt;
   BYTE             dummy;
   UWORD            Flags;
   UWORD            LinePtrn;
   WORD             cp_x, cp_y; /* pen position, set by Move()/Draw() */
   UBYTE            minterms[8];
   WORD             PenWidth;
   WORD             PenHeight;
   struct TextFont *Font;
   UBYTE            AlgoStyle;
   UBYTE            TxFlags;
   UWORD            TxHeight;
   UWORD            TxWidth;
   UWORD            TxBaseline;
   WORD             TxSpacing;
   APTR            *RP_User;
   ULONG            longreserved[2];
   UWORD            wordreserved[7];
   UBYTE            reserved[8];
};
#endif /* GRAPHICS_RASTPORT_H */
