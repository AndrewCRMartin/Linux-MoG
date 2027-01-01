/************************************************************************/
/**

   Program:    MoGLi
   \file       session.c

   \version    V1.2.0
   \date       01.01.27
   \brief      File > Load, Save and Save As: a session file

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
   A session file is a macro, of commands (.mogli) or Lua (.lua), that
   reads the structure again and makes it as it is shown now: File >
   Save and Save As write one, File > Load runs one (docs/macros.md).

   It sets the display's settings (the colours, depth cueing, the
   sizes, the lighting, the labels' style), then reads the structure
   from the file it was read from (OPENPDB, OPENCSSR or OPENMOG), and
   the fragments added to it (ADDFRAGMENT). What has been changed
   since (Modify's Torsion, Move Group, bonds and Change Label) is
   done again atom by atom: ATOMXYZ, CHANGELABEL, BOND and UNBOND, the
   atoms numbered in the file's order (#n). If atoms have been
   removed (Kill Unlinked) the molecule itself is saved (a MoG file of
   the session's name) and read instead.

   Then Display As, each atom's style and Atoms (ATOMDISPLAY), colour
   (ATOMCOLOUR, a run of atoms at a time) and label, the colours of
   bonds not the colour of the atom that holds them (BONDCOLOUR), the
   hydrogens and waters, Atom Selection, the view (VIEW: the rotation,
   move and zoom from the view as read, which Reset View gives), the
   slab and the surface.

   The file read is kept by LxSessionRead() (rou1.c's Open, Add
   Fragment and the command line), with its atoms as read, to which
   the atoms now are compared.

**************************************************************************

   Usage:
   ======
   LxSessionLoad(), LxSessionSave(), LxSessionSaveAs(): the menu items
   (main.c). LxCmdSession(): the commands (keywords.c's sActions[]).

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE
-  V1.1.0    01.01.27 File > View > Load and Save (LX_PATH_VIEW)
                      By: CLAUDE
-  V1.2.0    01.01.27 CLIP: Clip's limits   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>
#include <glib.h>

#include "includes.h"
#include "mog.h"
#include "menudefs.h"
#include "protos.h"
#include "keywords.h"
#include "atomsel.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_SESS_PATH   1024        /* a session file's name            */
#define LX_SESS_FRAGS  32          /* fragments kept                   */
#define LX_SESS_SAME   1.0e-4      /* A: a coordinate as read          */
#define LX_SESS_MSG    200         /* an error's room                  */
#define LX_SESS_ROT    1.0e-3      /* VIEW's matrix: a rotation        */
#define LX_SESS_FIT    1.0e-3      /* A: ATOMXYZ's view still right    */

/* A file being written: commands, or Lua                              */
typedef struct
{
   FILE *fp;
   int   lua;
}  LXSESSOUT;

/* A bond: its atoms (a < b)                                           */
typedef struct
{
   int a, b;
}  LXBOND;

/************************************************************************/
/* Globals
*/
/* The structure read: its file and type (LX_SESS_MOG ...; -1: none);
   the fragments added, with RENUMBER as it was then; its atoms as read
   (the whole molecule, sNRead); sChanged: atoms removed since
*/
static char   sSource[LX_SESS_PATH];
static int    sSourceType = -1;
static char   sFrags[LX_SESS_FRAGS][LX_SESS_PATH];
static int    sFragRenum[LX_SESS_FRAGS];
static int    sNFrags     = 0;
static int    sChanged    = FALSE;
static ENTRY *sRead       = NULL;
static int    sNRead      = 0;

/* The session file: Save's (none until Save As or Load)               */
static char   sName[LX_SESS_PATH] = "";

/* The bonds made since the structure was read: their colours saved    */
static LXBOND *sNewBonds  = NULL;
static int     sNNewBonds = 0;

/* ATOMXYZ's view (true coordinates to the atoms' x, y, z), kept while
   it is still right
*/
static REAL   sFitRot[3][3], sFitShift[3];
static int    sFitKept = FALSE;

static char   sMsg[LX_SESS_MSG];

/* The words the commands take, in the order of the values they are    */
static const char *const sStyleWords[] = {"DEFAULT", "WIREFRAME",
   "BALLSTICK", "CPK", "CARTOON", "WORMS", NULL};
static const char *const sSelWords[] = {"ALL", "NOWATERS",
   "NOHYDROGENS", "CABACKBONE", "NCAC", "NCACO", NULL};
static const char *const sSelectWords[] = {"ALL", "CA", "NCAC",
   "NCACO"};
static const char *const sSurfaceWords[] = {"NONE", "VDW",
   "ACCESSIBLE", "CONNOLLY"};

/************************************************************************/
/* Prototypes
*/
static int  wordIn(const char *text, const char *const *words);
static int  sessionKind(const char *file);
static int  shortPath(const char *file, char *out);
static void put(LXSESSOUT *out, const char *key, const char *types,
                ...);
static void putText(LXSESSOUT *out, const char *text, int first);
static void note(LXSESSOUT *out, const char *text);
static const char *colourText(int colour);
static void writeSettings(LXSESSOUT *out);
static int  writeOpen(LXSESSOUT *out, const char *file);
static int  writeMoG(LXSESSOUT *out, const char *file);
static int  bondsOf(const ENTRY *m, int n, LXBOND **bonds);
static int  compareBonds(const void *one, const void *two);
static void writeAtomEdits(LXSESSOUT *out);
static void writeBondEdits(LXSESSOUT *out);
static void writeStyles(LXSESSOUT *out);
static int  cpkRun(int j, int *end);
static void writeColours(LXSESSOUT *out);
static void writeLabels(LXSESSOUT *out);
static int  viewOf(REAL rot[3][3], REAL shift[3]);
static void writeView(LXSESSOUT *out, int sel);
static void writeSurface(LXSESSOUT *out);
static const char *writeSession(const char *file);
static int  loadSession(const char *file);
static int  atomNumber(const char *text, int *atom);
static int  atomsReady(int setup);
static int  cmdView(int setup);
static int  cmdAtomXyz(int setup);
static int  cmdAtomColour(int setup);
static int  cmdBondColour(int setup);
static int  cmdAtomDisplay(int setup);
static int  cmdSaveLoad(int key, int setup);

