#include <math.h>
// ORTHO Beta. Straight-alpha BGRA pixels. See CALIBRATION.md.
#include "profile.h"
typedef unsigned char Byte;
typedef unsigned int U;
typedef unsigned long long Size;
typedef struct {Byte b,g,r,a;} Pixel;
enum {RED,ORANGE,YELLOW,GREEN,CYAN,BLUE,STRENGTH,DESAT,EXPOSURE,CONTRAST,SHADOW,HIGH,BLACK,FADE,TINT,COUNT};
typedef struct {int v[COUNT];int profile;} Edit;
static const int minimum[COUNT]={-50,-50,-50,-50,-50,-50,0,0,-30,-70,-100,-100,0,0,-50};
static const int maximum[COUNT]={30,30,30,30,30,30,100,100,30,70,100,100,20,30,50};
enum {WERWULF=6,ORTHO,ACTINIC,INFRARED,PAN,SPECTRAL,NSTOCK};
static int hasGrain(int id){return id<4||id==WERWULF;}
static Edit stock(int i){Edit e={{0},i};e.v[STRENGTH]=i<4||i>=WERWULF?100:0;
 e.v[DESAT]=i==5?0:i==WERWULF?88:i==SPECTRAL?68:100;
 return e;}
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static float sat(float x){return minf(1,maxf(0,x));}
static float mix(float a,float b,float f){return a+(b-a)*f;}
static float smooth(float x){x=sat(x);return x*x*(3-2*x);}
static Byte quant(float x){return (Byte)(sat(x)*255+.5f);}
static float decode[256],encode[65537],positive[2][65537],sigmaD[2][65537];
static float hd(int variant,float h){
 float k=sat(h*.25f)*32;int i=(int)k;
 return i>=32?density[variant][32]:mix(density[variant][i],density[variant][i+1],k-i);
}
static float paper(int variant,float d){
 double mid=hd(variant,2.55f);
 double v=.18*(pow(10.,1.41*(d-.08))-1)/(pow(10.,1.41*(mid-.08))-1);
 if(v>.86)v=1-.14/(1+(v-.86)/.14);
 return encode[(int)(sat((float)v)*65536+.5f)];
}
static void initTables(void){
 for(int i=0;i<256;i++){double x=i/255.;decode[i]=(float)(x<=.04045?x/12.92:pow((x+.055)/1.055,2.4));}
 for(int i=0;i<=65536;i++){double x=i/65536.;encode[i]=(float)(x<=.0031308?x*12.92:1.055*pow(x,1/2.4)-.055);}
 for(int v=0;v<2;v++)for(int i=0;i<=65536;i++){
  // Log exposure domain up to eight times diffuse white. Table addressed by sqrt.
  double q=i/65536.;float h=i?(float)(2.55+log10(8*q*q/.18)):0;
  float d=hd(v,h),dgray=paper(v,d);
  positive[v][i]=dgray;
  // Local density-to-print slope, fading at base and at paper saturation.
  float slope=(paper(v,d+.005f)-paper(v,d-.005f))*100.f;
  sigmaD[v][i]=slope*.050f*sqrtf(sat((d-.08f)/.8f))*smooth(dgray*10)*smooth((1-dgray)*12);
 }
}
// A stationary random field sampled over a 36 x 24 mm virtual negative.
// Integrate separable linear reconstruction over each pixel, including subpixel grain.
static inline float knot(U x,U y){
 U a=x*0x9e3779b1u+y*0x85ebca77u+0x4294d3f1u;
 a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;a^=a>>16;
 return ((float)((a&255)+((a>>8)&255)+((a>>16)&255)+(a>>24))-510.f)*.00676588f;
}
static inline double tent(double x){
 if(x<=-1)return 0;
 if(x<0)return .5*(x+1)*(x+1);
 if(x<1)return 1-.5*(1-x)*(1-x);
 return 1;
}
static inline float areaNoise(int w,int h,int x,int y,int x1,int y1){
 const double a=6000./(w>h?w:h),b=4000./(w>h?h:w),step=a<b?a:b;
 const double ox=1.361+((w>=h?6000:4000)-step*w)*.5;
 const double oy=1.713+((w>=h?4000:6000)-step*h)*.5;
 double l=ox+x*step,r=ox+x1*step,t=oy+y*step,bot=oy+y1*step;
 double s=0;
 for(int j=(int)t;j<=((int)bot)+1;j++){
  double wy=tent(bot-j)-tent(t-j),row=0;
  for(int i=(int)l;i<=((int)r)+1;i++)row+=knot(i,j)*(tent(r-i)-tent(l-i));
  s+=row*wy;
 }
 return (float)(s/((bot-t)*(r-l)));
}
typedef struct {Edit e;float gains[6],tone[16385],scale,tint,chroma,strength;int alter;float warmth,daylight;} Recipe;
static void prepare(Recipe *p,Edit e){
 p->warmth=0;p->daylight=1;p->e=e;const int *v=e.v;p->alter=0;
 for(int i=0;i<6;i++){p->gains[i]=(float)pow(2,v[i]/10.);if(v[i])p->alter=1;}
 p->tint=v[TINT]*.002f;p->chroma=1-v[DESAT]/100.f;p->strength=v[STRENGTH]/100.f;
 p->scale=(float)pow(2,v[EXPOSURE]/10.);
 for(int i=0;i<=16384;i++){
  float x=i/16384.f,lift=v[FADE]*.005f,cut=v[BLACK]*.006f;
  x=sat((x-cut)/(1-cut));float s=4*x*(1-x);
  x+=s*(.30f*(v[SHADOW]*(1-x)+v[HIGH]*x)/100.f);
  x=sat(x);x+=v[CONTRAST]*.0069f*(x-.5f)*4*x*(1-x);
  p->tone[i]=lift+(1-lift)*sat(x);
 }
}

