/************************************************************************/
/**

   Program:    MoGLi
   \file       macros.c

   \version    V0.7.0
   \date       01.01.27
   \brief      The Macros menu: Setup, Run, Ctrl+M and m1 to m5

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
   The Macros menu, before Ray Trace. A macro is a file of the
   keyword/value commands of mog.def and colour files, run as a colour
   file is read, or of Lua (luamacro.c). Its name ends .def, .mog,
   .mogli, .col or .lua (.lua: Lua).

   The macros are kept in ~/.config/mogli/macros/ (MOG_GTK_MACROS, for
   tests). There, the symbolic links m1 to m5 name the macros in the
   menu, after Setup and Run (labelled with their names without the
   extension), and the link default names the one Ctrl+M runs.
   The links are not macros of their own.

   Macros > Setup: a list of the macros, each with a check box; a
   double-click on one ends the requester and runs it. Add Macro copies
   a file into the directory; Delete Macro removes those ticked; Add to
   Menu (one to five ticked) makes them m1, m2, ... in the list's order,
   in place of those before; Assign (one ticked) makes it the default,
   shown in bold.

   Macros > Run: a file requester for a macro to run, from anywhere.

**************************************************************************

   Usage:
   ======
   LxMacrosMenu() adds the menu and Ctrl+M, once the display is open.

**************************************************************************

   Revision History:
   =================
-  V0.1.0    28.12.26 Original: the menu, Setup and Run as placeholders
                      By: CLAUDE
-  V0.2.0    28.12.26 Setup's list and buttons; Run runs the file; the
                      menu's macros m1 to m5; Ctrl+M runs the default
                      By: CLAUDE
-  V0.3.0    28.12.26 Macros' files end .def, .mog, .mogli, .col or
                      .lua; the menu's macros without the extension
                      By: CLAUDE
-  V0.4.0    28.12.26 Lua macros run (luamacro.c)   By: CLAUDE
-  V0.5.0    29.12.26 Escape stops a macro   By: CLAUDE
-  V0.5.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V0.6.0    31.12.26 LxRunMacro(): RUN   By: CLAUDE
-  V0.6.1    31.12.26 The Macros menu before Ray Trace (was Space Fill)
                      By: CLAUDE
-  V0.6.2    01.01.27 The Macros menu before Render   By: CLAUDE
-  V0.7.0    01.01.27 LxScriptCommand(): the script's command
                      By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <glib.h>
#include <glib/gstdio.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_MACRO_PATH  1024         /* a file's name and directory     */
#define LX_MACRO_MENU  5            /* m1 to m5: the menu's macros     */
#define LX_MACRO_LIST  220          /* Setup's list's height (pixels)  */
#define LX_MACRO_DEF   "default"    /* the link for Ctrl+M             */
#define LX_MACRO_DEPTH 8            /* macros run within macros (RUN)  */

/* Macros > Setup's requester, its macros and its buttons              */
typedef struct
{
   LxDialog *dialog;
   char    **names;                 /* the macros, sorted              */
   int       count;
   int       addAction,
             deleteAction,
             menuAction,
             assignAction;
   char     *run;                   /* the one double-clicked          */
}  MACROSETUP;

/************************************************************************/
/* Globals
*/
static char *sDir = NULL;           /* the macros' directory           */
static void *sMenuItem[LX_MACRO_MENU];  /* the menu's macros, m1 to m5 */
static void *sMenuLine = NULL;      /* the line above them             */

