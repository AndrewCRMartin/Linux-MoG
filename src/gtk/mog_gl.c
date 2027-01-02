/************************************************************************/
/**

   Program:    MoGLi
   \file       mog_gl.c

   \version    V1.3.1
   \date       02.01.27
   \brief      MoGLi's molecule display drawn with OpenGL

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
   MoGLi's molecule display drawn with OpenGL (the GTK build;
   README.linux).

   The display is a GtkGLArea, GTK's own OpenGL widget: the only part of
   the window that is OpenGL. MoGLi hands it (lx_gl_scene()) the bonds,
   each as two halves, and the crosses of unbonded atoms (lines), and
   the spheres of Display As > Ball and Stick (triangles), in MoGLi's
   own coordinates, and (lx_gl_view()) the view: a rotation and
   translation (3 x 4) and a zoom. The vertex shader does what MoGLi's
   xrotate1() ... zrotate2(), translate(), magnify() and MakeDispArray()
   did for every atom on every frame: it turns, moves and scales each
   atom, finds its pixel as MakeDispArray() did (HalfScrWidth + x / h,
   HalfScrHeight - Aspect * y / h, truncated), a bond's middle (the two
   pixels' mean), and picks the half's colour, darker if its atom is
   behind the centre (depth cueing, LxCue()).

   On top goes MoGLi's own drawing (atom labels, text): the double buffer
   that mog_gtk.c keeps, as a texture, its background colour clear.

   lx_gl_available() decides at the start whether OpenGL can be used:
   not on GTK's broadway backend, say, where MoGLi then says it needs
   OpenGL and stops (mog_gtk.c's needOpenGL()).

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    16.12.26 Original
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -std=c11 -pedantic -Wall   By: CLAUDE
-  V1.1.0    31.12.26 MOG_GTK_DEBUG: a new cartoon's size
                      (lx_gl_cartoon())   By: CLAUDE
-  V1.2.0    01.01.27 lx_gl_clip(): the panel's Clip in the shaders
                      By: CLAUDE
-  V1.3.0    02.01.27 lx_gl_clip(): the surface's only; Clip takes
                      the atoms' residues away whole   By: CLAUDE
-  V1.3.1    02.01.27 lx_gl_clip() unused: the surface's residues
                      taken away whole too   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

#include <epoxy/gl.h>
#include <gtk/gtk.h>

#include "mog_gtk.h"
#include "mog_gl.h"

static GLuint prog, vao, vbo, oprog, ovao, otex;
/* The scene's depths (sceneSeen()), read once a frame when an atom's
   label needs them: w x h device pixels, row 0 at the bottom
   (30.12.26 By: CLAUDE)
*/
static float *sSceneDepth = NULL;
static int    sSceneW     = 0,
              sSceneH     = 0,
              sSceneRead  = FALSE;
static int    ready = 0;  /* the GL objects are made                   */

static LxGLVertex *verts = NULL;  /* the scene                         */
static int         nverts = 0, cap = 0, uploaded = -1;
/* How many of verts[] are lines; the rest are triangles (spheres)     */
static int         sLines = 0;

