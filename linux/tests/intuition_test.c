/* intuition.library on SDL2, run with SDL's dummy video driver: screens,
 * windows and layers, gadgets, requesters, menus, AutoRequest and the
 * event script. Input is fed in through the shim's internal input calls
 * (screen coordinates), as the SDL event loop would. */
#include <proto/all.h>
#include <SDL.h>
#include <unistd.h>
#include "shim_internal.h"

static int failures = 0, checks = 0;
/* Messages read from a port */
#define MAXMSG 16
static struct { ULONG class; UWORD code; APTR addr; WORD x, y; } got[MAXMSG];
static int ngot;

static void show_got(void)
{
   int i;
   for(i = 0; i < ngot; i++)
      printf("   message %d: class 0x%lx code 0x%x at %d,%d\n", i,
             (unsigned long)got[i].class, got[i].code, got[i].x, got[i].y);
}

#define CHECK(c) do { checks++; if(!(c)) { failures++; \
   printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); show_got(); } \
   } while(0)

static void collect(struct Window *w)
{
   struct IntuiMessage *m;
   ngot = 0;
   while((m = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL)
   {
      if(ngot < MAXMSG)
      {
         got[ngot].class = m->Class; got[ngot].code = m->Code;
         got[ngot].addr = m->IAddress;
         got[ngot].x = m->MouseX; got[ngot].y = m->MouseY;
         ngot++;
      }
      ReplyMsg(&m->ExecMessage);
   }
}

static struct ShimScreen *S;
static int pix(int x, int y) { return(shim_bm_get(&S->screen.BitMap, x, y)); }

static void click(int x, int y)
{
   shim_input_mouse(S, x, y, 0);
   shim_input_button(S, SHIM_LBUTTON, TRUE, x, y, IEQUALIFIER_LEFTBUTTON);
   shim_input_button(S, SHIM_LBUTTON, FALSE, x, y, 0);
}

static void key(UBYTE c, UWORD raw)
{
   shim_input_key(S, raw, c, 0);
   shim_input_key(S, raw | IECODE_UP_PREFIX, 0, 0);
}

/* ---- gadgets, requester and menus used below ---- */
static struct Gadget bool_g = {
   NULL, 10, 10, 20, 10, GADGHCOMP, GADGIMMEDIATE | RELVERIFY, BOOLGADGET,
   NULL, NULL, NULL, 0, NULL, 1, NULL };

static UBYTE strbuf[16] = "7", undo[16];
static struct StringInfo strinfo = { strbuf, undo, 0, 16 };
static struct Gadget str_g = {
   NULL, 10, 30, 80, 8, GADGHCOMP, RELVERIFY | LONGINT, STRGADGET,
   NULL, NULL, NULL, 0, &strinfo, 2, NULL };

static struct PropInfo propinfo = { AUTOKNOB | FREEHORIZ, 0, 0, 0x4000, 0 };
static struct Image knob;
static struct Gadget prop_g = {
   NULL, 10, 50, 100, 10, GADGHNONE, RELVERIFY | FOLLOWMOUSE, PROPGADGET,
   &knob, NULL, NULL, 0, &propinfo, 3, NULL };

static struct Gadget ok_g = {
   NULL, 5, 5, 30, 12, GADGHCOMP, RELVERIFY | ENDGADGET,
   BOOLGADGET | REQGADGET, NULL, NULL, NULL, 0, NULL, 4, NULL };
static struct Requester req;

static struct IntuiText t_open = { 0, 1, JAM2, 0, 0, NULL, (STRPTR)"Open", NULL };
static struct IntuiText t_quit = { 0, 1, JAM2, 0, 0, NULL, (STRPTR)"Quit", NULL };
static struct IntuiText t_lab  = { 0, 1, JAM2, 0, 0, NULL, (STRPTR)"Labels", NULL };
static struct MenuItem quit_i = { NULL, 0, 10, 80, 10,
   ITEMTEXT | ITEMENABLED | HIGHCOMP | COMMSEQ, 0, &t_quit, NULL, 'Q', NULL,
   MENUNULL };
static struct MenuItem open_i = { &quit_i, 0, 0, 80, 10,
   ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t_open, NULL, 0, NULL, MENUNULL };
static struct MenuItem lab_i = { NULL, 0, 0, 80, 10,
   ITEMTEXT | ITEMENABLED | HIGHCOMP | CHECKIT | MENUTOGGLE, 0, &t_lab, NULL,
   0, NULL, MENUNULL };
static struct Menu menu2 = { NULL, 70, 0, 60, 10, MENUENABLED,
   (STRPTR)"Display", &lab_i };
static struct Menu menu1 = { &menu2, 0, 0, 60, 10, MENUENABLED,
   (STRPTR)"Project", &open_i };

int main(void)
{
   struct Screen     sdata, *scr;
   struct NewWindow  nw;
   struct Window    *back, *win, *top;
   struct IntuiText  body = { 1, 0, JAM1, 0, 0, NULL, (STRPTR)"Sure?", NULL };
   struct IntuiText  yes  = { 1, 0, JAM1, 6, 3, NULL, (STRPTR)"Yes", NULL };
   struct IntuiText  no   = { 1, 0, JAM1, 6, 3, NULL, (STRPTR)"No", NULL };
   UWORD  pens[] = { 0, 14, 1, 15, 14, 1, 13, 0, 13, (UWORD)~0 };
   char   script[] = "/tmp/intuition_test_XXXXXX", dump[300];
   struct Remember *remember = NULL;
   int    fd, before, n;
   FILE  *fp;

   setenv("SDL_VIDEODRIVER", "dummy", 1);
   unsetenv("AMIGA_DISPLAY");
   unsetenv("AMIGA_WBSIZE");
   if((fd = mkstemp(script)) < 0 || !(fp = fdopen(fd, "w")))
   {
      printf("FAIL: cannot make a temp file\n");
      return(1);
   }
   snprintf(dump, sizeof(dump), "%s.ppm", script);
   fprintf(fp, "# answers the two AutoRequests\nidle\nkey return\n"
               "idle\nkey escape\ndump %s\n", dump);
   fclose(fp);
   setenv("AMIGA_EVENT_SCRIPT", script, 1);

   /* Workbench screen data, without a Workbench */
   memset(&sdata, 0, sizeof(sdata));
   CHECK(GetScreenData(&sdata, sizeof(sdata), WBENCHSCREEN, NULL));
   CHECK(sdata.Width == 640 && sdata.Height == 256);

   /* A public custom screen with pens */
   {
      struct NewScreen ns = { 0, 0, 640, 200, 4, 0, 1, HIRES, CUSTOMSCREEN,
                              NULL, NULL, NULL, NULL };
      scr = OpenScreenTags(&ns, SA_PubName, "TestScreen", SA_Pens, pens,
                           TAG_DONE);
      CHECK(scr != NULL);
      if(!scr) { printf("cannot open a screen: stopping\n"); return(1); }
      CHECK(OpenScreenTags(&ns, SA_PubName, "testscreen", TAG_DONE) == NULL);
      CHECK(LockPubScreen((CONST_STRPTR)"TestScreen") == scr);
   }
   S = (struct ShimScreen *)scr;
   CHECK(scr->Width == 640 && scr->Height == 200 && scr->BitMap.Depth == 4);
   CHECK(S->pens[SHIM_SHINEPEN] == 15 && S->pens[SHIM_FILLTEXTPEN] == 13);
   CHECK(scr->ViewPort.RasInfo->BitMap == &scr->BitMap);
   LoadRGB4(&scr->ViewPort, (UWORD[]){0x000, 0xFFF, 0xF00}, 3);
   CHECK(GetRGB4(scr->ViewPort.ColorMap, 2) == 0xF00);

   /* A backdrop window over the whole screen */
   memset(&nw, 0, sizeof(nw));
   nw.Width = 640; nw.Height = 200;
   nw.IDCMPFlags = MOUSEBUTTONS | MENUPICK | GADGETUP | GADGETDOWN |
                   REQSET | REQCLEAR | MOUSEMOVE | ACTIVEWINDOW;
   nw.Flags = BACKDROP | BORDERLESS | ACTIVATE;
   nw.Screen = scr;
   nw.Type = CUSTOMSCREEN;
   back = OpenWindow(&nw);
   CHECK(back != NULL && back->UserPort != NULL);
   SetRast(back->RPort, 0);
   collect(back);
   CHECK(ngot == 1 && got[0].class == ACTIVEWINDOW);

   /* A window at (100,50): drawing is offset and clipped to it */
   nw.LeftEdge = 100; nw.TopEdge = 50; nw.Width = 200; nw.Height = 100;
   nw.Flags = BORDERLESS | SMART_REFRESH;
   nw.FirstGadget = &bool_g;
   bool_g.NextGadget = &str_g;
   str_g.NextGadget = &prop_g;
   win = OpenWindow(&nw);
   CHECK(win != NULL);
   SetAPen(win->RPort, 3);
   RectFill(win->RPort, 0, 0, 0, 0);
   CHECK(pix(100, 50) == 3);
   RectFill(win->RPort, 190, 95, 400, 400);
   CHECK(pix(299, 149) == 3 && pix(300, 150) == 0);

   /* A third window on top: drawing underneath it is kept */
   nw.LeftEdge = 250; nw.TopEdge = 100; nw.Width = 100; nw.Height = 60;
   nw.FirstGadget = NULL;
   nw.IDCMPFlags = 0;
   top = OpenWindow(&nw);
   CHECK(top != NULL && top->UserPort == NULL);
   CHECK(pix(260, 110) == 0);
   SetAPen(win->RPort, 6);
   RectFill(win->RPort, 160, 60, 160, 60);              /* screen 260,110 */
   CHECK(pix(260, 110) == 0);                           /* hidden...      */
   CHECK(ReadPixel(win->RPort, 160, 60) == 6);          /* reads it back  */
   CHECK(ReadPixel(win->RPort, 200, 0) == -1);          /* outside window */
   {
      struct BitMap one;
      UBYTE plane[2][2] = {{0x80, 0}, {0x80, 0}};
      InitBitMap(&one, 2, 16, 1);
      one.Planes[0] = plane[0];
      one.Planes[1] = plane[1];
      BltBitMapRastPort(&one, 0, 0, win->RPort, 161, 60, 1, 1, 0xC0);
      CHECK(ReadPixel(win->RPort, 161, 60) == 3 && pix(261, 110) == 0);
      BltBitMapRastPort(&one, 0, 0, win->RPort, 199, 99, 4, 4, 0xC0);
      CHECK(ReadPixel(win->RPort, 199, 99) == 3 && pix(300, 150) == 0);
   }
   CloseWindow(top);
   CHECK(pix(260, 110) == 6);                           /* ...shown now   */
   CHECK(pix(261, 110) == 3);
   CHECK(pix(299, 149) == 3);

   /* Boolean gadget: GADGETDOWN, highlight while held, GADGETUP */
   ActivateWindow(win);
   collect(win);
   before = pix(110, 60);
   shim_input_mouse(S, 115, 65, 0);
   shim_input_button(S, SHIM_LBUTTON, TRUE, 115, 65, IEQUALIFIER_LEFTBUTTON);
   CHECK(pix(110, 60) == (before ^ 0xF));               /* GADGHCOMP */
   CHECK(bool_g.Flags & SELECTED);
   shim_input_button(S, SHIM_LBUTTON, FALSE, 115, 65, 0);
   CHECK(pix(110, 60) == before && !(bool_g.Flags & SELECTED));
   collect(win);
   CHECK(ngot == 2 && got[0].class == GADGETDOWN && got[0].addr == &bool_g &&
         got[1].class == GADGETUP && got[1].addr == &bool_g);
   CHECK(ngot == 2 && got[1].x == 15 && got[1].y == 15);
   /* released outside: no GADGETUP */
   shim_input_button(S, SHIM_LBUTTON, TRUE, 115, 65, IEQUALIFIER_LEFTBUTTON);
   shim_input_mouse(S, 180, 140, IEQUALIFIER_LEFTBUTTON);
   shim_input_button(S, SHIM_LBUTTON, FALSE, 180, 140, 0);
   collect(win);
   CHECK(ngot == 1 && got[0].class == GADGETDOWN);
   /* elsewhere: MOUSEBUTTONS */
   click(180, 140);
   collect(win);
   CHECK(ngot == 2 && got[0].class == MOUSEBUTTONS &&
         got[0].code == SELECTDOWN && got[1].code == SELECTUP);
   /* disabled: ignored */
   OffGadget(&bool_g, win, NULL);
   click(115, 65);
   collect(win);
   CHECK(ngot == 0);
   OnGadget(&bool_g, win, NULL);

   /* String gadget (LONGINT): edit, Return, GADGETUP, LongInt */
   click(150, 83);                                      /* after the "7" */
   CHECK(strinfo.BufferPos == 1);
   key('4', 0x05);
   key('x', 0x32);                                      /* not a digit */
   key('2', 0x02);
   key(8, 0x41);                                        /* backspace */
   key('1', 0x01);
   CHECK(strcmp((char *)strbuf, "741") == 0);
   key(13, 0x44);
   collect(win);
   CHECK(ngot == 1 && got[0].class == GADGETUP && got[0].addr == &str_g);
   CHECK(strinfo.LongInt == 741);
   /* ActivateGadget, Amiga-X clears, Amiga-Q undoes */
   CHECK(ActivateGadget(&str_g, win, NULL));
   shim_input_key(S, 0x32, 'x', IEQUALIFIER_RCOMMAND);
   CHECK(strbuf[0] == 0);
   shim_input_key(S, 0x10, 'q', IEQUALIFIER_RCOMMAND);
   CHECK(strcmp((char *)strbuf, "741") == 0);
   click(180, 140);                       /* clicking away: no GADGETUP */
   collect(win);
   CHECK(ngot == 2 && got[0].class == MOUSEBUTTONS);

   /* Proportional gadget: drag the knob right, FOLLOWMOUSE */
   shim_input_button(S, SHIM_LBUTTON, TRUE, 113, 105, IEQUALIFIER_LEFTBUTTON);
   shim_input_mouse(S, 160, 105, IEQUALIFIER_LEFTBUTTON);
   shim_input_mouse(S, 400, 105, IEQUALIFIER_LEFTBUTTON);
   shim_input_button(S, SHIM_LBUTTON, FALSE, 400, 105, 0);
   CHECK(propinfo.HorizPot == MAXPOT);
   collect(win);
   CHECK(ngot == 2 && got[0].class == MOUSEMOVE && got[0].addr == &prop_g &&
         got[1].class == GADGETUP);
   /* click in the container left of the knob: one page back */
   click(112, 105);
   CHECK(propinfo.HorizPot == MAXPOT - 0x4000);
   collect(win);

   /* Requester: REQSET, gadget, GADGETUP then REQCLEAR, pixels restored */
   ActivateWindow(back);
   SetAPen(back->RPort, 9);
   RectFill(back->RPort, 20, 20, 21, 21);
   collect(back);
   memset(&req, 0, sizeof(req));
   req.LeftEdge = 10; req.TopEdge = 10; req.Width = 60; req.Height = 30;
   req.ReqGadget = &ok_g;
   req.BackFill = 2;
   CHECK(Request(&req, back));
   CHECK(req.ReqLayer != NULL && req.ReqLayer->rp != NULL);
   CHECK(pix(20, 20) == 2);
   click(500, 150);                                   /* outside: ignored */
   click(20, 20);
   CHECK(pix(20, 20) == 9 && req.ReqLayer == NULL && !back->FirstRequest);
   collect(back);
   CHECK(ngot == 3 && got[0].class == REQSET && got[1].class == GADGETUP &&
         got[1].addr == &ok_g && got[2].class == REQCLEAR);

   /* Menus */
   CHECK(SetMenuStrip(back, &menu1));
   CHECK(ItemAddress(&menu1, FULLMENUNUM(0, 1, NOSUB)) == &quit_i);
   CHECK(ItemAddress(&menu1, MENUNULL) == NULL);
   before = pix(300, 100);
   shim_input_mouse(S, 10, 5, 0);
   shim_input_button(S, SHIM_RBUTTON, TRUE, 10, 5, IEQUALIFIER_RBUTTON);
   CHECK(shim_menu_active());
   shim_input_mouse(S, 20, 25, IEQUALIFIER_RBUTTON);      /* "Quit" */
   shim_input_button(S, SHIM_RBUTTON, FALSE, 20, 25, 0);
   CHECK(!shim_menu_active());
   CHECK(pix(20, 20) == 9);                                /* restored */
   collect(back);
   CHECK(ngot == 1 && got[0].class == MENUPICK &&
         got[0].code == FULLMENUNUM(0, 1, NOSUB));
   CHECK(quit_i.NextSelect == MENUNULL);
   /* CHECKIT + MENUTOGGLE in the second menu */
   shim_input_button(S, SHIM_RBUTTON, TRUE, 80, 5, IEQUALIFIER_RBUTTON);
   shim_input_mouse(S, 90, 14, IEQUALIFIER_RBUTTON);
   shim_input_button(S, SHIM_RBUTTON, FALSE, 90, 14, 0);
   collect(back);
   CHECK(ngot == 1 && got[0].code == FULLMENUNUM(1, 0, NOSUB));
   CHECK(lab_i.Flags & CHECKED);
   /* released off the menus: MENUNULL; disabled item: MENUNULL */
   shim_input_button(S, SHIM_RBUTTON, TRUE, 10, 5, IEQUALIFIER_RBUTTON);
   shim_input_button(S, SHIM_RBUTTON, FALSE, 400, 150, 0);
   OffMenu(back, FULLMENUNUM(0, 1, NOSUB));
   shim_input_button(S, SHIM_RBUTTON, TRUE, 10, 5, IEQUALIFIER_RBUTTON);
   shim_input_button(S, SHIM_RBUTTON, FALSE, 20, 25, 0);
   collect(back);
   CHECK(ngot == 2 && got[0].code == MENUNULL && got[1].code == MENUNULL);
   /* Amiga-key shortcut */
   shim_input_key(S, 0x10, 'q', IEQUALIFIER_RCOMMAND);
   collect(back);
   CHECK(ngot == 0);                                  /* still disabled */
   OnMenu(back, FULLMENUNUM(0, 1, NOSUB));
   shim_input_key(S, 0x10, 'q', IEQUALIFIER_RCOMMAND);
   collect(back);
   CHECK(ngot == 1 && got[0].class == MENUPICK &&
         got[0].code == FULLMENUNUM(0, 1, NOSUB));
   CHECK(pix(300, 100) == before);
   ClearMenuStrip(back);

   /* AutoRequest, answered by the event script (Return, then Escape) */
   CHECK(AutoRequest(back, &body, &yes, &no, 0, 0, 200, 60) == TRUE);
   CHECK(AutoRequest(back, &body, &yes, &no, 0, 0, 200, 60) == FALSE);
   /* the script's dump runs when the program next waits or polls */
   for(n = 0; n < 200 && access(dump, F_OK) != 0; n++)
   {
      collect(back);
      usleep(10000);
   }
   {
      char head[32] = "";
      FILE *d = fopen(dump, "rb");
      n = d ? (int)fread(head, 1, 15, d) : 0;
      if(d) fclose(d);
      CHECK(n == 15 && strncmp(head, "P6\n640 200\n255\n", 15) == 0);
   }
   unlink(dump);
   unlink(script);

   /* Remember */
   CHECK(AllocRemember(&remember, 100, MEMF_CLEAR) != NULL);
   CHECK(AllocRemember(&remember, 50, 0) != NULL);
   CHECK(remember && remember->RememberSize == 50);
   FreeRemember(&remember, TRUE);
   CHECK(remember == NULL);

   /* OpenWindowTags: inner size, flags from tags, public screens */
   {
      struct Window *tw = OpenWindowTags(NULL, WA_CustomScreen, (uintptr_t)scr,
                                         WA_Left, 20, WA_Top, 30,
                                         WA_InnerWidth, 100, WA_InnerHeight, 40,
                                         WA_DragBar, TRUE,
                                         WA_Title, (uintptr_t)"Tags",
                                         WA_IDCMP, CLOSEWINDOW, TAG_DONE);
      CHECK(tw != NULL);
      if(tw)
      {
         CHECK(tw->WScreen == scr && tw->LeftEdge == 20 && tw->TopEdge == 30);
         CHECK(tw->Width == 108 && tw->Height == 53 && tw->BorderTop == 11);
         CHECK((tw->Flags & WINDOWDRAG) && tw->UserPort != NULL);
         CHECK(tw->GZZWidth == 100 && tw->GZZHeight == 40);
         CloseWindow(tw);
      }
      tw = OpenWindowTags(NULL, WA_PubScreenName, (uintptr_t)"TestScreen",
                          WA_Borderless, TRUE, WA_Width, 50, WA_Height, 20,
                          TAG_DONE);
      CHECK(tw != NULL && tw->WScreen == scr && tw->BorderTop == 0 &&
            tw->UserPort == NULL);
      if(tw) CloseWindow(tw);
      CHECK(OpenWindowTags(NULL, WA_PubScreenName, (uintptr_t)"NoSuch",
                           TAG_DONE) == NULL);
   }

   /* Through SDL: events pushed on SDL's queue reach Window->UserPort as
    * IntuiMessages when the program waits on it (WaitPort -> pump), and
    * what was drawn is presented as the wait starts. */
   {
      struct Window *ew = OpenWindowTags(NULL, WA_CustomScreen, (uintptr_t)scr,
            WA_Left, 300, WA_Top, 20, WA_Width, 120, WA_Height, 60,
            WA_Activate, TRUE,
            WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_VANILLAKEY,
            TAG_DONE);
      SDL_Event e;
      int i, vanilla = 0, rawup = 0, f1 = 0, f1up = 0, close = 0;
      CHECK(ew != NULL);
      if(ew)
      {
         memset(&e, 0, sizeof(e));
         e.type = SDL_KEYDOWN;
         e.key.keysym.scancode = SDL_SCANCODE_A; e.key.keysym.sym = SDLK_a;
         SDL_PushEvent(&e);
         memset(&e, 0, sizeof(e));
         e.type = SDL_TEXTINPUT; strcpy(e.text.text, "a");
         SDL_PushEvent(&e);
         memset(&e, 0, sizeof(e));
         e.type = SDL_KEYUP;
         e.key.keysym.scancode = SDL_SCANCODE_A; e.key.keysym.sym = SDLK_a;
         SDL_PushEvent(&e);
         e.type = SDL_KEYDOWN;
         e.key.keysym.scancode = SDL_SCANCODE_F1; e.key.keysym.sym = SDLK_F1;
         SDL_PushEvent(&e);
         e.type = SDL_KEYUP;
         SDL_PushEvent(&e);
         SetAPen(ew->RPort, 5);
         RectFill(ew->RPort, 10, 15, 20, 25);
         CHECK(shim_gfx_dirty != 0);
         CHECK(WaitPort(ew->UserPort) != NULL);
         CHECK(shim_gfx_dirty == 0);                  /* presented */
         shim_display_pump(0);
         collect(ew);
         for(i = 0; i < ngot; i++)
         {
            if(got[i].class == IDCMP_VANILLAKEY && got[i].code == 'a') vanilla++;
            if(got[i].class == IDCMP_RAWKEY && got[i].code == 0xA0) rawup++;
            if(got[i].class == IDCMP_RAWKEY && got[i].code == 0x50) f1++;
            if(got[i].class == IDCMP_RAWKEY && got[i].code == 0xD0) f1up++;
         }
         CHECK(vanilla == 1 && rawup == 1 && f1 == 1 && f1up == 1);
         CHECK(ngot == 4);

         /* SDL_QUIT: CLOSEWINDOW goes to a window that takes it, even
          * when the active one does not */
         if(!(win->IDCMPFlags & CLOSEWINDOW))
         {
            ActivateWindow(win);
            collect(win);
            memset(&e, 0, sizeof(e));
            e.type = SDL_QUIT;
            SDL_PushEvent(&e);
            WaitPort(ew->UserPort);
            collect(ew);
            for(i = 0; i < ngot; i++)
               if(got[i].class == IDCMP_CLOSEWINDOW) close++;
            CHECK(close == 1);
         }
         CloseWindow(ew);
      }
   }

   /* Closing: a screen with windows stays open */
   CHECK(CloseScreen(scr) == FALSE);
   CloseWindow(win);
   CloseWindow(back);
   CHECK(CloseScreen(scr) == TRUE);

   /* A screen bigger than the desktop opens in a window that fits it,
    * same shape; the screen itself keeps its size */
   {
      struct NewScreen nb = {0, 0, 2048, 1536, 2, 0, 1, HIRES | LACE,
                             CUSTOMSCREEN, NULL, (UBYTE *)"BigScreen",
                             NULL, NULL};
      struct Screen *sb;
      SDL_Rect r;
      CHECK((sb = OpenScreen(&nb)) != NULL);
      if(sb && SDL_GetDisplayUsableBounds(0, &r) == 0)
      {
         Uint32 id;
         int    ww = 0, wh = 0;
         for(id = 1; id < 256; id++)
         {
            SDL_Window *w = SDL_GetWindowFromID(id);
            if(w && !strcmp(SDL_GetWindowTitle(w), "BigScreen"))
               SDL_GetWindowSize(w, &ww, &wh);
         }
         CHECK(ww > 0 && ww <= r.w && wh <= r.h);
         CHECK(ww * 1536 / 2048 - wh <= 1 && wh - ww * 1536 / 2048 <= 1);
         CHECK(sb->Width == 2048 && sb->Height == 1536);
      }
      if(sb) CloseScreen(sb);
   }

   /* WBenchToFront/WBenchToBack move the Workbench screen (CPK's control
    * window lives there) in front of or behind a custom screen */
   {
      struct NewScreen nsw = {0, 0, 320, 200, 2, 0, 1, 0, CUSTOMSCREEN,
                              NULL, (UBYTE *)"OverWB", NULL, NULL};
      struct Window *ww = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0,
                                         WA_Width, 100, WA_Height, 50,
                                         TAG_DONE);
      struct Screen *cs = OpenScreen(&nsw);
      CHECK(ww != NULL && cs != NULL);
      if(ww && cs)
      {
         struct ShimScreen *wb = shim_window_of(ww)->layer.screen;
         CHECK(&shim_front_screen()->screen == cs);
         CHECK(WBenchToFront() && shim_front_screen() == wb);
         CHECK(WBenchToBack() && &shim_front_screen()->screen == cs);
      }
      if(cs) CloseScreen(cs);
      if(ww) CloseWindow(ww);
   }

   /* A program-chosen scale (shim_display_set_scale) sizes the window,
    * unless AMIGA_SCALE is set */
   if(!getenv("AMIGA_SCALE"))
   {
      struct NewScreen ns2 = {0, 0, 400, 300, 2, 0, 1, HIRES | LACE,
                              CUSTOMSCREEN, NULL, (UBYTE *)"ScaledScreen",
                              NULL, NULL};
      struct Screen *s2;
      shim_display_set_scale(2);
      CHECK((s2 = OpenScreen(&ns2)) != NULL);
      shim_display_set_scale(1);
      if(s2)
      {
         Uint32 id;
         int    ww = 0, wh = 0;
         for(id = 1; id < 256; id++)
         {
            SDL_Window *w = SDL_GetWindowFromID(id);
            if(w && !strcmp(SDL_GetWindowTitle(w), "ScaledScreen"))
               SDL_GetWindowSize(w, &ww, &wh);
         }
         CHECK(ww == 800 && wh == 600);
         CHECK(s2->Width == 400 && s2->Height == 300);
         /* ...and gives it fine lines, which a window opened over them
          * and closed again puts back */
         if(!getenv("AMIGA_FINE"))
         {
            struct ShimFine *f = shim_fine_of(&s2->BitMap);
            struct Window   *a, *b;
            CHECK(f != NULL && f->fx == 2 && f->fy == 2 && f->width == 1);
            a = OpenWindowTags(NULL, WA_CustomScreen, (uintptr_t)s2,
                               WA_Left, 0, WA_Top, 20, WA_Width, 400,
                               WA_Height, 200, WA_Borderless, TRUE, TAG_DONE);
            CHECK(a != NULL);
            if(f && a)
            {
               size_t npix = (size_t)f->w * 2 * f->h * 2;
               size_t ncell = (size_t)f->w * f->h;
               UBYTE *pix = malloc(npix), *cell = malloc(ncell);
               SetAPen(a->RPort, 1);
               Move(a->RPort, 10, 10);          /* screen (10,30)-(110,80) */
               Draw(a->RPort, 110, 60);
               CHECK(f->cell[30 * f->w + 10] && f->cell[55 * f->w + 60]);
               CHECK(f->pix[61 * f->w * 2 + 21] == 1);
               CHECK(f->pix[111 * f->w * 2 + 121] == 1);
               if(pix && cell)
               {
                  memcpy(pix, f->pix, npix);
                  memcpy(cell, f->cell, ncell);
                  b = OpenWindowTags(NULL, WA_CustomScreen, (uintptr_t)s2,
                                     WA_Left, 50, WA_Top, 40, WA_Width, 100,
                                     WA_Height, 60, WA_Title, (uintptr_t)"B",
                                     TAG_DONE);
                  CHECK(b != NULL);
                  CHECK(!f->cell[55 * f->w + 60]);
                  if(b) CloseWindow(b);
                  CHECK(!memcmp(cell, f->cell, ncell));
                  CHECK(!memcmp(pix, f->pix, npix));
               }
               free(pix);
               free(cell);
            }
            if(a) CloseWindow(a);
         }
         CloseScreen(s2);
      }
   }

   /* 6-plane HAM and Extra-Halfbrite screens, as the display shows them */
   {
      static const UWORD modes[2] = {HAM, EXTRA_HALFBRITE};
      int m, i;
      for(m = 0; m < 2; m++)
      {
         struct NewScreen ns6 = {0, 0, 320, 200, 6, 0, 1, 0, CUSTOMSCREEN,
                                 NULL, NULL, NULL, NULL};
         struct Screen *s6;
         unsigned char px[64 * 3];
         char  path[] = "/tmp/intuition_test_XXXXXX";
         int   fd, ok = 0;
         FILE *fp;

         ns6.ViewModes = modes[m];
         CHECK((s6 = OpenScreen(&ns6)) != NULL);
         if(!s6) continue;
         SetRGB4(&s6->ViewPort, 0, 0, 0, 0);
         SetRGB4(&s6->ViewPort, 1, 15, 0, 0);
         SetRGB4(&s6->ViewPort, 2, 4, 8, 12);
         SetRast(&s6->RastPort, 0);
         if(modes[m] == HAM)
         {  /* x: 1 red | blue 9 | green 5 | 2 | red 3 */
            static const int pens[5] = {1, 0x10 | 9, 0x30 | 5, 2, 0x20 | 3};
            for(i = 0; i < 5; i++)
            {
               SetAPen(&s6->RastPort, pens[i]);
               WritePixel(&s6->RastPort, i, 50);
            }
         }
         else
         {  /* x: 1 red | 33 half red | 34 half of 2 */
            SetAPen(&s6->RastPort, 1);  WritePixel(&s6->RastPort, 0, 50);
            SetAPen(&s6->RastPort, 33); WritePixel(&s6->RastPort, 1, 50);
            SetAPen(&s6->RastPort, 34); WritePixel(&s6->RastPort, 2, 50);
         }
         if((fd = mkstemp(path)) >= 0)
         {
            close(fd);
            if(shim_display_dump(path) && (fp = fopen(path, "rb")) != NULL)
            {
               int w, h, max;
               if(fscanf(fp, "P6 %d %d %d", &w, &h, &max) == 3 && fgetc(fp) &&
                  w == 320 && h == 200 &&
                  fseek(fp, (long)(50 * 320) * 3, SEEK_CUR) == 0 &&
                  fread(px, 3, 5, fp) == 5)
                  ok = 1;
               fclose(fp);
            }
            unlink(path);
         }
         CHECK(ok);
#define RGB(k, r, g, b) (px[3*(k)] == (r) && px[3*(k)+1] == (g) && px[3*(k)+2] == (b))
         if(ok && modes[m] == HAM)
         {
            CHECK(RGB(0, 0xFF, 0, 0));          /* register 1        */
            CHECK(RGB(1, 0xFF, 0, 0x99));       /* blue := 9         */
            CHECK(RGB(2, 0xFF, 0x55, 0x99));    /* green := 5        */
            CHECK(RGB(3, 0x44, 0x88, 0xCC));    /* register 2        */
            CHECK(RGB(4, 0x33, 0x88, 0xCC));    /* red := 3          */
         }
         else if(ok)
         {
            CHECK(RGB(0, 0xFF, 0, 0));
            CHECK(RGB(1, 0x77, 0, 0));          /* 15 -> 7           */
            CHECK(RGB(2, 0x22, 0x44, 0x66));    /* 4,8,12 -> 2,4,6   */
         }
#undef RGB
         CloseScreen(s6);
      }
   }

   printf("intuition_test: %d checks, %d failed\n", checks, failures);
   return(failures != 0);
}
