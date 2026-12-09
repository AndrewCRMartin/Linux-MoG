/* Prototypes for functions defined in rou2.c */
int DoInitialScaling(void);
int Display(int init);
int MakeDispArray(void);
int Erase(struct RastPort *ras_p);
int EndDisplay(void);
int RefreshDisplay(int flag);
int xrotate1(void);
int xrotate2(void);
int yrotate1(void);
int yrotate2(void);
int zrotate1(void);
int zrotate2(void);
int translate(int x,
              int y,
              int z);
int magnify(void);
int reduce(void);
int DrawIt(struct RastPort *ras_p);
int ApplyMatrix(float (*matrix)[]);
int DisplayLabels(void);
int PickAtom(int mousex,
             int mousey);
