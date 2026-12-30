/************************************************************************/
/**

   Program:    MoGLi
   \file       orientate.c

   \version    V1.0.0
   \date       31.12.26
   \brief      Display > Orientate: the CAs' principal axes along Y
               and X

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
   The amino acids' CA atoms' principal axes: the eigenvectors of
   their coordinates' covariance matrix (by Jacobi rotations). The
   molecule is turned so that the first (the largest eigenvalue: the
   CAs' longest direction) points along the screen's Y axis, the
   N-terminus (the first CA) towards the top, and the second along X,
   the C-terminus (the last CA) towards the right (or not to the
   left); the third is then along Z (a turn, never a mirror image).
   The CAs' centre is put at the centre of the display and of
   rotation (as Display > Recentre puts the atoms'), so the view is
   the same whatever it was before; the zoom is kept.

**************************************************************************

   Usage:
   ======
   LxOrientate() is Display > Orientate.

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original   By: CLAUDE

*************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "includes.h"
#include "mog.h"

/************************************************************************/
/* Defines and macros
*/
#define LX_JACOBI_SWEEPS 50          /* Jacobi's most sweeps           */
#define LX_JACOBI_SMALL  1.0e-12     /* off-diagonal taken as 0        */

/************************************************************************/
/* Globals
*/

/************************************************************************/
/* Prototypes
*/
int MakeDispArray(void);
int RefreshDisplay(int flag);

static int  isCA(int j);
static int  caCentre(double centre[3], int *first, int *last);
static void covariance(const double centre[3], double cov[3][3]);
static void jacobi(double a[3][3], double value[3],
                   double vector[3][3]);
static void rotateJacobi(double a[3][3], double vector[3][3], int p,
                         int q);
static void principalAxes(double cov[3][3], double axis[3][3]);
static void cross(const double a[3], const double b[3], double out[3]);
static void signAxes(double axis[3][3], const double centre[3],
                     int first, int last);
static void turnAtoms(double axis[3][3], const double centre[3]);

/************************************************************************/
/*>static int isCA(int j)
   ----------------------
*//**

   \param[in]     j        An atom (index into mol[])
   \return                 TRUE if it is an amino acid's CA

-  31.12.26 Original   By: CLAUDE
*/
static int isCA(int j)
{
   return(!strcmp(mol[j].atnam, "CA") &&
          LxIsAminoAcid(mol[j].resnam));
}

/************************************************************************/
/*>static int caCentre(double centre[3], int *first, int *last)
   ------------------------------------------------------------
*//**

   \param[out]    centre   The CAs' mean true coordinates
   \param[out]    first    The first CA (index into mol[])
   \param[out]    last     The last
   \return                 How many CAs there are

-  31.12.26 Original   By: CLAUDE
*/
static int caCentre(double centre[3], int *first, int *last)
{
   int j, n = 0;

   centre[0] = centre[1] = centre[2] = 0.0;
   *first = *last = -1;
   for(j = 0; j < NAtom; j++)
   {
      if(!isCA(j)) continue;
      if(*first < 0) *first = j;
      *last = j;
      centre[0] += mol[j].truex;
      centre[1] += mol[j].truey;
      centre[2] += mol[j].truez;
      n++;
   }
   if(n > 0)
   {
      centre[0] /= n;
      centre[1] /= n;
      centre[2] /= n;
   }
   return(n);
}

/************************************************************************/
/*>static void covariance(const double centre[3], double cov[3][3])
   ----------------------------------------------------------------
*//**

   \param[in]     centre   The CAs' centre
   \param[out]    cov      Their coordinates' covariance matrix (summed,
                           not divided: the eigenvectors are the same)

-  31.12.26 Original   By: CLAUDE
*/
static void covariance(const double centre[3], double cov[3][3])
{
   double d[3];
   int    j, row, col;

   memset(cov, 0, 9 * sizeof(double));
   for(j = 0; j < NAtom; j++)
   {
      if(!isCA(j)) continue;
      d[0] = mol[j].truex - centre[0];
      d[1] = mol[j].truey - centre[1];
      d[2] = mol[j].truez - centre[2];
      for(row = 0; row < 3; row++)
      {
         for(col = 0; col < 3; col++)
            cov[row][col] += d[row] * d[col];
      }
   }
}