/************************************************************************/
/* Prototypes
*/
static const char *macroDir(void);
static char *macroPath(const char *name);
static int  isLinkName(const char *name);
static int  isMacroFile(const char *file, int say);
static char *menuLabel(const char *name);
static char *linkTarget(const char *link);
static int  compareNames(const void *one, const void *two);
static void readMacros(MACROSETUP *setup);
static void fillList(MACROSETUP *setup);
static int  checkedCount(MACROSETUP *setup);
static void setupChanged(LxDialog *dialog, void *data);
static int  copyMacro(const char *file, const char *name);
static void addMacro(LxDialog *dialog, void *data);
static void removeLinksTo(const char *name);
static void deleteMacros(LxDialog *dialog, void *data);
static int  makeLink(const char *name, const char *link);
static void addToMenu(LxDialog *dialog, void *data);
static void assignMacro(LxDialog *dialog, void *data);
static void macroActivated(LxDialog *dialog, int row, void *data);
static void runMacroFile(const char *file, const char *name);
static void runLink(const char *link);
static void macroSetup(void);
static void macroRun(void);
static void runDefault(void);
static void runMenu1(void);
static void runMenu2(void);
static void runMenu3(void);
static void runMenu4(void);
static void runMenu5(void);
static void rebuildMenu(void);

/************************************************************************/
/*>static const char *macroDir(void)
   ---------------------------------
*//**

   \return                 The macros' directory: MOG_GTK_MACROS (for
                           tests), else ~/.config/mogli/macros (made
                           by Add Macro, when there is a macro)

-  28.12.26 Original   By: CLAUDE
*/
static const char *macroDir(void)
{
   const char *env;

   if(!sDir)
   {
      env  = g_getenv("MOG_GTK_MACROS");
      sDir = (env && env[0])
             ? g_strdup(env)
             : g_build_filename(g_get_user_config_dir(), "mogli",
                                "macros", NULL);
   }
   return(sDir);
}

/************************************************************************/
/*>static char *macroPath(const char *name)
   ----------------------------------------
*//**

   \param[in]     name     A macro's (or link's) name
   \return                 Its file in the macros' directory (g_free()
                           it)

-  28.12.26 Original   By: CLAUDE
*/
static char *macroPath(const char *name)
{
   return(g_build_filename(macroDir(), name, NULL));
}

/************************************************************************/
/*>static int isLinkName(const char *name)
   ---------------------------------------
*//**

   \param[in]     name     A name in the macros' directory
   \return                 TRUE for the links' names (m1 to m5 and
                           default), which are not macros

-  28.12.26 Original   By: CLAUDE
*/
static int isLinkName(const char *name)
{
   if(!strcmp(name, LX_MACRO_DEF)) return(TRUE);
   return(name[0] == 'm' && name[1] >= '1' &&
          name[1] <= '0' + LX_MACRO_MENU && name[2] == '\0');
}

/************************************************************************/
/*>static int isMacroFile(const char *file, int say)
   -------------------------------------------------
*//**

   \param[in]     file     A file's name
   \param[in]     say      TRUE: say so if it is not a macro's
   \return                 TRUE if it ends (in either case) .def, .mog,
                           .mogli, .col or .lua

-  28.12.26 Original   By: CLAUDE
*/
static int isMacroFile(const char *file, int say)
{
   static const char *const ends[] =
      { ".def", ".mog", ".mogli", ".col", ".lua", NULL };
   char *lower = g_ascii_strdown(file, -1);
   int   i,
         found = FALSE;

   for(i = 0; ends[i] && !found; i++)
      found = g_str_has_suffix(lower, ends[i]);
   g_free(lower);
   if(!found && say)
      ReqMessage2(NULL, "A macro's name must end .def, .mog, .mogli,",
                  ".col or .lua", FALSE);
   return(found);
}

/************************************************************************/
/*>static char *menuLabel(const char *name)
   ----------------------------------------
*//**

   \param[in]     name     A macro's name ("colours.def")
   \return                 Its label in the Macros menu, without the
                           extension ("colours"; g_free() it)

-  28.12.26 Original   By: CLAUDE
*/
static char *menuLabel(const char *name)
{
   const char *dot = strrchr(name, '.');

   return((dot && dot != name) ? g_strndup(name, (gsize)(dot - name))
                               : g_strdup(name));
}

