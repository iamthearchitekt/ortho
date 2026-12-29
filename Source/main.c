#include "win.h"
#include "engine.h"
#define WM_RESULT 0x8001
#define WM_FILE 0x8002
#define BGR 0x26200a
#define RGB(x) ((((x)&255)<<16)|((x)&65280)|((x)>>16))
#define BG 0x101113
#define PANEL 0x1c1d20
#define DIM 0x999da5
#define FG 0xe3e4e6
#define LINE 0x34363b
#define ACC 0xb6cecc
#define MAXPATH 8192
static H wnd,fonts[4],dc;
static int ww,wh,side,top,foot,dpi=96,offset,maxoff,drag=-1,sel=-1;
static int iw,ih,pw,ph,tw,th,waiting,running,locked,active,undopos,undolen;
static Edit edit,history[80];
static Ch name[MAXPATH],input[MAXPATH],output[MAXPATH],temp[MAXPATH+80],file[MAXPATH];
static Str status=L"";
static Pixel *source,*preview;
static volatile int generation;
static void *alloc(Size bytes){return VirtualAlloc(0,bytes,0x3000,4);}
static void release(H p){if(p)VirtualFree(p,0,0x8000);}
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int px(int v){return (v*dpi+48)/96;}
static void redraw(void){InvalidateRect(wnd,0,0);}
static void alert(Str msg){MessageBoxW(wnd,msg,L"ORTHO",0x30);}
static int equal(Edit a,Edit b){for(int i=0;i<COUNT;i++)if(a.v[i]!=b.v[i])return 0;return a.profile==b.profile;}
static void commit(void){
 if(undolen&&equal(edit,history[undopos]))return;
 if(undopos>=79){for(int i=0;i<79;i++)history[i]=history[i+1];undopos--;}
 if(undolen)undopos++;
 history[undopos]=edit;undolen=undopos+1;
}
static Str presetName(int i){
 switch(i){case 0:return L"Daylight   /   ID-11   8 min";case 1:return L"Daylight   /   ID-11   10 min";case 2:return L"Tungsten   /   ID-11   8 min";case 3:return L"Tungsten   /   ID-11   10 min";case 4:return L"Neutral monochrome";case 5:return L"Color baseline";case WERWULF:return L"Werwulf   /   Cinematic ortho";
 case ORTHO:return L"Orthochromatic";
 case ACTINIC:return L"Actinic   /   Collodion";
 case INFRARED:return L"Infrared-inspired";
 case PAN:return L"Panchromatic";
 case SPECTRAL:return L"Spectral";
 default:return L"Custom";}
}
static Str label(int i){
 switch(i){case RED:return L"Red";case ORANGE:return L"Orange";case YELLOW:return L"Yellow";case GREEN:return L"Green";case CYAN:return L"Cyan";case BLUE:return L"Blue";case STRENGTH:return L"Response";case DESAT:return L"Desaturation";case EXPOSURE:return L"Exposure";case CONTRAST:return L"Contrast";case SHADOW:return L"Shadows";case HIGH:return L"Highlights";case BLACK:return L"Black point";case FADE:return L"Fade";default:return L"Tint";}
}
static void dimensions(void){
 if(!source)return;
 int aw=max(1,side-px(38)),ah=max(1,wh-top-foot-px(38));
 double s=(double)aw/iw;if(s*ih>ah)s=(double)ah/ih;
 tw=max(1,(int)(iw*s+.5));th=max(1,(int)(ih*s+.5));
}
typedef struct {Edit edit;Recipe recipe;int w,h,exporting,fast,version,fmt,ok;Pixel *out;} Job;
static Job job;
static short *grainMap;
static int readyGrain;
static inline float readNoise(int x,int y){
 if(!hasGrain(job.edit.profile))return 0;
 if(!grainMap)return areaNoise(iw,ih,x,y,x+1,y+1);
 return grainMap[(Size)y*iw+x]/8192.f;
}
static DWORD grainLane(H arg){
 for(int y=(int)(W)arg;y<ih;y+=6)for(int x=0;x<iw;x++){
  float n=areaNoise(iw,ih,x,y,x+1,y+1);
  grainMap[(Size)y*iw+x]=(short)(n*8192.f+(n>=0?.5f:-.5f));
 }
 return 0;
}
static void lanes(DWORD (*fn)(H)){
 H threads[5];int n=0;
 for(int i=1;i<6;i++){H t=CreateThread(0,0,fn,(H)(W)i,0,0);if(t)threads[n++]=t;else fn((H)(W)i);}
 fn(0);if(n)WaitForMultipleObjects(n,threads,1,0xffffffff);
 for(int i=0;i<n;i++)CloseHandle(threads[i]);
}
static int pendingExport;
static void queue(int fast){
 if(!source)return;
 if(!locked&&!(fast&&running&&job.fast))++generation;
 int previous=waiting;waiting=fast?1:2;
 if(!fast||previous!=1)SetTimer(wnd,1,fast?16:44,0);
}
static void update(int fast){active=-1;for(int i=0;i<(int)NSTOCK;i++)if(equal(edit,stock(i)))active=i;queue(fast);redraw();}
static DWORD stripe(H arg){
 int lane=(int)(W)arg;Job *j=&job;
 for(int y=lane;y<j->h;y+=6){
  if(!j->exporting&&generation!=j->version)break;
  int y0=(int)(((L)y*ih)/j->h),y1=max(y0+1,(int)(((L)(y+1)*ih)/j->h));
  for(int x=0;x<j->w;x++){
   int x0=(int)(((L)x*iw)/j->w),x1=max(x0+1,(int)(((L)(x+1)*iw)/j->w));
   Pixel a;
   if((j->fast && (Size)iw*ih>3000000)||(x1==x0+1&&y1==y0+1)){
    int X=(x0+x1-1)/2,Y=(y0+y1-1)/2;
    float noise=0;
    if(j->fast && (x1-x0>1||y1-y0>1) && hasGrain(j->edit.profile)){
     if(grainMap){
      L sum=0;
      for(int v=y0;v<y1;v++)for(int u=x0;u<x1;u++)sum+=grainMap[(Size)v*iw+u];
      noise=(float)sum/(8192.f*(x1-x0)*(y1-y0));
     }else noise=areaNoise(iw,ih,x0,y0,x1,y1);
    }else noise=readNoise(X,Y);
    a=renderAt(source,iw,ih,X,Y,noise,&j->recipe);
   }else{
    Size rr=0,gg=0,bb=0,aa=0;
    for(int v=y0;v<y1;v++)for(int u=x0;u<x1;u++){
     Pixel z=renderAt(source,iw,ih,u,v,readNoise(u,v),&j->recipe);
     rr+=z.r*z.a;gg+=z.g*z.a;bb+=z.b*z.a;aa+=z.a;
    }
    Size n=(Size)(x1-x0)*(y1-y0),d=aa?aa:1;
    a=(Pixel){(Byte)((bb+d/2)/d),(Byte)((gg+d/2)/d),(Byte)((rr+d/2)/d),(Byte)((aa+n/2)/n)};
   }
   if(!j->exporting||j->fmt==2){
    int m=j->exporting?255:(((x/10+y/10)&1)?49:36);
    if(a.a<255){a.r=(a.r*a.a+m*(255-a.a)+127)/255;a.g=(a.g*a.a+m*(255-a.a)+127)/255;a.b=(a.b*a.a+m*(255-a.a)+127)/255;a.a=255;}
   }
   j->out[(Size)y*j->w+x]=a;
  }
 }
 return 0;
}
static int saveImage(void){
 Guid codec={job.fmt==2?0x557cf401:job.fmt==3?0x557cf405:0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
 DWORD quality=96;
 Params p={1,{{0x1d5be4b5,0xfa4a,0x452d,{0x9c,0xdd,0x5d,0xb3,0x51,0x05,0xe7,0xeb}},1,4,&quality}};
 H b=0;if(GdipCreateBitmapFromScan0(iw,ih,iw*4,BGR,(B*)job.out,&b))return 0;
 int ok=!GdipSaveImageToFile(b,temp,&codec,job.fmt==2?&p:0);
 GdipDisposeImage(b);
 if(ok)ok=MoveFileExW(temp,output,9);
 if(!ok)DeleteFileW(temp);
 return ok;
}
static DWORD worker(H unused){
 (void)unused;Job *j=&job;j->out=alloc((Size)j->w*j->h*4);j->ok=0;
 if(j->out){
  prepare(&j->recipe,j->edit);scene(&j->recipe,source,iw,ih);
  if(!readyGrain&&hasGrain(j->edit.profile)){
   grainMap=alloc((Size)iw*ih*2);
   if(grainMap)lanes(grainLane);
   readyGrain=1;
  }
  lanes(stripe);
  j->ok=j->exporting?saveImage():1;
 }
 PostMessageW(wnd,WM_RESULT,0,0);return 0;
}
static void startJob(void){
 if(running||!source||(!waiting&&!pendingExport))return;
 KillTimer(wnd,1);dimensions();job.edit=edit;job.exporting=pendingExport!=0;job.fmt=pendingExport;pendingExport=0;
 job.w=job.exporting?iw:min(iw,tw);job.h=job.exporting?ih:min(ih,th);
 job.fast=!job.exporting&&waiting==1&&drag>=0;
 job.version=generation;running=1;if(!job.exporting)waiting=0;
 status=job.exporting?L"Saving full resolution...":L"Rendering...";
 H thread=CreateThread(0,0,worker,0,0,0);
 if(thread)CloseHandle(thread);else{running=locked=0;status=L"Cannot start render";}redraw();
}
static void finish(void){
 running=0;
 if(job.exporting){
  locked=0;status=job.ok?L"Saved":L"Save failed";
  if(!job.ok)alert(L"Unable to save. Check the destination, free space and available memory.");
 }else if(job.version==generation&&job.ok){
  release(preview);preview=job.out;job.out=0;pw=job.w;ph=job.h;status=job.fast?L"Preview":L"";
 }else if(!job.ok)status=L"Insufficient memory";
 release(job.out);job.out=0;
 if(pendingExport||waiting)startJob();
 redraw();
}
static int loadImage(Str path){
 H bmp=0;DWORD w=0,h=0;Pixel *data=0;int ok=0;
 if(GdipCreateBitmapFromFileICM(path,&bmp))return 0;
 DWORD len=0;
 if(!GdipGetPropertyItemSize(bmp,274,&len)&&len>=sizeof(Property)&&len<65536){
  Property *prop=alloc(len);
  if(prop&&!GdipGetPropertyItem(bmp,274,len,prop)&&prop->value&&prop->type==3&&prop->len>=2){
   int orientation=*(S*)prop->value;const int rot[9]={0,0,4,2,6,5,1,7,3};if(orientation>=2&&orientation<=8)GdipImageRotateFlip(bmp,rot[orientation]);
  }release(prop);
 }
 if(!GdipGetImageWidth(bmp,&w)&&!GdipGetImageHeight(bmp,&h)&&w&&h&&w<=100000&&h<=100000&&(Size)w*h<=160000000){
  data=alloc((Size)w*h*4);Rect rect={0,0,(int)w,(int)h};Bits bits={0};
  if(data&&!GdipBitmapLockBits(bmp,&rect,1,BGR,&bits)){
   for(DWORD row=0;row<h;row++){Pixel *s=(Pixel*)((B*)bits.data+(L)row*bits.stride);for(DWORD col=0;col<w;col++)data[(Size)row*w+col]=s[col];}
   GdipBitmapUnlockBits(bmp,&bits);ok=1;
  }
 }
 GdipDisposeImage(bmp);
 if(!ok){release(data);return 0;}
 release(source);release(preview);release(grainMap);grainMap=0;readyGrain=0;preview=0;source=data;iw=w;ih=h;
 lstrcpynW(input,path,MAXPATH);Str base=path;for(Str t=path;*t;t++)if(*t=='\\'||*t=='/')base=t+1;
 lstrcpynW(name,base,MAXPATH);dimensions();queue(0);redraw();return 1;
}
static int hasFile;
static void requestFile(void){
 if(locked)return;
 if(running){++generation;hasFile=1;waiting=0;KillTimer(wnd,1);return;}
 hasFile=0;if(!loadImage(file))alert(L"Unable to open this image. Try a PNG, JPEG, TIFF or BMP up to 160 megapixels.");
}
static void openImage(void){
 if(locked||hasFile)return;
 file[0]=0;Dialog d={0};d.size=sizeof d;d.owner=wnd;d.filter=L"Photographs\0*.jpg;*.jpeg;*.png;*.tif;*.tiff;*.bmp;*.gif\0All files\0*.*\0";d.file=file;d.maxFile=MAXPATH;d.flags=0x8180c;d.title=L"Open photograph";
 if(GetOpenFileNameW(&d))requestFile();
}
static void exportPhoto(void){
 if(locked||!source||hasFile)return;
 lstrcpynW(output,name,MAXPATH-40);int n=lstrlenW(output);
 for(int i=n-1;i>0;i--)if(output[i]=='.'){n=i;break;}
 lstrcpynW(output+n,L"-ortho",30);
 Dialog d={0};d.size=sizeof d;d.owner=wnd;d.filter=L"PNG (lossless)\0*.png\0JPEG (quality 96)\0*.jpg;*.jpeg\0TIFF (8-bit)\0*.tif;*.tiff\0";d.index=1;d.file=output;d.maxFile=MAXPATH-12;d.flags=0x8080e;d.title=L"Export photograph";
 if(!GetSaveFileNameW(&d))return;
 n=lstrlenW(output);int fmt=d.index;Str suffix=0;
 for(int i=n-1;i>=0&&output[i]!='\\';i--)if(output[i]=='.'){suffix=output+i;break;}
 if(suffix&&!lstrcmpiW(suffix,L".png"))fmt=1;
 else if(suffix&&(!lstrcmpiW(suffix,L".jpg")||!lstrcmpiW(suffix,L".jpeg")))fmt=2;
 else if(suffix&&(!lstrcmpiW(suffix,L".tiff")||!lstrcmpiW(suffix,L".tif")))fmt=3;
 else{
  lstrcpynW(output+n,fmt==1?L".png":fmt==2?L".jpg":L".tif",8);
  if(GetFileAttributesW(output)!=0xffffffff&&MessageBoxW(wnd,L"Replace the existing export?",L"ORTHO",0x34)!=6)return;
 }
 if(!lstrcmpiW(input,output)){alert(L"Choose a different filename to preserve your original.");return;}
 lstrcpynW(temp,output,MAXPATH);wsprintfW(temp+lstrlenW(temp),L".ortho-%u.tmp",GetCurrentProcessId());
 if(GetFileAttributesW(temp)!=0xffffffff){alert(L"A temporary export already exists. Choose a different filename.");return;}
 locked=1;pendingExport=fmt;++generation;if(running||waiting)waiting=2;startJob();redraw();
}
static Rect sliders[COUNT],buttons[16];static int trackLeft,trackRight;
static void box(int x,int y,int w,int h,int color){
 if(w<=0||h<=0)return;
 Rect r={x,y,x+w,y+h};H brush=CreateSolidBrush(RGB(color));FillRect(dc,&r,brush);DeleteObject(brush);
}
static void text(int x,int y,int w,int h,Str s,int font,int c,int align){
 if(w<=0)return;
 Rect r={x,y,x+w,y+h};SelectObject(dc,fonts[font]);SetTextColor(dc,RGB(c));
 DrawTextW(dc,s,-1,&r,0x8824|align);
}
static int inside(Rect r,int x,int y){return x>=r.l&&y>=r.t&&x<r.r&&y<r.b;}
static void button(int i,int x,int y,int w,int h,Str s,int color,int fg){
 buttons[i]=(Rect){x,y,x+w,y+h};box(x,y,w,h,color);text(x,y,w,h,s,1,fg,1);
}
static void section(int y,Str title,int action,Str caption){
 int x=side+px(20);box(x,y,ww-x-px(20),1,LINE);
 text(x,y,px(170),px(37),title,1,FG,0);
 button(action,ww-px(100),y+px(5),px(82),px(27),caption,PANEL,DIM);
}
static void drawPanel(void){
 int x=side+px(20),r=ww-px(20),w=r-x;
 box(side,0,ww-side,wh,PANEL);box(side,0,1,wh,LINE);
 int row=max(px(26),min(px(32),(wh-px(256))/COUNT));
 offset=min(offset,max(0,px(120)+2*px(37)+px(12)+px(20)+row*COUNT-wh));
 int y=px(120)-offset;
 trackLeft=x+px(114);trackRight=r-px(58);
 const int hues[]={0xd87770,0xe29e61,0xd6c469,0x86b493,0x74b8c7,0x829ade};
 for(int i=0;i<COUNT;i++){
  if(i==RED||i==EXPOSURE){
   section(y,i==RED?L"Color adjustments":L"Tone",i==RED?8:9,L"Reset");y+=px(37);
  }
  sliders[i]=(Rect){x,y,r,y+row};
  int cy=y+row/2,v=edit.v[i],isHue=i>=RED&&i<=BLUE,c=isHue?hues[i-RED]:ACC;
  if(y+row>px(115)&&y<wh){
   if(isHue)box(x,cy-px(3),px(6),px(6),c);
   text(x+(isHue?px(14):0),y,px(110),row,label(i),0,sel==i?ACC:FG,0);
   int range=maximum[i]-minimum[i],width=trackRight-trackLeft;
   int middle=trackLeft+width*(max(0,minimum[i])-minimum[i])/range;
   int pos=trackLeft+width*(v-minimum[i])/range;
   box(trackLeft,cy-1,width,px(2),0x45474b);
   box(min(middle,pos),cy-1,max(1,pos>middle?pos-middle:middle-pos),px(2),c);
   box(pos-px(2),cy-px(6),px(4),px(12),drag==i?ACC:FG);
   Ch val[48];int av=v<0?-v:v;
   if(i==EXPOSURE||isHue)wsprintfW(val,L"%s%d.%d%s",v<0?L"-":v>0?L"+":L"",av/10,av%10,L"");
   else wsprintfW(val,L"%d%s",v,i==DESAT||i==STRENGTH?L"%":L"");
   text(trackRight+px(3),y,r-trackRight-px(3),row,val,0,sel==i?FG:DIM,2);
  }
  y+=row;
  if(i==DESAT)y+=px(12);
 }
 maxoff=max(0,y+offset+px(20)-wh);
 if(maxoff){int span=max(1,wh-px(115)),thumb=span*span/(span+maxoff);box(ww-px(4),px(115)+offset*(span-thumb)/maxoff,px(3),thumb,0x62666c);}
 box(side+1,0,ww-side-1,px(115),PANEL);
 text(x,px(10),w,px(22),edit.profile<4?L"ILFORD ORTHO PLUS   /   35 mm":edit.profile==WERWULF?L"CINEMATIC   /   35 mm":edit.profile>WERWULF?L"PHOTOGRAPHIC   /   RGB":L"Standard RGB",1,ACC,0);
 button(5,x,px(39),w,px(35),L"",0x2b2d31,FG);
 text(x+px(12),px(39),w-px(40),px(35),presetName(edit.profile),1,FG,0);
 text(x,px(77),w,px(32),edit.profile<4?(edit.profile<2?L"ISO 80    /    20 C    /    Fixed fine grain":L"ISO 40    /    20 C    /    Fixed fine grain"):edit.profile==WERWULF?L"Adaptive colour    /    Fixed grain":edit.profile>WERWULF?L"RGB approximation    /    No grain":L"Unprofiled    /    No grain",0,DIM,0);
 if(active<0)text(r-px(65),px(10),px(65),px(22),L"Edited",0,DIM,2);
 text(r-px(34),px(39),px(30),px(35),L"\x25be",1,DIM,1);
}
static void draw(void){
 box(0,0,ww,wh,BG);box(0,0,side,top,PANEL);box(0,top-1,side,1,LINE);
 text(px(21),0,px(100),top,L"ORTHO",2,FG,0);
 button(0,px(129),px(14),px(77),px(34),L"Open",0x303237,FG);
 button(1,px(219),px(14),px(54),px(34),L"Undo",PANEL,undopos>0?FG:0x65676c);
 button(2,px(273),px(14),px(54),px(34),L"Redo",PANEL,undopos+1<undolen?FG:0x65676c);
 button(3,side-px(117),px(14),px(97),px(34),L"Export",source&&!locked?ACC:0x343539,source&&!locked?BG:DIM);
 if(!source){
  int cy=(wh+top-foot)/2;
  text(0,cy-px(60),side,px(43),L"Drop a photograph here",3,FG,1);
  text(0,cy-px(13),side,px(24),L"JPEG, PNG, TIFF or BMP",0,DIM,1);
  button(4,side/2-px(66),cy+px(28),px(132),px(37),L"Open image",ACC,BG);
 }else if(preview){
  DIB info={sizeof(DIB),pw,-ph,1,32,0,0,0,0,0,0};
  SetStretchBltMode(dc,3);
  StretchDIBits(dc,(side-tw)/2,top+(wh-top-foot-th)/2,tw,th,0,0,pw,ph,preview,&info,0,0x00cc0020);
 }
 box(0,wh-foot,side,foot,PANEL);
 if(source){
  Ch dims[80];wsprintfW(dims,L"%d \x00d7 %d px",iw,ih);
  text(px(16),wh-foot,side-px(312),foot,name,0,DIM,0);
  text(side-px(307),wh-foot,px(160),foot,dims,0,DIM,2);
 }
 text(side-px(145),wh-foot,px(130),foot,status,0,ACC,2);drawPanel();
}
static void paint(void){
 Paint p;H screen=BeginPaint(wnd,&p);
 if(ww>0&&wh>0){
  dc=CreateCompatibleDC(screen);H mem=CreateCompatibleBitmap(screen,ww,wh),old=SelectObject(dc,mem);
  SetBkMode(dc,1);draw();BitBlt(screen,0,0,ww,wh,dc,0,0,0x00cc0020);
  SelectObject(dc,old);DeleteObject(mem);DeleteDC(dc);
 }
 EndPaint(wnd,&p);
}
static void presets(void){
 H menu=CreatePopupMenu();for(int i=0;i<(int)NSTOCK;i++){
  if(i==4||i==WERWULF||i==ORTHO)AppendMenuW(menu,0x800,0,0);
  AppendMenuW(menu,edit.profile==i?8:0,i+1,presetName(i));
 }
 Point point={buttons[5].l,buttons[5].b};ClientToScreen(wnd,&point);
 int a=TrackPopupMenu(menu,0x102,point.x,point.y,0,wnd,0);DestroyMenu(menu);
 if(a>0&&a<=(int)NSTOCK){edit=stock(a-1);commit();update(0);}
}
static void undo(int step){
 int i=undopos+step;if(i<0||i>=undolen)return;undopos=i;edit=history[i];update(0);
}
static void moveControl(int x){
 int i=drag;if(i<0)return;int v=minimum[i]+(int)(.5f+sat((x-trackLeft)/(float)max(1,trackRight-trackLeft))*(maximum[i]-minimum[i]));
 if(v!=edit.v[i]){edit.v[i]=v;update(1);}
}
static void click(int x,int y,int dbl){
 if(locked||hasFile)return;
 sel=-1;
 for(int i=0;i<=9;i++){
  if(i==4&&source)continue;
  if(i>=6&&y<px(115))continue;
  if(!inside(buttons[i],x,y))continue;
  switch(i){
   case 0:case 4:openImage();return;
   case 1:undo(-1);return;case 2:undo(1);return;
   case 3:exportPhoto();return;case 5:presets();return;
   case 6:case 7:return;
   default:{
    int a=i==7?0:i==8?RED:EXPOSURE,b=i==7?RED:i==8?EXPOSURE:COUNT;
    for(int k=a;k<b;k++)edit.v[k]=stock(edit.profile).v[k];
    
   }
  }
  commit();update(0);return;
 }
 if(x<side||y<px(115))return;
 for(int i=0;i<COUNT;i++)if(inside(sliders[i],x,y)){
  sel=i;if(dbl){edit.v[i]=stock(edit.profile).v[i];commit();update(0);}
  else if(x>=trackLeft-px(8)&&x<=trackRight+px(8)){drag=i;SetCapture(wnd);moveControl(x);}
  redraw();return;
 }
}
static L proc(H h,DWORD m,W w,L l){
 int x=(short)l,y=(short)(l>>16);
 switch(m){
 case 0x24:{Point *p=(Point*)l;p[3].x=px(866);p[3].y=px(525);return 0;}
 case 5:if(w!=1){ww=(int)(l&65535);wh=(int)((l>>16)&65535);side=ww-px(356);offset=min(offset,max(0,px(935)-wh));dimensions();if(wnd){queue(0);redraw();}}return 0;
 case 15:if(wnd)paint();else return DefWindowProcW(h,m,w,l);return 0;
 case 20:return 1;
 case 0x201:case 0x203:click(x,y,m==0x203);return 0;
 case 0x200:if(drag>=0)moveControl(x);return 0;
 case 0x202:case 0x215:if(drag>=0){drag=-1;ReleaseCapture();commit();update(0);}return 0;
 case 0x20a:if(drag<0&&maxoff>0){offset=max(0,min(maxoff,offset-((short)(w>>16))*px(74)/120));redraw();}return 0;
 case 0x100:
  if(locked||drag>=0||hasFile)return 0;
  if(GetKeyState(17)<0){
   if(w=='O')openImage();else if(w=='S')exportPhoto();else if(w=='Z')undo(GetKeyState(16)<0?1:-1);else if(w=='Y')undo(1);
  }else if(sel>=0&&(w==37||w==39)){
   int v=edit.v[sel]+(w==37?-1:1)*(GetKeyState(16)<0?5:1);
   edit.v[sel]=max(minimum[sel],min(maximum[sel],v));commit();update(0);
  }else if(w==0x22||w==0x21){offset=max(0,min(maxoff,offset+(w==0x22?1:-1)*px(260)));redraw();}
  return 0;
 case 0x233:
  if(!locked&&!hasFile&&DragQueryFileW((H)w,0,file,MAXPATH))requestFile();
  DragFinish((H)w);return 0;
 case 275:if(w==1){KillTimer(wnd,1);startJob();}return 0;
 case WM_RESULT:if(hasFile)waiting=0;finish();if(hasFile)requestFile();return 0;
 case 16:if(locked){alert(L"Please wait for the export to finish.");return 0;}break;
 case 2:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
void start(void){
 SetProcessDPIAware();H scr=GetDC(0);dpi=max(96,GetDeviceCaps(scr,88));ReleaseDC(0,scr);
 W token;GdiStartup gd={1,0,0,0};if(GdiplusStartup(&token,&gd,0))ExitProcess(1);
 initTables();edit=stock(0);commit();active=0;top=px(62);foot=px(34);
 for(int i=0;i<4;i++)fonts[i]=CreateFontW(-px(i==2?23:i==3?24:13),0,0,0,i==0?400:i==2?750:600,0,0,0,1,0,0,5,0,L"Segoe UI");
 H app=GetModuleHandleW(0);Class cls={11,proc,0,0,app,LoadIconW(app,(Str)101),LoadCursorW(0,(Str)32512),0,0,L"OrthoStudioWin"};
 if(!RegisterClassW(&cls))ExitProcess(2);
 int sw=GetSystemMetrics(0),sh=GetSystemMetrics(1),width=min(px(1440),sw-px(48)),height=min(px(980),sh-px(92));
 wnd=CreateWindowExW(0,cls.name,L"ORTHO Beta   /   Film processor",0xcf0000,(sw-width)/2,(sh-height)/2,width,height,0,0,app,0);
 if(!wnd)ExitProcess(3);
 Rect client;GetClientRect(wnd,&client);ww=client.r;wh=client.b;side=ww-px(356);
 DragAcceptFiles(wnd,1);ShowWindow(wnd,5);
 Msg msg;while(GetMessageW(&msg,0,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}ExitProcess(0);
}
int __stdcall WinMain(void* h,void* prev,char* args,int show){start();return 0;}


