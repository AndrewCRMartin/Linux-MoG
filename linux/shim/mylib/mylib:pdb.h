/* "mylib:pdb.h": the PDB linked list: BiopLib's (../../../bioplib), whose
 * blReadPDB() returns the list it allocates.
 *
 * BiopLib's old names (deprecated.h: ReadPDB() and others) are left out
 * (NODEPRECATION). This wrapper adds an include guard, shared by every
 * alias of the header. */
#ifndef SHIM_REAL_PDB_H
#define SHIM_REAL_PDB_H
#ifndef NODEPRECATION
#define NODEPRECATION
#endif
/* BiopLib's MathType.h has a COOR type, as CPK's cpk.h has (both three
   doubles, x, y, z): BiopLib's is renamed while its headers are read */
#define COOR blCOOR
#include "../../../src/bioplib/pdb.h"
#include "../../../src/bioplib/cssr.h"
#undef COOR
#endif
