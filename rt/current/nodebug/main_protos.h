/* Prototypes for functions defined in main.c */
int main(int argc,
         char **argv);
int OpenControlWindow(void);
int DoEventLoop(void);
int HandleMenu(USHORT firstcode);
int OpenLibraries(void);
int Die(char *string);
int QuitProgram(APTR object);
int GetScreenSizes(void);
int ReadDefaults(void);
