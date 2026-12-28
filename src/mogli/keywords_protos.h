/* Prototypes for functions defined in keywords.c (in place of
   UserSource.c's: 28.12.26 By: CLAUDE)
*/
int SetupParser(void);
int Interpret(struct FileHandle *fh, int setup);
int LxRunKeyword(int key, int on, int setup, int tell);
const char *LxKeywordError(void);
