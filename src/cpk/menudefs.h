/***************************************************************************

   Program:    CPK
   File:       menudefs.h
   
   Version:    V1.0
   Date:       14.03.91
   Function:   Menu definitions
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.0     07/10/91
   First full working version

***************************************************************************/
#define ColourGadgetList ColourOK
#define LightGadgetList  LightOK

/*                                              Sub  Item  Menu
                                               <----><-----><----> */
#define MenuNumPreview        0x0020        /* 0000 0000 0010 0000 */
#define MenuNumRender         0x0040        /* 0000 0000 0100 0000 */
#define MenuNumSaveIFF        0x0060        /* 0000 0000 0110 0000 */
#define MenuNumRemoveImage    0x0080        /* 0000 0000 1000 0000 */
#ifdef __linux__
/* GTK: Project > Export has a sub-menu (IFF, PNG, JPEG) in place of
   Save IFF: enable and disable the whole item */
#undef  MenuNumSaveIFF
#define MenuNumSaveIFF        (0x0060|(NOSUB<<11))
#endif

#define MenuNumProject        0x0000|(NOITEM<<5)
#define MenuNumStructure      0x0001|(NOITEM<<5)
#define MenuNumDisplay        0x0002|(NOITEM<<5)
#define MenuNumAttributes     0x0003|(NOITEM<<5)