/************************************************************************/
/*>void LxSessionRead(const char *file, int type, int added)
   ---------------------------------------------------------
*//**

   \param[in]     file     The file read
   \param[in]     type     Its type: LX_SESS_MOG, LX_SESS_PDB or
                           LX_SESS_CSSR
   \param[in]     added    TRUE: a fragment added to the molecule (Add
                           Fragment), a MoG file

   A structure has been read: its file kept, and its atoms as read
   (the fragment's after those before, which are kept as they were
   read). A structure read in place of the last is a new session: Save
   asks for its name.

-  31.12.26 Original   By: CLAUDE
*/
void LxSessionRead(const char *file, int type, int added)
{
   ENTRY *m = mol, *more;
   int    n = NAtom, from = 0;
   char  *path = g_canonicalize_filename(file, NULL);

   if(added && sSourceType < 0) added = FALSE;    /* nothing before it */
   lx_sel_full(&m, &n);
   if(!added)
   {
      g_strlcpy(sSource, path, sizeof(sSource));
      sSourceType = type;
      sNFrags     = 0;
      sChanged    = FALSE;
      sName[0]    = '\0';
   }
   else if(sNFrags < LX_SESS_FRAGS && n >= sNRead)
   {
      g_strlcpy(sFrags[sNFrags], path, sizeof(sFrags[0]));
      sFragRenum[sNFrags++] = RenumFlag;
      from = sNRead;                   /* the atoms before: as read    */
   }
   else
   {
      sChanged = TRUE;                 /* too many: the molecule saved */
   }
   g_free(path);
   if((more = (ENTRY *)realloc(sRead, (n > 0 ? n : 1) * sizeof(ENTRY)))
      == NULL)
   {
      sChanged = TRUE;
      return;
   }
   sRead = more;
   if(n > from)
      memcpy(sRead + from, m + from, (n - from) * sizeof(ENTRY));
   sNRead = n;
}

/************************************************************************/
/*>void LxSessionChanged(void)
   ---------------------------
*//**

   Atoms have been removed (Modify > Kill Unlinked): they are no longer
   those read, so File > Save saves the molecule itself.

-  31.12.26 Original   By: CLAUDE
*/
void LxSessionChanged(void)
{
   sChanged = TRUE;
}

/************************************************************************/
/*>static int wordIn(const char *text, const char *const *words)
   -------------------------------------------------------------
*//**

   \param[in]     text     A parameter
   \param[in]     words    The words it may be (NULL at the end)
   \return                 Its number in words (any case); -1 if none

-  31.12.26 Original   By: CLAUDE
*/
static int wordIn(const char *text, const char *const *words)
{
   int i;

   for(i = 0; words[i]; i++)
   {
      if(!strcasecmp(text, words[i])) return(i);
   }
   return(-1);
}

/************************************************************************/
/*>static int sessionKind(const char *file)
   ----------------------------------------
*//**

   \param[in]     file     A session file's name
   \return                 0 for commands (.mogli), 1 for Lua (.lua), -1
                           for neither (any case)

-  31.12.26 Original   By: CLAUDE
*/
static int sessionKind(const char *file)
{
   char *lower = g_ascii_strdown(file, -1);
   int   kind  = g_str_has_suffix(lower, ".mogli") ? 0 :
                 g_str_has_suffix(lower, ".lua")   ? 1 : -1;

   g_free(lower);
   return(kind);
}

/************************************************************************/
/*>static int shortPath(const char *file, char *out)
   -------------------------------------------------
*//**

   \param[in]     file     A file's name, in full
   \param[out]    out      It, as a command can take it (SMALLBUFF)
   \return                 FALSE (sMsg says why) if it is too long

   A command's file name is SMALLBUFF - 1 characters at most: the name
   in full, else from the current directory, if it is in it.

-  31.12.26 Original   By: CLAUDE
*/
static int shortPath(const char *file, char *out)
{
   char *cwd = g_get_current_dir();
   int   n   = (int)strlen(cwd);

   if(strlen(file) >= SMALLBUFF && !strncmp(file, cwd, n) &&
      file[n] == '/')
      file += n + 1;
   g_free(cwd);
   if(strlen(file) >= SMALLBUFF || strchr(file, '"'))
   {
      snprintf(sMsg, sizeof(sMsg), "A file's name is %d characters at "
               "most, without \": %.60s", SMALLBUFF - 1, file);
      return(FALSE);
   }
   strcpy(out, file);
   return(TRUE);
}

/************************************************************************/
/*>static void putText(LXSESSOUT *out, const char *text, int first)
   ----------------------------------------------------------------
*//**

   \param[in]     out      The file
   \param[in]     text     A parameter, a string
   \param[in]     first    TRUE if it is the first

   Writes it: for commands, after a space, in quotes if it has spaces
   in it or is empty; for Lua, a string, after a comma but the first.

-  31.12.26 Original   By: CLAUDE
*/
static void putText(LXSESSOUT *out, const char *text, int first)
{
   const char *c;

   if(!out->lua)
   {
      if(!text[0] || strpbrk(text, " \t"))
         fprintf(out->fp, " \"%s\"", text);
      else
         fprintf(out->fp, " %s", text);
      return;
   }
   fprintf(out->fp, "%s\"", first ? "" : ", ");
   for(c = text; *c; c++)
   {
      if(*c == '"' || *c == '\\') fputc('\\', out->fp);
      fputc(*c, out->fp);
   }
   fputc('"', out->fp);
}

/************************************************************************/
/*>static void put(LXSESSOUT *out, const char *key, const char *types,
                   ...)
   -------------------------------------------------------------------
*//**

   \param[in]     out      The file
   \param[in]     key      A command (its name in capitals)
   \param[in]     types    Its parameters' types, a letter each: s a
                           string, i an int, f a double (6 figures), x
                           a double (5 places), r a double (10 figures)
   \param[in]     ...      The parameters

   Writes the command: KEY a b c, or mog.key(a, b, c) for Lua.

-  31.12.26 Original   By: CLAUDE
*/
static void put(LXSESSOUT *out, const char *key, const char *types,
                ...)
{
   va_list     args;
   const char *t;
   char        number[40];
   int         i;

   va_start(args, types);
   if(out->lua)
   {
      fputs("mog.", out->fp);
      for(i = 0; key[i]; i++)
         fputc(tolower((unsigned char)key[i]), out->fp);
      fputc('(', out->fp);
   }
   else
   {
      fputs(key, out->fp);
   }
   for(t = types; *t; t++)
   {
      if(*t == 's')
      {
         putText(out, va_arg(args, const char *), t == types);
         continue;
      }
      if(*t == 'i')      sprintf(number, "%d", va_arg(args, int));
      else if(*t == 'f') sprintf(number, "%g", va_arg(args, double));
      else if(*t == 'x') sprintf(number, "%.5f", va_arg(args, double));
      else               sprintf(number, "%.10g", va_arg(args, double));
      fprintf(out->fp, out->lua ? "%s%s" : " %s%s",
              (out->lua && t != types) ? ", " : "", number);
   }
   fputs(out->lua ? ")\n" : "\n", out->fp);
   va_end(args);
}

