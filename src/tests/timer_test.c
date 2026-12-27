/* timer.device and dos Delay(): waits measured with CLOCK_MONOTONIC,
 * the system time, asynchronous requests, their order and AbortIO. */
#include <stdio.h>
#include <time.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/timer.h>

static int failures = 0, checks = 0;
#define CHECK(c) do { checks++; if(!(c)) { failures++; \
   printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while(0)

static long now_ms(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return((long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static void after(struct timerequest *tr, ULONG secs, ULONG micro)
{
   tr->tr_node.io_Command = TR_ADDREQUEST;
   tr->tr_time.tv_secs    = secs;
   tr->tr_time.tv_micro   = micro;
}

int main(void)
{
   struct MsgPort     *port;
   struct timerequest *tr, *tr2, *tw;
   struct IORequest    bad;
   struct timeval      a, b, c;
   struct EClockVal    e;
   struct timespec     ts;
   long   t;

   /* Delay(): ticks of 1/50 s */
   t = now_ms();
   Delay(5);
   t = now_ms() - t;
   CHECK(t >= 99 && t < 1000);

   CHECK(OpenDevice((CONST_STRPTR)"serial.device", 0, &bad, 0) ==
         IOERR_OPENFAIL && bad.io_Device == NULL);

   CHECK((port = CreateMsgPort()) != NULL);
   tr  = CreateIORequest(port, sizeof(*tr));
   tr2 = CreateIORequest(port, sizeof(*tr2));
   tw  = CreateIORequest(port, sizeof(*tw));
   CHECK(tr && tr2 && tw);
   if(!port || !tr || !tr2 || !tw) return(1);
   CHECK(OpenDevice((CONST_STRPTR)TIMERNAME, 99, &tr->tr_node, 0) ==
         IOERR_OPENFAIL);
   CHECK(OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ, &tr->tr_node, 0)
         == 0);
   CHECK(OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ, &tr2->tr_node, 0)
         == 0);
   CHECK(OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_WAITUNTIL, &tw->tr_node,
                    0) == 0);
   TimerBase = tr->tr_node.io_Device;
   CHECK(TimerBase != NULL && TimerBase->dd_Library.lib_OpenCnt == 3);

   /* The system time is CLOCK_MONOTONIC */
   GetSysTime(&a);
   clock_gettime(CLOCK_MONOTONIC, &ts);
   t = ((long)ts.tv_sec - (long)a.tv_secs) * 1000 +
       ((long)ts.tv_nsec / 1000 - (long)a.tv_micro) / 1000;
   CHECK(t >= 0 && t < 50 && a.tv_micro < 1000000);
   tr->tr_node.io_Command = TR_GETSYSTIME;
   CHECK(DoIO(&tr->tr_node) == 0);
   CHECK(CmpTime(&tr->tr_time, &a) <= 0);       /* not earlier than a */

   /* DoIO waits in the caller */
   after(tr, 0, 150000);
   t = now_ms();
   CHECK(DoIO(&tr->tr_node) == 0);
   t = now_ms() - t;
   CHECK(t >= 149 && t < 1000);
   CHECK(CheckIO(&tr->tr_node) == &tr->tr_node && IsMsgPortEmpty(port));

   /* SendIO: replied to the port when due */
   after(tr, 0, 100000);
   t = now_ms();
   SendIO(&tr->tr_node);
   CHECK(CheckIO(&tr->tr_node) == NULL);
   CHECK(WaitIO(&tr->tr_node) == 0);
   t = now_ms() - t;
   CHECK(t >= 99 && t < 1000);
   CHECK(CheckIO(&tr->tr_node) == &tr->tr_node && IsMsgPortEmpty(port));

   /* ...in order of due time, not of sending */
   after(tr, 0, 300000);
   after(tr2, 0, 50000);
   SendIO(&tr->tr_node);
   SendIO(&tr2->tr_node);
   WaitPort(port);
   CHECK(GetMsg(port) == &tr2->tr_node.io_Message);
   CHECK(CheckIO(&tr->tr_node) == NULL);
   WaitPort(port);
   CHECK(GetMsg(port) == &tr->tr_node.io_Message);

   /* AbortIO replies at once */
   after(tr, 10, 0);
   t = now_ms();
   SendIO(&tr->tr_node);
   AbortIO(&tr->tr_node);
   CHECK(WaitIO(&tr->tr_node) == IOERR_ABORTED);
   CHECK(now_ms() - t < 500 && IsMsgPortEmpty(port));

   /* UNIT_WAITUNTIL: until the system time reaches tr_time */
   GetSysTime(&a);
   b.tv_secs = 0; b.tv_micro = 120000;
   AddTime(&a, &b);
   tw->tr_node.io_Command = TR_ADDREQUEST;
   tw->tr_time = a;
   t = now_ms();
   CHECK(DoIO(&tw->tr_node) == 0);
   t = now_ms() - t;
   CHECK(t >= 110 && t < 1000);
   GetSysTime(&c);
   CHECK(CmpTime(&c, &a) <= 0);

   /* The E-clock: PAL rate, same time base */
   CHECK(ReadEClock(&e) == 709379);
   {
      struct EClockVal e2;
      Delay(5);
      ReadEClock(&e2);
      t = (long)(((((uint64_t)e2.ev_hi << 32) | e2.ev_lo) -
                  (((uint64_t)e.ev_hi << 32) | e.ev_lo)) * 1000 / 709379);
      CHECK(t >= 99 && t < 1000);
   }

   /* Time arithmetic */
   a.tv_secs = 5; a.tv_micro = 900000;
   b.tv_secs = 1; b.tv_micro = 200000;
   AddTime(&a, &b);
   CHECK(a.tv_secs == 7 && a.tv_micro == 100000);
   SubTime(&a, &b);
   CHECK(a.tv_secs == 5 && a.tv_micro == 900000);
   CHECK(CmpTime(&a, &b) == -1 && CmpTime(&b, &a) == 1 &&
         CmpTime(&a, &a) == 0);

   /* TR_SETSYSTIME moves the system time; unknown commands fail */
   tr->tr_node.io_Command = TR_SETSYSTIME;
   tr->tr_time.tv_secs = 1000; tr->tr_time.tv_micro = 0;
   CHECK(DoIO(&tr->tr_node) == 0);
   GetSysTime(&a);
   CHECK(a.tv_secs == 1000);
   tr->tr_node.io_Command = CMD_READ;
   CHECK(DoIO(&tr->tr_node) == IOERR_NOCMD);

   CloseDevice(&tw->tr_node);
   CloseDevice(&tr2->tr_node);
   CloseDevice(&tr->tr_node);
   CHECK(TimerBase->dd_Library.lib_OpenCnt == 0 &&
         tr->tr_node.io_Device == NULL);
   DeleteIORequest(tw);
   DeleteIORequest(tr2);
   DeleteIORequest(tr);
   DeleteMsgPort(port);

   printf("timer_test: %d checks, %d failed\n", checks, failures);
   return(failures != 0);
}