/************************************************************************/
/*>static char *linkTarget(const char *link)
   -----------------------------------------
*//**

   \param[in]     link     A link's name (m1 or default)
   \return                 The name of the macro it names (g_free()
                           it), or NULL if it is not there or names
                           nothing

-  28.12.26 Original   By: CLAUDE
*/
static char *linkTarget(const char *link)
{
   char *path   = macroPath(link),
        *target = NULL,
        *name   = NULL;

   if(g_file_test(path, G_FILE_TEST_IS_REGULAR) &&
      (target = g_file_read_link(path, NULL)) != NULL)
      name = g_path_get_basename(target);
   g_free(target);
   g_free(path);
   return(name);
}

/************************************************************************/
/*>static int compareNames(const void *one, const void *two)
   ---------------------------------------------------------
*//**

   \param[in]     one      A macro's name (char **)
   \param[in]     two      Another's
   \return                 For qsort(): their order, by g_utf8_collate()

-  28.12.26 Original   By: CLAUDE
*/
static int compareNames(const void *one, const void *two)
{
   return(g_utf8_collate(*(char *const *)one, *(char *const *)two));
}

/************************************************************************/
/*>static void readMacros(MACROSETUP *setup)
   -----------------------------------------
*//**

   \param[in,out] setup    Setup's requester: its names read again

   The macros: the directory's macro files (isMacroFile()), not the
   links (m1 to m5 and default) or hidden files, in order.

-  28.12.26 Original   By: CLAUDE
*/
static void readMacros(MACROSETUP *setup)
{
   GDir       *dir;
   GPtrArray  *names = g_ptr_array_new();
   const char *name;
   char       *path;

   g_strfreev(setup->names);
   if((dir = g_dir_open(macroDir(), 0, NULL)) != NULL)
   {
      while((name = g_dir_read_name(dir)) != NULL)
      {
         if(name[0] == '.' || isLinkName(name) ||
            !isMacroFile(name, FALSE)) continue;
         path = macroPath(name);
         if(g_file_test(path, G_FILE_TEST_IS_REGULAR))
            g_ptr_array_add(names, g_strdup(name));
         g_free(path);
      }
      g_dir_close(dir);
   }
   setup->count = (int)names->len;
   qsort(names->pdata, names->len, sizeof(char *), compareNames);
   g_ptr_array_add(names, NULL);
   setup->names = (char **)g_ptr_array_free(names, FALSE);
}

/************************************************************************/
/*>static void fillList(MACROSETUP *setup)
   ---------------------------------------
*//**

   \param[in,out] setup    Setup's requester

   Reads the macros again and lists them, every box unticked, the
   default macro (Ctrl+M's) in bold.

-  28.12.26 Original   By: CLAUDE
*/
static void fillList(MACROSETUP *setup)
{
   char *def;
   int  *bold,
        row;

   readMacros(setup);
   def  = linkTarget(LX_MACRO_DEF);
   bold = g_new0(int, setup->count + 1);
   for(row = 0; row < setup->count; row++)
      bold[row] = def && !strcmp(def, setup->names[row]);
   LxDialogCheckListFill(setup->dialog, setup->count,
                         (const char *const *)setup->names, bold);
   g_free(bold);
   g_free(def);
}

/************************************************************************/
/*>static int checkedCount(MACROSETUP *setup)
   ------------------------------------------
*//**

   \param[in]     setup    Setup's requester
   \return                 How many macros are ticked

-  28.12.26 Original   By: CLAUDE
*/
static int checkedCount(MACROSETUP *setup)
{
   int row,
       count = 0;

   for(row = 0; row < setup->count; row++)
      if(LxDialogCheckListChecked(setup->dialog, row)) count++;
   return(count);
}

