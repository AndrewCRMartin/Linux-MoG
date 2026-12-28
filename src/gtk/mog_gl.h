/* mog_gl.h: the OpenGL display (mog_gl.c), for mog_gtk.c only; MoGLi's
 * side is in mog_gtk.h (lx_gl_scene(), lx_gl_view()) */
#ifndef MOG_GL_H
#define MOG_GL_H
#include <gtk/gtk.h>

/* MoGLi's own drawing, the shown buffer as 0xAARRGGBB (its background
 * colour clear), *w x *h device pixels; NULL for none */
typedef const guint32 *(*lx_gl_overlay_fn)(int *w, int *h);

int            lx_gl_available(void);
GtkWidget     *lx_gl_area_new(lx_gl_overlay_fn overlay);
int            lx_gl_read(GtkWidget *area, guint32 *argb, int w, int h,
                          int lw, int lh);
unsigned long  lx_gl_background(void);
/* Lines (bonds, crosses) width pixels wide, as far as OpenGL can draw
   them: for a picture drawn bigger than the window (LxRenderBegin()) */
void           LxGLLineWidth(double width);
#endif
