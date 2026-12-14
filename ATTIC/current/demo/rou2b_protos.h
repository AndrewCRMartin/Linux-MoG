/* Prototypes for functions defined in
rou2b.c
 */

int CalcCofG(void);

int Origin(void);

int DeOrigin(void);

int MakeTrueFit(void);

int DoBreak(int , int );

int DoMake(int , int );

int MakeTorsionGroup(int , int );

int SpinTor(int );

int SpinTorTrue(int );

int doPSPlot(char * );

int ScaleForPlot(void);

int doHPGLPlot(void);

int doWriteDef(struct FileHandle * );

int CheckUnlinked(void);

int ShowTorAngle(struct RastPort * );

int GroupMenusOff(int );

int GroupMenusOn(int );

int CopyItem(ENTRY * , ENTRY );

int BlankItem(ENTRY * );