/************************************************************************/
/*>static void rotateJacobi(double a[3][3], double vector[3][3], int p,
                            int q)
   --------------------------------------------------------------------
*//**

   \param[in,out] a        A symmetric matrix: a[p][q] made 0
   \param[in,out] vector   The rotations so far (columns): this one
                           added
   \param[in]     p        A row
   \param[in]     q        A column (p < q)

   One Jacobi rotation.

-  31.12.26 Original   By: CLAUDE
*/
static void rotateJacobi(double a[3][3], double vector[3][3], int p,
                         int q)
{
   double theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]),
          tangent, cosine, sine, kp, kq;
   int    k;

   tangent = (theta >= 0.0 ? 1.0 : -1.0) /
             (fabs(theta) + sqrt(theta * theta + 1.0));
   cosine  = 1.0 / sqrt(tangent * tangent + 1.0);
   sine    = tangent * cosine;
   for(k = 0; k < 3; k++)                  /* a = J' a J               */
   {
      kp = a[k][p];
      kq = a[k][q];
      a[k][p] = cosine * kp - sine * kq;
      a[k][q] = sine * kp + cosine * kq;
   }
   for(k = 0; k < 3; k++)
   {
      kp = a[p][k];
      kq = a[q][k];
      a[p][k] = cosine * kp - sine * kq;
      a[q][k] = sine * kp + cosine * kq;
   }
   for(k = 0; k < 3; k++)
   {
      kp = vector[k][p];
      kq = vector[k][q];
      vector[k][p] = cosine * kp - sine * kq;
      vector[k][q] = sine * kp + cosine * kq;
   }
}

/************************************************************************/
/*>static void jacobi(double a[3][3], double value[3],
                      double vector[3][3])
   ---------------------------------------------------
*//**

   \param[in,out] a        A symmetric matrix (made diagonal)
   \param[out]    value    Its eigenvalues
   \param[out]    vector   Their eigenvectors (the columns)

-  31.12.26 Original   By: CLAUDE
*/
static void jacobi(double a[3][3], double value[3],
                   double vector[3][3])
{
   int sweep, p, q;

   memset(vector, 0, 9 * sizeof(double));
   vector[0][0] = vector[1][1] = vector[2][2] = 1.0;
   for(sweep = 0; sweep < LX_JACOBI_SWEEPS; sweep++)
   {
      if(fabs(a[0][1]) + fabs(a[0][2]) + fabs(a[1][2]) <
         LX_JACOBI_SMALL * (fabs(a[0][0]) + fabs(a[1][1]) +
                            fabs(a[2][2]) + LX_JACOBI_SMALL))
         break;
      for(p = 0; p < 2; p++)
      {
         for(q = p + 1; q < 3; q++)
         {
            if(a[p][q] != 0.0) rotateJacobi(a, vector, p, q);
         }
      }
   }
   for(p = 0; p < 3; p++)
      value[p] = a[p][p];
}

/************************************************************************/
/*>static void cross(const double a[3], const double b[3],
                     double out[3])
   -------------------------------------------------------
*//**

   \param[in]     a        A vector
   \param[in]     b        Another
   \param[out]    out      a x b

-  31.12.26 Original   By: CLAUDE
*/
static void cross(const double a[3], const double b[3], double out[3])
{
   out[0] = a[1] * b[2] - a[2] * b[1];
   out[1] = a[2] * b[0] - a[0] * b[2];
   out[2] = a[0] * b[1] - a[1] * b[0];
}

/************************************************************************/
/*>static void principalAxes(double cov[3][3], double axis[3][3])
   --------------------------------------------------------------
*//**

   \param[in,out] cov      The CAs' covariance matrix (made diagonal)
   \param[out]    axis     axis[0] the eigenvector of the largest
                           eigenvalue, axis[1] the next's, axis[2]
                           axis[1] x axis[0] (unit vectors)

-  31.12.26 Original   By: CLAUDE
*/
static void principalAxes(double cov[3][3], double axis[3][3])
{
   double value[3], vector[3][3];
   int    order[3] = {0, 1, 2}, i, k, swap;

   jacobi(cov, value, vector);
   for(i = 0; i < 2; i++)                  /* largest first            */
   {
      for(k = i + 1; k < 3; k++)
      {
         if(value[order[k]] > value[order[i]])
         {
            swap     = order[i];
            order[i] = order[k];
            order[k] = swap;
         }
      }
   }
   for(i = 0; i < 2; i++)
   {
      for(k = 0; k < 3; k++)
         axis[i][k] = vector[k][order[i]];
   }
   cross(axis[1], axis[0], axis[2]);       /* X x Y = Z                */
}

