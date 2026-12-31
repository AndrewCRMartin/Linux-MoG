/************************************************************************/
/**

   Program:    MoGLi
   \file       luamacro.c

   \version    V1.4.0
   \date       31.12.26
   \brief      Lua macros: the keywords of .def files as Lua functions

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
   Runs a Lua macro (a .lua file: macros.c). Every keyword of the
   preferences, .def, colour and macro files is a Lua function in the
   table mog, named in lower case, taking the keyword's parameters as
   arguments (docs/macros.md):

      mog.depthcue(true)                DEPTHCUE
      mog.depthcue(false)               NODEPTHCUE
      mog.atom("CA", "#FF0000")         ATOM CA #FF0000
      mog.rotate("y", 30)               ROTATE Y 30
      mog.animrotate("y", 90)           ANIMROTATE Y 90
      mog.resetview()                   RESETVIEW

   A keyword with no parameters takes true or false: on or off (its
   pair, as NODEPTHCUE for DEPTHCUE; an error for one with no off);
   or nothing, on (mog.resetview()).
   Each function checks that it is given as many arguments as the
   keyword takes, and numbers for a keyword of numbers; a keyword of
   strings takes numbers too (as their text). An error in a keyword's
   parameters is a Lua error. mog.command(line) does a line as a .def
   file's ("ZONE A10 A20 #00FF00"). The display is drawn again when the
   macro ends.

   The functions are made from keywords[] (keywords.c's MAKEKEY()s) as
   the macro starts, and do the keyword by LxRunKeyword(), as
   Interpret() does: a new keyword is a Lua function with nothing more
   to do here. Lua functions that are not a keyword's (or that take
   other arguments than it) go in addFunctions().

**************************************************************************

   Usage:
   ======
   LxRunLua(file) runs the Lua macro in file.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    28.12.26 Original   By: CLAUDE
-  V1.1.0    28.12.26 No PEN, LINK or 3DLOOK (keywords.c); a keyword of
                      no parameters takes true or false; a keyword's
                      error is a Lua error   By: CLAUDE
-  V1.2.0    29.12.26 Escape stops a macro (stopHook())   By: CLAUDE
-  V1.3.0    29.12.26 A keyword with no parameters, given none: on
-  V1.3.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE
-  V1.4.0    31.12.26 A command's value returned (DISTANCE and the like)
                      By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include "includes.h"
#include "mog.h"
#include "keywords.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_LUA_TABLE "mog"          /* the functions' table            */
#define LX_LUA_NAME  32             /* a function's name               */
#define LX_LUA_EVERY 10000          /* instructions between Escape
                                       checks (stopHook())
                                    */
#define LX_LUA_STOP  "stopped (Escape)"  /* stopHook()'s error         */

/************************************************************************/
/* Prototypes
*/
static void lowerName(const char *name, char *lower, int size);
static void stopHook(lua_State *lua, lua_Debug *debug);
static int  keywordFailed(lua_State *lua, const char *name);
static int  getOnOff(lua_State *lua, const char *name, int given);
static int  callKeyword(lua_State *lua);
static int  callCommand(lua_State *lua);
static void addKeywords(lua_State *lua);
static void addFunctions(lua_State *lua);

/************************************************************************/
/*>static void lowerName(const char *name, char *lower, int size)
   --------------------------------------------------------------
*//**

   \param[in]     name     A keyword ("DEPTHCUE")
   \param[out]    lower    Its Lua function's name ("depthcue")
   \param[in]     size     lower's size

-  28.12.26 Original   By: CLAUDE
*/
static void lowerName(const char *name, char *lower, int size)
{
   int i;

   for(i = 0; name[i] && i < size - 1; i++)
      lower[i] = (char)tolower((unsigned char)name[i]);
   lower[i] = '\0';
}

/************************************************************************/
/*>static int keywordFailed(lua_State *lua, const char *name)
   ----------------------------------------------------------
*//**

   \param[in,out] lua      The macro's Lua
   \param[in]     name     The function's name ("rotate"; "command")
   \return                 Does not return: a Lua error, saying what
                           LxRunKeyword() found wrong

-  28.12.26 Original   By: CLAUDE
*/
static int keywordFailed(lua_State *lua, const char *name)
{
   const char *error = LxKeywordError();

   if(!error)
      return(luaL_error(lua, "%s.%s: not a command", LX_LUA_TABLE,
                        name));
   return(luaL_error(lua, "%s.%s: %s", LX_LUA_TABLE, name,
                     error[0] ? error : "a parameter is not right"));
}

