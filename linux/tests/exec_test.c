/* Tests for the POSIX exec.library in linux/shim/src/shim_exec.c. */
#include <pthread.h>
#include <proto/all.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include "shim_backend.h"

static int failures = 0, checks = 0;

#define CHECK(cond, ...)                                      \
   do { checks++; if(!(cond)) { failures++;                   \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);  \
        fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } \
   } while(0)

/* ---------------------------------------------------------------- */
static void test_libraries(void)
{
   struct Library *i1, *i2, *g;
   struct GfxBase *gfx;

   i1 = OpenLibrary("intuition.library", 29);
   CHECK(i1 != NULL, "intuition.library v29");
   if(!i1) return;
   CHECK(i1->lib_Version == 40, "version %u", i1->lib_Version);
   CHECK(i1->lib_Node.ln_Type == NT_LIBRARY, "ln_Type");
   CHECK(!strcmp(i1->lib_Node.ln_Name, "intuition.library"), "ln_Name");
   i2 = OpenLibrary("LIBS:intuition.library", 36);
   CHECK(i2 == i1, "one shared base per library");
   CHECK(i1->lib_OpenCnt == 2, "OpenCnt %u", i1->lib_OpenCnt);
   CloseLibrary(i2);
   CHECK(i1->lib_OpenCnt == 1, "OpenCnt after close %u", i1->lib_OpenCnt);
   CHECK(((struct IntuitionBase *)i1)->LibNode.lib_Version >= 36,
         "MoG's OS 2.0 test passes");
   CloseLibrary(i1);

   /* A too-new version is faked; unknown libraries give NULL */
   i2 = OpenLibrary("intuition.library", 41);
   CHECK(i2 == i1 && i2->lib_Version == 41, "v41 faked");
   CloseLibrary(i2);
   i2 = OpenLibrary("LIBS:asl.library", 36);
   CHECK(i2 != NULL && i2 != i1, "asl.library provided");
   if(i2) CloseLibrary(i2);
   CHECK(OpenLibrary("diskfont.library", 0) == NULL, "diskfont.library not provided");
   CHECK(OpenLibrary("nonesuch.library", 0) == NULL, "unknown library");
   CHECK(OpenLibrary(NULL, 0) == NULL, "no name, no library");

   g = OpenLibrary("graphics.library", 29);
   gfx = (struct GfxBase *)g;
   CHECK(g && gfx->ActiView != NULL, "GfxBase->ActiView");
   CHECK(g && (gfx->DisplayFlags & (PAL|NTSC)) == PAL, "PAL by default");
   CloseLibrary(g);
}

/* ---------------------------------------------------------------- */
static void test_memory(void)
{
   UBYTE *p;
   int    i, zero = 1;

   CHECK(AllocMem(0, MEMF_ANY) == NULL, "AllocMem(0) is NULL");
   p = AllocMem(1000, MEMF_CHIP | MEMF_CLEAR);
   CHECK(p != NULL, "AllocMem");
   if(!p) return;
   for(i = 0; i < 1000; i++) if(p[i]) zero = 0;
   CHECK(zero, "MEMF_CLEAR zeroes");
   CHECK(((uintptr_t)p & 15) == 0, "16-byte aligned");
   memset(p, 0xAA, 1000);                 /* the whole block is usable */
   FreeMem(p, 1000);
   FreeMem(NULL, 0);                      /* ignored */

   p = AllocVec(33, MEMF_ANY);
   CHECK(p != NULL, "AllocVec");
   memset(p, 1, 33);
   FreeVec(p);
   CHECK(AvailMem(MEMF_ANY) > 0, "AvailMem");
}

/* ---------------------------------------------------------------- */
static const char *order(struct List *l, char *buf)
{
   struct Node *n;
   buf[0] = '\0';
   for(n = l->lh_Head; n->ln_Succ; n = n->ln_Succ) strcat(buf, n->ln_Name);
   return(buf);
}

static void test_lists(void)
{
   struct List l;
   struct Node a, b, c, d, e;
   char        buf[16];

   memset(&a, 0, sizeof(a)); a.ln_Name = "a";
   b = a; b.ln_Name = "b"; c = a; c.ln_Name = "c";
   d = a; d.ln_Name = "d"; e = a; e.ln_Name = "e";

   NewList(&l);
   CHECK(IsListEmpty(&l), "new list is empty");
   CHECK(RemHead(&l) == NULL && RemTail(&l) == NULL, "empty Rem* NULL");
   AddTail(&l, &a); AddTail(&l, &b); AddHead(&l, &c);
   CHECK(!strcmp(order(&l, buf), "cab"), "order %s", buf);
   CHECK(FindName(&l, "b") == &b && FindName(&l, "z") == NULL, "FindName");
   CHECK(RemHead(&l) == &c && RemTail(&l) == &b, "RemHead/RemTail");
   Remove(&a);
   CHECK(IsListEmpty(&l), "empty again");

   a.ln_Pri = 0; b.ln_Pri = 5; c.ln_Pri = -3; d.ln_Pri = 5; e.ln_Pri = 0;
   Enqueue(&l, &a); Enqueue(&l, &b); Enqueue(&l, &c);
   Enqueue(&l, &d); Enqueue(&l, &e);
   CHECK(!strcmp(order(&l, buf), "bdaec"), "Enqueue order %s", buf);
}

