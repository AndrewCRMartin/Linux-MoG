/* Prototypes for functions defined in main.c */
int main(void);
int HandleMenu(USHORT firstcode);
int OpenLibraries(void);
int OpenDisplay(void);
int Die(char *string);
int QuitProgram(APTR object);
int GetScreenSizes(void);
int PickAtom(int x,
             int y);