static float  view[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
static float  zoom = 1.0f, halfw, halfh, aspect = 1.0f;
static float  bg[3];
static unsigned long bg_rgb = 0;

static lx_gl_overlay_fn overlay_fn = NULL;

/* Gradual dimming (lx_gl_depth_cue()): on, and the view's depths of
   the nearest and farthest atoms shown
*/
static int   sGradual = 0;
static float sCueNear = 0.0f,
             sCueFar  = 0.0f;
static GtkWidget       *gl_area = NULL;
/* LxGLLineWidth(): how wide lines are drawn, and the widest OpenGL
   draws them (28.12.26 By: CLAUDE)
*/
static float sLineWidth = 1.0f,
             sLineMax   = 1.0f;
/* Render > Surface (lx_gl_surface()): its program and buffers, its
   vertices and triangles (surface.c's), whether they are in the
   buffers, its opacity and the atoms' h (29.12.26 By: CLAUDE)
*/
static GLuint                   sSurfProg, sSurfVao, sSurfVbo, sSurfEbo;
static const LxGLSurfaceVertex *sSurfVerts    = NULL;
static const unsigned int      *sSurfTri      = NULL;
static int                      sSurfN        = 0,
                                sSurfNTri     = 0,
                                sSurfUploaded = 0;
/* Render > Display As > Cartoon (lx_gl_cartoon()): drawn as the
   surface is, opaque, by its program; its own buffers, vertices and
   triangles (cartoon.c's), whether they are in the buffers, and the
   atoms' h (31.12.26 By: CLAUDE)
*/
static GLuint                   sCartVao, sCartVbo, sCartEbo;
static const LxGLSurfaceVertex *sCartVerts    = NULL;
static const unsigned int      *sCartTri      = NULL;
static int                      sCartN        = 0,
                                sCartNTri     = 0,
                                sCartUploaded = 0;
static float                    sCartH        = 1.0f;
static float              sSlab         = 0.0f;  /* lx_gl_slab()       */
/* lx_gl_clip(): across, up (01.01.27)                                 */
static float              sClip[2]      = {0.0f, 0.0f};
/* lx_gl_lighting(): the ambient light's share, the highlight's
   strength and exponent, the direct light's direction (29.12.26)
*/
static float               sAmbient      = 0.25f,
                           sShine        = 0.4f,
                           sSpExp        = 40.0f,
                           sLight[3]     = {-0.3363f, 0.4204f, 0.8408f};
static void setLighting(GLuint shaders);

/************************************************************************/
/* Prototypes (30.12.26)
*/
static GLuint pixelTexture(void);
static void   readSceneDepth(void);
static int    sceneSeen(int x, int y, float depth);
static void   drawOverlay(void);
static void   makeCartoonObjects(void);
static void   meshUniforms(int lw, int lh, float h, float alpha,
                           int both);
static void   drawCartoon(int lw, int lh);
static float              sSurfOpacity  = 1.0f,
                          sSurfH        = 1.0f;

/* ----------------------------------------------------------------    */
/* Shaders                                                             */
/* ----------------------------------------------------------------    */
/* An atom's pixel as MakeDispArray() made it, (int) truncating; a
   bond's middle, the two pixels' mean truncated; then the centre of
   that (logical) pixel, as NDC. Its depth: the atom's z in the view
   (or the mean of a and b's), nearer smaller, LX_GL_DEPTH A each way.
   A sphere's vertex (ball 1) is a corner of the square around it, off
   (+-r, +-r) in A, scaled as the atom is but at least a pixel across:
   uv is where in the square (-1 to 1), for the fragment shader. A
   joint's (ball 3) is the same, but none (the square of no size)
   under 3 pixels across, where the bonds are plain lines.
   With gradual, each vertex's colour is from col to dim, as its depth
   is from cuenear to cuefar (Gradual dimming; 27.12.26 By: CLAUDE).
   A cylinder's vertex (ball 2: a bond's half, cylinder()) is a corner
   of the rectangle from atom a's pixel to the bond's middle (off.x 0
   or 1), off.y (-1 or 1) its side: as wide as the cylinder (radius,
   A, scaled as the atom is) or, if that is less, a pixel across along
   the bond's major axis, as a line is drawn; and half a pixel (along
   that axis) longer at each end, so that no end is on a pixel's
   centre: the pixels of a and the middle are drawn, as the lines drew
   them (the middle's by the half drawn second). Under 3 pixels
   across, it is a line's colour (sphere 0); else shaded (sphere 2),
   with uv.x across it (-1 to 1), side the way across on the screen,
   vz its axis's depth
   27.12.26 Cylinders (By: CLAUDE)
*/
#define LX_GL_DEPTH "10000.0"
static const char *vs_src =
   "#version 150\n"
   "uniform mat4  view;\n"
   "uniform float zoom, aspect;\n"
   "uniform float gradual, cuenear, cuefar;\n"
   "uniform vec2  halfsize, size;\n"
   "in vec3  a;   in float ha;\n"
   "in vec3  b;   in float hb;\n"
   "in float mid;\n"
   "in vec2  off;\n"
   "in vec3  col; in vec3 dim;\n"
   "in float ball;\n"
   "in float radius;\n"
   "out vec3 c;\n"
   "out vec2 uv;\n"
   "out float vz;\n"
   "flat out float sphere, cz, rad;\n"
   "flat out vec2 side;\n"
   "vec2 pixel(vec3 p, float h)\n"
   "{\n"
   "   vec4 v = view * vec4(p, 1.0);\n"
   "   return trunc(vec2(halfsize.x + v.x * zoom / h,\n"
   "                     halfsize.y - aspect * (v.y * zoom / h)));\n"
   "}\n"
   "void cylinder(inout vec2 p, inout float z)\n"
   "{\n"
   "   vec2  q     = trunc((p - 0.5 + pixel(b, hb)) / 2.0) + 0.5;\n"
   "   vec2  d     = q - p;\n"
   "   float len   = length(d),\n"
   "         major = max(abs(d.x), abs(d.y)),\n"
   "         h     = off.x > 0.5 ? (ha + hb) / 2.0 : ha,\n"
   "         w     = 2.0 * radius * zoom / h,\n"
   "         hw    = 0.0,\n"
   "         ext   = 0.0;\n"
   "   vec2  u     = vec2(1.0, 0.0);\n"
   "   if(len > 0.0)\n"
   "   {\n"
   "      u  = d / len;\n"
   "      hw  = 0.5 * max(w, major / len);\n"
   "      ext = 0.5 * len / major;\n"
   "   }\n"
   "   side   = vec2(-u.y, u.x);\n"
   "   uv     = vec2(off.y, 0.0);\n"
   "   rad    = radius;\n"
   "   sphere = w < 3.0 ? 0.0 : 2.0;\n"
   "   p     += (off.x > 0.5 ? d : vec2(0.0))\n"
   "            + u * (off.x > 0.5 ? ext : -ext) + side * off.y * hw;\n"
   "   if(off.x > 0.5) z = (z + (view * vec4(b, 1.0)).z) / 2.0;\n"
   "}\n"
   "void main()\n"
   "{\n"
   "   vec2  p = pixel(a, ha);\n"
   "   float z = (view * vec4(a, 1.0)).z;\n"
   "   c = z < 0.0 ? dim : col;\n"
   "   if(mid > 0.5 && ball < 1.5)\n"
   "   {\n"
   "      p = trunc((p + pixel(b, hb)) / 2.0);\n"
   "      z = (z + (view * vec4(b, 1.0)).z) / 2.0;\n"
   "   }\n"
   "   sphere = ball > 2.5 ? 1.0 : ball;\n"
   "   rad    = 0.0;\n"
   "   uv     = vec2(0.0);\n"
   "   p     += 0.5;\n"
   "   if((ball > 0.5 && ball < 1.5) || ball > 2.5)\n"
   "   {\n"
   "      rad = abs(off.x);\n"
   "      uv  = off / rad;\n"
   "      if(ball < 2.5 || 2.0 * rad * zoom / ha >= 3.0)\n"
   "         p += off * vec2(1.0, aspect) *\n"
   "              max(zoom / ha, 1.0 / rad);\n"
   "   }\n"
   "   else if(ball < 0.5) p += off;\n"
   "   side = vec2(0.0);\n"
   "   if(ball > 1.5 && ball < 2.5) cylinder(p, z);\n"
   "   cz = z;\n"
   "   vz = z;\n"
   "   if(gradual > 0.5)\n"
   "      c = mix(col, dim, cuenear > cuefar ?\n"
   "              clamp((cuenear - z) / (cuenear - cuefar), 0.0, 1.0)\n"
   "              : 0.0);\n"
   "   gl_Position = vec4(p.x / size.x * 2.0 - 1.0,\n"
   "                      1.0 - p.y / size.y * 2.0,\n"
   "                      -z / " LX_GL_DEPTH ", 1.0);\n"
   "}\n";

/* A line (or a cylinder under 3 pixels across): its colour. A
   sphere: the square's pixels inside its circle; a cylinder: its
   rectangle's, the surface's normal turning across it (side, on the
   screen; y down). Each lit from the upper left and in front
   (diffuse, with some ambient, and a highlight), at the depth of its
   surface there. With a slab (lx_gl_slab()), none outside it: a
   sphere or cylinder cut by its front shows a flat face there. The
   light: lx_gl_lighting()'s (Render > Spacefill Style)
   27.12.26 Cylinders (By: CLAUDE)
   29.12.26 The slab (By: CLAUDE)
   29.12.26 The lighting a uniform's (By: CLAUDE)
   01.01.27 Clip (lx_gl_clip()): none outside its limits across and
            up (cxy, the vertex shader's: the view's x and y, A)
            (By: CLAUDE)
   02.01.27 Not Clip: it takes whole residues away, as the scene is
            made (LxClipped(), slab.c) (By: CLAUDE)
*/
static const char *fs_src =
   "#version 150\n"
   "uniform float slab;\n"
   "uniform vec3  light;\n"
   "uniform float ambient, shine, spexp;\n"
   "in vec3 c;\n"
   "in vec2 uv;\n"
   "in float vz;\n"
   "flat in float sphere, cz, rad;\n"
   "flat in vec2 side;\n"
   "out vec4 colour;\n"
   "void main()\n"
   "{\n"
   "   if(sphere > 0.5)\n"
   "   {\n"
   "      float r2 = dot(uv, uv), z = cz;\n"
   "      vec3  n;\n"
   "      if(r2 > 1.0) discard;\n"
   "      if(sphere > 1.5)\n"
   "      {\n"
   "         n = vec3(uv.x * side.x, -uv.x * side.y, sqrt(1.0 - r2));\n"
   "         z = vz;\n"
   "      }\n"
   "      else n = vec3(uv.x, -uv.y, sqrt(1.0 - r2));\n"
   "      float zs = z + n.z * rad;\n"
   "      float d  = max(dot(n, light), 0.0);\n"
   "      float sp = pow(max(dot(n, normalize(light +\n"
   "                                          vec3(0.0, 0.0, 1.0))),\n"
   "                         0.0), spexp);\n"
   "      colour = vec4(c * (ambient + (1.0 - ambient) * d) +\n"
   "                    vec3(shine * sp), 1.0);\n"
   "      if(slab > 0.0)\n"
   "      {\n"
   "         if(zs < -slab || z - n.z * rad > slab) discard;\n"
   "         if(zs > slab)\n"
   "         {\n"
   "            zs     = slab;\n"
   "            colour = vec4(c * 0.7, 1.0);\n"
   "         }\n"
   "      }\n"
   "      gl_FragDepth = 0.5 - zs / (2.0 * " LX_GL_DEPTH ");\n"
   "   }\n"
   "   else\n"
   "   {\n"
   "      if(slab > 0.0 && abs(vz) > slab) discard;\n"
   "      colour = vec4(c, 1.0);\n"
   "      gl_FragDepth = gl_FragCoord.z;\n"
   "   }\n"
   "}\n";

/* Render > Surface: a triangle's vertex, in the view as an atom is
   (but not to the pixel), its depth as theirs; coloured as they are
   (depth cueing), its normal turned with the view
   29.12.26 Original (By: CLAUDE)
*/
static const char *svs_src =
   "#version 150\n"
   "uniform mat4  view;\n"
   "uniform float zoom, aspect, h;\n"
   "uniform float gradual, cuenear, cuefar;\n"
   "uniform vec2  halfsize, size;\n"
   "in vec3 pos;\n"
   "in vec3 normal;\n"
   "in vec3 col;\n"
   "in vec3 dim;\n"
   "out vec3 c;\n"
   "out vec3 n;\n"
   "out float sz;\n"
   "out vec2 cxy;\n"
   "void main()\n"
   "{\n"
   "   vec4  v = view * vec4(pos, 1.0);\n"
   "   vec2  p = vec2(halfsize.x + v.x * zoom / h,\n"
   "                  halfsize.y - aspect * (v.y * zoom / h));\n"
   "   float z = v.z;\n"
   "   c = z < 0.0 ? dim : col;\n"
   "   if(gradual > 0.5)\n"
   "      c = mix(col, dim, cuenear > cuefar ?\n"
   "              clamp((cuenear - z) / (cuenear - cuefar), 0.0, 1.0)\n"
   "              : 0.0);\n"
   "   n  = mat3(view) * normal;\n"
   "   sz = z;\n"
   "   cxy = v.xy;\n"
   "   gl_Position = vec4(p.x / size.x * 2.0 - 1.0,\n"
   "                      1.0 - p.y / size.y * 2.0,\n"
   "                      -z / " LX_GL_DEPTH ", 1.0);\n"
   "}\n";

/* Render > Surface: lit as the spheres are, from either side (its
   inside darker), its opacity alpha; none in front of the slab
   (lx_gl_slab()), but all behind it, so that a slab shows the inside
   of the surface behind the atoms in it, cut away. The cartoon too
   (both 1: none behind the slab either, as the atoms)
   29.12.26 Original (By: CLAUDE)
   29.12.26 The lighting a uniform's (By: CLAUDE)
   31.12.26 both, for the cartoon (By: CLAUDE)
   01.01.27 Clip, at both sides (By: CLAUDE)
   02.01.27 Clip the surface's only (both 0): the cartoon's residues
            are taken away whole (cartoon.c) (By: CLAUDE)
*/
static const char *sfs_src =
   "#version 150\n"
   "uniform float alpha, slab, both;\n"
   "uniform vec2  clip;\n"
   "uniform vec3  light;\n"
   "uniform float ambient, shine, spexp;\n"
   "in vec3 c;\n"
   "in vec3 n;\n"
   "in float sz;\n"
   "in vec2 cxy;\n"
   "out vec4 colour;\n"
   "void main()\n"
   "{\n"
   "   if(both < 0.5 &&\n"
   "      ((clip.x > 0.0 && abs(cxy.x) > clip.x) ||\n"
   "       (clip.y > 0.0 && abs(cxy.y) > clip.y))) discard;\n"
   "   if(slab > 0.0 && (sz > slab || (both > 0.5 && sz < -slab)))\n"
   "      discard;\n"
   "   vec3  nn = normalize(n);\n"
   "   float inside = 1.0;\n"
   "   if(nn.z < 0.0)\n"
   "   {\n"
   "      nn = -nn;\n"
   "      inside = 0.7;\n"
   "   }\n"
   "   float d  = max(dot(nn, light), 0.0);\n"
   "   float sp = pow(max(dot(nn, normalize(light +\n"
   "                                        vec3(0.0, 0.0, 1.0))),\n"
   "                      0.0), spexp);\n"
   "   colour = vec4(inside * (c * (ambient + (1.0 - ambient) * d) +\n"
   "                           vec3(shine * sp)), alpha);\n"
   "}\n";

/* The overlay: a texture over the whole display, row 0 at the top     */
static const char *ovs_src =
   "#version 150\n"
   "in vec2 corner;\n"
   "out vec2 uv;\n"
   "void main()\n"
   "{\n"
   "   uv = vec2(corner.x, 1.0 - corner.y);\n"
   "   gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);\n"
   "}\n";

static const char *ofs_src =
   "#version 150\n"
   "uniform sampler2D tex;\n"
   "in vec2 uv;\n"
   "out vec4 colour;\n"
   "void main() { colour = texture(tex, uv); }\n";

/************************************************************************/
/* Prototypes
*/
static GLuint shader(GLenum type, const char *src);
static GLuint program(const char *vs, const char *fs);
static void attrib(GLuint p, const char *name, int n, size_t offset);
static void surfAttrib(const char *name, size_t offset);
static void makeSurfaceObjects(void);
static void make_objects(void);
static void drawSurface(int lw, int lh);
static void draw_scene(int w, int h, int lw, int lh);
static gboolean on_render(GtkGLArea *area, GdkGLContext *ctx,
                          gpointer data);
static void on_realize(GtkWidget *w, gpointer data);
static void on_unrealize(GtkWidget *w, gpointer data);

/************************************************************************/
/*>static GLuint shader(GLenum type, const char *src)
   --------------------------------------------------
*//**

   \param[in]     type     GL_VERTEX_SHADER or GL_FRAGMENT_SHADER
   \param[in]     src      The shader's GLSL source
   \return                 The shader (if it did not compile, its log
                           goes to stderr)

   Compiles a shader.

-  31.12.26 Original   By: CLAUDE
*/
static GLuint shader(GLenum type, const char *src)
{
   GLuint s = glCreateShader(type);
   GLint  ok;
   glShaderSource(s, 1, &src, NULL);
   glCompileShader(s);
   glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
   if(!ok)
   {
      char log[1024];
      glGetShaderInfoLog(s, sizeof(log), NULL, log);
      fprintf(stderr, "MoGLi OpenGL: shader: %s\n", log);
   }
   return(s);
}

/************************************************************************/
/*>static GLuint program(const char *vs, const char *fs)
   -----------------------------------------------------
*//**

   \param[in]     vs       The vertex shader's source
   \param[in]     fs       The fragment shader's source
   \return                 The program (if it did not link, its log goes
                           to stderr)

   Compiles and links a shader program.

-  31.12.26 Original   By: CLAUDE
*/
static GLuint program(const char *vs, const char *fs)
{
   GLuint p = glCreateProgram(), v = shader(GL_VERTEX_SHADER, vs),
          f = shader(GL_FRAGMENT_SHADER, fs);
   GLint  ok;
   glAttachShader(p, v);
   glAttachShader(p, f);
   glLinkProgram(p);
   glGetProgramiv(p, GL_LINK_STATUS, &ok);
   if(!ok)
   {
      char log[1024];
      glGetProgramInfoLog(p, sizeof(log), NULL, log);
      fprintf(stderr, "MoGLi OpenGL: program: %s\n", log);
   }
   glDeleteShader(v);
   glDeleteShader(f);
   return(p);
}

/************************************************************************/
/*>static void attrib(GLuint p, const char *name, int n, size_t offset)
   --------------------------------------------------------------------
*//**

   \param[in]     p        The program
   \param[in]     name     The vertex attribute's name in it
   \param[in]     n        Its number of floats
   \param[in]     offset   Its offset in LxGLVertex

   Points a vertex attribute at its member of the bound LxGLVertex buffer
   (if the shader has it).

-  31.12.26 Original   By: CLAUDE
*/
static void attrib(GLuint p, const char *name, int n, size_t offset)
{
   GLint at = glGetAttribLocation(p, name);
   if(at < 0) return;
   glEnableVertexAttribArray((GLuint)at);
   glVertexAttribPointer((GLuint)at, n, GL_FLOAT, GL_FALSE,
                         sizeof(LxGLVertex), (const void *)offset);
}

/************************************************************************/
/*>static void surfAttrib(const char *name, size_t offset)
   -------------------------------------------------------
*//**

   \param[in]     name     A vertex shader input of svs_src (3 floats)
   \param[in]     offset   Its offset in LxGLSurfaceVertex

-  29.12.26 Original   By: CLAUDE
*/
static void surfAttrib(const char *name, size_t offset)
{
   GLint at = glGetAttribLocation(sSurfProg, name);

   if(at < 0) return;
   glEnableVertexAttribArray((GLuint)at);
   glVertexAttribPointer((GLuint)at, 3, GL_FLOAT, GL_FALSE,
                         sizeof(LxGLSurfaceVertex),
                         (const void *)offset);
}

/************************************************************************/
/*>static void makeSurfaceObjects(void)
   ------------------------------------
*//**

   Render > Surface's program, vertex array and buffers, its vertices
   and triangles to be put in them again.

-  29.12.26 Original   By: CLAUDE
*/
static void makeSurfaceObjects(void)
{
   sSurfProg = program(svs_src, sfs_src);
   glGenVertexArrays(1, &sSurfVao);
   glBindVertexArray(sSurfVao);
   glGenBuffers(1, &sSurfVbo);
   glBindBuffer(GL_ARRAY_BUFFER, sSurfVbo);
   surfAttrib("pos",    offsetof(LxGLSurfaceVertex, pos));
   surfAttrib("normal", offsetof(LxGLSurfaceVertex, normal));
   surfAttrib("col",    offsetof(LxGLSurfaceVertex, col));
   surfAttrib("dim",    offsetof(LxGLSurfaceVertex, dim));
   glGenBuffers(1, &sSurfEbo);
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sSurfEbo);
   glBindVertexArray(0);
   sSurfUploaded = 0;
}

