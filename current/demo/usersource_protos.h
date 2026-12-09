/* Prototypes for functions defined in /usersource.c */
int SetupParser(void);
int UserInit(void);
int OpenLibraries(void);
int UserCleanup(void);
int User(APTR object);
int Interpret(struct FileHandle *fh,
              int setup);