/************************************************************************/
/*>static int getOnOff(lua_State *lua, const char *name, int given)
   ----------------------------------------------------------------
*//**

   \param[in,out] lua      The macro's Lua
   \param[in]     name     The function's name ("depthcue")
   \param[in]     given    How many arguments it was given
   \return                 Its one argument, true or false (none: true);
                           a Lua error (no return) if it is not one
                           boolean

-  28.12.26 Original   By: CLAUDE
-  29.12.26 None: true (mog.resetview())
*/
static int getOnOff(lua_State *lua, const char *name, int given)
{
   if(given == 0) return(TRUE);
   if(given != 1 || !lua_isboolean(lua, 1))
      return(luaL_error(lua, "%s.%s: true or false expected",
                        LX_LUA_TABLE, name));
   return(lua_toboolean(lua, 1));
}

/************************************************************************/
/*>static int callKeyword(lua_State *lua)
   --------------------------------------
*//**

   \param[in,out] lua      The macro's Lua; the keyword's number is the
                           function's upvalue
   \return                 0: no results; 1, the value, for a command
                           that gives one (DISTANCE)

   A keyword's Lua function: its arguments checked against keywords[]
   and put in floatparam[] or strparam[], as parse() does (or true or
   false, for a keyword with none); then the keyword done, by
   LxRunKeyword().

-  28.12.26 Original   By: CLAUDE
-  28.12.26 true or false; a keyword's error a Lua error   By: CLAUDE
-  29.12.26 Escape meanwhile stops the macro   By: CLAUDE
-  31.12.26 A command's value returned (LxKeywordResult())   By: CLAUDE
*/
static int callKeyword(lua_State *lua)
{
   int         key   = (int)lua_tointeger(lua, lua_upvalueindex(1)),
               given = lua_gettop(lua),
               on    = TRUE,
               i;
   KeyWd      *word  = &keywords[key];
   const char *text;
   size_t      length;
   char        name[LX_LUA_NAME];
   double      value;

   lowerName(word->name, name, LX_LUA_NAME);
   if(word->nparam == 0)
      on = getOnOff(lua, name, given);
   else if(given != word->nparam)
      return(luaL_error(lua, "%s.%s: %d argument%s expected, %d given",
                        LX_LUA_TABLE, name, word->nparam,
                        word->nparam == 1 ? "" : "s", given));
   for(i = 0; i < word->nparam; i++)
   {
      if(!word->string)
      {
         floatparam[i] = (REAL)luaL_checknumber(lua, i + 1);
         continue;
      }
      text = luaL_checklstring(lua, i + 1, &length);
      if(length >= SMALLBUFF)
         return(luaL_error(lua, "%s.%s: argument %d too long",
                           LX_LUA_TABLE, name, i + 1));
      strcpy(strparam[i], text);
   }
   if(!LxRunKeyword(key, on, FALSE, FALSE))
      return(keywordFailed(lua, name));
   stopHook(lua, NULL);                 /* Escape meanwhile: stop      */
   if(LxKeywordResult(&value))          /* DISTANCE's distance ...     */
   {
      lua_pushnumber(lua, (lua_Number)value);
      return(1);
   }
   return(0);
}

/************************************************************************/
/*>static int callCommand(lua_State *lua)
   --------------------------------------
*//**

   \param[in,out] lua      The macro's Lua: its argument a line, as in
                           a .def file
   \return                 0: no results

   mog.command(line): the line done as Interpret() does one of a
   file's (a keyword's name may be shortened, as there).

-  28.12.26 Original   By: CLAUDE
-  28.12.26 Its error a Lua error   By: CLAUDE
-  29.12.26 Escape meanwhile stops the macro   By: CLAUDE
*/
static int callCommand(lua_State *lua)
{
   char        line[LARGEBUFF];
   const char *text = luaL_checkstring(lua, 1);

   if(strlen(text) >= LARGEBUFF)
      return(luaL_error(lua, "%s.command: the line is too long",
                        LX_LUA_TABLE));
   strcpy(line, text);
   TERMINATE(line);
   if(!LxRunKeyword(parse(line, NCOMM, keywords, floatparam, strparam),
                    TRUE, FALSE, FALSE))
      return(keywordFailed(lua, "command"));
   stopHook(lua, NULL);                 /* Escape meanwhile: stop      */
   return(0);
}