/************************************************************************/
/*>static void makeCartoonObjects(void)
   ------------------------------------
*//**

   The cartoon's vertex array and buffers (for Render > Surface's
   program), its vertices and triangles to be put in them again.

-  31.12.26 Original   By: CLAUDE
*/
static void makeCartoonObjects(void)
{
   glGenVertexArrays(1, &sCartVao);
   glBindVertexArray(sCartVao);
   glGenBuffers(1, &sCartVbo);
   glBindBuffer(GL_ARRAY_BUFFER, sCartVbo);
   surfAttrib("pos",    offsetof(LxGLSurfaceVertex, pos));
   surfAttrib("normal", offsetof(LxGLSurfaceVertex, normal));
   surfAttrib("col",    offsetof(LxGLSurfaceVertex, col));
   surfAttrib("dim",    offsetof(LxGLSurfaceVertex, dim));
   glGenBuffers(1, &sCartEbo);
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sCartEbo);
   glBindVertexArray(0);
   sCartUploaded = 0;
}

/************************************************************************/
/*>static GLuint pixelTexture(void)
   --------------------------------
*//**

   \return                 A new texture, read pixel for pixel (no
                           filtering, clamped at its edges)

-  30.12.26 Original (from make_objects())   By: CLAUDE
*/
static GLuint pixelTexture(void)
{
   GLuint texture;

   glGenTextures(1, &texture);
   glBindTexture(GL_TEXTURE_2D, texture);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
   return(texture);
}

