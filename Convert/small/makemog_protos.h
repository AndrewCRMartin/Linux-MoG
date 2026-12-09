/* Prototypes for functions defined in makemog.c */
int PDB2MOG(char *filename);
int CSSR2MOG(char *filename);
int CreateMOGName(char *filename,
                  char *mogfname,
                  int select);
int WritePDBAsMOG(struct _iobuf *fp,
                  PDB *pdb,
                  int natom,
                  int select);
int ProcessResidue(struct _iobuf *fp,
                   PDB *p,
                   int ninres,
                   int resnum,
                   char *insert,
                   char *resnam,
                   char *chain,
                   char (*atnam)[],
                   int *atnum,
                   float *x,
                   float *y,
                   float *z,
                   int c_posn,
                   int o3_posn);
int WriteCSSRAsMOG(struct _iobuf *fp,
                   CSSR *cssr,
                   int natom,
                   int select);
int StringToUpper(char *string1,
                  char *string2);
int padterm(char *string,
            int length);
int terminate(char *string);
