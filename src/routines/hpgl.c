/************************************************************************/
/**

   Program:    MoGLi
   \file       hpgl.c

   \version    V1.1.1
   \date       31.12.26
   \brief      HPGL plotting support commands

   \copyright  (c) Prof. Andrew C. R. Martin, 1991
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
   HPGL plotting support commands.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.1.0    28.05.92 ANSIed
                      Added PSMark for MoG
-  V1.1.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE

*************************************************************************/

#define HPGL_MAIN 1


/* Includes
*/
#include <string.h>
#include <stdio.h>
#include <dos/dosextens.h>
#include "HPGL.h"
#include "ps.h"

#include "myio.h"

/************************************************************************/
/*>int HPGLInit(void)
   ------------------
*//**

   \return                 Always 0

   Initialise an HPGL plot

-  28.05.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLInit(void)
{
   char buffer[80];


   sprintf(buffer,"IN; IP250,250,%d,%d;\n",(int)(PSxpicsize*1024)+250,
                                       (int)(PSypicsize*1024)+250);
   myputs(HPGLFile,buffer);

   sprintf(buffer,"SC0,10000,0,10000;DT\\;\n");
   myputs(HPGLFile,buffer);

   return(0);
}
/************************************************************************/
/*>int HPGLPen(int num)
   --------------------
*//**

   \param[in]     num      The pen's number
   \return                 Always 0

   Select a Pen

-  28.05.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLPen(int num)
{
   char buffer[80];

   sprintf(buffer,"SP%1d;\n",num);
   myputs(HPGLFile,buffer);

   return(0);
}
/************************************************************************/
/*>int HPGLMove(double x, double y)
   --------------------------------
*//**

   \param[in]     x        x position (0.0 to 1.0 across the picture)
   \param[in]     y        y position (0.0 to 1.0 up the picture)
   \return                 Always 0

   Move on HPGL plot

-  28.05.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLMove(double x,
             double y)
{
   char buffer[80];

   sprintf(buffer,"PU;PA%d, %d;\n", (int)(10000*x),(int)(10000*y));
   myputs(HPGLFile,buffer);

   return(0);
}
/************************************************************************/
/*>int HPGLDraw(double x, double y)
   --------------------------------
*//**

   \param[in]     x        x position (0.0 to 1.0 across the picture)
   \param[in]     y        y position (0.0 to 1.0 up the picture)
   \return                 Always 0

   Draw on HPGL plot

-  28.05.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLDraw(double x,
             double y)
{
   char buffer[80];

   sprintf(buffer,"PD;PA%d, %d;\n",(int)(10000*x),(int)(10000*y));
   myputs(HPGLFile,buffer);

   return(0);
}
/************************************************************************/
/*>int HPGLLText(double x, double y, char *string)
   -----------------------------------------------
*//**

   \param[in]     x        x position of the text's left end (0.0 to 1.0
                           across the picture)
   \param[in]     y        y position of its bottom (0.0 to 1.0 up the
                           picture)
   \param[in]     string   The text
   \return                 Always 0

   Write text on HPGL plot

-  28.05.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLLText(double x,
              double y,
              char  *string)
{
   char buffer[80];

   sprintf(buffer,"PU;PA%d, %d;LB%s\\;\n", (int)(10000*x)+25,
           (int)(10000*y)+25,string);
   myputs(HPGLFile,buffer);

   return(0);
}
/************************************************************************/
/*>int HPGLFont(int font, int size)
   --------------------------------
*//**

   \param[in]     font     The HPGL character set
   \param[in]     size     The size (points)
   \return                 Always 0

   Set font for HPGL plot

-  28.05.92 Original   By: ACRM
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int HPGLFont(int font,
             int size)
{
   char buffer[80];
   double width,height;

   height =
      (double)size * 10000 * 2.54 / (1.5 * 72.0 * PSxpicsize * 1024);
   width  =
      (double)size * 20000 * 2.54 / (6.0 * 72.0 * PSxpicsize * 1024);

   sprintf(buffer,"CA%-2d;SI%5.3f, %5.3f;\n",font,width,height);
   myputs(HPGLFile,buffer);

   return(0);
}

/************************************************************************/
/*>int HPGLCross(double x, double y, double size)
   ----------------------------------------------
*//**

   \param[in]     x        x position (0.0 to 1.0 across the picture)
   \param[in]     y        y position (0.0 to 1.0 up the picture)
   \param[in]     size     The cross's size (points)
   \return                 Always 0

   Draws a cross of size at x,y.

-  08.12.92 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
int HPGLCross(double x,
              double y,
              double size)
{
   char     buffer[160];
   int      xpos,
            ypos,
            xpltsize,
            ypltsize;

   xpos     = (int)(10000.0 * x);
   ypos     = (int)(10000.0 * y);
   size    /= 4.0;
   xpltsize = (int)((size * 10000.0) / (72.0 * PSxpicsize));
   ypltsize = (int)((size * 10000.0) / (72.0 * PSypicsize));

   sprintf(buffer,"PU;PA%d,%d;PD;PA%d,%d;PU;PA%d,%d;PD;PA%d,%d;\n",
           xpos-xpltsize,ypos-ypltsize,xpos+xpltsize,ypos+ypltsize,
           xpos-xpltsize,ypos+ypltsize,xpos+xpltsize,ypos-ypltsize);
   myputs(HPGLFile,buffer);

   return(0);
}

