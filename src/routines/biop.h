/************************************************************************/
/**

   Program:    MoGLi
   \file       biop.h

   \version    V1.0.1
   \date       31.12.26
   \brief      Function prototypes for Biop library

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
   Function prototypes for Biop library.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; an include guard;
                      conventional #includes   By: CLAUDE

*************************************************************************/
#ifndef ROUTINES_BIOP_H
#define ROUTINES_BIOP_H

/* ******** Prototypes for functions defined in angle.c *********      */
double angle(double xi,double yi,double zi,
            double xj,double yj,double zj,
            double xk,double yk,double zk);
double phi(double xi,double yi,double zi,
          double xj,double yj,double zj,
          double xk,double yk,double zk,
          double xl,double yl,double zl);
double simpleangle(double ang);

#endif /* ROUTINES_BIOP_H                                              */