// Estimate illumination only from the original. A red object alone should
// not turn an entire picture amber. Transparent pixels carry no evidence.
static void scene(Recipe *p,const Pixel *src,int w,int h){
 if(p->e.profile!=WERWULF)return;
 double total=0,light=0,warm=0;
 for(int y=0;y<h;y+=1+h/180)for(int x=0;x<w;x+=1+w/240){
  Pixel t=src[(Size)y*w+x];float a=t.a/255.f;
  float v=(.2126f*t.r+.7152f*t.g+.0722f*t.b)/255;
  total+=a;light+=a*v;
  warm+=a*v*smooth((t.r-t.b-10.f)/60.f)*smooth((t.g-t.b+2.f)/24.f);
 }
 p->warmth=light>0?smooth(((float)(warm/light)-.08f)/.65f):0;
 p->daylight=total>0?smooth(((float)(light/total)-.15f)/.32f):0;
}
static inline Pixel processPixel(Pixel src,float random,float detail,const Recipe *p){
 if(!src.a)return src;
 float r=decode[src.r],g=decode[src.g],b=decode[src.b],l=.2126f*r+.7152f*g+.0722f*b;
 int id=p->e.profile;float q=l;
 if(id<4){const float *co=weights[id/2];q=mix(l,co[0]*r+co[1]*g+co[2]*b,p->strength);}
 if(id>=WERWULF){
  float response=l;
  switch(id){
   case WERWULF:{
    float warm=p->warmth;
    response=(.055f+.095f*warm)*r+.505f*g+(.44f-.095f*warm)*b;
    break;
   }
   case ORTHO:response=.015f*r+.525f*g+.46f*b;break;
   case ACTINIC:response=.003f*r+.067f*g+.93f*b;break;
   case INFRARED:{
    // Visible green is only a proxy for foliage, never measured IR.
    float leaf=smooth((g-.70f*r-.30f*b)/(g+.035f)*1.75f);
    float sky=smooth((b-r)/(b+.04f))*smooth((b-g+.02f)/(b+.04f)*2);
    response=(.58f*r+.40f*g+.02f*b)*(1-.85f*sky);
    response=mix(response,.96f*sqrtf(sqrtf(g)),leaf);break;
   }
   case PAN:response=.28f*r+.57f*g+.15f*b;break;
   case SPECTRAL:response=.025f*r+.375f*g+.60f*b;break;
  }
  q=mix(l,response,p->strength);
 }
 if(p->alter){
  float hi=maxf(r,maxf(g,b)),lo=minf(r,minf(g,b)),diff=hi-lo;
  if(diff>0){
   float h=hi==r?(g-b)/diff:hi==g?2+(b-r)/diff:4+(r-g)/diff;
   if(h<0)h+=6;
   float k=h<1?2*h:h<4?h+1:5+.5f*(h-4);int idx=(int)k;if(idx>5)idx=5;
   float mult=mix(p->gains[idx],p->gains[(idx+1)%6],smooth(k-idx));
   q*=1+(mult-1)*sat(1-lo/maxf(l,.000001f));
  }
 }
 float val;
 if(id<4){
  int n=(int)(sqrtf(sat(q*p->scale*.125f))*65536+.5f);
  val=sat(positive[id%2][n]+sigmaD[id%2][n]*random);
 }else val=encode[(int)(sat(q*p->scale)*65536+.5f)];
 if(id==WERWULF){
  // A low key print with a gentle toe and space for bright practicals.
  float x=val;
  val=.012f+x*(.225f+x*(.19f+x*(.12f+.29f*x*x)));
  val+=detail*(.13f+.10f*x);
  val+=random*(.013f+.043f*smooth(3*val))*smooth(val*22)*smooth((1-val)*4);
  val=sat(val);
 }else if(id==ACTINIC)val=smooth(val)*.96f+.018f;
 else if(id==PAN)val=mix(val,smooth(val),.18f);
 float gray=p->tone[(int)(val*16384+.5f)];
 if(p->chroma==0&&p->tint==0){Byte a=quant(gray);return (Pixel){a,a,a,src.a};}
 float base=encode[(int)(sat(l)*65536+.5f)],tint=4*gray*(1-gray)*p->tint;
 r=(src.r/255.f-base)*p->chroma+tint;g=(src.g/255.f-base)*p->chroma;b=(src.b/255.f-base)*p->chroma-tint;
 if(id==WERWULF){
  float zone=smooth(gray/.18f)*smooth((1-gray)/.44f);
  float fire=p->warmth*smooth((src.r-src.b-4.f)/62.f);
  float amount=p->chroma/.12f;
  float residual=(.42f+.48f*p->daylight+.45f*fire)*smooth(gray/.12f);
  float cool=(1-fire)*zone*amount;
  r=(r-tint)*residual+tint-.011f*cool+.067f*fire*zone*amount;
  g=g*residual+.006f*cool;
  b=(b+tint)*residual-tint+(.010f-.027f*p->daylight)*cool-.072f*fire*zone*amount;
 }else if(id==SPECTRAL){
  float cold=4*gray*(1-gray)*p->chroma;
  r=minf(r-tint,0)+.12f*maxf(r-tint,0)+tint-.065f*cold;
  b=maxf(b+tint,0)+.18f*minf(b+tint,0)-tint+.09f*cold;
 }
 float mult=1,high=maxf(r,maxf(g,b)),low=minf(r,minf(g,b));
 if(high>1-gray)mult=(1-gray)/high;
 if(low< -gray)mult=minf(mult,-gray/low);
 return (Pixel){quant(gray+mult*b),quant(gray+mult*g),quant(gray+mult*r),src.a};
}


static inline Pixel develop(Pixel src,float noise,const Recipe *p){
 return processPixel(src,noise,0,p);
}
// Source-space local contrast, identical for settled previews and export.
static inline Pixel renderAt(const Pixel *image,int w,int h,int x,int y,float noise,const Recipe *p){
 const Pixel *c=image+(Size)y*w+x;
 if(p->e.profile!=WERWULF)return develop(*c,noise,p);
 int k=1+(w>h?w:h)/1700;
 float d=0;
 if(x>=k&&x<w-k&&y>=k&&y<h-k){
  int dy=k*w;
  Pixel a=c[-k],b=c[k],u=c[-dy],v=c[dy];
  if(a.a&&b.a&&u.a&&v.a){
   d=(4*c->g-a.g-b.g-u.g-v.g)/1020.f;
   d=d/(1+12*fabsf(d));
  }
 }
 return processPixel(*c,noise,d,p);
}
