/***************************************************************************

   Program:    CPK
   File:       rt.c
   
   Version:    V1.0
   Date:       08.02.91
   Function:   Raytracing and sphere shading routines
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

****************************************************************************

   Description:
   ============

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.0     07/10/91
   First full working version

***************************************************************************/
#ifdef FPU
#include <m68881.h>
#endif

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <graphics/gfxmacros.h>

#include "includes.h"
#include "cpk.h"
#include "menudefs.h"

/**************************************************************************/
extern struct Menu     MenuRender1;
extern struct Menu     Menu1;
extern struct MenuItem MenuItemRender1;
extern struct MenuItem MenuItemRender2;
DoRayTrace()
{
   int      i,    j,
            ii,   jj,
            si,   sj,
            RemoveWindow = FALSE;
   double   brite[3],
            line[6];

   si=1+(Observer.nx-1)/Size;
   sj=1+(Observer.ny-1)/Size;

   /* Set up HAM screen */
   switch(ScreenMode)
   {
      case 0:  InitHAMScreen(si,sj);
               break;
      case 1:  InitEHBScreen(si,sj);
               break;
   }


   /* Do appropriate shading model and resolution */
   if(ScreenMode==0 && ColourMode==0)     /* HAM, RT */
   {
      for(jj=j=0; j<Observer.ny; j+=Size,jj++)
      {
         for(ii=i=0; i<Observer.nx; i+=Size,ii++)
         {
            pixline(line,&Observer,i,j);
            raytrace(brite,line,&World);
            ham(ii,jj,brite);
         }
         if(CheckIDCMP())
         {
            RemoveWindow = TRUE;
            break;
         }
      }
   }
   else if(ScreenMode==0 && ColourMode==1)     /* HAM, SHADE */
   {
      for(jj=j=0; j<Observer.ny; j+=Size,jj++)
      {
         for(ii=i=0; i<Observer.nx; i+=Size,ii++)
         {
            pixline(line,&Observer,i,j);
            cshade(line,&World,brite);
            ham(ii,jj,brite);
         }
         if(CheckIDCMP())
         {
            RemoveWindow = TRUE;
            break;
         }
      }
   }
   if(ScreenMode==1 && ColourMode==0)     /* EHB, RT */
   {
      for(jj=j=0; j<Observer.ny; j+=Size,jj++)
      {
         for(ii=i=0; i<Observer.nx; i+=Size,ii++)
         {
            pixline(line,&Observer,i,j);
            raytrace(brite,line,&World);
            ehb(ii,jj,brite);
         }
         if(CheckIDCMP())
         {
            RemoveWindow = TRUE;
            break;
         }
      }
   }
   if(ScreenMode==1 && ColourMode==1)     /* EHB, SHADE */
   {
      for(jj=j=0; j<Observer.ny; j+=Size,jj++)
      {
         for(ii=i=0; i<Observer.nx; i+=Size,ii++)
         {
            pixline(line,&Observer,i,j);
            cshade(line,&World,brite);
            ehb(ii,jj,brite);
         }
         if(CheckIDCMP())
         {
            RemoveWindow = TRUE;
            break;
         }
      }
   }

#ifdef __linux__
   lx_image_show();
#endif
   if(RemoveWindow)                 /* If we have aborted */
   {
      WBenchToFront();
//      if(DWindow)
//      {  /* If the window was opened clear it up */
//         ClearMenuStrip(DWindow);
//         CloseWindow(DWindow);
//         DWindow = NULL;
//      }
//      if(MyScreen)
//      {
//         CloseScreen(MyScreen);
//         MyScreen = NULL;
//      }
//      if(CWindow)
//      {
//         /* If we have a control window, OffMenu the relevant items */
//         OffMenu(CWindow,MenuNumSaveIFF);
//         OffMenu(CWindow,MenuNumRemoveImage);
//      }
   }

   return(0);
}


/********************************************************************/
CheckIDCMP()
{
   /* Variables for IDCMP handling */
   struct   IntuiMessage *message;
   ULONG    MIClass;
   USHORT   MICode;
   APTR     MIAddress;
   int      retval = 0,
            done = FALSE;
#ifdef __linux__

   /* GTK: a click or Escape in the picture, or closing it, interrupts */
   if(lx_image_poll())
      retval = ReqMessage3(CWindow,"Rendering Interrupted"," ","Abort?",1);
   return(retval);
#endif

   /* Handle messages from the display window */
   while (message = (struct IntuiMessage *)
      GetMsg(DWindow->UserPort))
   {
      MIClass   = message->Class;
      MICode    = message->Code;
      MIAddress = message->IAddress;
      
      ReplyMsg(message);
      if(!done)
      {
         if(MIClass==MENUPICK)
         {
            if(CWindow)
            {
               WBenchToFront();
               if(ReqMessage3(CWindow,"Rendering Interrupted"," ","Abort?",1))
               {
                  retval = TRUE;
                  ActivateWindow(CWindow);
               }
               else
               {
                  ScreenToFront(MyScreen);
               }
            }
            else
            {
               if(ReqMessage3(DWindow,"Rendering Interrupted"," ","Abort?",1))
                  retval = TRUE;
            }
            done = TRUE;
         }
      }
   }

   return(retval);
}

