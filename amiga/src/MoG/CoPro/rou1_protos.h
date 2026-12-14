/* Prototypes for functions defined in
rou1.c
 */

int OpenFile(APTR );

int AddFile(APTR );

int SetConvert(APTR );

int Convert(APTR );

int About(APTR );

int SetStepSize(APTR );

int SetView(APTR );

int LabAllAtoms(APTR );

int LabelsOff(APTR );

int ToggleShowCoords(APTR );

int CalcDist(APTR );

int CalcAngle(APTR );

int CalcTorsion(APTR );

int SetPalette(APTR );

int BondMake(APTR );

int BondBreak(APTR );

int IFFPlot(APTR );

int DepthCue(APTR );

int ToBackScreen(APTR );

int SetPaper(APTR );

extern char pal_fname[101];

extern char pal_fdir[101];

extern char pal_file[101];

extern UBYTE pal_firstcall;

int SavePalette(APTR );

int LoadPalette(APTR );

int ReadDef(APTR );

int ReadCol(APTR );

int SetColours(APTR );

int ResetColourReq(void);

extern UBYTE SA_firstcall;

int SaveAs(APTR );

int Save(APTR );

int MoveAtoms(APTR );

int CalcView(APTR );

int CentreAtom(APTR );

int SetTor(APTR );

int CPKSetup(APTR );

int Highlight(struct Gadget * );

int Unhighlight(struct Gadget * );

int RunCPK(APTR );

int PSPlot(APTR );

int HPGLPlot(APTR );

int WriteDef(APTR );

int KillUnlinked(APTR );

int ChangeLabel(APTR );

