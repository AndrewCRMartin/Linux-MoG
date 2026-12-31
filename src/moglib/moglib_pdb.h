/************************************************************************/
/**

   Program:    MoGLi
   \file       moglib_pdb.h

   \version    V1.0.0
   \date       31.12.26
   \brief      BiopLib's PDB and CSSR headers, for MoGLi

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
   Brings in BiopLib's pdb.h and cssr.h (the PDB linked list;
   blReadPDB() returns the list it allocates). BiopLib's old names
   (deprecated.h: ReadPDB() and others) are left out (NODEPRECATION).
   BiopLib's MathType.h has a COOR type, as src/routines/fit.h has (both
   three doubles, x, y, z): BiopLib's is renamed while its headers are
   read.

**************************************************************************

   Usage:
   ======

**************************************************************************

   Revision History:
   =================
-  V1.0.0    31.12.26 Original (from shim/mylib/mylib:pdb.h)
                      By: CLAUDE

*************************************************************************/
#ifndef MOGLIB_PDB_H
#define MOGLIB_PDB_H

#ifndef NODEPRECATION
#define NODEPRECATION
#endif

#define COOR blCOOR
#include "../bioplib/pdb.h"
#include "../bioplib/cssr.h"
#undef COOR

#endif /* MOGLIB_PDB_H                                                 */