/************************************************************************/
/*>static void addKeywords(lua_State *lua)
   ---------------------------------------
*//**

   \param[in,out] lua      The macro's Lua, the table mog on its stack

   A function in mog for each keyword in keywords[], named in lower
   case.

-  28.12.26 Original   By: CLAUDE
-  28.12.26 None retired, no aliases   By: CLAUDE
*/
static void addKeywords(lua_State *lua)
{
   char lower[LX_LUA_NAME];
   int  key;

   for(key = 0; key < NCOMM; key++)
   {
      if(!keywords[key].name) continue;
      lowerName(keywords[key].name, lower, LX_LUA_NAME);
      lua_pushinteger(lua, key);
      lua_pushcclosure(lua, callKeyword, 1);
      lua_setfield(lua, -2, lower);
   }
}

/************************************************************************/
/*>static void addFunctions(lua_State *lua)
   ----------------------------------------
*//**

   \param[in,out] lua      The macro's Lua, the table mog on its stack

   The Lua functions that are not a keyword's (or that take other
   arguments than it): mog.command(line). Those to come go here; one
   named as a keyword's function takes its place.

-  28.12.26 Original   By: CLAUDE
*/
static void addFunctions(lua_State *lua)
{
   lua_pushcfunction(lua, callCommand);
   lua_setfield(lua, -2, "command");
}

/************************************************************************/
/*>static void stopHook(lua_State *lua, lua_Debug *debug)
   ------------------------------------------------------
*//**

   \param[in,out] lua      The macro's Lua
   \param[in]     debug    Unused

   Every LX_LUA_EVERY instructions (lua_sethook()), and after each
   keyword's function (callKeyword(), callCommand()): if Escape has
   been pressed (LxMacroStopped()), a Lua error (LX_LUA_STOP) ends the
   macro.

-  29.12.26 Original   By: CLAUDE
*/
static void stopHook(lua_State *lua, lua_Debug *debug)
{
   (void)debug;
   if(LxMacroStopped()) luaL_error(lua, LX_LUA_STOP);
}

/************************************************************************/
/*>int LxRunLua(const char *file)
   ------------------------------
*//**

   \param[in]     file     A Lua macro
   \return                 TRUE if it ran without an error

   Runs it, with Lua's standard libraries and the table mog, in a Lua
   of its own; an error in it is shown, and ends it; Escape stops it
   (stopHook(): not shown as an error). The display is then drawn
   again.

-  28.12.26 Original   By: CLAUDE
-  29.12.26 Escape stops it
-  30.12.26 Drawn again erased: no labels left where the atoms were
*/
int LxRunLua(const char *file)
{
   lua_State *lua = luaL_newstate();
   int        done;

   if(!lua)
   {
      ReqMessage(NULL, "Unable to start Lua", FALSE);
      return(FALSE);
   }
   luaL_openlibs(lua);
   lua_newtable(lua);
   addKeywords(lua);
   addFunctions(lua);
   lua_setglobal(lua, LX_LUA_TABLE);
   lua_sethook(lua, stopHook, LUA_MASKCOUNT, LX_LUA_EVERY);
   done = (luaL_loadfile(lua, file) == LUA_OK &&
           lua_pcall(lua, 0, 0, 0) == LUA_OK);
   if(!done && !LxMacroStopped())
      ReqMessage2(NULL, "Error in Lua macro:",
                  lua_isstring(lua, -1) ? lua_tostring(lua, -1)
                                        : "(no message)", FALSE);
   lua_close(lua);
   RefreshDisplay(TRUE);        /* erased: no labels left (30.12.26)   */
   return(done);
}
