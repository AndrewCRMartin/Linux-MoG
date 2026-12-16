/* Prototypes for functions defined in
main.c
 */

extern struct Window * DWindow;

extern struct Window * CWindow;

extern struct Screen * MyScreen;

extern struct GfxBase * GfxBase;

extern struct IntuitionBase * IntuitionBase;

extern struct Library * AslBase;

extern struct RastPort * rp1;

extern struct RastPort * rp2;

extern struct RastPort * rp;

extern ENTRY * mol;

extern int NAtom;

extern int ScrHeight;

extern int ScrWidth;

extern int HalfScrHeight;

extern int HalfScrWidth;

extern int ScreenWidth;

extern int DepthCueFlag;

extern int RenumFlag;

extern int showcoords;

extern int boxit;

extern int PSOverride;

extern int DispOverride;

extern int DoGroups;

extern int group;

extern int DoTorsion;

extern int tor1;

extern int tor2;

extern int tor3;

extern int tor4;

extern int centreatom;

extern int labelpen;

extern int labelsize;

extern int CPKMode;

extern int CPKDisplay;

extern int CPKSurface;

extern int CPKYoff;

extern int CPKSize;

extern int CPKDispose;

extern int Style3D;

extern int Lace;

extern REAL xmin;

extern REAL xmax;

extern REAL ymin;

extern REAL ymax;

extern REAL zmin;

extern REAL zmax;

extern char ConvertCommand[101];

extern char labelfont[20];

extern REAL Aspect;

extern REAL sinxrot;

extern REAL cosxrot;

extern REAL sinyrot;

extern REAL cosyrot;

extern REAL sinzrot;

extern REAL coszrot;

extern REAL rotstep;

extern REAL transstep;

extern REAL magstep;

extern REAL CofG[3];

extern REAL TCofG[3];

extern REAL CPKBack[3];

extern REAL CPKAmb[3];

extern REAL MaxLen;

extern UWORD Pen[16];

extern COOR * fit_true;

extern COOR * fit_disp;

#ifdef __linux__
extern KeyWd keywords[NCOMM];   /* Linux: 43, with BACKCOLOUR, CHAIN,
                                   DIMMING */
#else
extern KeyWd keywords[40];
#endif

extern char * strparam[5];

extern REAL floatparam[10];

extern UWORD gadgets_iff_data[4][282][6];

extern UWORD nl_gadgets_iff_data[4][182][6];

extern UWORD logo_iff_data[4][102][5];

extern UBYTE * vers;

#ifdef __linux__
int main(int argc, char **argv);
#else
int main(void);
#endif

extern USHORT Palette[16];

int OpenDisplay(void);

int Die(char * );

int QuitProgram(APTR );

int DisplayGadgets(void);

int DisplayLogo(void);

int GetScreenSizes(void);

int ReadDefaults(void);