/************************************************************************/
/*>static void readSceneDepth(void)
   --------------------------------
*//**

   The depths of the scene drawn so far (the bound framebuffer's,
   sSceneW x sSceneH), into sSceneDepth, once a frame.

-  30.12.26 Original   By: CLAUDE
*/
static void readSceneDepth(void)
{
   static gsize have = 0;
   gsize        need = (gsize)sSceneW * sSceneH;

   if(sSceneRead || need == 0) return;
   if(need > have)
   {
      sSceneDepth = g_realloc(sSceneDepth, need * sizeof(float));
      have        = need;
   }
   glPixelStorei(GL_PACK_ALIGNMENT, 4);
   glReadPixels(0, 0, sSceneW, sSceneH, GL_DEPTH_COMPONENT, GL_FLOAT,
                sSceneDepth);
   sSceneRead = TRUE;
}

/************************************************************************/
/*>static int sceneSeen(int x, int y, float depth)
   -----------------------------------------------
*//**

   \param[in]     x        A device pixel (row 0 at the top)
   \param[in]     y
   \param[in]     depth    An atom's depth there (OpenGL's: the front
                           of its sphere, a little nearer)
   \return                 TRUE if nothing in the scene is nearer
                           there: the atom is seen; FALSE if not, or
                           if the pixel is off the display

   For the overlay's atom labels (lx_gl_seen_fn): each is shown whole,
   or not at all.

-  30.12.26 Original   By: CLAUDE
*/
static int sceneSeen(int x, int y, float depth)
{
   if(x < 0 || y < 0 || x >= sSceneW || y >= sSceneH) return(FALSE);
   readSceneDepth();
   if(!sSceneDepth) return(TRUE);
   return(sSceneDepth[(size_t)(sSceneH - 1 - y) * sSceneW + x] >= depth);
}

/************************************************************************/
/*>static void drawOverlay(void)
   -----------------------------
*//**

   MoGLi's own drawing (the overlay: overlay_fn's), over the scene,
   its background colour clear, and the labels of atoms not seen
   (sceneSeen(): something nearer at the atom's pixel) left out.

-  30.12.26 Original (from draw_scene())   By: CLAUDE
*/
static void drawOverlay(void)
{
   const guint32 *pix;
   int            width, height;

   if(!overlay_fn ||
      (pix = overlay_fn(&width, &height, sceneSeen)) == NULL)
   {
      return;
   }
   glDisable(GL_DEPTH_TEST);
   glBindVertexArray(ovao);
   glUseProgram(oprog);
   glActiveTexture(GL_TEXTURE0);
   glBindTexture(GL_TEXTURE_2D, otex);
   glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_BGRA,
                GL_UNSIGNED_BYTE, pix);
   glUniform1i(glGetUniformLocation(oprog, "tex"), 0);
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
   glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
   glDisable(GL_BLEND);
}

