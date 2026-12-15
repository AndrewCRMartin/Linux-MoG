/* Prototypes for functions defined in rou2.c */
int ReadFile(char *file,
             int ados);
int Interpret(struct FileHandle *fh,
              struct _iobuf *fp,
              int init);
int DoLoadPDB(char *file);
int DoLoadMOG(char *file);
int MolToWorld(void);
int SetUp(struct observer *o,
          struct world *w);
int SetZoneColour(int res1,
                  int res2,
                  int col);
int SetResColour(char *res,
                 int col);
int SetAtomColour(char *atm,
                  int col);
int RangeCheck(double *value,
               double minval,
               double maxval);
int InsertDefColour(int defcol);
int RefreshMessages(void);
