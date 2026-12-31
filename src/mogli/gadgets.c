/************************************************************************/
/**

   Program:    MoGLi
   \file       gadgets.c

   \version    V1.0.1
   \date       31.12.26
   \brief      Gadget structures

   \copyright  (c) Prof. Andrew C. R. Martin, 1991
   \author     Prof. Andrew C. R. Martin
   \par
               abYinformatics, Ltd.
   \par
               andrew@bioinf.org.uk
               andrew@abyinformatics.com

**************************************************************************

   This program is not in the public domain. It may only be copied
   according to the conditions laid out in the accompanying COPYING.DOC
   or LICENCE files.

   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified.

   The code may not be sold commercially or included as part of a
   commercial product except as described in the COPYING.DOC or LICENCE
   files.

**************************************************************************

   Description:
   ============
   Gadget structures.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    25.09.91 First full working version
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include "includes.h"
#include "mog.h"
#include "protos.h"

/************************************************************************/
/* Globals
*/
extern struct TextAttr TOPAZ80;

struct Gadget ReduceGadget = {
   NULL,   /* next gadget                                              */
   49,254,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget MagnifyGadget = {
   &ReduceGadget,   /* next gadget                                     */
   15,254,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget ZTrans2Gadget = {
   &MagnifyGadget,   /* next gadget                                    */
   49,210,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget ZTrans1Gadget = {
   &ZTrans2Gadget,   /* next gadget                                    */
   15,210,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget YTrans2Gadget = {
   &ZTrans1Gadget,   /* next gadget                                    */
   49,176,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget YTrans1Gadget = {
   &YTrans2Gadget,   /* next gadget                                    */
   15,176,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget XTrans2Gadget = {
   &YTrans1Gadget,   /* next gadget                                    */
   49,142,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget XTrans1Gadget = {
   &XTrans2Gadget,   /* next gadget                                    */
   15,142,   /* origin XY of hit box relative to window TopLeft        */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget ZRot2Gadget = {
   &XTrans1Gadget,   /* next gadget                                    */
   49,97,   /* origin XY of hit box relative to window TopLeft         */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget ZRot1Gadget = {
   &ZRot2Gadget,   /* next gadget                                      */
   15,97,   /* origin XY of hit box relative to window TopLeft         */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget YRot2Gadget = {
   &ZRot1Gadget,   /* next gadget                                      */
   49,63,   /* origin XY of hit box relative to window TopLeft         */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget YRot1Gadget = {
   &YRot2Gadget,   /* next gadget                                      */
   15,63,   /* origin XY of hit box relative to window TopLeft         */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};

struct Gadget XRot2Gadget = {
   &YRot1Gadget,   /* next gadget                                      */
   49,29,   /* origin XY of hit box relative to window TopLeft         */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


struct Gadget XRot1Gadget = {
   &XRot2Gadget,   /* next gadget                                      */
   15,29,   /* origin XY of hit box relative to window TopLeft         */
   25,25,   /* hit box width and height                                */
   GADGHNONE,   /* gadget flags                                        */
   GADGIMMEDIATE|RELVERIFY,   /* activation flags                      */
   BOOLGADGET,   /* gadget type flags                                  */
   NULL,   /* gadget border or image to be rendered                    */
   NULL,   /* alternate imagery for selection                          */
   NULL,   /* first IntuiText structure                                */
   NULL,   /* gadget mutual-exclude long word                          */
   NULL,   /* SpecialInfo structure                                    */
   NULL,   /* user-definable data                                      */
   NULL   /* pointer to user-definable data                            */
};


/************************************************************************/
/*>int HandleGadget(APTR object)
   -----------------------------
*//**

   \param[in]     object   The gadget pressed
   \return                 Always 0

   Handles rotation, translation and scaling gadgets in the control
   window.

-  25.09.91 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HandleGadget(APTR object)
{
   if (object == (APTR)&XRot1Gadget)
   {
      DoXRot1(object);
      return(0);
   }
   if (object == (APTR)&XRot2Gadget)
   {
      DoXRot2(object);
      return(0);
   }
   if (object == (APTR)&YRot1Gadget)
   {
      DoYRot1(object);
      return(0);
   }
   if (object == (APTR)&YRot2Gadget)
   {
      DoYRot2(object);
      return(0);
   }
   if (object == (APTR)&ZRot1Gadget)
   {
      DoZRot1(object);
      return(0);
   }
   if (object == (APTR)&ZRot2Gadget)
   {
      DoZRot2(object);
      return(0);
   }
   if (object == (APTR)&XTrans1Gadget)
   {
      DoXTrans1(object);
      return(0);
   }
   if (object == (APTR)&XTrans2Gadget)
   {
      DoXTrans2(object);
      return(0);
   }
   if (object == (APTR)&YTrans1Gadget)
   {
      DoYTrans1(object);
      return(0);
   }
   if (object == (APTR)&YTrans2Gadget)
   {
      DoYTrans2(object);
      return(0);
   }
   if (object == (APTR)&ZTrans1Gadget)
   {
      DoZTrans1(object);
      return(0);
   }
   if (object == (APTR)&ZTrans2Gadget)
   {
      DoZTrans2(object);
      return(0);
   }
   if (object == (APTR)&MagnifyGadget)
   {
      DoMagnify(object);
      return(0);
   }
   if (object == (APTR)&ReduceGadget)
   {
      DoReduce(object);
      return(0);
   }

   return(0);
}
