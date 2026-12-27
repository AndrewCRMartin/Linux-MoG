/* The PDB/CSSR <-> MoG conversions of Convert (../../src/Convert/rou2.c) and
 * UnConvert (../../UnConvert/rou2.c), shared: those two files are built
 * once into the library mogconvert, which the GTK convert, unconvert and
 * MoGLi all link. This is the interface MoGLi uses, file to file; convert
 * and unconvert keep calling PDB2MOG(), MOG2PDB(), ... as they always
 * did.
 *
 * Each function returns NULL when it has worked, else a message saying
 * what went wrong.
 */
#ifndef MOG_CONVERT_H
#define MOG_CONVERT_H

/* File types: Convert's and UnConvert's TYPE_PDB and TYPE_CSSR */
#define MC_PDB      0
#define MC_CSSR     1

/* Atom selections: Convert's SELECT_ALL ... SELECT_NCACO (a CSSR file
   takes MC_ALL or MC_NOH; any other is taken as MC_ALL, as in Convert) */
#define MC_ALL      0
#define MC_NOH      1
#define MC_CA       2
#define MC_NCAC     3
#define MC_NCACO    4

/* Atoms with an x, y or z over this (9999.000 marks an atom with no
   position) are left out of every conversion, both ways (Convert's and
   UnConvert's FARCOORD) */
#define MC_FAR      9998.0

/* Leave them out of a PDB or CSSR list: they are unlinked and freed,
   except, with keep_leading, those before the first kept, which are
   passed over (still linked to the list's first entry, for its owner to
   free). Gives the first atom kept (NULL if none) and how many are
   kept (natom may be NULL). In src/Convert/rou2.c. */
struct pdb_entry  *DropFarPDB(struct pdb_entry *pdb, int *natom,
                              int keep_leading);
struct cssr_entry *DropFarCSSR(struct cssr_entry *cssr, int *natom,
                               int keep_leading);

/* A PDB or CSSR file as a MoG file, with the atoms selected */
const char *mc_to_mog(const char *infile, int type, int selection,
                      const char *mogfile);
/* A MoG file as a PDB or CSSR file */
const char *mc_from_mog(const char *mogfile, int type, const char *outfile);

/* A new empty temporary file, name.ext: TRUE with its name in buf */
int         mc_temp_file(char *buf, int size, const char *ext);

#endif