/************************************************************************/
/*>static void setupChanged(LxDialog *dialog, void *data)
   ------------------------------------------------------
*//**

   \param[in,out] dialog   Setup's requester
   \param[in]     data     Its MACROSETUP

   A box ticked or unticked, or the list filled: Delete Macro with one
   or more ticked, Add to Menu with one to five, Assign with one.

-  28.12.26 Original   By: CLAUDE
*/
static void setupChanged(LxDialog *dialog, void *data)
{
   MACROSETUP *setup = data;
   int         count = checkedCount(setup);

   LxDialogActionSensitive(dialog, setup->deleteAction, count >= 1);
   LxDialogActionSensitive(dialog, setup->menuAction,
                           count >= 1 && count <= LX_MACRO_MENU);
   LxDialogActionSensitive(dialog, setup->assignAction, count == 1);
}

/************************************************************************/
/*>static int copyMacro(const char *file, const char *name)
   --------------------------------------------------------
*//**

   \param[in]     file     A macro, anywhere
   \param[in]     name     Its name in the macros' directory
   \return                 TRUE if it was copied there

   Asks before replacing a macro of the same name; refuses a link's
   name (m1 to m5, default).

-  28.12.26 Original   By: CLAUDE
*/
static int copyMacro(const char *file, const char *name)
{
   char  *dest = macroPath(name),
         *text = NULL;
   gsize  size = 0;
   int    done = FALSE;

   if(isLinkName(name) || name[0] == '.')
      ReqMessage2(NULL, "A macro may not be called", name, FALSE);
   else if(!g_file_get_contents(file, &text, &size, NULL))
      ReqMessage2(NULL, "Unable to read the macro", file, FALSE);
   else if(g_file_test(dest, G_FILE_TEST_EXISTS) &&
           !ReqMessage3(NULL, "There is already a macro called", name,
                        "Replace it?", TRUE))
      ;                                       /* kept as it was        */
   else if(g_mkdir_with_parents(macroDir(), 0755) != 0 ||
           !g_file_set_contents(dest, text, (gssize)size, NULL))
      ReqMessage2(NULL, "Unable to write the macro", dest, FALSE);
   else
      done = TRUE;
   g_free(text);
   g_free(dest);
   return(done);
}

/************************************************************************/
/*>static void addMacro(LxDialog *dialog, void *data)
   --------------------------------------------------
*//**

   \param[in,out] dialog   Setup's requester (unused)
   \param[in]     data     Its MACROSETUP

   Add Macro: a file requester for a macro, copied into the macros'
   directory (under its own name) and so added to the list.

-  28.12.26 Original   By: CLAUDE
*/
static void addMacro(LxDialog *dialog, void *data)
{
   static char fname[LX_MACRO_PATH] = "",
               fdir[LX_MACRO_PATH]  = "";
   char        file[LX_MACRO_PATH]  = "",
              *name,
              *dest;

   (void)dialog;
   if(!lx_get_file("Add Macro", fname, LX_MACRO_PATH, fdir,
                   LX_MACRO_PATH, file, LX_MACRO_PATH) ||
      !isMacroFile(file, TRUE)) return;
   name = g_path_get_basename(file);
   dest = macroPath(name);
   if(!strcmp(dest, file))                    /* already there         */
      ReqMessage2(NULL, "This is already a macro:", name, FALSE);
   else if(copyMacro(file, name))
      fillList((MACROSETUP *)data);
   g_free(dest);
   g_free(name);
}

/************************************************************************/
/*>static void removeLinksTo(const char *name)
   -------------------------------------------
*//**

   \param[in]     name     A macro being deleted

   Removes the links (m1 to m5, default) that name it.

-  28.12.26 Original   By: CLAUDE
*/
static void removeLinksTo(const char *name)
{
   char  link[8],
        *target,
        *path;
   int   slot;

   for(slot = 0; slot <= LX_MACRO_MENU; slot++)
   {
      if(slot == 0) g_strlcpy(link, LX_MACRO_DEF, sizeof(link));
      else          g_snprintf(link, sizeof(link), "m%d", slot);
      path = macroPath(link);
      if(g_file_test(path, G_FILE_TEST_IS_SYMLINK) &&
         (target = g_file_read_link(path, NULL)) != NULL)
      {
         if(!strcmp(target, name)) g_unlink(path);
         g_free(target);
      }
      g_free(path);
   }
}