/************************************************************************/
/*>static void note(LXSESSOUT *out, const char *text)
   --------------------------------------------------
*//**

   \param[in]     out      The file
   \param[in]     text     A comment

   Writes a comment line: ! for commands, -- for Lua.

-  31.12.26 Original   By: CLAUDE
*/
static void note(LXSESSOUT *out, const char *text)
{
   fprintf(out->fp, "%s %s\n", out->lua ? "--" : "!", text);
}

/************************************************************************/
/*>static const char *colourText(int colour)
   -----------------------------------------
*//**

   \param[in]     colour   A colour (LX_RGB | 0xRRGGBB, or 0-15)
   \return                 It as #RRGGBB (a static buffer)

-  31.12.26 Original   By: CLAUDE
*/
static const char *colourText(int colour)
{
   static char text[8];

   sprintf(text, "#%06lX", lx_rgb(colour) & 0xFFFFFFUL);
   return(text);
}

/************************************************************************/
/*>static void writeSettings(LXSESSOUT *out)
   -----------------------------------------
*//**

   \param[in]     out      The file

   The display's settings: the colours (the drawing colour too, which
   the atoms read take), the labels' style, depth cueing, the sizes,
   the lighting, the cartoon's settings, and the longest bond.

-  31.12.26 Original   By: CLAUDE
*/
static void writeSettings(LXSESSOUT *out)
{
   int shine, ambient, lr, ud;

   put(out, "BACKCOLOUR", "s", colourText(LxBackground));
   put(out, "COLOUR", "s", colourText(gDrawColour));
   put(out, "LABELPEN", "s", colourText(labelpen));
   put(out, "LABELFONT", "s", labelfont);
   put(out, "LABELSIZE", "i", labelsize);
   put(out, gLabelHide ? "HIDELABELS" : "NOHIDELABELS", "");
   put(out, DepthCueFlag ? "DEPTHCUE" : "NODEPTHCUE", "");
   put(out, "DIMMING", "i", LxDimming);
   put(out, "DIMSTYLE", "s", gGradualDim ? "GRADUAL" : "STEP");
   put(out, "BALLRADIUS", "f", (double)gBallRadius);
   put(out, "STICKRADIUS", "f", (double)gStickRadius[LX_STICK_BALL]);
   put(out, "WIRERADIUS", "f", (double)gStickRadius[LX_STICK_WIRE]);
   put(out, "BACKBONERADIUS", "f",
       (double)gStickRadius[LX_STICK_TRACE]);
   LxGetLighting(&shine, &ambient, &lr, &ud);
   put(out, "SHININESS", "i", shine);
   put(out, "AMBIENTLIGHT", "i", ambient);
   put(out, "LIGHTPOSITION", "ii", lr, ud);
   put(out, "HELIXRADIUS", "f", (double)gHelixRadius);
   put(out, "STRANDWIDTH", "f", (double)gStrandWidth);
   put(out, "STRANDTHICK", "f", (double)gStrandThick);
   put(out, "COILRADIUS", "f", (double)gCoilRadius);
   put(out, LxLowerCaseCoil() ? "LOWERCOIL" : "NOLOWERCOIL", "");
   put(out, "MAXBOND", "f", (double)MaxLen);
}

/************************************************************************/
/*>static int writeOpen(LXSESSOUT *out, const char *file)
   ------------------------------------------------------
*//**

   \param[in]     out      The file
   \param[in]     file     The session file's name
   \return                 1 if the structure's own file is read (its
                           changes since to be written), 0 if the
                           molecule is saved and read instead, -1 for
                           an error (sMsg)

   The structure read: its file, then each fragment added (with
   RENUMBER as it was). All its atoms are shown (SELECT ALL), but for a
   CSSR file's, which has only those.

-  31.12.26 Original   By: CLAUDE
*/
static int writeOpen(LXSESSOUT *out, const char *file)
{
   static const char *const opens[] = {"OPENMOG", "OPENPDB",
                                       "OPENCSSR"};
   char path[SMALLBUFF];
   int  i;

   if(sChanged || sSourceType < 0 || sRead == NULL || sNRead != NAtom)
      return(writeMoG(out, file));
   if(!shortPath(sSource, path)) return(-1);
   put(out, opens[sSourceType], "s", path);
   if(sSourceType != LX_SESS_CSSR) put(out, "SELECT", "s", "ALL");
   for(i = 0; i < sNFrags; i++)
   {
      if(!shortPath(sFrags[i], path)) return(-1);
      put(out, sFragRenum[i] ? "RENUMBER" : "NORENUMBER", "");
      put(out, "ADDFRAGMENT", "s", path);
   }
   if(sNFrags) put(out, RenumFlag ? "RENUMBER" : "NORENUMBER", "");
   return(1);
}

/************************************************************************/
/*>static int writeMoG(LXSESSOUT *out, const char *file)
   -----------------------------------------------------
*//**

   \param[in]     out      The file
   \param[in]     file     The session file's name
   \return                 0, or -1 for an error (sMsg)

   The molecule saved as it is, a MoG file of the session's name
   (x.mogli's x.mog), which the session reads.

-  31.12.26 Original   By: CLAUDE
*/
static int writeMoG(LXSESSOUT *out, const char *file)
{
   struct FileHandle *fh;
   char  *mog, *name, path[SMALLBUFF];
   int    ok, cut;

   cut  = (int)strlen(file) - (sessionKind(file) == 1 ? 4 : 6);
   name = g_strdup_printf("%.*s.mog", cut > 0 ? cut : 0, file);
   mog  = g_canonicalize_filename(name, NULL);      /* in full         */
   g_free(name);
   ok   = shortPath(mog, path);
   if(ok && (fh = (struct FileHandle *)Open(mog, MODE_NEWFILE)) == NULL)
   {
      snprintf(sMsg, sizeof(sMsg), "Unable to write %.120s", mog);
      ok = FALSE;
   }
   else if(ok)
   {
      WriteCoords(fh);
      Close((BPTR)fh);
      note(out, "The molecule (changed since it was read), as saved");
      put(out, "OPENMOG", "s", path);
      put(out, "SELECT", "s", "ALL");
   }
   g_free(mog);
   return(ok ? 0 : -1);
}

