/************************************************************************/
/**

   Program:    MoGLi
   \file       rou3.c

   \version    V1.2.1
   \date       31.12.26
   \brief      Gadget handler routines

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
   Gadget handler routines.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    25.09.91 First full working version
-  V1.1.0    16.10.91 Move group rotations didn't work (at all!!!).
                      Changed calls to MakeTrue() to MakeTrueFit().
-  V1.2.0    17.07.93 Compiles cleanly under SAS/C V6.3
-  V1.2.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall   By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

/* GTK: each transformation repeats until the control button is let go,
   which lx_control_poll() reports in place of the GADGETUP message
*/
#undef  GetMsg
#undef  ReplyMsg
/************************************************************************/
/* Defines and macros
*/
#define GetMsg(port)  lx_control_poll()
#define ReplyMsg(msg) ((void)0)

/************************************************************************/
/*>int DoXRot1(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform +ve x rotation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoXRot1(APTR object)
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
      } while(!(message=(struct IntuiMessage *)
                GetMsg(CWindow->UserPort)));
/*      MakeTrue(count,0,0);                                           */
/*    V1.1:                                                            */
      MakeTrueFit();
   }
   else
   {
      do
      {
         xrotate1();
         Display(0);
      } while(!(message=(struct IntuiMessage *)
                GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoXRot2(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform -ve x rotation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoXRot2(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
/*      MakeTrue(-count,0,0);                                          */
/*    V1.1:                                                            */
      MakeTrueFit();
   }
   else
   {
      do
      {
         xrotate2();
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoYRot1(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform +ve y rotation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoYRot1(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,count,0);                                           */
/*    V1.1:                                                            */
      MakeTrueFit();
   }
   else
   {
      do
      {
         yrotate1();
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoYRot2(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform -ve y rotation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoYRot2(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,-count,0);                                          */
/*    V1.1:                                                            */
      MakeTrueFit();
   }
   else
   {
      do
      {
         yrotate2();
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoZRot1(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform +ve z rotation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoZRot1(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,0,count);                                           */
/*    V1.1:                                                            */
      MakeTrueFit();
   }
   else
   {
      do
      {
         zrotate2();
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoZRot2(APTR object)
   ------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform -ve z rotation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoZRot2(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
/*      MakeTrue(0,0,-count);                                          */
/*    V1.1:                                                            */
      MakeTrueFit();
   }
   else
   {
      do
      {
         zrotate1();
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoXTrans1(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform -ve x translation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoXTrans1(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(-1,0,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoXTrans2(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform +ve x translation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoXTrans2(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(1,0,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoYTrans1(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform +ve y translation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoYTrans1(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(0,1,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoYTrans2(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform -ve y translation

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoYTrans2(APTR object)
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
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
      MakeTrueFit();
   }
   else
   {
      do
      {
         translate(0,-1,0);
         Display(0);
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoZTrans1(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform +ve z translation or +ve torsion spin

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoZTrans1(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoZTrans1()\n");
#endif
   /* Linux: Z+ moves the structure, in Torsion mode too: the panel's
      Torsion buttons spin the torsion (main.c's LxTorsion())
   */
   if(FALSE)
   {
      int count = 0;
      do
      {
         SpinTor(1);
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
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
         } while (!(message=(struct IntuiMessage *)
                    GetMsg(CWindow->UserPort)));
         MakeTrueFit();
      }
      else
      {
         do
         {
            translate(0,0,1);
            Display(0);
         } while (!(message=(struct IntuiMessage *)
                    GetMsg(CWindow->UserPort)));
      }
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoZTrans2(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform -ve z translation or -ve torsion spin

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoZTrans2(APTR object)
{
   struct IntuiMessage *message;
#ifdef TRACE
   printf("Entered DoZTrans2()\n");
#endif
   /* Linux: Z- moves the structure, in Torsion mode too (as Z+)       */
   if(FALSE)
   {
      int count = 0;
      do
      {
         SpinTor(-1);
         Display(0);
         count++;
      } while (!(message=(struct IntuiMessage *)
                 GetMsg(CWindow->UserPort)));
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
         } while (!(message=(struct IntuiMessage *)
                    GetMsg(CWindow->UserPort)));
         MakeTrueFit();
      }
      else
      {
         do
         {
            translate(0,0,-1);
            Display(0);
         } while (!(message=(struct IntuiMessage *)
                    GetMsg(CWindow->UserPort)));
      }
   }
   ReplyMsg((struct Message *)message);

   EndDisplay();
   return(0);
}
/************************************************************************/
/*>int DoMagnify(APTR object)
   --------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform magnification

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoMagnify(APTR object)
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
/************************************************************************/
/*>int DoReduce(APTR object)
   -------------------------
*//**

   \param[in]     object   Unused
   \return                 Always 0

   Handles gadget to perform reduction

-  25.09.91 Original   By: ACRM
-  19.05.92 ANSIed and documented
-  31.12.26 int return type given; header to CLAUDE.md   By: CLAUDE
*/
int DoReduce(APTR object)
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

