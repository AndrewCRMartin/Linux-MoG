/************************************************************************/
/**

   Program:    MoGLi
   \file       AmigaSupp.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Prototypes for the Amiga support routines

   \copyright  (c) Prof. Andrew C. R. Martin, 2026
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
   Prototypes for the Amiga support library's routines (borders,
   message windows, requesters, pointers, double buffering, fonts,
   menus); on Linux the GTK layer (mog_gtk.h) does most of them.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    09.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional
                      #includes; InitDBuff() returns its RastPort
                      By: CLAUDE

*************************************************************************/

#ifndef _AMIGASUPP_H
#define _AMIGASUPP_H

#include <exec/types.h>
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>
#include "font.h"

int WBBorder(struct RastPort *rp,
             int x,
             int y,
             int xsize,
             int ysize)
;
int WBDBorder(struct RastPort *rp,
              int x,
              int y,
              int xsize,
              int ysize)
;
int DBorder3D(struct RastPort *rp,
              int x,
              int y,
              int xsize,
              int ysize,
              int tlpen,
              int brpen)
;
int Border3D(struct RastPort *rp,
             int x,
             int y,
             int xsize,
             int ysize,
             int tlpen,
             int brpen)
;
int CreateMessageWindow(struct Screen   *scrn,
                        char            *title,
                        char            *portname,
                        int             left,
                        int             top,
                        int             width,
                        int             height)
;
int RemoveMessageWindow(void)
;
int WriteMessage(char *text)
;
int WriteMessageNR(char *text)
;
int CreateKeyboardWindow(struct Screen   *scrn,
                         char            *title,
                         char            *portname,
                         int             left,
                         int             top,
                         int             width,
                         int             height)
;
int RemoveKeyboardWindow(void)
;
int ReadKybd(char  *prompt,
             char  *text,
             int   maxchar)
;
int OnBoolGadget(struct Gadget    *gadg,
                 struct Window    *wind,
                 struct Requester *req)
;
int WaitPointer(struct Window *window)
;
int ClickPointerOld(struct Window *window)
;
int ClearPointerV2(struct Window *window)
;
int OnePointer(struct Window *window)
;
int TwoPointer(struct Window *window)
;
int ThreePointer(struct Window *window)
;
int FourPointer(struct Window *window)
;
int ClickPointer(struct Window *wind)
;
int SafeRectFill(struct RastPort *rastport,
                 int             x1,
                 int             y1,
                 int             x2,
                 int             y2)
;
int STSAutoRequest(struct Window    *wind,
                   struct IntuiText *itext,
                   struct IntuiText *oktext,
                   struct IntuiText *canceltext,
                   ULONG            posflags,
                   ULONG            negflags,
                   int              xsize,
                   int              ysize)
;
int CreateIText(struct IntuiText  *str,
                SHORT             left,
                SHORT             top,
                UBYTE             *mesg)
;
int ReqMessage(struct Window *wind,
               char          *string,
               int           flag)
;
int ReqMessage2(struct Window *wind,
                char          *string1,
                char          *string2,
                int           flag)
;
int ReqMessage3(struct Window *wind,
                char          *string1,
                char          *string2,
                char          *string3,
                int           flag)
;
int ReqMessage4(struct Window *wind,
                char          *string1,
                char          *string2,
                char          *string3,
                char          *string4,
                int           flag)
;
int CheckExt(struct Window *wind,
             char          *string,
             char          *ext)
;
APTR WaitForReq(struct Window *Wind)
;
int ClearWindow(struct Window *wind)
;
/* It returns the second RastPort (as an int on the Amiga, which would
   lose half of the pointer on a 64-bit machine)
*/
struct RastPort *InitDBuff(struct GfxBase *GfxBase,
                           struct Screen  *screen,
                           int            depth,
                           struct Window  *window)
;
int SetView1(void)
;
int SetView2(void)
;
int SwapView(struct Screen *scrn)
;
int FreeDBuff(struct Screen    *screen,
              int              depth,
              struct RastPort  *rport2)
;
int disptype(struct GfxBase *gbase,
             USHORT         *pal,
             USHORT         *GenLock)
;
int SetUpFont(struct RastPort *RPort,
              char *fontname,
              int size);
struct TextFont *infontlist(LOADEDFONT *fontlist,
                            char *name,
                            int size);
char *CorrectPSCase(char *font);
int Check(struct MenuItem *item)
;
int Uncheck(struct MenuItem *item)
;
int Select(struct Gadget *item)
;
int Unselect(struct Gadget *item)
;
int GetAFile(struct Library *AslBase,
             struct Window  *Wind,
             struct Screen  *Scr,
             char           *prompt,
             char           *fname,
             char           *fdir,
             char           *fbuff)
;
int HandleMenu(USHORT firstcode,
               struct Menu *Menu1);
int Make3D(APTR parent,
           int  requester,
           int  usepens,
           int  tlpen,
           int  brpen)
;
int movewords(UWORD *in, unsigned char *out, ULONG WordsPerPlane);
int ClipDraw(struct RastPort *rp, SHORT x0, SHORT y0, SHORT x1, SHORT y1,
             SHORT left, SHORT up, SHORT right, SHORT down);


#endif