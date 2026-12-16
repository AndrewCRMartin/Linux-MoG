/*************************************************************************

   colour.c: colours without pens (the GTK build only; linux/README).

   On the Amiga every colour was one of 16 pens, each set through the
   palette (Colour > Set Palette). Here a colour is the colour itself:
   LX_RGB | 0xRRGGBB (mog_gtk.h), any of 16.7M, which the display draws
   as it is. Atoms, bonds, labels and the background have one each.

   Numbers 0-15, where they are still read (mog.def's and colour files'
   ATOM, TYPE, ZONE, LINK and LABELPEN, as before), are the 16 standard
   colours: the Amiga palette's, which PEN lines set; LxColour() makes
   one the colour it is at that moment. A colour can also be given
   there as #RRGGBB.

   Depth cueing no longer sets pens 7-12 to darker copies of 1-6: a
   bond or atom behind the centre is drawn at 2/3 of its own colour
   (LxCue()), whatever the colour.

*************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "includes.h"
#include "mog.h"
#include "mylib:AmigaSupp.h"

extern int RefreshDisplay(int);

int LxBackground = 0;          /* standard colour 0 until chosen */

int LxColour(int colour)
{
   if(colour & LX_RGB) return(colour);
   if(colour < 0)  colour = 0;
   if(colour > 15) colour = 15;
   return(LX_RGB | (int)lx_rgb(colour));
}

/* Groups and Torsion colour each group by its number, as the Amiga
   took it as a pen: standard colour number & 15 */
int LxGroupColour(int group)
{
   return(LxColour(group & 15));
}

int LxCue(int colour, int behind)
{
   unsigned long v;
   if(!DepthCueFlag || !behind) return(LxColour(colour));
   v = lx_rgb(colour);
   return(LX_RGB | (int)(((((v >> 16) & 0xFF) * 2 / 3) << 16) |
                         ((((v >> 8)  & 0xFF) * 2 / 3) << 8)  |
                          (((v)       & 0xFF) * 2 / 3)));
}

/* "#RRGGBB" (any case), or a number, kept to 0-15 as the Amiga's MoG
   kept it: TRUE and *colour, or FALSE if neither */
int LxParseColour(char *s, int *colour)
{
   char *end;
   long  v;
   while(*s == ' ' || *s == '\t') s++;
   if(*s == '#')
   {
      v = strtol(s + 1, &end, 16);
      if(end != s + 7 || (*end && *end != ' ' && *end != '\t'))
         return(FALSE);
      *colour = LX_RGB | (int)v;
      return(TRUE);
   }
   v = strtol(s, &end, 10);
   if(end == s || (*end && *end != ' ' && *end != '\t')) return(FALSE);
   *colour = LxColour(v < 0 ? 0 : v > 15 ? 15 : (int)v);
   return(TRUE);
}

/* Colour > Background Colour */
void LxBackgroundColour(void)
{
   int c = LxBackground;
   if(lx_choose_colour("Background Colour", &c))
   {
      LxBackground = c;
      RefreshDisplay(TRUE);         /* erased in the new colour */
   }
}

/* Colour > Label Colour: atom labels, coordinates, measurements */
void LxLabelColour(void)
{
   int c = labelpen;
   if(lx_choose_colour("Label Colour", &c))
   {
      labelpen = c;
      RefreshDisplay(TRUE);
   }
}
