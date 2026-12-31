/* "mylib:AmigaSupp.h" -> src/routines/AmigaSupp.h, for the code that
 * still includes it by AmigaDOS assign (Convert, UnConvert, src/cpk);
 * MoGLi itself has #include "AmigaSupp.h". The header has its own
 * include guard and gives InitDBuff() its 64-bit return type. */
#include "../../routines/AmigaSupp.h"