/********************************************************************/
raytrace(brite,line,w)  /* Do the raytracing */
double   brite[3],
         *line;
struct   world    *w;
{
   double   t,
            tmin;
   int      k;
   struct   patch    ptch;
   struct   sphere   *spnear;
   struct   lamp     *lmpnear;

   /* can we see some spheres */
   tmin   = BIG;
   spnear = 0;
   
   for(k=0; k<w->numsp; ++k)
   {
      if(intsplin(&t,line,w->sp+k))
      {
         if(t<tmin)
         {
            tmin=t;
            spnear=w->sp+k;
         }
      }
   }

   /* are we looking at a lamp */
   lmpnear=0;
   for(k=0; k<w->numlmp; ++k)
   {
      if(intsplin(&t,line,w->lmp+k))
      {
         if(t < tmin)
         {
            tmin=t;
            lmpnear=w->lmp+k;
         }
      }
   }
   
   /* we see a lamp! */
   if(lmpnear)
   {
      for(k=0; k<3; ++k)
         brite[k]=lmpnear->color[k]/(lmpnear->radius*lmpnear->radius);
      return(0);
   }

   /* we see a sphere */
   if(spnear)
   {
      point(ptch.pos,tmin,line);
      setnorm(&ptch,spnear);
      colorcpy(ptch.color,spnear->color);
      /* treat the surface type */
      switch(spnear->type)
      {
         case BRIGHT:        /* is it a highlight? */
            if(glint(brite,&ptch,w,spnear,line)) return(0);
         case DULL:
            pixbrite(brite,&ptch,w,spnear);
            return(0);
      }
      return(0);
   }
   
   /* nothing else, must be sky */
   for(k=0; k<3; k++) brite[k] = World.skyhor[k];

   return(0);
}
 
/********************************************************************/
/* 
   Calculate ray for pixel i,j
*/
pixline(line,o,i,j)
double   *line;
struct   observer *o;
int      i,j;
{
   double   x,y,
            tp[3];
   int      k;
   
   y  = (0.5 * o->ny - j) * o->py;
   x  = (i - 0.5 * o->nx) * o->px;
   for(k=0; k<3; ++k)
   {
       tp[k] = o->viewdir[k] * o->fl+y * o->vhat[k] +
               x * o->uhat[k] +
               o->obspos[k];
   }
   /* generate equation of line */
   genline(line,o->obspos,tp);

   return(0);
}
 
/********************************************************************/
/*
   a=b-c for vectors
*/
vecsub(a,b,c)
double *a,*b,*c;
{
   int k;

   for(k=0; k<3; ++k)
      a[k]=b[k]-c[k];

   return(0);
}
 
/********************************************************************/
/*
   Intersection of sphere and line.
   t returns the parameter for where on the line
*/
intsplin(t,line,sp)
double   *t,
         *line;
struct   sphere   *sp;
{
   double   a,b,c,d,
            p,q,
            tt;
   int      k;
   
   /* the sphere is hit */
   a = b = 0.0;
   c = sp->radius;
   c = -c*c;
   for(k=0; k<3; ++k)
   {
      p  = (*line++) - sp->pos[k];
      q  = *line++;
      a += q*q;
      tt = q * p;
      b += (tt + tt);
      c += p*p;
   }
   
   /* a,b,c are coefficients of quadratic equation for t */
   d = b * b -4.0 * a * c;

   /* See if line misses sphere */
   if(d <= 0)
      return(0);
   d = sqrt(d);
   *t= -(b+d)/(a+a);

   if(*t<SMALL)
      *t = (d-b)/(a+a);

   /* is sphere is in front of us? */
   return(*t>SMALL);
}
 
/********************************************************************/
/*
   generate the equation of a line through the two points a and b
*/
genline(l,a,b)
double   *l,
         *a,
         *b;
{
   int k;

   for(k=0; k<3; ++k)
   {
      *l++=a[k];
      *l++=b[k]-a[k];
   }

   return(0);
}
 
/********************************************************************/
/*
   dot product of 2 vectors
*/
double dot(a,b)
double   *a,
         *b;
{
   return(a[0]*b[0] + a[1]*b[1] + a[2]*b[2]);
}
 
/********************************************************************/
/*
   calculate position of a point on the line with parameter t
*/
point(pos,t,line)
double   *pos,
         t,
         *line;
{
   int      k;
   double   a;
   
   for(k=0; k<3; ++k)
   {
      a      = *line++;
      pos[k] = a + (*line++) * t;
   }
   
   return(0);
}
 