/************************************************************************/
/*>static void deleteMacros(LxDialog *dialog, void *data)
   ------------------------------------------------------
*//**

   \param[in,out] dialog   Setup's requester
   \param[in]     data     Its MACROSETUP

   Delete Macro: after asking, removes the ticked macros from the
   macros' directory, and the links to them (so from the menu, and
   Ctrl+M).

-  28.12.26 Original   By: CLAUDE
*/
static void deleteMacros(LxDialog *dialog, void *data)
{
   MACROSETUP *setup = data;
   char        text[64],
              *path;
   int         row,
               count = checkedCount(setup);

   if(count == 1)
      g_strlcpy(text, "Delete the macro ticked?", sizeof(text));
   else
      g_snprintf(text, sizeof(text), "Delete the %d macros ticked?",
                 count);
   if(count < 1 || !ReqMessage(NULL, text, TRUE)) return;
   for(row = 0; row < setup->count; row++)
   {
      if(!LxDialogCheckListChecked(dialog, row)) continue;
      path = macroPath(setup->names[row]);
      if(g_unlink(path) != 0)
         ReqMessage2(NULL, "Unable to delete the macro",
                     setup->names[row], FALSE);
      else
         removeLinksTo(setup->names[row]);
      g_free(path);
   }
   rebuildMenu();
   fillList(setup);
}

/************************************************************************/
/*>static int makeLink(const char *name, const char *link)
   -------------------------------------------------------
*//**

   \param[in]     name     A macro
   \param[in]     link     A link's name (m1 or default)
   \return                 TRUE if it was made

   The link, in the macros' directory, to the macro there (by name, so
   that the directory may be moved), in place of one before.

-  28.12.26 Original   By: CLAUDE
*/
static int makeLink(const char *name, const char *link)
{
   char *path = macroPath(link);
   int   done;

   g_unlink(path);
   done = (symlink(name, path) == 0);
   if(!done)
      ReqMessage3(NULL, "Unable to link", link, g_strerror(errno),
                  FALSE);
   g_free(path);
   return(done);
}

/************************************************************************/
/*>static void addToMenu(LxDialog *dialog, void *data)
   ---------------------------------------------------
*//**

   \param[in,out] dialog   Setup's requester
   \param[in]     data     Its MACROSETUP

   Add to Menu: the ticked macros (one to five), in the list's order,
   become m1, m2, ... and the Macros menu's items, in place of those
   there before.

-  28.12.26 Original   By: CLAUDE
*/
static void addToMenu(LxDialog *dialog, void *data)
{
   MACROSETUP *setup = data;
   char        link[8],
              *path;
   int         row,
               slot = 0;

   if(checkedCount(setup) > LX_MACRO_MENU) return;
   for(row = 0; row < setup->count; row++)
   {
      if(!LxDialogCheckListChecked(dialog, row)) continue;
      g_snprintf(link, sizeof(link), "m%d", ++slot);
      makeLink(setup->names[row], link);
   }
   while(++slot <= LX_MACRO_MENU)             /* the rest: none        */
   {
      g_snprintf(link, sizeof(link), "m%d", slot);
      path = macroPath(link);
      g_unlink(path);
      g_free(path);
   }
   rebuildMenu();
   fillList(setup);
}

/************************************************************************/
/*>static void assignMacro(LxDialog *dialog, void *data)
   -----------------------------------------------------
*//**

   \param[in,out] dialog   Setup's requester
   \param[in]     data     Its MACROSETUP

   Assign: the ticked macro becomes the default, which Ctrl+M runs
   (the link default), shown in bold.

-  28.12.26 Original   By: CLAUDE
*/
static void assignMacro(LxDialog *dialog, void *data)
{
   MACROSETUP *setup = data;
   int         row;

   if(checkedCount(setup) != 1) return;
   for(row = 0; row < setup->count; row++)
      if(LxDialogCheckListChecked(dialog, row))
         makeLink(setup->names[row], LX_MACRO_DEF);
   fillList(setup);
}