/* ---------------------------------------------------------------- */
static void test_signals(void)
{
   struct Task *t = FindTask(NULL);
   BYTE s1, s2;

   CHECK(t && FindTask(NULL) == t, "FindTask(NULL) is stable");
   CHECK(t && t->tc_Node.ln_Name && FindTask(t->tc_Node.ln_Name) == t,
         "FindTask(name)");
   s1 = AllocSignal(-1);
   s2 = AllocSignal(-1);
   CHECK(s1 == 31 && s2 == 30, "AllocSignal gives %d, %d", s1, s2);
   CHECK(AllocSignal(31) == -1, "a taken signal cannot be allocated");
   CHECK(AllocSignal(12) == -1, "system signals are reserved");

   Signal(t, 1UL << s1);
   CHECK(SetSignal(0, 0) & (1UL << s1), "signal pending");
   CHECK(Wait((1UL << s1) | (1UL << s2)) == (1UL << s1), "Wait returns it");
   CHECK(!(SetSignal(0, 0) & (1UL << s1)), "Wait cleared it");
   SetSignal(1UL << s2, 1UL << s2);
   CHECK(Wait(1UL << s2) == (1UL << s2), "SetSignal sets");
   CHECK(Wait(0) == 0, "Wait(0) returns at once");
   FreeSignal(s1);
   FreeSignal(s2);
   CHECK(AllocSignal(-1) == 31, "freed signal reused");
   FreeSignal(31);
}

/* ---------------------------------------------------------------- */
/* Two threads exchange messages through ports.                      */
#define NMSG 200
struct TestMsg { struct Message msg; int n; };

static struct MsgPort *server_port;
static int client_replies = 0, client_badtype = 0;

static void *client(void *arg)
{
   struct MsgPort *reply = CreateMsgPort();
   struct TestMsg  msgs[NMSG];
   int i;
   (void)arg;
   for(i = 0; i < NMSG; i++)
   {
      memset(&msgs[i], 0, sizeof(msgs[i]));
      msgs[i].msg.mn_ReplyPort = reply;
      msgs[i].msg.mn_Length    = sizeof(msgs[i]);
      msgs[i].n = i;
      PutMsg(server_port, &msgs[i].msg);
   }
   while(client_replies < NMSG)
   {
      struct Message *m;
      WaitPort(reply);
      while((m = GetMsg(reply)) != NULL)
      {
         if(m->mn_Node.ln_Type != NT_REPLYMSG) client_badtype++;
         client_replies++;
      }
   }
   DeleteMsgPort(reply);
   return(NULL);
}

static void test_ports(void)
{
   pthread_t th;
   int got = 0, inorder = 1, badtype = 0;
   struct Message lone;

   server_port = CreateMsgPort();
   CHECK(server_port && server_port->mp_SigTask == FindTask(NULL),
         "CreateMsgPort");
   if(!server_port) return;
   CHECK(GetMsg(server_port) == NULL, "empty port");

   pthread_create(&th, NULL, client, NULL);
   while(got < NMSG)
   {
      struct TestMsg *m;
      Wait(1UL << server_port->mp_SigBit);
      while((m = (struct TestMsg *)GetMsg(server_port)) != NULL)
      {
         if(m->n != got) inorder = 0;
         if(m->msg.mn_Node.ln_Type != NT_MESSAGE) badtype++;
         got++;
         ReplyMsg(&m->msg);
      }
   }
   pthread_join(th, NULL);
   CHECK(got == NMSG && inorder, "server got %d messages in order", got);
   CHECK(!badtype && !client_badtype, "node types");
   CHECK(client_replies == NMSG, "client got %d replies", client_replies);

   memset(&lone, 0, sizeof(lone));
   ReplyMsg(&lone);
   CHECK(lone.mn_Node.ln_Type == NT_FREEMSG, "reply without a port");
   DeleteMsgPort(server_port);
}

/* ---------------------------------------------------------------- */
/* The backend wait hook: Wait() calls it until a message arrives.   */
static struct MsgPort *hook_port;
static struct Message  hook_msg;
static int             hook_calls = 0;

static void test_hook(void)
{
   hook_calls++;
   if(hook_calls == 3) PutMsg(hook_port, &hook_msg);    /* "an event" */
}

static void test_wait_hook(void)
{
   hook_port = CreateMsgPort();
   memset(&hook_msg, 0, sizeof(hook_msg));
   shim_exec_set_wait_hook(test_hook, NULL);
   Wait(1UL << hook_port->mp_SigBit);
   shim_exec_set_wait_hook(NULL, NULL);
   CHECK(hook_calls == 3, "hook called %d times", hook_calls);
   CHECK(GetMsg(hook_port) == &hook_msg, "hook's message arrived");
   DeleteMsgPort(hook_port);
}

int main(void)
{
   test_libraries();
   test_memory();
   test_lists();
   test_signals();
   test_ports();
   test_wait_hook();
   printf("exec_test: %d checks, %d failed\n", checks, failures);
   return(failures != 0);
}