/************************************************************************/
/*>static int bondsOf(const ENTRY *m, int n, LXBOND **bonds)
   ---------------------------------------------------------
*//**

   \param[in]     m        Atoms
   \param[in]     n        How many
   \param[out]    bonds    Their bonds, sorted (to free); NULL if none
   \return                 How many

-  31.12.26 Original   By: CLAUDE
*/
static int bondsOf(const ENTRY *m, int n, LXBOND **bonds)
{
   int j, k, b, count = 0;

   *bonds = (LXBOND *)malloc((n > 0 ? n : 1) * MAXLINK * sizeof(LXBOND));
   if(*bonds == NULL) return(0);
   for(j = 0; j < n; j++)
   {
      for(k = 0; k < MAXLINK && m[j].link[k]; k++)
      {
         b = j + m[j].link[k];
         (*bonds)[count].a   = j < b ? j : b;
         (*bonds)[count++].b = j < b ? b : j;
      }
   }
   qsort(*bonds, count, sizeof(LXBOND), compareBonds);
   return(count);
}

/************************************************************************/
/*>static int compareBonds(const void *one, const void *two)
   ---------------------------------------------------------
*//**

   \param[in]     one      A bond (LXBOND)
   \param[in]     two      Another
   \return                 <0, 0 or >0: the order they sort in

-  31.12.26 Original   By: CLAUDE
*/
static int compareBonds(const void *one, const void *two)
{
   const LXBOND *x = (const LXBOND *)one, *y = (const LXBOND *)two;

   return(x->a != y->a ? x->a - y->a : x->b - y->b);
}

/************************************************************************/
/*>static void writeAtomEdits(LXSESSOUT *out)
   ------------------------------------------
*//**

   \param[in]     out      The file

   The atoms changed since they were read: those moved (Torsion, Move
   Group) where they are now, true coordinates (ATOMXYZ); those
   relabelled (Change Label) as they are (CHANGELABEL).

-  31.12.26 Original   By: CLAUDE
*/
static void writeAtomEdits(LXSESSOUT *out)
{
   char atom[16];
   int  j;

   for(j = 0; j < NAtom; j++)
   {
      if(fabs(mol[j].truex - sRead[j].truex) > LX_SESS_SAME ||
         fabs(mol[j].truey - sRead[j].truey) > LX_SESS_SAME ||
         fabs(mol[j].truez - sRead[j].truez) > LX_SESS_SAME)
         put(out, "ATOMXYZ", "ixxx", j + 1, (double)mol[j].truex,
             (double)mol[j].truey, (double)mol[j].truez);
      if(strcmp(mol[j].atnam, sRead[j].atnam) ||
         strcmp(mol[j].resnam, sRead[j].resnam) ||
         strcmp(mol[j].chain, sRead[j].chain) ||
         mol[j].resnum != sRead[j].resnum)
      {
         sprintf(atom, "#%d", j + 1);
         put(out, "CHANGELABEL", "sssis", atom, mol[j].atnam,
             mol[j].resnam, mol[j].resnum,
             mol[j].chain[0] ? mol[j].chain : "-");
      }
   }
}

/************************************************************************/
/*>static void writeBondEdits(LXSESSOUT *out)
   ------------------------------------------
*//**

   \param[in]     out      The file

   The bonds broken since the structure was read (UNBOND), and those
   made (BOND; kept in sNewBonds, for their colours).

-  31.12.26 Original   By: CLAUDE
*/
static void writeBondEdits(LXSESSOUT *out)
{
   LXBOND *was, *now;
   int     nWas = bondsOf(sRead, sNRead, &was),
           nNow = bondsOf(mol, NAtom, &now), i = 0, k = 0, order;
   char    one[16], two[16];

   free(sNewBonds);
   sNewBonds  = (LXBOND *)malloc((nNow > 0 ? nNow : 1) * sizeof(LXBOND));
   sNNewBonds = 0;
   while(i < nWas || k < nNow)
   {
      order = (i == nWas) ? 1 : (k == nNow) ? -1
                                : compareBonds(&was[i], &now[k]);
      if(order == 0)
      {
         i++;
         k++;
         continue;
      }
      if(order < 0)
      {
         sprintf(one, "#%d", was[i].a + 1);
         sprintf(two, "#%d", was[i++].b + 1);
         put(out, "UNBOND", "ss", one, two);
         continue;
      }
      sprintf(one, "#%d", now[k].a + 1);
      sprintf(two, "#%d", now[k].b + 1);
      put(out, "BOND", "ss", one, two);
      if(sNewBonds) sNewBonds[sNNewBonds++] = now[k];
      k++;
   }
   free(was);
   free(now);
}

/************************************************************************/
/*>static void writeStyles(LXSESSOUT *out)
   ---------------------------------------
*//**

   \param[in]     out      The file

   Display As (which makes every atom its style), then the atoms of
   another style or Atoms (Style and Colours'), a run at a time
   (ATOMDISPLAY first last style atoms).

-  31.12.26 Original   By: CLAUDE
*/
static void writeStyles(LXSESSOUT *out)
{
   static const char *const displayAs[] = {"WIREFRAME", "BALLSTICK",
                                           "CPK", "CARTOON", "WORMS"};
   int j, first;

   if(gDisplayAs >= LX_WIREFRAME && gDisplayAs <= LX_WORMS)
      put(out, "DISPLAYAS", "s", displayAs[gDisplayAs]);
   for(j = 0; j < NAtom; j = first)
   {
      first = j + 1;
      if(mol[j].style == 0 && mol[j].sel == LX_SEL_ALL) continue;
      while(first < NAtom && mol[first].style == mol[j].style &&
            mol[first].sel == mol[j].sel)
         first++;
      if(mol[j].style >= 0 && mol[j].style <= LX_WORMS + 1 &&
         mol[j].sel >= LX_SEL_ALL && mol[j].sel <= LX_SEL_NCACO)
         put(out, "ATOMDISPLAY", "iiss", j + 1, first,
             sStyleWords[mol[j].style], sSelWords[mol[j].sel]);
   }
}

/************************************************************************/
/*>static int cpkRun(int j, int *end)
   ----------------------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \param[out]    end      The atom after the run of atoms from j each
                           its element's colour (CPK's)
   \return                 TRUE if that run is of more than one colour:
                           CPK colouring; FALSE for atoms of one colour
                           (an atom or a run that has its element's
                           colour, but was coloured as any other)

-  31.12.26 Original   By: CLAUDE
*/
static int cpkRun(int j, int *end)
{
   unsigned long colour = lx_rgb(mol[j].atcol);
   int           k, mixed = FALSE;

   for(k = j; k < NAtom; k++)
   {
      if(lx_rgb(mol[k].atcol) != lx_rgb(LxAtomTypeColour(k))) break;
      if(lx_rgb(mol[k].atcol) != colour) mixed = TRUE;
   }
   *end = k;
   return(mixed);
}