/************************************************************************/
/*>static void macroActivated(LxDialog *dialog, int row, void *data)
   -----------------------------------------------------------------
*//**

   \param[in]     dialog   Setup's requester (unused)
   \param[in]     row      The macro double-clicked
   \param[in]     data     Its MACROSETUP

   Kept, to run once the requester has gone.

-  28.12.26 Original   By: CLAUDE
*/
static void macroActivated(LxDialog *dialog, int row, void *data)
{
   MACROSETUP *setup = data;

   (void)dialog;
   if(row < 0 || row >= setup->count) return;
   g_free(setup->run);
   setup->run = g_strdup(setup->names[row]);
}

/************************************************************************/
/*>static void runMacroFile(const char *file, const char *name)
   -------------------------------------------------------------
*//**

   \param[in]     file     A macro (or a link to one)
   \param[in]     name     The macro's name (its extension says what it
                           is)

   Runs it: its commands, as a colour file's are read; then the
   display is drawn again. A Lua macro (.lua) is run by LxRunLua().
   Escape stops it (LxMacroStart() ... LxMacroEnd(), mog_gtk.c): the
   status bar then says so, until a mouse button is pressed.

-  28.12.26 Original   By: CLAUDE
-  28.12.26 Only macros' files; not yet Lua   By: CLAUDE
-  28.12.26 Lua macros   By: CLAUDE
-  29.12.26 Escape stops it   By: CLAUDE
-  30.12.26 Drawn again erased: no labels left where the atoms were
            By: CLAUDE
*/
static void runMacroFile(const char *file, const char *name)
{
   struct FileHandle *fh = NULL;
   char              *lower;
   int                lua;

   if(!isMacroFile(name, TRUE)) return;
   lower = g_ascii_strdown(name, -1);
   lua   = g_str_has_suffix(lower, ".lua");
   g_free(lower);
   if(!lua &&
      (fh = (struct FileHandle *)Open((char *)file, MODE_OLDFILE))
      == NULL)
   {
      ReqMessage2(NULL, "Unable to open the macro", file, FALSE);
      return;
   }
   if(g_getenv("MOG_GTK_DEBUG"))
      fprintf(stderr, "MoGLi macro: %s\n", file);
   LxMacroStart();
   if(lua)
   {
      LxRunLua(file);
   }
   else
   {
      Interpret(fh, 0);
      Close((BPTR)fh);
      /* Erased: no labels left where the atoms were before a ROTATE
         (30.12.26)
      */
      RefreshDisplay(TRUE);
   }
   if(LxMacroEnd())
   {
      LxStatusUntilPress("Macro stopped (Escape)");
      if(getenv("MOG_GTK_SCRIPT"))
      {
         printf("MACRO: stopped\n");
         fflush(stdout);
      }
   }
}

/************************************************************************/
/*>static void runLink(const char *link)
   -------------------------------------
*//**

   \param[in]     link     A link's name (m1 or default)

   Runs the macro it names (if it is there).

-  28.12.26 Original   By: CLAUDE
*/
static void runLink(const char *link)
{
   char *path = macroPath(link),
        *name = linkTarget(link);

   if(name)
      runMacroFile(path, name);
   else if(!strcmp(link, LX_MACRO_DEF))
      ReqMessage2(NULL, "There is no default macro: Macros > Setup,",
                  "tick one and press Assign", FALSE);
   else
      ReqMessage2(NULL, "The macro is not there:", link, FALSE);
   g_free(name);
   g_free(path);
}