/********************************************************************/
/*
   Are we looking at a highlight?
*/
glint(brite,p,w,spc,incident)
double   brite[3];
struct   patch    *p;
struct   world    *w;
struct   sphere   *spc;
double   *incident;
{
   int      k,l,
            firstlite = 1;
   static   double   minglint = 0.95;
   double   line[6],
            t,r,
            lp[3],
            *pp,*ll,
            cosi;
   double   incvec[3],
            refvec[3],
            ref2;
            
   for(l=0; l<w->numlmp; ++l)
   {
      ll = (w->lmp+l)->pos;
      pp = p->pos;
      vecsub(lp,ll,pp);
      cosi = dot(lp,p->normal);

      if(cosi <= 0.0) continue; /* not with this lamp! */

      genline(line,pp,ll);
      for(k=0; k<w->numsp; ++k)
      {
         if (w->sp+k == spc) continue;
         if (intsplin(&t,line,w->sp+k)) goto cont;
      }
      if(firstlite)
      {
         incvec[0] = incident[1];
         incvec[1] = incident[3];
         incvec[2] = incident[5];
         reflect(refvec,p->normal,incvec);
         ref2      = dot(refvec,refvec);
         firstlite = 0;
      }
      r  = dot(lp,lp);
      t  = dot(lp,refvec);
      t *= t/(dot(lp,lp)*ref2);
      
      if(t > minglint)
      {  /* it's a highlight */
         for(k=0; k<3; ++k)
            brite[k] = (w->lmp+l)->color[k];
//            brite[k]=1.0;
         return(1);
      }
cont:
   }
   
   return(0);
}
 
/********************************************************************/
/*
   How bright is the patch?
*/
pixbrite(brite,p,w,spc)
double   brite[3];
struct   patch    *p;
struct   world    *w;
struct   sphere   *spc;
{
   int      k,l;
   double   line[6],
            t,r,
            lp[3],
            *pp,
            *ll,
            cosi,
            diffuse;
   static   double   zenith[3]={0.0,0.0,1.0},
                     f1=1.5,
                     f2=0.4;
                     
   diffuse = (dot(zenith,p->normal)+f1)*f2;

   for(k=0; k<3; ++k)
      brite[k] = diffuse*w->illum[k]*p->color[k];

   if(p && w)
   {
      for(l=0; l<w->numlmp; ++l)
      {
         ll = (w->lmp+l)->pos;
         pp = p->pos;  
         vecsub(lp,ll,pp);
         cosi = dot(lp,p->normal);  
         if(cosi <= 0.0) goto cont;

         genline(line,pp,ll);
         for(k=0; k<w->numsp; ++k)
         {
            if(w->sp+k == spc) continue;
            if(intsplin(&t,line,w->sp+k)) goto cont;
         }
         
         r     = sqrt(dot(lp,lp));
         cosi  = cosi/(r*r*r);

         for(k=0; k<3; ++k)
            brite[k] += cosi * p->color[k] * w->lmp[l].color[k];
cont:
      }
   }
   
   return(0);
}
 
/********************************************************************/
/*
   Normal (radial) direction of sphere
*/
setnorm(p,s)
struct   patch    *p;
struct   sphere   *s;
{
   double   *t,
            a;
   int      k;
   
   vecsub(t=p->normal,p->pos,s->pos);
   a = 1.0/s->radius;
   for(k=0; k<3; ++k)
   {
      *t=(*t)*a;
      ++t;
   }

   return(0);
}
 
/********************************************************************/
/*
   a=b for colors
*/
colorcpy(a,b)
double   *a,
         *b;
{
   int k;

   for(k=0; k<3; ++k)
      a[k]=b[k];

   return(0);
}
 
/********************************************************************/
/*
   Law of reflection, n is unit normal,
   x is incoming ray, y is outgoing ray
*/
reflect(y,n,x)
double   *y,
         *n,
         *x; 
{
   double   u[3],
            v[3],
            vv,
            xn,
            xv;
   int      k;
   
   vecprod(u,x,n);         /* normal to the plane of n and y */
   if(veczero(u))
   {  /* bounce right back */
      y[0]=-x[0];
      y[1]=-x[1];
      y[2]=-x[2];
      return(0);
   }

   vecprod(v,u,n);         /* u,v and n are orthogonal */
   vv = dot(v,v);
   xv = dot(x,v)/vv;
   xn = dot(x,n);

   for(k=0; k<3; ++k)
      y[k] = xv*v[k] - (xn*n[k]);
      
   return(0);
}
 
/********************************************************************/
/*
   vector product a=b^c
*/
vecprod(a,b,c)
double   *a,
         *b,
         *c;
{
   a[0]=b[1]*c[2]-b[2]*c[1];
   a[1]=b[2]*c[0]-b[0]*c[2];
   a[2]=b[0]*c[1]-b[1]*c[0];

   return(0);
}
 