/************************************************************************/
/*>static void writeColours(LXSESSOUT *out)
   ----------------------------------------
*//**

   \param[in]     out      The file

   Each atom's colour, a run of atoms of one colour at a time
   (ATOMCOLOUR first last colour; CPK for a run each of its element's
   colour, of more than one element: cpkRun()), which colours the
   bonds each holds; then each bond of another colour, and each made
   since the structure was read (BONDCOLOUR).

-  31.12.26 Original   By: CLAUDE
-  31.12.26 CPK only for a run of atoms of more than one colour (not
            an atom alone that has its element's)   By: CLAUDE
*/
static void writeColours(LXSESSOUT *out)
{
   unsigned long colour;
   LXBOND        bond;
   int           j, k, first, cpk, other;

   for(j = 0; j < NAtom; j = first)
   {
      colour = lx_rgb(mol[j].atcol);
      cpk    = cpkRun(j, &first);
      if(!cpk)
      {
         for(first = j + 1; first < NAtom &&
             lx_rgb(mol[first].atcol) == colour; first++);
      }
      put(out, "ATOMCOLOUR", "iis", j + 1, first,
          cpk ? "CPK" : colourText(mol[j].atcol));
   }
   for(j = 0; j < NAtom; j++)
   {
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
      {
         other  = j + mol[j].link[k];
         bond.a = j < other ? j : other;
         bond.b = j < other ? other : j;
         if(lx_rgb(mol[j].colour[k]) != lx_rgb(mol[j].atcol) ||
            (sNewBonds && bsearch(&bond, sNewBonds, sNNewBonds,
                                  sizeof(LXBOND), compareBonds)))
            put(out, "BONDCOLOUR", "iis", bond.a + 1, bond.b + 1,
                colourText(mol[j].colour[k]));
      }
   }
}

/************************************************************************/
/*>static void writeLabels(LXSESSOUT *out)
   ---------------------------------------
*//**

   \param[in]     out      The file

   The atoms labelled (LABEL #n), and the hydrogens and waters shown or
   hidden.

-  31.12.26 Original   By: CLAUDE
*/
static void writeLabels(LXSESSOUT *out)
{
   char atom[16];
   int  j;

   for(j = 0; j < NAtom; j++)
   {
      if(!mol[j].label) continue;
      sprintf(atom, "#%d", j + 1);
      put(out, "LABEL", "s", atom);
   }
   put(out, LxShowH ? "HYDROGENS" : "NOHYDROGENS", "");
   put(out, LxShowWater ? "WATERS" : "NOWATERS", "");
}

/************************************************************************/
/*>static int viewOf(REAL rot[3][3], REAL shift[3])
   ------------------------------------------------
*//**

   \param[out]    rot      The rotation ...
   \param[out]    shift    ... and shift that take the atoms' true
                           coordinates to where they are shown (x, y,
                           z): rot true + shift
   \return                 FALSE if there are no atoms

   Fitted (matfit(), as Calculate > View does) over all the atoms; the
   view given to them first (LxGLBake()).

-  31.12.26 Original   By: CLAUDE
*/
static int viewOf(REAL rot[3][3], REAL shift[3])
{
   COOR  *from, *to;
   REAL   c1[3] = {0.0, 0.0, 0.0}, c2[3] = {0.0, 0.0, 0.0}, rm[3][3],
          err[2] = {0.0, 0.0}, d;
   int    j, i, k, t, n = NAtom;

   if(n < 1) return(FALSE);
   from = (COOR *)malloc(n * sizeof(COOR));
   to   = (COOR *)malloc(n * sizeof(COOR));
   if(from == NULL || to == NULL)
   {
      free(from);
      free(to);
      return(FALSE);
   }
   for(j = 0; j < n; j++)
   {
      c1[0] += mol[j].truex;
      c1[1] += mol[j].truey;
      c1[2] += mol[j].truez;
      c2[0] += mol[j].x;
      c2[1] += mol[j].y;
      c2[2] += mol[j].z;
   }
   for(i = 0; i < 3; i++)
   {
      c1[i] /= n;
      c2[i] /= n;
   }
   for(j = 0; j < n; j++)
   {
      from[j].x = mol[j].truex - c1[0];
      from[j].y = mol[j].truey - c1[1];
      from[j].z = mol[j].truez - c1[2];
      to[j].x   = mol[j].x - c2[0];
      to[j].y   = mol[j].y - c2[1];
      to[j].z   = mol[j].z - c2[2];
   }
   if(n < 2 || !matfit(from, to, rm, n, 0, NULL, 0, 0))
      for(i = 0; i < 3; i++)
         for(k = 0; k < 3; k++) rm[i][k] = (i == k);
   /* rm, or its transpose: whichever takes the atoms where they are   */
   for(t = 0; t < 2; t++)
      for(j = 0; j < n; j++)
         for(i = 0; i < 3; i++)
         {
            REAL r0 = t ? rm[0][i] : rm[i][0],
                 r1 = t ? rm[1][i] : rm[i][1],
                 r2 = t ? rm[2][i] : rm[i][2],
                 want = i == 0 ? to[j].x : i == 1 ? to[j].y : to[j].z;
            d = r0 * from[j].x + r1 * from[j].y + r2 * from[j].z - want;
            err[t] += d * d;
         }
   for(i = 0; i < 3; i++)
      for(k = 0; k < 3; k++)
         rot[i][k] = (err[1] < err[0]) ? rm[k][i] : rm[i][k];
   for(i = 0; i < 3; i++)
      shift[i] = c2[i] - (rot[i][0] * c1[0] + rot[i][1] * c1[1] +
                          rot[i][2] * c1[2]);
   free(from);
   free(to);
   return(TRUE);
}

