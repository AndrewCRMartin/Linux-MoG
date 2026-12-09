/* Prototypes for functions defined in readcssr.c */
int ReadCSSR(struct _iobuf *fp,
             CSSR *cssr,
             int *natom,
             char *name,
             char *title);
int ReadCSSRasPDB(struct _iobuf *fp,
                  PDB *pdb,
                  int *natom);
int NormaliseCSSR(CSSR *cssr,
                  float *cell,
                  float alpha,
                  float beta,
                  float gamma);
int NormalisePDB(PDB *pdb,
                 float *cell,
                 float alpha,
                 float beta,
                 float gamma);
int ortho(float *cell,
          float alpha,
          float beta,
          float gamma,
          float (*amatrx)[],
          int isw,
          int ncode);
int invert33(float (*s)[],
             float (*ss)[]);