/********************************************************************/
/*
   Is vector null?
*/
veczero(v)
double   *v;
{
   if(v[0] != 0.0) return(0);
   if(v[1] != 0.0) return(0);
   if(v[2] != 0.0) return(0);

   return(1);
}
/********************************************************************/
/*
   Do a HAM pixel
*/
ham(i,j,brite)
int      i,j;
double   brite[3];
{
   int   k,
         pix[3];
#ifdef __linux__

   /* GTK: the pixel in full colour, not HAM's or EHB's 4096 */
   lx_image_rgb(i,j,brite);
   return(0);
#endif

   for(k=0; k<3; ++k)
   {
      pix[k] = 16.0 * brite[k] + 0.5;
      if(pix[k] < 0)    pix[k] = 0;
      if(pix[k] > 15)   pix[k] = 15;
   }
   ham2(i,j,pix);

   return(0);
}
/********************************************************************/
static   int   creg[32][3]=
{  {0,0,0},
   {15,15,15},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0},
   {0,0,0}
};

/********************************************************************/
/*
   Set up the screen and window
*/
extern struct Menu MenuRender1;

InitHAMScreen(width,height)
int   width,
      height;
{
   int      i;
   static   UWORD pointer[] = {0,0,0,0,0,0};
   struct NewScreen newscreen = 
   {
      0,0,         /* Leftedge, topedge */
      320,200,     /* Width, height */
      6,           /* Depth */
      0,0,         /* pens */
      HAM,         /* ViewModes */
      CUSTOMSCREEN,
      NULL,        /* Font */
      NULL,        /* title */
      NULL,        /* gadgets */
      NULL         /* bitmap */
   };
   struct NewWindow newwindow = 
   {
      0,0,              /* LeftEdge, TopEdge   */
      320,200,          /* Width, Height       */
      0,1,              /* DetailPen, BlockPen */
      MENUPICK,         /* IDCMPFlags          */
      BORDERLESS | ACTIVATE,
                        /* Flags               */
      NULL,             /* FirstGadget         */
      NULL,             /* CheckMark           */
      NULL,             /* Title               */
      NULL,             /* Screen              */
      NULL,             /* BitMap              */
      0,0,              /* MinWidth, MinHeight */
      0,0,              /* MaxWidth, MaxHeight */
      CUSTOMSCREEN      /* Type                */
   };
 
#ifdef __linux__
   /* GTK: a picture window; the Amiga palette for the preview */
   {
      char title[SMALLBUFF+8];
      sprintf(title,"CPK%s%s",*structfile ? ": " : "",structfile);
      rp = lx_image_open(title,width,height);
   }
   MyScreen = lx_screen();
   DWindow  = lx_window();
   viewport = &(MyScreen->ViewPort);
   for(i=0; i<32; ++i)
      SetRGB4(viewport,i,0,0,0);
   SetRGB4(viewport,1,15,15,15);
   nallocr = 2;
   return(0);
#endif
   newscreen.Width  = (ScrWidth > 400) ? ScrWidth/2 : ScrWidth;
   newscreen.Height = ScrHeight;
   newscreen.TopEdge = yscreenpos;
   if(AslBase)
   {
      if(newscreen.Width < 362)
         newscreen.LeftEdge = (362 - newscreen.Width)/2;
   }

   if(DWindow)  CloseWindow(DWindow);
   if(MyScreen) CloseScreen(MyScreen);
 
   MyScreen = OpenScreen(&newscreen);
   if(!MyScreen) Die("in opening display screen");

   newwindow.Screen=MyScreen;
   newwindow.Width=width;
   newwindow.MinWidth=width;
   newwindow.MaxWidth=width;
   newwindow.Height=height;
   newwindow.MinHeight=height;
   newwindow.MaxHeight=height;

   DWindow = OpenWindow(&newwindow);
   if(!DWindow) Die("in opening display window");

   rp = DWindow->RPort;
 
   viewport = &(MyScreen->ViewPort);

   for(i=0; i<32; ++i)
      SetRGB4(viewport,i,0,0,0);

   SetRGB4(viewport,1,15,15,15);
   
   SetPointer(DWindow,pointer,1,8,0,0);

   nallocr = 2;   /* Reset number of allocated colour registers */

   return(0);
}
/********************************************************************/
ham2(i,j,pix)
int   i,
      j;
