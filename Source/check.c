#include <math.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "engine.h"
static Recipe p;
static void scaleTest(int w,int h){
 double sq=0,err=0;int count=0;
 for(int y=0;y<h;y+=13)for(int x=0;x<w;x+=17){
  float a=areaNoise(w,h,x,y,x+1,y+1),b=0;
  for(int j=0;j<2;j++)for(int i=0;i<2;i++)b+=areaNoise(w*2,h*2,2*x+i,2*y+j,2*x+i+1,2*y+j+1)*.25f;
  double d=fabs(a-b);if(d>err)err=d;sq+=a*a;count++;
 }
 printf("%dx%d vs 2x: max difference in averaged noise %.9f, rms %.5f\n",w,h,err,sqrt(sq/count));assert(err<.000001);
}
int main(void){
 initTables();
 for(int i=0;i<4;i++){
  prepare(&p,stock(i));int previous=-1;
  for(int n=0;n<256;n++){
   Pixel a={n,n,n,172};Pixel z=develop(a,0,&p);
   assert(z.r==z.b&&z.r==z.g&&z.a==172&&z.r>=previous);previous=z.r;
  }
  printf("Profile %d: red %d green %d blue %d midgray %d\n",i,develop((Pixel){0,0,255,255},0,&p).r,develop((Pixel){0,255,0,255},0,&p).r,develop((Pixel){255,0,0,255},0,&p).r,develop((Pixel){118,118,118,255},0,&p).r);
  assert(develop((Pixel){0,0,255,255},0,&p).r<35);
 }
 prepare(&p,stock(5));for(int n=0;n<100000;n++){
 Pixel a={rand()%256,rand()%256,rand()%256,rand()%256},o=develop(a,0,&p);
 assert(o.a==a.a&&abs(o.r-a.r)<=1&&abs(o.b-a.b)<=1&&abs(o.g-a.g)<=1);}
 scaleTest(1536,2048);scaleTest(3000,2000);scaleTest(640,640);scaleTest(1200,800);
 puts("All processing tests passed.");
}