/************************************************************************/
/*>static void make_objects(void)
   ------------------------------
*//**

   Makes the OpenGL objects once there is a context: the scene's program,
   vertex array and buffer, and the overlay's (a quad of MoGLi's own
   drawing, its texture).

-  31.12.26 Original   By: CLAUDE
*/
static void make_objects(void)
{
   static const float corners[] = {0,0, 1,0, 0,1, 1,1};
   GLuint cb;

   prog = program(vs_src, fs_src);
   glGenVertexArrays(1, &vao);
   glBindVertexArray(vao);
   glGenBuffers(1, &vbo);
   glBindBuffer(GL_ARRAY_BUFFER, vbo);
   attrib(prog, "a",   3, offsetof(LxGLVertex, a));
   attrib(prog, "ha",  1, offsetof(LxGLVertex, ha));
   attrib(prog, "b",   3, offsetof(LxGLVertex, b));
   attrib(prog, "hb",  1, offsetof(LxGLVertex, hb));
   attrib(prog, "mid", 1, offsetof(LxGLVertex, mid));
   attrib(prog, "off", 2, offsetof(LxGLVertex, off));
   attrib(prog, "col", 3, offsetof(LxGLVertex, col));
   attrib(prog, "dim", 3, offsetof(LxGLVertex, dim));
   attrib(prog, "ball", 1, offsetof(LxGLVertex, ball));
   attrib(prog, "radius", 1, offsetof(LxGLVertex, radius));

   oprog = program(ovs_src, ofs_src);
   glGenVertexArrays(1, &ovao);
   glBindVertexArray(ovao);
   glGenBuffers(1, &cb);
   glBindBuffer(GL_ARRAY_BUFFER, cb);
   glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners,
                GL_STATIC_DRAW);
   glEnableVertexAttribArray((GLuint)
                             glGetAttribLocation(oprog, "corner"));
   glVertexAttribPointer((GLuint)glGetAttribLocation(oprog, "corner"), 2,
                         GL_FLOAT, GL_FALSE, 0, NULL);
   otex = pixelTexture();
   glBindVertexArray(0);
   makeSurfaceObjects();
   makeCartoonObjects();                                   /* 31.12.26 */
   uploaded = -1;
   ready = 1;
}

/************************************************************************/
/*>static void meshUniforms(int lw, int lh, float h, float alpha,
                            int both)
   --------------------------------------------------------------
*//**

   \param[in]     lw       The display's width (logical pixels)
   \param[in]     lh       Its height
   \param[in]     h        The atoms' h
   \param[in]     alpha    The mesh's opacity
   \param[in]     both     TRUE: cut at the slab's back too

   Render > Surface's program in use, with the view, depth cueing and
   slab as the scene's: for the surface, or the cartoon.

-  29.12.26 Original (surfaceUniforms())   By: CLAUDE
-  31.12.26 h, alpha and both given: the cartoon too
*/
static void meshUniforms(int lw, int lh, float h, float alpha, int both)
{
   GLuint sp = sSurfProg;

   glUseProgram(sp);
   glUniformMatrix4fv(glGetUniformLocation(sp, "view"), 1, GL_FALSE,
                      view);
   glUniform1f(glGetUniformLocation(sp, "zoom"),   zoom);
   glUniform1f(glGetUniformLocation(sp, "aspect"), aspect);
   glUniform1f(glGetUniformLocation(sp, "h"),      h);
   glUniform1f(glGetUniformLocation(sp, "gradual"),
               sGradual ? 1.0f : 0.0f);
   glUniform1f(glGetUniformLocation(sp, "cuenear"), sCueNear);
   glUniform1f(glGetUniformLocation(sp, "cuefar"),  sCueFar);
   glUniform2f(glGetUniformLocation(sp, "halfsize"), halfw, halfh);
   glUniform2f(glGetUniformLocation(sp, "size"), (float)lw, (float)lh);
   glUniform1f(glGetUniformLocation(sp, "alpha"), alpha);
   glUniform1f(glGetUniformLocation(sp, "slab"),  sSlab);
   glUniform2f(glGetUniformLocation(sp, "clip"),  sClip[0], sClip[1]);
   glUniform1f(glGetUniformLocation(sp, "both"),  both ? 1.0f : 0.0f);
   setLighting(sp);
}

/************************************************************************/
/*>static void drawSurface(int lw, int lh)
   ---------------------------------------
*//**

   \param[in]     lw       The display's width (logical pixels)
   \param[in]     lh       Its height

   Render > Surface, over the scene drawn (the depth test on). Opaque,
   drawn as the scene is; else twice: its depths alone, then its
   colours where they are the nearest, blended with what is behind,
   so that only its nearest layer is seen through.

-  29.12.26 Original   By: CLAUDE
*/
static void drawSurface(int lw, int lh)
{
   if(sSurfNTri == 0 || sSurfOpacity <= 0.0f) return;
   glBindVertexArray(sSurfVao);
   if(!sSurfUploaded)
   {
      glBindBuffer(GL_ARRAY_BUFFER, sSurfVbo);
      glBufferData(GL_ARRAY_BUFFER,
                   (GLsizeiptr)(sSurfN * sizeof(LxGLSurfaceVertex)),
                   sSurfVerts, GL_STATIC_DRAW);
      glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                   (GLsizeiptr)(sSurfNTri * sizeof(unsigned int)),
                   sSurfTri, GL_STATIC_DRAW);
      sSurfUploaded = 1;
   }
   meshUniforms(lw, lh, sSurfH, sSurfOpacity, FALSE);
   if(sSurfOpacity >= 1.0f)
   {
      glDrawElements(GL_TRIANGLES, sSurfNTri, GL_UNSIGNED_INT, NULL);
      return;
   }
   glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
   glDrawElements(GL_TRIANGLES, sSurfNTri, GL_UNSIGNED_INT, NULL);
   glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
   glDepthMask(GL_FALSE);
   glEnable(GL_BLEND);
   glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
   glDrawElements(GL_TRIANGLES, sSurfNTri, GL_UNSIGNED_INT, NULL);
   glDisable(GL_BLEND);
   glDepthMask(GL_TRUE);
}

/************************************************************************/
/*>static void drawCartoon(int lw, int lh)
   ---------------------------------------
*//**

   \param[in]     lw       The display's width (logical pixels)
   \param[in]     lh       Its height

   The cartoon (lx_gl_cartoon()), opaque, with the scene (the depth
   test on), cut at both faces of the slab as the atoms are.

-  31.12.26 Original   By: CLAUDE
*/
static void drawCartoon(int lw, int lh)
{
   if(sCartNTri == 0) return;
   glBindVertexArray(sCartVao);
   if(!sCartUploaded)
   {
      glBindBuffer(GL_ARRAY_BUFFER, sCartVbo);
      glBufferData(GL_ARRAY_BUFFER,
                   (GLsizeiptr)(sCartN * sizeof(LxGLSurfaceVertex)),
                   sCartVerts, GL_STATIC_DRAW);
      glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                   (GLsizeiptr)(sCartNTri * sizeof(unsigned int)),
                   sCartTri, GL_STATIC_DRAW);
      sCartUploaded = 1;
   }
   meshUniforms(lw, lh, sCartH, 1.0f, TRUE);
   glDrawElements(GL_TRIANGLES, sCartNTri, GL_UNSIGNED_INT, NULL);
}