int   pix[3];
{
   int      k;
   static   int   prevpix[3],
                  map[3] = {0x20,0x30,0x10};
   int      dif,dif2,
            id,
            maxdif,
            pen,
            regist = FALSE;
   /* If the first pixel on a line, use a register */
   if(!i)
   {
      pen = nearestp(pix,&dif2);
reg:
      for(k=0; k<3; ++k)
         prevpix[k] = creg[pen][k];
      regist = TRUE;
   }
   else
   {  /* what change from last pixel? */
      dif = coldist(pix,prevpix);
      if(dif)
      {
         /* which register is nearest */
         pen = nearestp(pix,&dif2);
         if(dif2 < dif)
            goto reg;
         else
            regist = FALSE;
      }
      else   /* My new bit */
      {
         /* See if last pixel was a register */
         if(regist)
         {
            pen = nearestp(pix,&dif2);
            goto reg;
         }
      }

      id = maxdif = 0;
      for(k=0; k<3; ++k)
      {
         dif = pix[k] - prevpix[k];
         if(dif < 0) dif=-dif;
         if(dif > maxdif)
         {
            maxdif=dif;
            id=k;
         }
      }

      pen = map[id]+pix[id];
      prevpix[id] = pix[id];      /* use HAM */
   }
   SetAPen(rp,pen);
   WritePixel(rp,i,j);

   return(0);
}
 
 
/********************************************************************/
/*
  Return the pen nearest to the color c.
  Allocate a new register if necessary and possible.
*/
nearestp(c,dist)
int   *c,
      *dist;
{
   int   i,
         mindist,
         nearest,
         d;
 
   mindist=32000;
 
   for(i=0; i<nallocr; ++i)
   {
      d=coldist2(c,creg[i]);
      if(d < mindist)
      {
         mindist=d;
         nearest=i;
      }
   }
   if(mindist > threshhold && nallocr < 16)
   {
      for(i=0; i<3; ++i)
         creg[nallocr][i]=c[i];
      SetRGB4(viewport,nallocr, c[0],c[1],c[2]);
      nearest = nallocr++;
      mindist = 0;
   }
   *dist = mindist;

   return(nearest);
}
 
 
/********************************************************************/
/*
   The 'distance' between two colours.
   After we correct the worst colour.
*/
coldist(a,b)
int   *a,
      *b;
{
   int   k,
         r,
         d,
         m;
 
   for(r=k=m=0; k<3; ++k)
   {
      d = a[k]-b[k];
      if(d < 0) d = -d;

      r += d;
      if(d > m) m = d;
   }
   
   return(r-m);
}
 
 
/********************************************************************/
coldist2(a,b)   /* the 'distance' between two colors */
int   *a,
      *b;
{
   int   k,
         r,
         d;
 
   for(r=k=0; k<3; ++k)
   {
      d = a[k]-b[k];
      if(d < 0) d=-d;

      r += d;
   }

   return(r);
}
/********************************************************************/

cshade(line,w,brite)
double *line;
struct world *w;
double *brite;
{
   int k;
   struct sphere *spnear;
   struct patch  ptch;
   double tmin = BIG,
          t,
          d,
          sn, sl, sp,
          rd, gd, bd,
          qx, qy, qz, sq,
          rr, gg, bb,
          cosval, cosa2, cosa,
          spec,
          lp[3],
          *ll,
          *pp;
   
   /* See if the line intersects a sphere */
   spnear = 0;
   for(k=0; k<w->numsp; ++k)
   {
      if(intsplin(&t,line,w->sp+k))
      {
         if(t<tmin)
         {
            tmin=t;
            spnear=w->sp+k;
         }
      }
   }
   
   if(!spnear)
   {
      /* return the background colour */
      for(k=0; k<3; k++) brite[k] = World.skyhor[k];
      return(0);
   }
   
   /* Set up a patch */
   point(ptch.pos,tmin,line);
   setnorm(&ptch,spnear);
   colorcpy(ptch.color,spnear->color);
   
   /* Posn of lamp */
   ll = w->lmp->pos;
   
   /* Posn of patch */
   pp = ptch.pos;

   /* lamp to patch */
   vecsub(lp,ll,pp);    // was s%p

   d = dot(ptch.normal,lp);

   sn = sqrt(dot(ptch.normal,ptch.normal));
   if(sn==0.0) sn=1.0;

   sl  = sqrt(dot(lp,lp));
   if(sl==0.0) sl=1.0;
   
   cosval = d / (sn * sl);

   if (cosval < 0.0) cosval = 0.0;

   rd = ptch.color[0] * ((1.0 - w->illum[0]) * cosval + w->illum[0]);
   gd = ptch.color[1] * ((1.0 - w->illum[1]) * cosval + w->illum[1]);
   bd = ptch.color[2] * ((1.0 - w->illum[2]) * cosval + w->illum[2]);

   sp = sqrt(dot(pp,pp));
   qx = -pp[0]/sp + lp[0]/sl;
   qy = -pp[1]/sp + lp[1]/sl;
   qz = -pp[2]/sp + lp[2]/sl;

   sq = sqrt(qx * qx + qy * qy + qz * qz);

   cosa2 = (qx * ptch.normal[0] + 
            qy * ptch.normal[1] + 
            qz * ptch.normal[2]) / (sn * sq);

   cosa  = 2.0 * cosa2 * cosa2 - 1.0;
   if (cosa < 0.00001)
   {
      spec = 0.0;
   }
   else
   {
      /* multiplier is sm[] power is material factor (mf) */
spec = 0.0;
//      spec = 0.5 * pow(cosa,(double)1.0);
   }

   rr = rd + spec;
   if (rr > 1.0) rr = 1.0;
   if (rr == 0.0) rr = 0.063;

   gg = gd + spec;
   if (gg > 1.0) gg = 1.0;
   if (gg == 0.0) gg = 0.063;

   bb = bd + spec;
   if (bb > 1.0) bb = 1.0;
   if (bb == 0.0) bb = 0.063;

   brite[0] = rr;
   brite[1] = gg;
   brite[2] = bb;

   return(0);
}


