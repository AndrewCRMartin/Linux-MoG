/****************************************************************************

   Program:    MoG
   File:       Gadgets.c
   
   Version:    V1.0
   Date:       06.03.91
   Function:   Gadget structures
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
*****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   V1.0  25.09.91
   First full working version

****************************************************************************/
#include "includes.h"
#include "mog.h"
#include "protos.h"

extern struct TextAttr TOPAZ80;

SHORT SpinBorderVectors1[] = {
   0,0,
   26,0,
   26,26,
   0,26,
   0,0
};
struct Border SpinBorder1 = {
   -1,-1,   /* XY origin relative to container TopLeft */
   3,0,JAM1,   /* front pen, back pen and drawmode */
   5,   /* number of XY vectors */
   SpinBorderVectors1,   /* pointer to XY vectors */
   NULL   /* next border in list */
};

/* To put the borders back in change the gadget border line to:
   (APTR)&SpinBorder1,
*/

struct Gadget ReduceGadget = {
   NULL,   /* next gadget */
   49,254,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget MagnifyGadget = {
   &ReduceGadget,   /* next gadget */
   15,254,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget ZTrans2Gadget = {
   &MagnifyGadget,   /* next gadget */
   49,210,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget ZTrans1Gadget = {
   &ZTrans2Gadget,   /* next gadget */
   15,210,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget YTrans2Gadget = {
   &ZTrans1Gadget,   /* next gadget */
   49,176,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget YTrans1Gadget = {
   &YTrans2Gadget,   /* next gadget */
   15,176,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget XTrans2Gadget = {
   &YTrans1Gadget,   /* next gadget */
   49,142,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget XTrans1Gadget = {
   &XTrans2Gadget,   /* next gadget */
   15,142,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget ZRot2Gadget = {
   &XTrans1Gadget,   /* next gadget */
   49,97,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget ZRot1Gadget = {
   &ZRot2Gadget,   /* next gadget */
   15,97,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget YRot2Gadget = {
   &ZRot1Gadget,   /* next gadget */
   49,63,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget YRot1Gadget = {
   &YRot2Gadget,   /* next gadget */
   15,63,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};

struct Gadget XRot2Gadget = {
   &YRot1Gadget,   /* next gadget */
   49,29,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};


struct Gadget XRot1Gadget = {
   &XRot2Gadget,   /* next gadget */
   15,29,   /* origin XY of hit box relative to window TopLeft */
   25,25,   /* hit box width and height */
   GADGHNONE,   /* gadget flags */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags */
   BOOLGADGET,   /* gadget type flags */
   NULL,   /* gadget border or image to be rendered */
   NULL,   /* alternate imagery for selection */
   NULL,   /* first IntuiText structure */
   NULL,   /* gadget mutual-exclude long word */
   NULL,   /* SpecialInfo structure */
   NULL,   /* user-definable data */
   NULL   /* pointer to user-definable data */
};


/***************************************************************************/
/*>HandleGadget(APTR object)
   -------------------------
   Handles rotation, translation and scaling gadgets in the control window.
*/
HandleGadget(APTR object)
{
   if (object == (APTR)&XRot1Gadget)    { DoXRot1(object);   return(0); }
   if (object == (APTR)&XRot2Gadget)    { DoXRot2(object);   return(0); }
   if (object == (APTR)&YRot1Gadget)    { DoYRot1(object);   return(0); }
   if (object == (APTR)&YRot2Gadget)    { DoYRot2(object);   return(0); }
   if (object == (APTR)&ZRot1Gadget)    { DoZRot1(object);   return(0); }
   if (object == (APTR)&ZRot2Gadget)    { DoZRot2(object);   return(0); }
   if (object == (APTR)&XTrans1Gadget)  { DoXTrans1(object); return(0); }
   if (object == (APTR)&XTrans2Gadget)  { DoXTrans2(object); return(0); }
   if (object == (APTR)&YTrans1Gadget)  { DoYTrans1(object); return(0); }
   if (object == (APTR)&YTrans2Gadget)  { DoYTrans2(object); return(0); }
   if (object == (APTR)&ZTrans1Gadget)  { DoZTrans1(object); return(0); }
   if (object == (APTR)&ZTrans2Gadget)  { DoZTrans2(object); return(0); }
   if (object == (APTR)&MagnifyGadget)  { DoMagnify(object); return(0); }
   if (object == (APTR)&ReduceGadget)   { DoReduce(object);  return(0); }

   return(0);
}   