/* ----------------------------------------------------------------    */
/* Drawing                                                             */
/* ----------------------------------------------------------------    */
/************************************************************************/
/*>static void draw_scene(int w, int h, int lw, int lh)
   ----------------------------------------------------
*//**

   \param[in]     w        The width (device pixels)
   \param[in]     h        The height
   \param[in]     lw       The display's width (logical pixels)
   \param[in]     lh       Its height

   The scene and overlay into the bound framebuffer, w x h device pixels
   for a display of lw x lh logical ones

-  31.12.26 Original   By: CLAUDE
*/
static void draw_scene(int w, int h, int lw, int lh)
{
   glViewport(0, 0, w, h);
   glClearColor(bg[0], bg[1], bg[2], 1.0f);
   glClearDepth(1.0);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
   if(!ready) return;

   glBindVertexArray(vao);
   glBindBuffer(GL_ARRAY_BUFFER, vbo);
   if(uploaded != nverts || uploaded < 0)
      glBufferData(GL_ARRAY_BUFFER,
                   (GLsizeiptr)(nverts * sizeof(LxGLVertex)),
                   verts, GL_STREAM_DRAW);
   else
      glBufferSubData(GL_ARRAY_BUFFER, 0,
                      (GLsizeiptr)(nverts * sizeof(LxGLVertex)), verts);
   uploaded = nverts;
   glUseProgram(prog);
   glUniformMatrix4fv(glGetUniformLocation(prog, "view"), 1, GL_FALSE,
                      view);
   glUniform1f(glGetUniformLocation(prog, "zoom"), zoom);
   glUniform1f(glGetUniformLocation(prog, "aspect"), aspect);
   glUniform1f(glGetUniformLocation(prog, "gradual"),
               sGradual ? 1.0f : 0.0f);
   glUniform1f(glGetUniformLocation(prog, "cuenear"), sCueNear);
   glUniform1f(glGetUniformLocation(prog, "cuefar"),  sCueFar);
   glUniform2f(glGetUniformLocation(prog, "halfsize"), halfw, halfh);
   glUniform2f(glGetUniformLocation(prog, "size"), (float)lw, (float)lh);
   glUniform1f(glGetUniformLocation(prog, "slab"), sSlab);
   setLighting(prog);
   /* nearer over further (spheres where they meet, bonds inside them) */
   glEnable(GL_DEPTH_TEST);
   glDepthFunc(GL_LEQUAL);
   if(sLines)
   {
      glLineWidth(sLineWidth < sLineMax ? sLineWidth : sLineMax);
      glDrawArrays(GL_LINES, 0, sLines);
      glLineWidth(1.0f);
   }
   if(nverts > sLines)
      glDrawArrays(GL_TRIANGLES, sLines, nverts - sLines);
   drawCartoon(lw, lh);             /* Display As > Cartoon (31.12.26) */
   /* Render > Surface, over the rest; then MoGLi's own drawing, the
      labels of atoms not seen left out (30.12.26): the depths read
      before a surface seen through, which hides no atom
   */
   sSceneW    = w;
   sSceneH    = h;
   sSceneRead = FALSE;
   if(sSurfNTri > 0 && sSurfOpacity > 0.0f && sSurfOpacity < 1.0f &&
      overlay_fn)
   {
      readSceneDepth();
   }
   drawSurface(lw, lh);
   drawOverlay();
   glDisable(GL_DEPTH_TEST);
   glBindVertexArray(0);
   glUseProgram(0);
}

/************************************************************************/
/*>static gboolean on_render(GtkGLArea *area, GdkGLContext *ctx,
                             gpointer data)
   -------------------------------------------------------------
*//**

   \param[in]     area     The GL area
   \param[in]     ctx      Its context (unused)
   \param[in]     data     Unused
   \return                 Always TRUE

   The GL area's render signal: draws the scene and overlay.

-  31.12.26 Original   By: CLAUDE
*/
static gboolean on_render(GtkGLArea *area, GdkGLContext *ctx,
                          gpointer data)
{
   GtkWidget *w = GTK_WIDGET(area);
   int        s = gtk_widget_get_scale_factor(w),
              lw = gtk_widget_get_allocated_width(w),
              lh = gtk_widget_get_allocated_height(w);
   (void)ctx; (void)data;
   draw_scene(lw * s, lh * s, lw, lh);
   return(TRUE);
}

/************************************************************************/
/*>static void on_realize(GtkWidget *w, gpointer data)
   ---------------------------------------------------
*//**

   \param[in]     w        The GL area
   \param[in]     data     Unused

   The GL area's realize signal: its OpenGL objects made (a message to
   stderr if OpenGL cannot be used), and the widest line OpenGL draws
   noted.

-  31.12.26 Original   By: CLAUDE
*/
static void on_realize(GtkWidget *w, gpointer data)
{
   (void)data;
   gtk_gl_area_make_current(GTK_GL_AREA(w));
   if(gtk_gl_area_get_error(GTK_GL_AREA(w)))
   {
      fprintf(stderr, "MoGLi OpenGL: %s\n",
              gtk_gl_area_get_error(GTK_GL_AREA(w))->message);
      return;
   }
   make_objects();
   {
      GLfloat range[2] = {1.0f, 1.0f};
      glGetFloatv(GL_ALIASED_LINE_WIDTH_RANGE, range);
      sLineMax = range[1] >= 1.0f ? range[1] : 1.0f;
   }
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi display: OpenGL %s, %s\n",
              (const char *)glGetString(GL_VERSION),
              (const char *)glGetString(GL_RENDERER));
}

/************************************************************************/
/*>static void on_unrealize(GtkWidget *w, gpointer data)
   -----------------------------------------------------
*//**

   \param[in]     w        The GL area
   \param[in]     data     Unused

   The GL area's unrealize signal: its OpenGL objects freed.

-  31.12.26 Original   By: CLAUDE
*/
static void on_unrealize(GtkWidget *w, gpointer data)
{
   (void)data;
   gtk_gl_area_make_current(GTK_GL_AREA(w));
   if(gtk_gl_area_get_error(GTK_GL_AREA(w)) || !ready) return;
   glDeleteProgram(prog);
   glDeleteProgram(oprog);
   glDeleteBuffers(1, &vbo);
   glDeleteVertexArrays(1, &vao);
   glDeleteVertexArrays(1, &ovao);
   glDeleteTextures(1, &otex);
   glDeleteProgram(sSurfProg);
   glDeleteBuffers(1, &sSurfVbo);
   glDeleteBuffers(1, &sSurfEbo);
   glDeleteVertexArrays(1, &sSurfVao);
   glDeleteBuffers(1, &sCartVbo);                          /* 31.12.26 */
   glDeleteBuffers(1, &sCartEbo);
   glDeleteVertexArrays(1, &sCartVao);
   ready = 0;
}

/* ----------------------------------------------------------------    */
/* For mog_gtk.c                                                       */
/* ----------------------------------------------------------------    */
/************************************************************************/
/*>int lx_gl_available(void)
   -------------------------
*//**

   \return                 TRUE if it can

   Can the display be OpenGL? Not where GDK cannot make an OpenGL context
   (broadway)

-  31.12.26 Original   By: CLAUDE
*/
int lx_gl_available(void)
{
   GtkWidget    *probe;
   GdkGLContext *ctx;
   GError       *err = NULL;
   int           ok = 0;

   probe = gtk_window_new(GTK_WINDOW_TOPLEVEL);
   gtk_widget_realize(probe);
   ctx =
      gdk_window_create_gl_context(gtk_widget_get_window(probe), &err);
   if(ctx && gdk_gl_context_realize(ctx, &err)) ok = 1;
   if(!ok)
      fprintf(stderr, "MoGLi display: no OpenGL: %s\n",
              err ? err->message : "?");
   if(ctx) g_object_unref(ctx);
   if(err) g_error_free(err);
   gtk_widget_destroy(probe);
   return(ok);
}