/********************************************************************/
InitEHBScreen(width,height)
int   width,
      height;
{
   int      i;
   static   UWORD pointer[] = {0,0,0,0,0,0};
   struct NewScreen newscreen = 
   {
      0,0,         /* Leftedge, topedge */
      320,200,     /* Width, height */
      6,           /* Depth */
      0,0,         /* pens */
      EXTRA_HALFBRITE,         /* ViewModes */
      CUSTOMSCREEN,
      NULL,        /* Font */
      NULL,        /* title */
      NULL,        /* gadgets */
      NULL         /* bitmap */
   };
   struct NewWindow newwindow = 
   {
      0,0,              /* LeftEdge, TopEdge   */
      320,200,          /* Width, Height       */
      0,1,              /* DetailPen, BlockPen */
      MENUPICK,         /* IDCMPFlags          */
      BORDERLESS | ACTIVATE,
                        /* Flags               */
      NULL,             /* FirstGadget         */
      NULL,             /* CheckMark           */
      NULL,             /* Title               */
      NULL,             /* Screen              */
      NULL,             /* BitMap              */
      0,0,              /* MinWidth, MinHeight */
      0,0,              /* MaxWidth, MaxHeight */
      CUSTOMSCREEN      /* Type                */
   };
 
#ifdef __linux__
   /* GTK: a picture window; the Amiga palette for the preview */
   {
      char title[SMALLBUFF+8];
      sprintf(title,"CPK%s%s",*structfile ? ": " : "",structfile);
      rp = lx_image_open(title,width,height);
   }
   MyScreen = lx_screen();
   DWindow  = lx_window();
   viewport = &(MyScreen->ViewPort);
   for(i=0; i<32; ++i)
      SetRGB4(viewport,i,0,0,0);
   SetRGB4(viewport,1,15,15,15);
   nallocr = 2;
   return(0);
#endif
   newscreen.Width  = (ScrWidth > 400) ? ScrWidth/2 : ScrWidth;
   newscreen.Height = ScrHeight;
   newscreen.TopEdge = yscreenpos;
 
   if(AslBase)
   {
      if(newscreen.Width < 362)
         newscreen.LeftEdge = (362 - newscreen.Width)/2;
   }

   if(DWindow)  CloseWindow(DWindow);
   if(MyScreen) CloseScreen(MyScreen);
 
   MyScreen = OpenScreen(&newscreen);
   if(!MyScreen) Die("in opening display screen");

   newwindow.Screen=MyScreen;
   newwindow.Width=width;
   newwindow.MinWidth=width;
   newwindow.MaxWidth=width;
   newwindow.Height=height;
   newwindow.MinHeight=height;
   newwindow.MaxHeight=height;

   DWindow = OpenWindow(&newwindow);
   if(!DWindow) Die("in opening display window");

   rp = DWindow->RPort;
 
   viewport = &(MyScreen->ViewPort);

   for(i=0; i<32; ++i)
      SetRGB4(viewport,i,0,0,0);

   SetRGB4(viewport,1,15,15,15);
   
   SetPointer(DWindow,pointer,1,8,0,0);

   nallocr = 2;   /* Reset number of allocated colour registers */

   return(0);
}
/********************************************************************/
ehb2(x,y,rgb)
int x,y;
int rgb[3];
{
   int pen,
       diff;
       
   pen = nearestpehb(rgb,&diff);
   
   SetAPen(rp,pen);
   WritePixel(rp,x,y);
   
   return(0);
}
/********************************************************************/
nearestpehb(c,dist)
int   *c,
      *dist;
{
   int   i,
         mindist,
         nearest,
         d1,d2;
 
   mindist=32000;
 
   for(i=0; i<nallocr; ++i)
   {
      d1=coldist2ehb(c,creg[i]);
      if(d1 < mindist)
      {
         mindist=d1;
         nearest=i;
      }
      d2=coldist2behb(c,creg[i]);
      if(d2 < mindist)
      {
         mindist=d2;
         nearest=i+32;
      }
   }
   if(mindist > threshhold && nallocr < 32)
   {
      if(c[0] < 8 && c[1] < 8 && c[2] < 8)
      {
         for(i=0; i<3; ++i) creg[nallocr][i]=2*c[i];
         SetRGB4(viewport,nallocr, c[0],c[1],c[2]);
         nearest=32+nallocr++;
      }
      else
      {
         for(i=0; i<3; ++i) creg[nallocr][i]=c[i];
         SetRGB4(viewport,nallocr, c[0],c[1],c[2]);
         nearest=nallocr++;
      }
   }
   *dist = mindist;

   return(nearest);
}
 
