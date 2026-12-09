/* Prototypes for functions defined in rou2.c */
int MOG2PDB(char *filename);
int CreateName(char *inname,
               char *outname,
               char *extension);
int MOG2CSSR(char *filename);
int ReadMOGAsCSSR(struct _iobuf *fp,
                  CSSR *cssr);
int ReadMOGAsPDB(struct _iobuf *fp,
                 PDB *pdb);
