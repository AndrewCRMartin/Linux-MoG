/****************************************************************************

   Program:    MoG
   File:       rou3.c
   
   Version:    V1.2
   Date:       12.02.91
   Function:   Gadget handler routines
   
   Copyright:  1991
   Author:     Andrew C. R. Martin
   EMail:      andrew@andrew-martin.org
               
*****************************************************************************

   This program is copyright and is licenced under the GPL V3.0
   Contact the author for any other licencing requirements.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   V1.0  25.09.91 First full working version
   V1.1  16.10.91 Move group rotations didn't work (at all!!!). 
                  Changed calls to MakeTrue() to MakeTrueFit().
   V1.2  17.07.93 Compiles cleanly under SAS/C V6.3

****************************************************************************/
#ifdef FPU
#include <m68881.h>
#endif

#include <stdio.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "mog.h"
#ifdef __linux__

/* GTK: each transformation repeats until the control button is let go,
   which lx_control_poll() reports in place of the GADGETUP message
*/
#undef  GetMsg
#undef  ReplyMsg
#define GetMsg(port)  lx_control_poll()
#define ReplyMsg(msg) ((void)0)
#endif

/***************************************************************************/
/*>DoXRot1(APTR object)
   --------------------
   Handles gadget to perform +ve x rotation
   19.05.92 ANSIed and documented
*/
DoXRot1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoXRot1()\n");
#endif
   if(DoGroups)
   {
      int count=0;
      do
      {
         xrotate1b();
         Display(0);
         count++;
      } while(!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
/*      MakeTrue(count,0,0); */
/*    V1.1: */
      MakeTrueFit();
   }
   else
   {
      do
      {
         xrotate1();
         Display(0);
      } while(!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoXRot2(APTR object)
   --------------------
   Handles gadget to perform -ve x rotation
   19.05.92 ANSIed and documented
*/
DoXRot2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoXRot2()\n");
#endif
   if(DoGroups)
   {
      int count=0;
      do
      {
         xrotate2b();
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
/*      MakeTrue(-count,0,0); */
/*    V1.1: */
      MakeTrueFit();
   }
   else
   {
      do
      {
         xrotate2();
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoYRot1(APTR object)
   --------------------
   Handles gadget to perform +ve y rotation
   19.05.92 ANSIed and documented
*/
DoYRot1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoYRot1()\n");
#endif
   if(DoGroups)
   {
      int count=0;
      do
      {
         yrotate1b();
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,count,0);  */
/*    V1.1: */
      MakeTrueFit();
   }
   else
   {
      do
      {
         yrotate1();
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoYRot2(APTR object)
   --------------------
   Handles gadget to perform -ve y rotation
   19.05.92 ANSIed and documented
*/
DoYRot2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoYRot2()\n");
#endif
   if(DoGroups)
   {
      int count=0;
      do
      {
         yrotate2b();
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,-count,0); */
/*    V1.1: */
      MakeTrueFit();
   }
   else
   {
      do
      {
         yrotate2();
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoZRot1(APTR object)
   --------------------
   Handles gadget to perform +ve z rotation
   19.05.92 ANSIed and documented
*/
DoZRot1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoZRot1()\n");
#endif
   if(DoGroups)
   {
      int count=0;
      do
      {
         zrotate2b();
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,0,count);  */
/*    V1.1: */
      MakeTrueFit();
   }
   else
   {
      do
      {
         zrotate2();
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoZRot2(APTR object)
   --------------------
   Handles gadget to perform -ve z rotation
   19.05.92 ANSIed and documented
*/
DoZRot2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoZRot2()\n");
#endif
   if(DoGroups)
   {
      int count=0;
      do
      {
         zrotate1b();
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,0,-count); */
/*    V1.1: */
      MakeTrueFit();
   }
   else
   {
      do
      {
         zrotate1();
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoXTrans1(APTR object)
   ----------------------
   Handles gadget to perform -ve x translation
   19.05.92 ANSIed and documented
*/
DoXTrans1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoXTrans1()\n");
#endif
   if(DoGroups)
   {
      do
      {
         translateb(-1,0,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(-1,0,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoXTrans2(APTR object)
   ----------------------
   Handles gadget to perform +ve x translation
   19.05.92 ANSIed and documented
*/
DoXTrans2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoXTrans2()\n");
#endif
   if(DoGroups)
   {
      do
      {
         translateb(1,0,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(1,0,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoYTrans1(APTR object)
   ----------------------
   Handles gadget to perform +ve y translation
   19.05.92 ANSIed and documented

*/
DoYTrans1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoYTrans1()\n");
#endif
   if(DoGroups)
   {
      do
      {
         translateb(0,1,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(0,1,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoYTrans2(APTR object)
   ----------------------
   Handles gadget to perform -ve y translation
   19.05.92 ANSIed and documented
*/
DoYTrans2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoYTrans2()\n");
#endif
   if(DoGroups)
   {
      do
      {
         translateb(0,-1,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(0,-1,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoZTrans1(APTR object)
   ----------------------
   Handles gadget to perform +ve z translation or +ve torsion spin
   19.05.92 ANSIed and documented
*/
DoZTrans1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoZTrans1()\n");
#endif
#ifdef __linux__
   /* Linux: Z+ moves the structure, in Torsion mode too: the panel's
      Torsion buttons spin the torsion (main.c's LxTorsion()) */
   if(FALSE)
#else
   if(DoTorsion)
#endif
   {
      int count = 0;
      do
      {
         SpinTor(1);
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      SpinTorTrue(count);
   }
   else
   {
      if(DoGroups)
      {
         do
         {
            translateb(0,0,1);
            Display(0);
         } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
         MakeTrueFit();
      }
      else
      {
         do
         {
            translate(0,0,1);
            Display(0);
         } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      }
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoZTrans2(APTR object)
   ----------------------
   Handles gadget to perform -ve z translation or -ve torsion spin
   19.05.92 ANSIed and documented
*/
DoZTrans2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoZTrans2()\n");
#endif
#ifdef __linux__
   /* Linux: Z- moves the structure, in Torsion mode too (as Z+) */
   if(FALSE)
#else
   if(DoTorsion)
#endif
   {
      int count = 0;
      do
      {
         SpinTor(-1);
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      SpinTorTrue(-count);
   }
   else
   {
      if(DoGroups)
      {
         do
         {
            translateb(0,0,-1);
            Display(0);
         } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
         MakeTrueFit();
      }
      else
      {
         do
         {
            translate(0,0,-1);
            Display(0);
         } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
      }
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoMagnify(APTR object)
   ----------------------
   Handles gadget to perform magnification
   19.05.92 ANSIed and documented
*/
DoMagnify(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoMagnify()\n");
#endif
   do
   {
      magnify();
      Display(0);
   } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/***************************************************************************/
/*>DoReduce(APTR object)
   ---------------------
   Handles gadget to perform reduction
   19.05.92 ANSIed and documented
*/
DoReduce(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoReduce()\n");
#endif
   do
   {
      reduce();
      Display(0);
   } while (!(message=(struct IntuiMessage *)GetMsg(CWindow->UserPort)));
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}