/********************************************************************/
coldist2ehb(a,b)   /* the 'distance' between two colors */
int   *a,
      *b;
{
   int   k,
         r,
         d;
 
   for(r=k=0; k<3; ++k)
   {
      d = a[k]-b[k];
      if(d < 0) d=-d;

      r += d;
   }

   return(r);
}
/********************************************************************/
coldist2behb(a,b)   /* the 'distance' between two colors */
int   *a,
      *b;
{
   int   k,
         r,
         d;
 
   for(r=k=0; k<3; ++k)
   {
      d = a[k]-(int)(b[k]/2);
      if(d < 0) d=-d;

      r += d;
   }

   return(r);
}
/********************************************************************/
ehb(i,j,brite)
int      i,j;
double   brite[3];
{
   int   k,
         pix[3];
#ifdef __linux__

   /* GTK: the pixel in full colour, not HAM's or EHB's 4096 */
   lx_image_rgb(i,j,brite);
   return(0);
#endif

   for(k=0; k<3; ++k)
   {
      pix[k] = 16.0 * brite[k] + 0.5;
      if(pix[k] < 0)    pix[k] = 0;
      if(pix[k] > 15)   pix[k] = 15;
   }
   ehb2(i,j,pix);

   return(0);
}
/********************************************************************/
DoPreview()
{
   int      j,
            si,   sj,
            numpix,
            *indx;
            
   double   size,
            scale;

   indx = (int *)malloc(World.numsp * sizeof(int));
   if(!indx) Die("allocating memory for Z-buffer index");

   si=1+(Observer.nx-1)/Size;
   sj=1+(Observer.ny-1)/Size;
   
   /* Set up EHB screen */
   InitEHBScreen(si,sj);
   viewport = &(MyScreen->ViewPort);
   rp->AreaInfo = &AInfo;
   
   SetRGB4(viewport,0,0,0,0);
   creg[0][0] = 0; creg[0][1] = 0; creg[0][2] = 0;

   /* Set up colours */
/* White */
   SetRGB4(viewport, 1,15,15,15);
   creg[1][0] = 15; creg[1][1] = 15; creg[1][2] = 15;
   SetRGB4(viewport, 2,13,13,13);
   creg[2][0] = 13; creg[2][1] = 13; creg[2][2] = 13;
   SetRGB4(viewport, 3,11,11,11);
   creg[3][0] = 11; creg[3][1] = 11; creg[3][2] = 11;
   SetRGB4(viewport, 4, 9, 9, 9);
   creg[4][0] =  9; creg[4][1] =  9; creg[4][2] =  9;
/* Red */
   SetRGB4(viewport, 5,15, 0, 0);
   creg[5][0] = 15; creg[5][1] = 0; creg[5][2] = 0;
   SetRGB4(viewport, 6,13, 0, 0);
   creg[6][0] = 13; creg[6][1] = 0; creg[6][2] = 0;
   SetRGB4(viewport, 7,11, 0, 0);
   creg[7][0] = 11; creg[7][1] = 0; creg[7][2] = 0;
   SetRGB4(viewport, 8, 9, 0, 0);
   creg[8][0] =  9; creg[8][1] = 0; creg[8][2] = 0;
/* Green */
   SetRGB4(viewport, 9, 0,15, 0);
   creg[9][0] =  0; creg[9][1] = 15; creg[9][2] = 0;
   SetRGB4(viewport,10, 0,13, 0);
   creg[10][0] = 0; creg[10][1] = 13; creg[10][2] = 0;
   SetRGB4(viewport,11, 0,11, 0);
   creg[11][0] = 0; creg[11][1] = 11; creg[11][2] = 0;
   SetRGB4(viewport,12, 0, 9, 0);
   creg[12][0] = 0; creg[12][1] =  9; creg[12][2] = 0;
/* Blue */
   SetRGB4(viewport,13, 0, 0,15);
   creg[13][0] = 0; creg[13][1] = 0; creg[13][2] = 15;
   SetRGB4(viewport,14, 0, 0,13);
   creg[14][0] = 0; creg[14][1] = 0; creg[14][2] = 13;
   SetRGB4(viewport,15, 0, 0,11);
   creg[15][0] = 0; creg[15][1] = 0; creg[15][2] = 11;
   SetRGB4(viewport,16, 0, 0, 9);
   creg[16][0] = 0; creg[16][1] = 0; creg[16][2] =  9;
/* Yellow */
   SetRGB4(viewport,17,15,15, 0);
   creg[17][0] = 15; creg[17][1] = 15; creg[17][2] =  0;
   SetRGB4(viewport,18,13,13, 0);
   creg[18][0] = 13; creg[18][1] = 13; creg[18][2] =  0;
   SetRGB4(viewport,19,11,11, 0);
   creg[19][0] = 11; creg[19][1] = 11; creg[19][2] =  0;
   SetRGB4(viewport,20, 9, 9, 0);
   creg[20][0] =  9; creg[20][1] =  9; creg[20][2] =  0;
/* Magenta */
   SetRGB4(viewport,21,15, 0,15);
   creg[21][0] = 15; creg[21][1] =  0; creg[21][2] = 15;
   SetRGB4(viewport,22,13, 0,13);
   creg[22][0] = 13; creg[22][1] =  0; creg[22][2] = 13;
   SetRGB4(viewport,23,11, 0,11);
   creg[23][0] = 11; creg[23][1] =  0; creg[23][2] = 11;
   SetRGB4(viewport,24, 9, 0, 9);
   creg[24][0] =  9; creg[24][1] =  0; creg[24][2] =  9;
/* Cyan */
   SetRGB4(viewport,25, 0,15,15);
   creg[25][0] =  0; creg[25][1] = 15; creg[25][2] = 15;
   SetRGB4(viewport,26, 0,13,13);
   creg[26][0] =  0; creg[26][1] = 13; creg[26][2] = 13;
   SetRGB4(viewport,27, 0,11,11);
   creg[27][0] =  0; creg[27][1] = 11; creg[27][2] = 11;
   SetRGB4(viewport,28, 0,9,9);
   creg[28][0] =  0; creg[28][1] =  9; creg[28][2] =  9;

   SetRGB4(viewport,29,15,15,15);
   creg[29][0] = 15; creg[29][1] = 15; creg[29][2] = 15;
   SetRGB4(viewport,30,15,15,15);
   creg[30][0] = 15; creg[30][1] = 15; creg[30][2] = 15;
   SetRGB4(viewport,31,15,15,15);
   creg[31][0] = 15; creg[31][1] = 15; creg[31][2] = 15;

   nallocr = 32;  /* All registers allocated */

   /* Work out scale factor */
   numpix = min(si,sj);
   size   = max((MaxSp.x - MinSp.x),(MaxSp.y - MinSp.y)) + 3.5;
   size   *= 1.3725;    /* Fudge to same scale as raytrace (was 1.83) */
   scale  = (double)numpix / size;

#ifndef __linux__
   /* Init the area fill buffer large enough for biggest sphere (5A) */
   if((TBuf = (PLANEPTR)AllocRaster(si,sj)) == NULL)
      Die("allocating memory for area fills");
   rp->TmpRas =
      (struct TmpRas *)InitTmpRas(&TRas,TBuf,RASSIZE(si,sj));
#endif
   
   /* Sort the sphere list on Z */
   IndexSpheres(indx);
   
   /* Draw the atoms */
   for(j=0;j<World.numsp;j++)
   {
      DrawSphere(&World.sp[indx[j]],scale,(int)(si/2),(int)(sj/2));
   }

#ifndef __linux__
   /* Free up the temp area fill memory */
   FreeRaster(TBuf,si,sj);
#endif
   
   free(indx);
#ifdef __linux__
   lx_image_show();
#endif

   return(0);
}
/********************************************************************/
DrawSphere(sph,scale,offx,offy)
struct sphere  *sph;
double         scale;
int            offx,
               offy;
{
   int      x,y,r,
            pen,
            rgb[3],
            k,
            dist;
   
   x     = offx - (int)(sph->pos[1] * scale);
   y     = offy - (int)(sph->pos[2] * scale);
   r     = (int)(sph->radius * scale);

   if(r<1)
      r = 1;
   else if(r>100)
      r = 100;
   
   for(k=0; k<3; ++k)
   {
      rgb[k] = 16.0 * sph->color[k] + 0.5;
      if(rgb[k] < 0)    rgb[k] = 0;
      if(rgb[k] > 15)   rgb[k] = 15;
   }

   pen   = nearestpehb(rgb,&dist);

   if(pen>31) pen -= 32;      /* Get the normal register pen */
   pen = 1 + 4*(int)(pen/4);  /* Get nearest base colour */
   if(pen >= 29) pen = 1;     /* If it's returned the high whites */

   SetAPen(rp,pen+34);
   AreaCircle(rp,x,y,r);
   AreaEnd(rp);

   SetAPen(rp,pen+33);
   AreaCircle(rp,x+r/15,y-r/15,r-r/15);
   AreaEnd(rp);

   SetAPen(rp,pen+32);
   AreaCircle(rp,x+r/13,y-r/13,r-r/13);
   AreaEnd(rp);

   SetAPen(rp,pen+3);
   AreaCircle(rp,x+r/10,y-r/10,r-r/10);
   AreaEnd(rp);

   SetAPen(rp,pen+2);
   AreaCircle(rp,x+r/8,y-r/8,r-r/7);
   AreaEnd(rp);

   SetAPen(rp,pen+1);
   AreaCircle(rp,x+r/7,y-r/7,r-r/4);
   AreaEnd(rp);

   SetAPen(rp,pen);
   AreaCircle(rp,x+r/4,y-r/4,r-r/3);
   AreaEnd(rp);
      
   return(0);
}
/********************************************************************/
/*
   Index sort the spheres on Z
*/
IndexSpheres(indx)
int *indx;
{
   float *z;
   int   j;
   
   /* Copy the Z values into an array */
   z = (float *)malloc(World.numsp * sizeof(float));
   if(!z) Die("allocating memory for z array");
   
   for(j=0;j<World.numsp;j++)
      z[j] = -(float)World.sp[j].pos[0];
      
   if(World.numsp > 1)
      indexf(World.numsp,z,indx);
   else
      indx[0] = 0;
   
   free(z);
   
   return(0);
}
