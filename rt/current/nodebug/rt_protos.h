/* Prototypes for functions defined in rt.c */
int DoRayTrace(void);
int CheckIDCMP(void);
int raytrace(double *brite,
             double *line,
             struct world *w);
int pixline(double *line,
            struct observer *o,
            int i,
            int j);
int vecsub(double *a,
           double *b,
           double *c);
int intsplin(double *t,
             double *line,
             struct sphere *sp);
int genline(double *l,
            double *a,
            double *b);
double dot(double *a,
           double *b);
int point(double *pos,
          double t,
          double *line);
int glint(double *brite,
          struct patch *p,
          struct world *w,
          struct sphere *spc,
          double *incident);
int pixbrite(double *brite,
             struct patch *p,
             struct world *w,
             struct sphere *spc);
int setnorm(struct patch *p,
            struct sphere *s);
int colorcpy(double *a,
             double *b);
int reflect(double *y,
            double *n,
            double *x);
int vecprod(double *a,
            double *b,
            double *c);
int veczero(double *v);
int ham(int i,
        int j,
        double *brite);
int InitHAMScreen(int width,
                  int height);
int ham2(int i,
         int j,
         int *pix);
int nearestp(int *c,
             int *dist);
int coldist(int *a,
            int *b);
int coldist2(int *a,
             int *b);
int cshade(double *line,
           struct world *w,
           double *brite);
int InitEHBScreen(int width,
                  int height);
int ehb2(int x,
         int y,
         int *rgb);
int nearestpehb(int *c,
                int *dist);
int coldist2ehb(int *a,
                int *b);
int coldist2behb(int *a,
                 int *b);
int ehb(int i,
        int j,
        double *brite);
int DoPreview(void);
int DrawSphere(struct sphere *sph,
               double scale,
               int offx,
               int offy);
int IndexSpheres(int *indx);