/************************************************************************/
/*>static void writeView(LXSESSOUT *out, int sel)
   ----------------------------------------------
*//**

   \param[in]     out      The file
   \param[in]     sel      Render > Atom Selection's item (0 All atoms
                           ... 3)

   Atom Selection, the view (VIEW: the rotation, move and zoom from the
   view as read), the slab and Clip's limits (CLIP).

-  31.12.26 Original   By: CLAUDE
-  01.01.27 CLIP   By: CLAUDE
*/
static void writeView(LXSESSOUT *out, int sel)
{
   REAL rot[3][3], shift[3], off[3], scale, move[3];
   int  i;

   if(sel > 0 && sel < 4) put(out, "SELECT", "s", sSelectWords[sel]);
   if(viewOf(rot, shift))
   {
      LxInitialViewGet(off, &scale);
      /* x = rot (true - off) + move: from the view as read            */
      for(i = 0; i < 3; i++)
         move[i] = shift[i] + rot[i][0] * off[0] + rot[i][1] * off[1] +
                   rot[i][2] * off[2];
      put(out, "VIEW", "rrrrrrrrrrrrr",
          (double)rot[0][0], (double)rot[0][1], (double)rot[0][2],
          (double)rot[1][0], (double)rot[1][1], (double)rot[1][2],
          (double)rot[2][0], (double)rot[2][1], (double)rot[2][2],
          (double)move[0], (double)move[1], (double)move[2],
          (double)((1.0 / scale) / mol[0].h));
   }
   put(out, "SLAB", "f", LxSlabDepth());
   put(out, "CLIP", "ff", LxClipWidth(LX_CLIP_X),
       LxClipWidth(LX_CLIP_Y));                           /* 01.01.27  */
}

/************************************************************************/
/*>static void writeSurface(LXSESSOUT *out)
   ----------------------------------------
*//**

   \param[in]     out      The file

   Render > Surface's settings, then its surface (made last, once).

-  31.12.26 Original   By: CLAUDE
*/
static void writeSurface(LXSESSOUT *out)
{
   LXSURFSET set;

   LxSurfaceGet(&set);
   put(out, "PROBE", "f", set.probe);
   put(out, "TRANSPARENCY", "i", set.clear);
   put(out, "SURFACECOLOUR", "s", set.byAtom ? "ATOMS"
                                            : colourText(set.colour));
   put(out, set.all ? "SURFACEALL" : "NOSURFACEALL", "");
   if(set.type > LX_SURFACE_NONE && set.type <= LX_SURFACE_SES)
      put(out, "SURFACE", "s", sSurfaceWords[set.type]);
}

/************************************************************************/
/*>static const char *writeSession(const char *file)
   -------------------------------------------------
*//**

   \param[in]     file     The session file (.mogli: commands; .lua:
                           Lua)
   \return                 NULL, or what is wrong (the file is then
                           removed)

   Writes the session: the settings, the structure read and its changes
   since, its styles, colours and labels, Atom Selection, the view,
   slab and surface. The whole molecule is shown meanwhile, if a part
   is (Atom Selection), so that all its atoms are saved.

-  31.12.26 Original   By: CLAUDE
*/
static const char *writeSession(const char *file)
{
   LXSESSOUT out;
   int       sel, edits;

   if(NAtom <= 0) return("There is no molecule to save");
   if(DoGroups || DoTorsion)
      return("Finish Move Group or Torsion first");
   if((out.fp = fopen(file, "w")) == NULL)
   {
      snprintf(sMsg, sizeof(sMsg), "Unable to write %.150s", file);
      return(sMsg);
   }
   out.lua = (sessionKind(file) == 1);
   if((sel = LxAtomSelection()) != 0) LxSelectAtoms(0);
   LxGLBake();
   note(&out, "MoGLi session (File > Save): File > Load reads it");
   writeSettings(&out);
   if((edits = writeOpen(&out, file)) >= 0)
      put(&out, "SURFACE", "s", "NONE");     /* made once, at the end  */
   if(edits == 1)
   {
      writeAtomEdits(&out);
      writeBondEdits(&out);
   }
   else
   {
      sNNewBonds = 0;
   }
   if(edits >= 0)
   {
      writeStyles(&out);
      writeColours(&out);
      writeLabels(&out);
      writeView(&out, sel);
      writeSurface(&out);
   }
   if(sel) LxSelectAtoms(sel);
   if(fclose(out.fp) != 0 && edits >= 0)
   {
      snprintf(sMsg, sizeof(sMsg), "Unable to write %.150s", file);
      edits = -1;
   }
   if(edits < 0) remove(file);
   return(edits < 0 ? sMsg : NULL);
}

/************************************************************************/
/*>static int loadSession(const char *file)
   ----------------------------------------
*//**

   \param[in]     file     A session file (.mogli or .lua)
   \return                 TRUE if it ran without an error

   Runs it (as Macros > Run), stopping at its first error (a structure
   that is not there, say): the status bar says so. Then it is the
   session File > Save saves to.

-  31.12.26 Original   By: CLAUDE
*/
static int loadSession(const char *file)
{
   int before = LxKeywordStopOnError(TRUE), failed;

   LxRunMacro(file);
   failed = LxKeywordFailed();
   LxKeywordStopOnError(before);
   if(failed)
   {
      LxStatusUntilPress("File > Load stopped at an error");
      return(FALSE);
   }
   g_strlcpy(sName, file, sizeof(sName));
   return(TRUE);
}

/************************************************************************/
/*>void LxSessionLoad(void)
   ------------------------
*//**

   File > Load: a session file (.mogli or .lua) run.

-  31.12.26 Original   By: CLAUDE
*/
void LxSessionLoad(void)
{
   static char name[LX_SESS_PATH] = "", dir[LX_SESS_PATH] = "";
   char        file[LX_SESS_PATH] = "";

   if(!lx_get_file("Load Session", name, LX_SESS_PATH, dir,
                   LX_SESS_PATH, file, LX_SESS_PATH))
      return;
   if(sessionKind(file) < 0)
   {
      ReqMessage2(DWindow, "A session file's name ends .mogli or .lua",
                  file, FALSE);
      return;
   }
   loadSession(file);
}

/************************************************************************/
/*>void LxSessionSaveAs(void)
   --------------------------
*//**

   File > Save As: a session file, of commands (its name ending
   .mogli, as it is given if its name ends with neither) or Lua
   (.lua); then the one Save saves to.

-  31.12.26 Original   By: CLAUDE
*/
void LxSessionSaveAs(void)
{
   static char name[LX_SESS_PATH] = "", dir[LX_SESS_PATH] = "";
   char        file[LX_SESS_PATH] = "";
   const char *error;

   if(NAtom <= 0)
   {
      ReqMessage(DWindow, "There is no molecule to save", FALSE);
      return;
   }
   if(sName[0]) g_strlcpy(name, sName, sizeof(name));
   if(!lx_get_file("Save Session", name, LX_SESS_PATH, dir,
                   LX_SESS_PATH, file, LX_SESS_PATH))
      return;
   if(sessionKind(file) < 0 && strlen(file) + 6 < sizeof(file))
      strcat(file, ".mogli");
   if((error = writeSession(file)) != NULL)
   {
      ReqMessage2(DWindow, "Unable to save the session", error, FALSE);
      return;
   }
   g_strlcpy(sName, file, sizeof(sName));
}

