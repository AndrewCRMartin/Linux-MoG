/***************************************************************************

   Program:    Build
   File:       rou2.c
   
   Version:    V0.1
   Date:       08.03.91
   Function:   Menu and gadget handler routines
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================

***************************************************************************/

#include <string.h>

#include "includes.h"
#include "build.h"

/**************************************************************************/
PlaceGroup(num)
int num;
{
   /* Allocate space for the next item in the structure */
   if(mol)
   {
      ALLOCNEXTPREV(mol,GROUP);
   }
   else
   {
      INITPREV(mol,GROUP);
      molstart = mol;
   }
   
   if(!NAtom)
   {
      /* Simply place it in the middle */
      CopyGroup(mol,groups[num]);
   }
   else
   {
      GROUP *atom;
      int   link;
   
      /* Copy it in to the mol array */
      CopyGroup(mol,groups[num]);
      /* Wait for user to click on a position */
      WaitAndFindPos(&atom,&link);
      
      /* Place it there */
      ActualPlaceGroup(atom,link);
   }
   NAtom++;

   DrawIt();
   
   return(0);
}

/**************************************************************************/
ReadKnownGroups()
{
   int j;
   
   j=0;
   
   /* Number of joins */
   groups[j].njoin = 4;
   /* Allocate space */
   groups[j].x     = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].y     = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].link  = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].truex = (float *)malloc(groups[j].njoin * sizeof(float));
   groups[j].truey = (float *)malloc(groups[j].njoin * sizeof(float));
   groups[j].truez = (float *)malloc(groups[j].njoin * sizeof(float));
   /* Copy in information */
   strcpy(groups[j].label,"C");
   groups[j].centx = 0;
   groups[j].centy = 0;

   groups[j].x[0] =  20; groups[j].y[0] =   0;
   groups[j].x[1] =   0; groups[j].y[1] =  20;
   groups[j].x[2] = -20; groups[j].y[2] =   0;
   groups[j].x[3] =   0; groups[j].y[3] = -20;
   
   groups[j].link[0] = -1;
   groups[j].link[1] = -1;
   groups[j].link[2] = -1;
   groups[j].link[3] = -1;
   
   j=1;
   
   /* Number of joins */
   groups[j].njoin = 3;
   /* Allocate space */
   groups[j].x     = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].y     = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].link  = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].truex = (float *)malloc(groups[j].njoin * sizeof(float));
   groups[j].truey = (float *)malloc(groups[j].njoin * sizeof(float));
   groups[j].truez = (float *)malloc(groups[j].njoin * sizeof(float));
   /* Copy in information */
   strcpy(groups[j].label,"C");
   groups[j].centx = 0;
   groups[j].centy = 0;

   groups[j].x[0] =  20; groups[j].y[0] =   0;
   groups[j].x[1] = -14; groups[j].y[1] =  14;
   groups[j].x[2] = -14; groups[j].y[2] = -14;
   
   groups[j].link[0] = -1;
   groups[j].link[1] = -1;
   groups[j].link[2] = -1;
   
   j=2;
   
   /* Number of joins */
   groups[j].njoin = 2;
   /* Allocate space */
   groups[j].x     = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].y     = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].link  = (int   *)malloc(groups[j].njoin * sizeof(int));
   groups[j].truex = (float *)malloc(groups[j].njoin * sizeof(float));
   groups[j].truey = (float *)malloc(groups[j].njoin * sizeof(float));
   groups[j].truez = (float *)malloc(groups[j].njoin * sizeof(float));
   /* Copy in information */
   strcpy(groups[j].label,"C");
   groups[j].centx = 0;
   groups[j].centy = 0;

   groups[j].x[0] =  20; groups[j].y[0] =   0;
   groups[j].x[1] = -20; groups[j].y[1] =   0;
   
   groups[j].link[0] = -1;
   groups[j].link[1] = -1;
   
   return(0);
}
/**************************************************************************/
CopyGroup(to,from)
GROUP *to,from;
{
   int j;
   
   strcpy(to->label,from.label);
   to->centx = 0;
   to->centy = 0;
   to->njoin = from.njoin;
   /* Allocate space */
   to->x     = (int   *)malloc(to->njoin * sizeof(int));
   to->y     = (int   *)malloc(to->njoin * sizeof(int));
   to->link  = (int   *)malloc(to->njoin * sizeof(int));
   to->truex = (float *)malloc(to->njoin * sizeof(float));
   to->truey = (float *)malloc(to->njoin * sizeof(float));
   to->truez = (float *)malloc(to->njoin * sizeof(float));
   
   for(j=0;j<to->njoin;j++)
   {
      to->x[j]     = from.x[j];
      to->y[j]     = from.y[j];
      to->truex[j] = from.truex[j];
      to->truey[j] = from.truey[j];
      to->truez[j] = from.truez[j];
      to->link[j]  = from.link[j];
   }
   
   return(0);
}

