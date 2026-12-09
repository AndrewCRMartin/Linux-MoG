/* Prototypes for functions defined in main.c */
int main(int argc,
         char **argv);
int CheckExt(struct Window *wind,
             char *string,
             char *ext);
int Die(char *string);
int ReqMessage3(struct Window *wind,
                char *string1,
                char *string2,
                char *string3,
                int flag);
int CreateIText(struct IntuiText *str,
                SHORT left,
                SHORT top,
                UBYTE *mesg);
int Usage(void);