/************************************************************************/
/*>static void signAxes(double axis[3][3], const double centre[3],
                        int first, int last)
   ---------------------------------------------------------------
*//**

   \param[in,out] axis     The principal axes (principalAxes()'s)
   \param[in]     centre   The CAs' centre
   \param[in]     first    The first CA (the N-terminus)
   \param[in]     last     The last (the C-terminus)

   The first axis turned to point from the centre towards the first
   CA; the second towards the last; the third their cross product
   again (a turn, never a mirror image).

-  31.12.26 Original   By: CLAUDE
*/
static void signAxes(double axis[3][3], const double centre[3],
                     int first, int last)
{
   int    atom[2], i, k;
   double d[3], dot;

   atom[0] = first;
   atom[1] = last;
   for(i = 0; i < 2; i++)
   {
      d[0] = mol[atom[i]].truex - centre[0];
      d[1] = mol[atom[i]].truey - centre[1];
      d[2] = mol[atom[i]].truez - centre[2];
      dot  = d[0] * axis[i][0] + d[1] * axis[i][1] + d[2] * axis[i][2];
      if(dot < 0.0)
      {
         for(k = 0; k < 3; k++)
            axis[i][k] = -axis[i][k];
      }
   }
   cross(axis[1], axis[0], axis[2]);
}

/************************************************************************/
/*>static void turnAtoms(double axis[3][3], const double centre[3])
   ----------------------------------------------------------------
*//**

   \param[in]     axis     The principal axes: the view's Y, X and Z
   \param[in]     centre   The CAs' centre (true coordinates)

   Every atom's view coordinates: its true coordinates about the
   centre (the display's centre), in the axes, the second along X,
   the first along Y.

-  31.12.26 Original   By: CLAUDE
*/
static void turnAtoms(double axis[3][3], const double centre[3])
{
   static const int view[3] = {1, 0, 2};   /* axis[i] is the view's    */
   double           d[3], out[3];
   int              j, i;

   for(j = 0; j < NAtom; j++)
   {
      d[0] = mol[j].truex - centre[0];
      d[1] = mol[j].truey - centre[1];
      d[2] = mol[j].truez - centre[2];
      for(i = 0; i < 3; i++)
      {
         out[view[i]] = d[0] * axis[i][0] + d[1] * axis[i][1] +
                        d[2] * axis[i][2];
      }
      mol[j].x = out[0];
      mol[j].y = out[1];
      mol[j].z = out[2];
   }
}

/************************************************************************/
/*>void LxOrientate(void)
   ----------------------
*//**

   Display > Orientate (greyed in Move Group and Torsion modes:
   GroupMenusOff(), rou2b.c): the molecule turned so that the CAs'
   longest principal axis is along Y, the N-terminus at the top, and
   the next along X, their centre at the display's; a message if
   there are fewer than 3 CAs.

-  31.12.26 Original   By: CLAUDE
*/
void LxOrientate(void)
{
   double centre[3], cov[3][3], axis[3][3];
   int    first, last;

   if(DoGroups || DoTorsion) return;
   if(caCentre(centre, &first, &last) < 3)
   {
      ReqMessage(DWindow, "Orientate needs 3 or more amino acids' CAs",
                 0);
      return;
   }
   LxGLBake();                             /* OpenGL's turn: none      */
   covariance(centre, cov);
   principalAxes(cov, axis);
   signAxes(axis, centre, first, last);
   turnAtoms(axis, centre);
   if(LxScripted())
   {
      printf("ORIENTATE: Y %.4f %.4f %.4f X %.4f %.4f %.4f\n",
             axis[0][0], axis[0][1], axis[0][2], axis[1][0], axis[1][1],
             axis[1][2]);
      fflush(stdout);
   }
   MakeDispArray();
   RefreshDisplay(1);
}
