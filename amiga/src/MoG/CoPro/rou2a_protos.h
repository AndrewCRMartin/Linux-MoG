/* Prototypes for functions defined in
rou2a.c
 */

int DoInitialScaling(void);

int Display(int );

int MakeDispArray(void);

int Erase(struct RastPort * );

int EndDisplay(void);

int RefreshDisplay(int );

int xrotate1(void);

int xrotate2(void);

int yrotate1(void);

int yrotate2(void);

int zrotate1(void);

int zrotate2(void);

int translate(int , int , int );

int magnify(void);

int reduce(void);

int xrotate1b(void);

int xrotate2b(void);

int yrotate1b(void);

int yrotate2b(void);

int zrotate1b(void);

int zrotate2b(void);

int translateb(int , int , int );

int DrawIt(struct RastPort * );

int ApplyMatrix(REAL (* )[3]);

int DisplayLabels(void);

int PickAtom(int , int );

int WaitAndFindAtom(REAL * , REAL * , REAL * );

int SetDCColours(struct Screen * );

int ResetDCColours(struct Screen * );

int SetAtomColour(char * , int );

int SetResColour(char * , int );

int SetZoneColour(int , int , int );

int SetLinkColour(char * , char * , int );

int MakeGroups(void);

