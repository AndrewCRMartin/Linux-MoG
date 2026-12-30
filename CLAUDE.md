C source code should be split into functions which, as a general rule, should each have an individual purpose and be no longer than 65 lines in length.
Note that this is not a strict rule and should not be used at the expense of simple readable code.

Code should compile cleanly with -O3 -Wall -pedantic. In general, it should also compile cleanly with -ansi, but -std=c99 is allowed if it makes the code cleaner and simpler to read.

Code should be formatted such that lines are no longer than 73 characters wide.

Indentation should use 3 spaces with curly brackets on their own lines.

One-line comments should have the /* and */ on the same line. The */ should always occupy columns 72 and 73.

Multi-line comments must have the */ on a line by itself lined up with the /*

- Global variables are named in camel case with a leading lower case 'g' (for example, gData).
- Static variables (whether local to a function of shared between functions in a file) are named in camel case with a leading lower case 's' (for example, sData).
- Variables having more than one syllable are named in camel case; those with one syllable are named in lower case.
- Functions are named in camel case; static functions are named with the first letter in lower case, others start with an upper case letter.
- Variable names should not be single-letter, except for very simple counters. For example, use 'width' not 'w'.

Each source file should have a header formatted as follows where:

- {} encloses text that should be replaced with relevant information.
- Version numbers are in the form x.y.z where x is a major release number,
  y is a new feature and z is a bug fix.


```
/************************************************************************/
/**

   Program:    {Program name}
   \file       {filename}
   
   \version    V{x.y.z}
   \date       {dd.mm.yy}
   \brief      {brief description}
   
   \copyright  (c) Prof. Andrew C. R. Martin, {year}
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
   {Description of the purpose of the functions in this file}

**************************************************************************

   Usage:
   ======
   {If this is the main program, a brief description of how it is run}

**************************************************************************

   Revision History:
   =================
-  V{x.y.z}    {dd.mm.yy} {Summary text of what has changed}

*************************************************************************/
/* Includes
*/
{all includes are given here}

/************************************************************************/
/* Defines and macros
*/
{any #defines}

/************************************************************************/
/* Globals
*/
{any global or static variables shared between functions}

/************************************************************************/
/* Prototypes
*/
{any prototypes not in a header file}

/************************************************************************/
```

Note that all static functions should have prototypes provided in the
'Prototype' part of the header. Do not rely on the order in which the
functions are defined.



Each function should have a header formatted as follows
- the line starting '/*>' is identical to the function definition
- '\param[in]' lines are used to describe each input variable
- '\param[out]' lines are used to describe each output variable (which
  will be pointers used for variables modified by the code)
- '\return' describes what is returned by the function (not the type)
- The first date line is always followed by 'Original' and 'By:' which
  then provides the initials of the person who wrote the code (or
  'CLAUDE')
- The other date lines are added whenever a change is made to the code

Note that these lines are doxygen compatible.

```
/************************************************************************/
/*>{type} {functionName}({type} {variable}, {...})
   ---------------------------------------------
*//**

   \param[in]     {variable}   {Explanation}
   \param[out]    {variable}   {Explanation}
   \return                     {Explanation}
                           
   {Description of what the function does}

-  dd.mm.yy Original   By: {xxxx}
-  dd.mm.yy {Brief description of changes}
   {...}
*/
```
