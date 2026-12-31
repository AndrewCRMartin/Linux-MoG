/* "mylib:general.h" -> src/routines/general.h, for the code that
 * still includes it by AmigaDOS assign (Convert, UnConvert, src/cpk);
 * MoGLi itself has #include "general.h". The header has its own
 * include guard and redirects index() to AMLib's (amlib_index). */
#include "../../routines/general.h"
