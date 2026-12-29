#define TESTCORE
#include "main.c"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
static Pixel *renderTest(int w,int h,int save){
 job.out=calloc(w*h,sizeof(Pixel));job.w=w;job.h=h;job.fast=0;job.exporting=save;job.fmt=1;
 job.edit=edit;prepare(&job.recipe,edit);scene(&job.recipe,source,iw,ih);for(W lane=0;lane<6;lane++)stripe((H)lane);return job.out;
}
static void compare(int w,int h){
 Pixel *a=renderTest(iw,ih,1),*b=renderTest(w,h,0);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int n=0,r=0,g=0,c=0;
  for(int Y=y*ih/h;Y<(y+1)*ih/h;Y++)for(int X=x*iw/w;X<(x+1)*iw/w;X++){
   Pixel t=a[Y*iw+X];r+=t.r;g+=t.g;c+=t.b;n++;
  }
  Pixel t=b[y*w+x];assert(t.r==(r+n/2)/n&&t.g==(g+n/2)/n&&t.b==(c+n/2)/n);
 }
 free(a);free(b);
}
int main(void){
 initTables();iw=1019;ih=769;source=calloc(iw*ih,sizeof(Pixel));
 for(int i=0;i<iw*ih;i++)source[i]=(Pixel){rand()%256,rand()%256,rand()%256,255};
 grainMap=calloc(iw*ih,2);for(W lane=0;lane<6;lane++)grainLane((H)lane);for(int k=0;k<NSTOCK;k++){edit=stock(k);compare(317,209);}
 for(int i=0;i<iw*ih;i++)source[i].a=i%256;
 Pixel *full=renderTest(iw,ih,1);for(int i=0;i<iw*ih;i++)assert(full[i].a==source[i].a);
 free(full);free(source);free(grainMap);
 for(int d=96;d<=192;d+=24){dpi=d;for(int width=866;width<=2200;width+=50)for(int ht=500;ht<1200;ht+=30){
 ww=px(width);wh=px(ht);side=ww-px(356);top=px(62);foot=px(34);
 source=(H)1;dimensions();assert(tw<=side&&th<=wh-top-foot&&tw>0&&th>0);
 }}
 puts("Twelve presets: full render vs preview block averages matched. Alpha preserved. Whole-image layout fits 2400+ viewport and DPI combinations.");
}