/************************************************************************/
/*>static void macroSetup(void)
   ----------------------------
*//**

   Macros > Setup: the list of macros, with Add Macro, Delete Macro,
   Add to Menu and Assign; a double-click on a macro ends it and runs
   the macro.

-  28.12.26 Original   By: CLAUDE
*/
static void macroSetup(void)
{
   MACROSETUP  setup;
   char       *path;

   memset(&setup, 0, sizeof(setup));
   setup.dialog = lx_dialog_new("Macro Setup",
      "Tick macros, then press a button below. Double-click a macro "
      "to run it. Ctrl+M runs the macro in bold.");
   LxDialogCheckList(setup.dialog, LX_MACRO_LIST);
   setup.addAction    = LxDialogAction(setup.dialog, "Add Macro",
                                       addMacro, &setup);
   setup.deleteAction = LxDialogAction(setup.dialog, "Delete Macro",
                                       deleteMacros, &setup);
   setup.menuAction   = LxDialogAction(setup.dialog, "Add to Menu",
                                       addToMenu, &setup);
   setup.assignAction = LxDialogAction(setup.dialog, "Assign",
                                       assignMacro, &setup);
   LxDialogOnActivate(setup.dialog, macroActivated, &setup);
   fillList(&setup);
   setupChanged(setup.dialog, &setup);
   LxDialogOnChange(setup.dialog, setupChanged, &setup);
   lx_dialog_run(setup.dialog, NULL, NULL);
   lx_dialog_free(setup.dialog);
   if(setup.run)
   {
      path = macroPath(setup.run);
      runMacroFile(path, setup.run);
      g_free(path);
   }
   g_free(setup.run);
   g_strfreev(setup.names);
}

/************************************************************************/
/*>static void macroRun(void)
   --------------------------
*//**

   Macros > Run: a file requester for a macro to run, from anywhere.

-  28.12.26 Original   By: CLAUDE
*/
static void macroRun(void)
{
   static char name[LX_MACRO_PATH] = "",
               dir[LX_MACRO_PATH]  = "";
   char        file[LX_MACRO_PATH] = "";

   if(lx_get_file("Run Macro", name, LX_MACRO_PATH, dir, LX_MACRO_PATH,
                  file, LX_MACRO_PATH))
      runMacroFile(file, file);
}

/************************************************************************/
/*>static void runDefault(void)
   ----------------------------
*//**

   Ctrl+M: runs the default macro (Macros > Setup's Assign).

-  28.12.26 Original   By: CLAUDE
*/
static void runDefault(void)
{
   runLink(LX_MACRO_DEF);
}

/************************************************************************/
/*>static void runMenu1(void)
   --------------------------
*//**

   The Macros menu's first macro: runs its link, m1 (the others,
   runMenu2() to runMenu5(), m2 to m5).

-  28.12.26 Original   By: CLAUDE
*/
static void runMenu1(void)
{
   runLink("m1");
}
/************************************************************************/
/*>static void runMenu2(void)
   --------------------------
*//**

   As runMenu1(): runs m2.

-  28.12.26 Original   By: CLAUDE
-  31.12.26 m2 to m5 each with its own header
*/
static void runMenu2(void)
{
   runLink("m2");
}
/************************************************************************/
/*>static void runMenu3(void)
   --------------------------
*//**

   As runMenu1(): runs m3.

-  28.12.26 Original   By: CLAUDE
-  31.12.26 m2 to m5 each with its own header
*/
static void runMenu3(void)
{
   runLink("m3");
}
/************************************************************************/
/*>static void runMenu4(void)
   --------------------------
*//**

   As runMenu1(): runs m4.

-  28.12.26 Original   By: CLAUDE
-  31.12.26 m2 to m5 each with its own header
*/
static void runMenu4(void)
{
   runLink("m4");
}
/************************************************************************/
/*>static void runMenu5(void)
   --------------------------
*//**

   As runMenu1(): runs m5.

-  28.12.26 Original   By: CLAUDE
-  31.12.26 m2 to m5 each with its own header
*/
static void runMenu5(void)
{
   runLink("m5");
}