/************************************************************************/
/*>void LxSessionSave(void)
   ------------------------
*//**

   File > Save (Ctrl+S): the session saved to its file (Save As's, or
   Load's); Save As if it has none.

-  31.12.26 Original   By: CLAUDE
*/
void LxSessionSave(void)
{
   const char *error;

   if(!sName[0])
   {
      LxSessionSaveAs();
      return;
   }
   if((error = writeSession(sName)) != NULL)
      ReqMessage2(DWindow, "Unable to save the session", error, FALSE);
}

/************************************************************************/
/*>static int atomNumber(const char *text, int *atom)
   --------------------------------------------------
*//**

   \param[in]     text     An atom's number (1 the first)
   \param[out]    atom     Its index in mol[]
   \return                 FALSE (the command's error) if it is not one

-  31.12.26 Original   By: CLAUDE
*/
static int atomNumber(const char *text, int *atom)
{
   char *end;
   long  number = strtol(text, &end, 10);

   if(end == text || *end || number < 1 || number > NAtom)
   {
      snprintf(sMsg, sizeof(sMsg), "no such atom (1 to %d): %.40s",
               NAtom, text);
      return(LxCommandError(sMsg));
   }
   *atom = (int)number - 1;
   return(TRUE);
}

/************************************************************************/
/*>static int atomsReady(int setup)
   --------------------------------
*//**

   \param[in]     setup    TRUE at start-up
   \return                 FALSE (the command's error) unless the
                           atoms may be changed by number: in a macro,
                           not in Move Group or Torsion mode, all the
                           atoms shown (Atom Selection's All atoms)

-  31.12.26 Original   By: CLAUDE
*/
static int atomsReady(int setup)
{
   if(setup) return(LxCommandError("only in a macro"));
   if(DoGroups || DoTorsion)
      return(LxCommandError("not in Move Group or Torsion mode"));
   if(LxAtomSelReduced())
      return(LxCommandError("only with all the atoms shown (Render > "
                            "Atom Selection > All atoms)"));
   LxGLBake();
   return(TRUE);
}

/************************************************************************/
/*>static int cmdView(int setup)
   -----------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   VIEW r11 r12 r13 r21 r22 r23 r31 r32 r33 x y z zoom: the view, from
   the view as read (Display > Reset View's): the atoms turned by the
   rotation, moved by x, y, z (Angstroms), and zoom times the size.

-  31.12.26 Original   By: CLAUDE
*/
static int cmdView(int setup)
{
   REAL rot[3][3], off[3], scale, x, y, z, dot;
   int  i, k, j;

   if(setup) return(LxCommandError("only in a macro"));
   if(DoGroups || DoTorsion)
      return(LxCommandError("not in Move Group or Torsion mode"));
   for(k = 0; k < 9; k++) rot[k / 3][k % 3] = floatparam[k];
   for(i = 0; i < 3; i++)
      for(k = 0; k < 3; k++)
      {
         dot = rot[i][0] * rot[k][0] + rot[i][1] * rot[k][1] +
               rot[i][2] * rot[k][2];
         if(fabs(dot - (i == k)) > LX_SESS_ROT)
            return(LxCommandError("the matrix is not a rotation"));
      }
   if(floatparam[12] <= 0.0)
      return(LxCommandError("the zoom must be more than 0"));
   if(NAtom <= 0) return(TRUE);
   LxGLBake();
   LxInitialViewGet(off, &scale);
   for(j = 0; j < NAtom; j++)
   {
      x = mol[j].truex - off[0];
      y = mol[j].truey - off[1];
      z = mol[j].truez - off[2];
      mol[j].x = rot[0][0]*x + rot[0][1]*y + rot[0][2]*z +
                 floatparam[9];
      mol[j].y = rot[1][0]*x + rot[1][1]*y + rot[1][2]*z +
                 floatparam[10];
      mol[j].z = rot[2][0]*x + rot[2][1]*y + rot[2][2]*z +
                 floatparam[11];
      mol[j].h = (1.0 / scale) / floatparam[12];
   }
   MakeDispArray();
   RefreshDisplay(1);
   return(TRUE);
}

/************************************************************************/
/*>static int cmdAtomXyz(int setup)
   --------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   ATOMXYZ n x y z: atom n's true coordinates (Angstroms), as Torsion
   or Move Group would leave them; shown in the view as it is (fitted
   to the atoms, and kept while it still fits them).

-  31.12.26 Original   By: CLAUDE
*/
static int cmdAtomXyz(int setup)
{
   char  text[24];
   int   j = 0, i, r, a;
   REAL  p[3];

   if(!atomsReady(setup)) return(FALSE);
   if(floatparam[0] != floor(floatparam[0]) || fabs(floatparam[0]) > 1e9)
      return(LxCommandError("an atom's number is a whole number"));
   sprintf(text, "%.0f", (double)floatparam[0]);
   if(!atomNumber(text, &j)) return(FALSE);
   for(r = 0; sFitKept && r < 4; r++)      /* the view kept still fits */
   {
      a = (r * (NAtom - 1)) / 3;
      p[0] = mol[a].truex; p[1] = mol[a].truey; p[2] = mol[a].truez;
      for(i = 0; i < 3; i++)
         if(fabs(sFitRot[i][0] * p[0] + sFitRot[i][1] * p[1] +
                 sFitRot[i][2] * p[2] + sFitShift[i] -
                 (i == 0 ? mol[a].x : i == 1 ? mol[a].y : mol[a].z))
            > LX_SESS_FIT)
            sFitKept = FALSE;
   }
   if(!sFitKept) sFitKept = viewOf(sFitRot, sFitShift);
   mol[j].truex = p[0] = floatparam[1];
   mol[j].truey = p[1] = floatparam[2];
   mol[j].truez = p[2] = floatparam[3];
   mol[j].x = sFitRot[0][0]*p[0] + sFitRot[0][1]*p[1] +
              sFitRot[0][2]*p[2] + sFitShift[0];
   mol[j].y = sFitRot[1][0]*p[0] + sFitRot[1][1]*p[1] +
              sFitRot[1][2]*p[2] + sFitShift[1];
   mol[j].z = sFitRot[2][0]*p[0] + sFitRot[2][1]*p[1] +
              sFitRot[2][2]*p[2] + sFitShift[2];
   mol[j].dispx = (int)(HalfScrWidth + mol[j].x / mol[j].h);
   mol[j].dispy = (int)(HalfScrHeight - Aspect * (mol[j].y / mol[j].h));
   return(TRUE);
}