/************************************************************************/
/*>GtkWidget *lx_gl_area_new(lx_gl_overlay_fn overlay)
   ---------------------------------------------------
*//**

   \param[in]     overlay  The function that gives MoGLi's own drawing
                           (the labels and text), drawn over the scene
   \return                 The GL area

   Makes the display's GL area.

-  31.12.26 Original   By: CLAUDE
*/
GtkWidget *lx_gl_area_new(lx_gl_overlay_fn overlay)
{
   GtkWidget *w = gl_area = gtk_gl_area_new();
   overlay_fn = overlay;
   gtk_gl_area_set_has_alpha(GTK_GL_AREA(w), FALSE);
   gtk_gl_area_set_has_depth_buffer(GTK_GL_AREA(w), TRUE);
   gtk_gl_area_set_required_version(GTK_GL_AREA(w), 3, 2);
   g_signal_connect(w, "realize", G_CALLBACK(on_realize), NULL);
   g_signal_connect(w, "unrealize", G_CALLBACK(on_unrealize), NULL);
   g_signal_connect(w, "render", G_CALLBACK(on_render), NULL);
   return(w);
}

/************************************************************************/
/*>int lx_gl_read(GtkWidget *area, guint32 *argb, int w, int h, int lw,
                  int lh)
   --------------------------------------------------------------------
*//**

   \param[in]     area     The GL area
   \param[out]    argb     The pixels (w x h)
   \param[in]     w        The width (device pixels)
   \param[in]     h        The height
   \param[in]     lw       The display's width (logical pixels)
   \param[in]     lh       Its height
   \return                 TRUE if read

   The display as it is now, w x h device pixels (lw x lh logical), into
   argb (0xAARRGGBB, row 0 at the top): drawn again off the screen and
   read back. FALSE if OpenGL cannot be used now

-  31.12.26 Original   By: CLAUDE
*/
int lx_gl_read(GtkWidget *area, guint32 *argb, int w, int h, int lw,
               int lh)
{
   GLuint fbo, rb, db;
   GLint  old;
   int    y;
   if(!area || !gtk_widget_get_realized(area)) return(0);
   gtk_gl_area_make_current(GTK_GL_AREA(area));
   if(gtk_gl_area_get_error(GTK_GL_AREA(area)) || !ready) return(0);
   glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old);
   glGenFramebuffers(1, &fbo);
   glBindFramebuffer(GL_FRAMEBUFFER, fbo);
   glGenRenderbuffers(1, &rb);
   glBindRenderbuffer(GL_RENDERBUFFER, rb);
   glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                             GL_RENDERBUFFER, rb);
   glGenRenderbuffers(1, &db);
   glBindRenderbuffer(GL_RENDERBUFFER, db);
   glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                             GL_RENDERBUFFER, db);
   draw_scene(w, h, lw, lh);
   glPixelStorei(GL_PACK_ALIGNMENT, 4);
   glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, argb);
   glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)old);
   glDeleteRenderbuffers(1, &rb);
   glDeleteRenderbuffers(1, &db);
   glDeleteFramebuffers(1, &fbo);
   /* GL's rows are bottom up                                          */
   for(y = 0; y < h / 2; y++)
   {
      guint32 *r1 = argb + (size_t)y * w,
              *r2 = argb + (size_t)(h - 1 - y) * w;
      int      x;
      for(x = 0; x < w; x++)
      {
         guint32 t = r1[x];
         r1[x] = r2[x] | 0xFF000000u;
         r2[x] = t | 0xFF000000u;
      }
   }
   if(h & 1)
      for(y = 0; y < w; y++)
         argb[(size_t)(h / 2) * w + y] |= 0xFF000000u;
   return(1);
}

/************************************************************************/
/*>void LxGLLineWidth(double width)
   --------------------------------
*//**

   \param[in]     width    How many pixels wide lines are to be drawn
                           (1 as usual): no wider than OpenGL can

-  28.12.26 Original   By: CLAUDE
*/
void LxGLLineWidth(double width)
{
   sLineWidth = width < 1.0 ? 1.0f : (float)width;
}

/************************************************************************/
/*>unsigned long lx_gl_background(void)
   ------------------------------------
*//**

   \return                 The background colour (0xRRGGBB)

   The scene's background colour, as last given to lx_gl_scene().

-  31.12.26 Original   By: CLAUDE
*/
unsigned long lx_gl_background(void)
{
   return(bg_rgb);
}

/* ----------------------------------------------------------------    */
/* For MoGLi (mog_gtk.h)                                               */
/* ----------------------------------------------------------------    */
/************************************************************************/
/*>void lx_gl_scene(const LxGLVertex *v, int n, int lines,
                    unsigned long background)
   -------------------------------------------------------
*//**

   \param[in]     v          The vertices
   \param[in]     n          The number of them
   \param[in]     lines      The number of them that are lines
                             (GL_LINES); the rest are triangles
   \param[in]     background The background colour (0xRRGGBB)

   The scene to draw: its vertices (copied) and background. The first
   lines vertices are GL_LINES, the rest GL_TRIANGLES.

-  31.12.26 Original   By: CLAUDE
*/
void lx_gl_scene(const LxGLVertex *v, int n, int lines,
                 unsigned long background)
{
   if(n > cap)
   {
      cap   = n + n / 2 + 64;
      verts = realloc(verts, (size_t)cap * sizeof(LxGLVertex));
      if(!verts)
      {
         cap = nverts = 0;
         return;
      }
   }
   if(n) memcpy(verts, v, (size_t)n * sizeof(LxGLVertex));
   nverts = n;
   sLines = (lines < n) ? lines : n;
   bg_rgb = background & 0xFFFFFFul;
   bg[0]  = (float)((background >> 16) & 0xFF) / 255.0f;
   bg[1]  = (float)((background >> 8) & 0xFF) / 255.0f;
   bg[2]  = (float)(background & 0xFF) / 255.0f;
   if(gl_area) gtk_widget_queue_draw(gl_area);
}

/************************************************************************/
/*>void lx_gl_view(const double m[3][4], double z, double hw, double hh,
                   double asp)
   ---------------------------------------------------------------------
*//**

   \param[in]     m        The view: rotation (3 x 3) and translation
                           (column 3)
   \param[in]     z        The zoom
   \param[in]     hw       Half the display's width (pixels)
   \param[in]     hh       Half its height
   \param[in]     asp      Its aspect ratio (Aspect)

   The view: MoGLi's coordinates turned and moved by m, z times larger;
   the pixel as MakeDispArray() makes it.

-  31.12.26 Original   By: CLAUDE
*/
void lx_gl_view(const double m[3][4], double z, double hw, double hh,
                double asp)
{
   int r, c;
   /* column-major 4 x 4: rotation (3 x 3) and translation (column 3)  */
   for(c = 0; c < 4; c++)
   {
      for(r = 0; r < 3; r++) view[c * 4 + r] = (float)m[r][c];
      view[c * 4 + 3] = c == 3 ? 1.0f : 0.0f;
   }
   zoom   = (float)z;
   halfw  = (float)hw;
   halfh  = (float)hh;
   aspect = (float)asp;
}