/************************************************************************/
/*>static void rebuildMenu(void)
   -----------------------------
*//**

   The Macros menu's macros made again: after Setup and Run, a line,
   then each of m1 to m5 that names a macro, labelled with the macro's
   name without its extension.

-  28.12.26 Original   By: CLAUDE
*/
static void rebuildMenu(void)
{
   static void (*runs[LX_MACRO_MENU])(void) =
      { runMenu1, runMenu2, runMenu3, runMenu4, runMenu5 };
   char  link[8],
        *name,
        *label;
   int   slot;

   LxMenuItemDelete(sMenuLine);
   sMenuLine = NULL;
   for(slot = 0; slot < LX_MACRO_MENU; slot++)
   {
      LxMenuItemDelete(sMenuItem[slot]);
      sMenuItem[slot] = NULL;
   }
   for(slot = 0; slot < LX_MACRO_MENU; slot++)
   {
      g_snprintf(link, sizeof(link), "m%d", slot + 1);
      if((name = linkTarget(link)) == NULL) continue;
      if(!sMenuLine) sMenuLine = LxMenuPathSeparator("Macros");
      label = menuLabel(name);
      sMenuItem[slot] = LxMenuPathAdd("Macros", NULL, label, runs[slot],
                                      NULL);
      g_free(label);
      g_free(name);
   }
}

/************************************************************************/
/*>void LxMacrosMenu(void)
   -----------------------
*//**

   Adds the Macros menu before Render: Setup, Run and the macros
   m1 to m5 name; and Ctrl+M, which runs the default macro.

-  28.12.26 Original   By: CLAUDE
-  28.12.26 The menu's macros and Ctrl+M   By: CLAUDE
-  31.12.26 Before Ray Trace (was Space Fill)   By: CLAUDE
-  01.01.27 Before Render (Ray Trace now before Macros)   By: CLAUDE
*/
void LxMacrosMenu(void)
{
   LxMenuBarAdd("Render", "Macros");
   LxMenuPathAdd("Macros", NULL, "Setup", macroSetup, NULL);
   LxMenuPathAdd("Macros", NULL, "Run", macroRun, NULL);
   rebuildMenu();
   LxShortcut("m", runDefault);
}

/************************************************************************/
/*>int LxRunMacro(const char *file)
   --------------------------------
*//**

   \param[in]     file     A macro file (its name ends .def, .mog,
                           .mogli, .col or .lua)
   \return                 FALSE if it was not run: macros run within
                           macros LX_MACRO_DEPTH deep already (a macro
                           running itself)

   A macro's RUN (commands.c), as Macros > Run runs it
   (runMacroFile()).

-  31.12.26 Original   By: CLAUDE
*/
int LxRunMacro(const char *file)
{
   static int depth = 0;

   if(depth >= LX_MACRO_DEPTH) return(FALSE);
   depth++;
   runMacroFile(file, file);
   depth--;
   return(TRUE);
}

/************************************************************************/
/*>int LxScriptCommand(const char *line)
   -------------------------------------
*//**

   \param[in]     line     A macro's command ("OPENMOG x.mog")
   \return                 FALSE if it could not be run (no temporary
                           file)

   The test script's "command" (lx_set_script_command()): the line run
   as a macro of that line alone (a temporary .mogli file, removed
   after), as Macros > Run would run it.

-  01.01.27 Original   By: CLAUDE
*/
int LxScriptCommand(const char *line)
{
   gchar  *file = NULL;
   GError *error = NULL;
   int     fd, ok;

   if((fd = g_file_open_tmp("mogli-command-XXXXXX.mogli", &file,
                            &error)) < 0)
   {
      g_clear_error(&error);
      return(FALSE);
   }
   close(fd);
   printf("COMMAND: %s\n", line);
   ok = g_file_set_contents(file, line, -1, NULL) && LxRunMacro(file);
   g_remove(file);
   g_free(file);
   return(ok);
}
