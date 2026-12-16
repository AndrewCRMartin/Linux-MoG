/* "mylib:pdb.h": the PDB linked list.
 *
 * With __linux__ (the GTK programs) it is BiopLib's (../../../bioplib),
 * whose blReadPDB() returns the list it allocates. Without __linux__
 * (the .sdl programs, the original code unchanged) it is the original
 * library header, src/routines/pdb.h, with ReadPDB(fp, pdb, natom).
 *
 * BiopLib's old names (deprecated.h: ReadPDB() and others, with the new
 * arguments) are left out (NODEPRECATION): the original library's names
 * are different functions. The original headers have no include
 * guards; this wrapper adds one, shared by every alias of the header. */
#ifndef SHIM_REAL_PDB_H
#define SHIM_REAL_PDB_H
#ifdef __linux__
#ifndef NODEPRECATION
#define NODEPRECATION
#endif
/* BiopLib's MathType.h has a COOR type, as CPK's cpk.h has (both three
   doubles, x, y, z): BiopLib's is renamed while its headers are read */
#define COOR blCOOR
#include "../../../src/bioplib/pdb.h"
#include "../../../src/bioplib/cssr.h"
#undef COOR
#else
#include "../../../src/routines/pdb.h"
#endif
#endif
