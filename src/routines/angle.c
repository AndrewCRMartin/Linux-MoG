/************************************************************************/
/**

   Program:    MoGLi
   \file       angle.c

   \version    V1.4.1
   \date       31.12.26
   \brief      Calculates angles and torsions in 3D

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
   These routines return angles and torsion angles. The definition of a
   torsion angle is the chemical definition:
   i.e. Assuming the atoms are co-planar:
            A---B          A---B
                | = 0.0        |  = 180.0
                |              |
            D---C              C---D

**************************************************************************

   Usage:
   ======
   double angle(xi,yi,zi,xj,yj,zj,xk,yk,zk)
   Input:   double    xi,yi,zi    Input coordinates
                     xj,yj,zj
                     xk,yk,zk
   Returns: double                The angle between the 3 atoms


   double phi(xi,yi,zi,xj,yj,zj,xk,yk,zk,xl,yl,zl)
   Input:   double    xi,yi,zi    Input coordinates
                     xj,yj,zj
                     xk,yk,zk
                     xl,yl,zl
   Returns: double                The torsion angle between the 4 atoms


   double simpleang(ang)
   Input:   double    ang         An angle
   Returns: double                Simplified angle

   Simplifies a signed angle to an unsigned angle <=2*PI

**************************************************************************

   Revision History:
   =================
-  V1.1.0    17.02.91 Corrected comments to new standard and added phi()
-  V1.2.0    04.03.91 angle() and phi() now return _correct_ values!
-  V1.3.0    01.06.92 ANSIed
-  V1.4.0    08.12.92 Changed abs() to ABS() from macros.h
-  V1.4.1    31.12.26 Layout and headers to CLAUDE.md; compiles cleanly
                      with -ansi -pedantic -Wall; conventional #includes
                      By: CLAUDE

*************************************************************************/

/* Includes
*/
#include <math.h>


#include "biop.h"
#include "macros.h"

/************************************************************************/
/*>double angle(double xi, double yi, double zi, double xj, double yj,
                double zj, double xk, double yk, double zk)
   -------------------------------------------------------------------
*//**

   \param[in]     xi       ,yi,zi    Input coordinates
   \param[in]     yi       y of atom i
   \param[in]     zi       z of atom i
   \param[in]     xj       ,yj,zj
   \param[in]     yj       y of atom j
   \param[in]     zj       z of atom j
   \param[in]     xk       ,yk,zk
   \param[in]     yk       y of atom k
   \param[in]     zk       z of atom k
   \return                 The angle between the 3 atoms

   The angle i-j-k (radians).

-  17.02.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
double angle(double xi,
            double yi,
            double zi,
            double xj,
            double yj,
            double zj,
            double xk,
            double yk,
            double zk)
{
   double qx,qy,qz,sq,px,py,pz,sp,cosa2,a2;

   px = xi - xj;
   py = yi - yj;
   pz = zi - zj;
   sp = sqrt(px * px + py * py + pz * pz);

   qx = xk - xj;
   qy = yk - yj;
   qz = zk - zj;
   sq = sqrt(qx * qx + qy * qy + qz * qz);

   cosa2 = (qx * px + qy * py + qz * pz) / (sp * sq);
   a2 = acos(cosa2);

   return(a2);
}

/************************************************************************/
/*>double phi(double xi, double yi, double zi, double xj, double yj,
              double zj, double xk, double yk, double zk, double xl,
              double yl, double zl)
   -----------------------------------------------------------------
*//**

   \param[in]     xi       ,yi,zi    Input coordinates
   \param[in]     yi       y of atom i
   \param[in]     zi       z of atom i
   \param[in]     xj       ,yj,zj
   \param[in]     yj       y of atom j
   \param[in]     zj       z of atom j
   \param[in]     xk       ,yk,zk
   \param[in]     yk       y of atom k
   \param[in]     zk       z of atom k
   \param[in]     xl       ,yl,zl
   \param[in]     yl       y of atom l
   \param[in]     zl       z of atom l
   \return                 The torsion angle between the 4 atoms

   The torsion angle i-j-k-l (radians).

-  17.02.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
double phi(double xi,
          double yi,
          double zi,
          double xj,
          double yj,
          double zj,
          double xk,
          double yk,
          double zk,
          double xl,
          double yl,
          double zl)
{
   double xij,yij,zij,
         xkj,ykj,zkj,
         xkl,ykl,zkl,
         dxi,dyi,dzi,
         gxi,gyi,gzi,
         bi,bk,ct,
         z1,z2,ap,s;


   xij = xi - xj;
   yij = yi - yj;
   zij = zi - zj;
   xkj = xk - xj;
   ykj = yk - yj;
   zkj = zk - zj;
   xkl = xk - xl;
   ykl = yk - yl;
   zkl = zk - zl;

   dxi = yij * zkj - zij * ykj;
   dyi = zij * xkj - xij * zkj;
   dzi = xij * ykj - yij * xkj;
   gxi = zkj * ykl - ykj * zkl;
   gyi = xkj * zkl - zkj * xkl;
   gzi = ykj * xkl - xkj * ykl;

   bi = dxi * dxi + dyi * dyi + dzi * dzi;
   bk = gxi * gxi + gyi * gyi + gzi * gzi;
   ct = dxi * gxi + dyi * gyi + dzi * gzi;

   /* boi2 = 1./bi; boj2 = 1./bk; (unused)                             */
   bi  = sqrt(bi);
   bk  = sqrt(bk);
   z1  = 1./bi;
   z2  = 1./bk;
   /* bioj = bi * z2; bjoi = bk * z1; (unused)                         */
   ct  = ct * z1 * z2;
   if (ct >  1.0)   ct = 1.0;
   if (ct < (-1.0)) ct = -1.0;
   ap  = acos(ct);

   s = xkj * (dzi * gyi - dyi * gzi)
     + ykj * (dxi * gzi - dzi * gxi)
     + zkj * (dyi * gxi - dxi * gyi);

   if (s < 0.0) ap = -ap;

   ap = (ap > 0.0) ? PI-ap : -(PI+ap);

   return(ap);
}

/************************************************************************/
/*>double simpleangle(double ang)
   ------------------------------
*//**

   \param[in]     ang      An angle
   \return                 Simplified angle

   Simplifies a signed angle to an unsigned angle <=2*PI

-  17.02.91 Original   By: ACRM
-  31.12.26 Header to CLAUDE.md   By: CLAUDE
*/
double simpleangle(double ang)
{
   /* Reduce to less than 360 degrees                                  */
   while(ang > 2*PI) ang -= 2*PI;

   if(ang >= 0.0 && ang <= PI)         /* 1st & 2nd quadrant +ve       */
      return(ang);
   else if(ang > PI)                   /* 3rd & 4th quadrant +ve       */
      ang = 2*PI - ang;
   else if(ang < 0.0 && ang > -PI)     /* 1st & 2nd quadrant -ve       */
      ang = ABS(ang);
   else                                /* 3rd & 4th quadrant -ve       */
      ang = 2*PI + ang;

   return(ang);
}