/**************************************************************************/
DrawIt()
{
   GROUP *p;
   int   j,k;
   
   SetAPen(rp,1);
   SetBPen(rp,0);
   
   for(p=molstart;p;NEXT(p))
   {
      for(j=0;j<p->njoin;j++)
      {
         Move(rp,p->x[j]+HalfScrWidth,HalfScrHeight - p->y[j]);
         if((k=p->link[j]) == -1)
         {
            Draw(rp,p->centx+HalfScrWidth,HalfScrHeight - p->centy);
         }
         else
         {
            Draw(rp,p->x[j+k]+HalfScrWidth,HalfScrHeight - p->y[j+k]);
         }
      }
      SetDrMd(rp,JAM2);
      Move(rp,p->centx+HalfScrWidth,HalfScrHeight - p->centy);
      Text(rp,p->label,strlen(p->label));
      SetDrMd(rp,JAM1);
   }
   
   return(0);
}
/**************************************************************************/
/*
   This routine waits for a mouse click & returns the picked group and
   atom.
*/
WaitAndFindPos(nearp,nearj)
GROUP **nearp;
int   *nearj;
{
   int      dist,
            near = 1000000,
            mousex,
            mousey;
   ULONG    Signals,
            MIClass;
   USHORT   MICode;
   struct   IntuiMessage *message;
   GROUP    *p;


//   OffMenu(DWindow,MenuNumProject);

   Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
   while(message=(struct IntuiMessage *)GetMsg(DWindow->UserPort))
   {
      MIClass = message->Class;
      MICode  = message->Code;
      mousex  = message->MouseX;
      mousey  = message->MouseY;
      ReplyMsg(message);

      if((MIClass == MOUSEBUTTONS) && (MICode == SELECTDOWN))
      {
         /* Find the nearest atom */
         for(p=molstart;p;NEXT(p))
         {
            for(j=0;j<p->njoin;j++)
            {
               dist = (mousex - (p->x[j]+HalfScrWidth)) *
                      (mousex - (p->x[j]+HalfScrWidth)) +
                      (mousey - (HalfScrHeight - p->y[j])) *
                      (mousey - (HalfScrHeight - p->y[j]));
               if(dist < near)
               {
                  *nearp = p;
                  near   = dist;
                  *nearj = j;
               }
            }
         }
      }
   }
   
   if((MIClass == MOUSEBUTTONS) && (MICode == SELECTDOWN))
   {
      /* Eat messages from the SELECTUP */
   
      Signals = Wait(1<<DWindow->UserPort->mp_SigBit);
      while(message=(struct IntuiMessage *)GetMsg(DWindow->UserPort))
         ReplyMsg(message);
   }

//   OnMenu(DWindow,MenuNumProject);

   return(0);
}
/**************************************************************************/
/*
   Positions the current atom, mol, so it joins onto atom at link
*/
ActualPlaceGroup(atom,link)
GROUP *atom;
int   link;
{
   
   
   return(0);
}