/************************************************************************/
/*>void lx_gl_depth_cue(int gradual, double zNear, double zFar)
   ------------------------------------------------------------
*//**

   \param[in]     gradual  TRUE: each vertex's colour from col (at
                           zNear) to dim (at zFar), in proportion to its
                           depth; FALSE: col, or dim if its atom is
                           behind the centre
   \param[in]     zNear    The view's depth (z) of the nearest atom
   \param[in]     zFar     Of the farthest

   Depth cueing's dimming, graded or a step (Set Colours' Gradual
   dimming), for the next draw.

-  27.12.26 Original   By: CLAUDE
*/
void lx_gl_depth_cue(int gradual, double zNear, double zFar)
{
   sGradual = gradual;
   sCueNear = (float)zNear;
   sCueFar  = (float)zFar;
}

/************************************************************************/
/*>void lx_gl_surface(const LxGLSurfaceVertex *v, int n,
                      const unsigned int *tri, int nTri, int changed,
                      double opacity, double h)
   ------------------------------------------------------------------
*//**

   \param[in]     v        Render > Surface's vertices (kept, not
                           copied, until the next call)
   \param[in]     n        How many
   \param[in]     tri      Its triangles: 3 vertex numbers each (kept)
   \param[in]     nTri     How many numbers (0: no surface)
   \param[in]     changed  FALSE: v and tri are as last time
   \param[in]     opacity  0 (not seen) to 1 (opaque)
   \param[in]     h        The atoms' h (MoGLi's ENTRY h)

   The surface for the next draw (mog_gtk.h).

-  29.12.26 Original   By: CLAUDE
*/
void lx_gl_surface(const LxGLSurfaceVertex *v, int n,
                   const unsigned int *tri, int nTri, int changed,
                   double opacity, double h)
{
   sSurfOpacity = (float)(opacity < 0.0 ? 0.0 :
                          opacity > 1.0 ? 1.0 : opacity);
   sSurfH       = (h > 0.0) ? (float)h : 1.0f;
   sSurfVerts   = v;
   sSurfTri     = tri;
   if(!changed && n == sSurfN && nTri == sSurfNTri) return;
   sSurfN        = (v && tri) ? n : 0;
   sSurfNTri     = (v && tri) ? nTri : 0;
   sSurfUploaded = 0;
}

/************************************************************************/
/*>void lx_gl_cartoon(const LxGLSurfaceVertex *v, int n,
                      const unsigned int *tri, int nTri, int changed,
                      double h)
   ------------------------------------------------------------------
*//**

   \param[in]     v        The cartoon's vertices (kept, not copied,
                           until the next call)
   \param[in]     n        How many
   \param[in]     tri      Its triangles: 3 vertex numbers each (kept)
   \param[in]     nTri     How many numbers (0: no cartoon)
   \param[in]     changed  FALSE: v and tri are as last time
   \param[in]     h        The atoms' h (MoGLi's ENTRY h)

   The cartoon for the next draw (mog_gtk.h). With MOG_GTK_DEBUG set,
   a new one's size is said on stderr (CARTOON: vertices triangles).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 MOG_GTK_DEBUG: its size
*/
void lx_gl_cartoon(const LxGLSurfaceVertex *v, int n,
                   const unsigned int *tri, int nTri, int changed,
                   double h)
{
   sCartH     = (h > 0.0) ? (float)h : 1.0f;
   sCartVerts = v;
   sCartTri   = tri;
   if(!changed && n == sCartN && nTri == sCartNTri) return;
   sCartN        = (v && tri) ? n : 0;
   sCartNTri     = (v && tri) ? nTri : 0;
   sCartUploaded = 0;
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "CARTOON: %d %d\n", sCartN, sCartNTri / 3);
}

/************************************************************************/
/*>void lx_gl_lighting(double ambient, double shine, double exponent,
                       const double light[3])
   ------------------------------------------------------------------
*//**

   \param[in]     ambient  The ambient light's share of a colour (0 to
                           1)
   \param[in]     shine    The highlight's strength (0: none)
   \param[in]     exponent Its sharpness (larger: smaller)
   \param[in]     light    The direct light's direction, towards it
                           (x right, y up, z towards the viewer)

   For the next draw (mog_gtk.h; Render > Spacefill Style, lighting.c).

-  29.12.26 Original   By: CLAUDE
*/
void lx_gl_lighting(double ambient, double shine, double exponent,
                    const double light[3])
{
   double length = sqrt(light[0] * light[0] + light[1] * light[1] +
                        light[2] * light[2]);
   int    i;

   sAmbient = (float)ambient;
   sShine   = (float)shine;
   sSpExp   = (float)(exponent > 1.0 ? exponent : 1.0);
   for(i = 0; i < 3 && length > 0.0; i++)
      sLight[i] = (float)(light[i] / length);
}

/************************************************************************/
/*>static void setLighting(GLuint shaders)
   ---------------------------------------
*//**

   \param[in]     shaders  The spheres' and bonds' or the surface's
                           shaders, in use

   Their lighting's uniforms, lx_gl_lighting()'s.

-  29.12.26 Original   By: CLAUDE
*/
static void setLighting(GLuint shaders)
{
   glUniform3f(glGetUniformLocation(shaders, "light"),
               sLight[0], sLight[1], sLight[2]);
   glUniform1f(glGetUniformLocation(shaders, "ambient"), sAmbient);
   glUniform1f(glGetUniformLocation(shaders, "shine"),   sShine);
   glUniform1f(glGetUniformLocation(shaders, "spexp"),   sSpExp);
}

/************************************************************************/
/*>void lx_gl_slab(double depth)
   -----------------------------
*//**

   \param[in]     depth    The panel's Slab: only what is within depth
                           A of the display's centre (the view's z,
                           -depth to depth) is drawn; 0, everything

   For the next draw (mog_gtk.h).

-  29.12.26 Original   By: CLAUDE
*/
void lx_gl_slab(double depth)
{
   sSlab = (depth > 0.0) ? (float)depth : 0.0f;
}

/************************************************************************/
/*>void lx_gl_clip(double width, double height)
   --------------------------------------------
*//**

   \param[in]     width    The panel's Clip across: only the part of
                           Render > Surface's surface within width A of
                           the display's centre (the view's x) is
                           drawn; 0, all of it
   \param[in]     height   And up (the view's y), as width

   For the next draw (mog_gtk.h). The atoms, bonds and cartoon are not
   cut: Clip takes their residues away whole (slab.c).

   Unused since Clip takes the surface's residues away whole too
   (surface.c; 02.01.27): to be purged, with the surface shader's
   clip.

-  01.01.27 Original   By: CLAUDE
-  02.01.27 The surface only   By: CLAUDE
-  02.01.27 Unused   By: CLAUDE
*/
void lx_gl_clip(double width, double height)
{
   sClip[0] = (width  > 0.0) ? (float)width  : 0.0f;
   sClip[1] = (height > 0.0) ? (float)height : 0.0f;
}