/************************************************************************/
/*>static int cmdAtomColour(int setup)
   -----------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   ATOMCOLOUR first last colour: atoms first to last (numbered from 1,
   in the file's order) the colour (#RRGGBB, or CPK: each its
   element's), with the bonds each holds.

-  31.12.26 Original   By: CLAUDE
*/
static int cmdAtomColour(int setup)
{
   int first = 0, last = 0, colour = 0, cpk, j, k;

   if(!atomsReady(setup) || !atomNumber(strparam[0], &first) ||
      !atomNumber(strparam[1], &last))
      return(FALSE);
   if(last < first)
      return(LxCommandError("the last is before the first"));
   cpk = !strcasecmp(strparam[2], "CPK");
   if(!cpk && !LxParseColour(strparam[2], &colour))
      return(LxCommandError("a colour is #RRGGBB or CPK"));
   for(j = first; j <= last; j++)
   {
      mol[j].atcol = cpk ? LxAtomTypeColour(j) : colour;
      for(k = 0; k < MAXLINK && mol[j].link[k]; k++)
         mol[j].colour[k] = mol[j].atcol;
   }
   return(TRUE);
}

/************************************************************************/
/*>static int cmdBondColour(int setup)
   -----------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   BONDCOLOUR a b colour: the bond between atoms a and b (numbered from
   1) the colour (#RRGGBB).

-  31.12.26 Original   By: CLAUDE
*/
static int cmdBondColour(int setup)
{
   int one = 0, two = 0, colour = 0, k, done = FALSE;

   if(!atomsReady(setup) || !atomNumber(strparam[0], &one) ||
      !atomNumber(strparam[1], &two))
      return(FALSE);
   if(!LxParseColour(strparam[2], &colour))
      return(LxCommandError("a colour is #RRGGBB"));
   for(k = 0; k < MAXLINK && mol[one].link[k]; k++)
   {
      if(one + mol[one].link[k] == two)
      {
         mol[one].colour[k] = colour;
         done = TRUE;
      }
   }
   for(k = 0; !done && k < MAXLINK && mol[two].link[k]; k++)
   {
      if(two + mol[two].link[k] == one)
      {
         mol[two].colour[k] = colour;
         done = TRUE;
      }
   }
   return(done ? TRUE : LxCommandError("the atoms are not bonded"));
}

/************************************************************************/
/*>static int cmdAtomDisplay(int setup)
   ------------------------------------
*//**

   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   ATOMDISPLAY first last style atoms: atoms first to last (numbered
   from 1) given a style (DEFAULT, Display As's; WIREFRAME, BALLSTICK,
   CPK, CARTOON or WORMS) and Atoms (ALL, NOWATERS, NOHYDROGENS,
   CABACKBONE, NCAC or NCACO), as Style and Colours gives them.

-  31.12.26 Original   By: CLAUDE
*/
static int cmdAtomDisplay(int setup)
{
   int first = 0, last = 0, style, sel, j;

   if(!atomsReady(setup) || !atomNumber(strparam[0], &first) ||
      !atomNumber(strparam[1], &last))
      return(FALSE);
   if(last < first)
      return(LxCommandError("the last is before the first"));
   if((style = wordIn(strparam[2], sStyleWords)) < 0)
      return(LxCommandError("a style is DEFAULT, WIREFRAME, BALLSTICK, "
                            "CPK, CARTOON or WORMS"));
   if((sel = wordIn(strparam[3], sSelWords)) < 0)
      return(LxCommandError("the atoms are ALL, NOWATERS, NOHYDROGENS, "
                            "CABACKBONE, NCAC or NCACO"));
   for(j = first; j <= last; j++) LxSetAtomStyle(j, style, sel);
   return(TRUE);
}

/************************************************************************/
/*>static int cmdSaveLoad(int key, int setup)
   ------------------------------------------
*//**

   \param[in]     key      KW_SAVE or KW_LOAD
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   SAVE file: File > Save As, to the file given (.mogli or .lua; one
   there is written over). LOAD file: File > Load of it; an error in it
   stops it, and the macro that loaded it (its message given, not this
   one's).

-  31.12.26 Original   By: CLAUDE
-  01.01.27 File > View > Save and Load (LX_PATH_VIEW)   By: CLAUDE
*/
static int cmdSaveLoad(int key, int setup)
{
   const char *path = key == KW_SAVE ? LX_PATH_VIEW "/Save"
                                     : LX_PATH_VIEW "/Load",
              *error;
   FILE       *fp;

   if(setup) return(LxCommandError("only in a macro"));
   if(!LxMenuPathEnabled(path))
      return(LxCommandError("cannot be done now (greyed out)"));
   if(sessionKind(strparam[0]) < 0)
      return(LxCommandError("a session file's name ends .mogli or "
                            ".lua"));
   if(key == KW_SAVE)
   {
      if((error = writeSession(strparam[0])) != NULL)
         return(LxCommandError(error));
      g_strlcpy(sName, strparam[0], sizeof(sName));
      return(TRUE);
   }
   if((fp = fopen(strparam[0], "r")) == NULL)
      return(LxCommandError("no such file"));
   fclose(fp);
   loadSession(strparam[0]);
   return(TRUE);
}

/************************************************************************/
/*>int LxCmdSession(int key, int on, int setup)
   --------------------------------------------
*//**

   \param[in]     key      SAVE, LOAD, VIEW, ATOMXYZ, ATOMCOLOUR,
                           BONDCOLOUR or ATOMDISPLAY
   \param[in]     on       Unused
   \param[in]     setup    TRUE at start-up (an error)
   \return                 FALSE for an error

   File > Save's and Load's commands, and those a session file has.

-  31.12.26 Original   By: CLAUDE
*/
int LxCmdSession(int key, int on, int setup)
{
   (void)on;
   switch(key)
   {
   case KW_VIEW:
      return(cmdView(setup));
   case KW_ATOMXYZ:
      return(cmdAtomXyz(setup));
   case KW_ATOMCOLOUR:
      return(cmdAtomColour(setup));
   case KW_BONDCOLOUR:
      return(cmdBondColour(setup));
   case KW_ATOMDISPLAY:
      return(cmdAtomDisplay(setup));
   default:
      return(cmdSaveLoad(key, setup));
   }
}
