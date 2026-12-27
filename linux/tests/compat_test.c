/* Checks that amiga_compat.h and the shim header tree compile cleanly,
 * and that the keyword no-ops and type widths behave as intended. */
#include <exec/types.h>
#include <proto/all.h>
#include "mylib:amihelp.h"
#include "MyLib:AmigaSupp.h"

/* Every SAS/C keyword must vanish (except __asm, which GCC and glibc
 * use themselves; MoGLi never uses it). */
static LONG __saveds sasc_style(register __a0 STRPTR s,
                                      register __d0 LONG n)
{
   return(s ? n : -n);
}
static UWORD __chip chipdata[2] = { 0xFC00, 0x6600 };
static void __far __stdargs __regargs __interrupt farfunc(void) { }

int main(void)
{
   int   failures = 0;
   char  buf[]    = "x";
   void *p        = buf;
   BPTR  b        = (BPTR)p;      /* the MoGLi FileHandle <-> BPTR pattern */

   farfunc();
#define CHECK(c) do { if(!(c)) { printf("FAIL: %s\n", #c); failures++; } } while(0)
   CHECK(sasc_style(buf, 3) == 3);
   CHECK(chipdata[0] == 0xFC00);
   CHECK((void *)b == p);          /* BPTR round-trips a 64-bit pointer */
   CHECK(BADDR(MKBADDR(p)) == p);
   CHECK(sizeof(ULONG) == 4 && sizeof(LONG) == 4);
   CHECK((LONG)0xFFFFFFFFu == -1);
   CHECK(TRUE == 1 && FALSE == 0);
   printf("%s\n", failures ? "compat_test: FAILED" : "compat_test: OK");
   return(failures != 0);
}
