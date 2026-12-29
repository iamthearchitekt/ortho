// Small Windows x64 ABI surface, also used by the Linux-to-Windows build.
typedef void *H;
typedef unsigned int DWORD;
typedef long long L;
typedef unsigned long long W;
typedef unsigned short S;
typedef unsigned short Ch;
typedef const Ch *Str;
typedef unsigned char B;
typedef struct {int x,y;} Point;
typedef struct {int l,t,r,b;} Rect;
typedef struct {H wnd;DWORD id;W wp;L lp;DWORD time;Point point;DWORD priv;} Msg;
typedef struct {H hdc;int erase;Rect paint;int restore,update;B reserve[32];} Paint;
typedef L (*WndProc)(H,DWORD,W,L);
typedef struct {DWORD style;WndProc proc;int cls,win;H inst,icon,cursor,brush;Str menu,name;} Class;
typedef struct {DWORD size;H owner,inst;Str filter;Ch *custom;DWORD maxCustom,index;Ch *file;DWORD maxFile;Ch *fileTitle;DWORD maxTitle;Str dir,title;DWORD flags;S offset,ext;Str def;L data;H hook;Str tpl;H reserved;DWORD reserved2,flagsEx;} Dialog;
typedef struct {DWORD size;int width,height;S planes,bits;DWORD compression,bytes;int x,y;DWORD used,important;} DIB;
typedef struct {DWORD version;H callback;int suppress,suppress2;} GdiStartup;
typedef struct {DWORD width,height;int stride,format;H data;W reserved;} Bits;
typedef struct {DWORD a;S b,c;B d[8];} Guid;
typedef struct {DWORD count;struct {Guid guid;DWORD count,type;H data;} item;} Params;
typedef struct {DWORD id,len;S type;H value;} Property;
_Static_assert(sizeof(Dialog)==152 && sizeof(Msg)==48 && sizeof(Class)==72 && sizeof(Bits)==32 && sizeof(Paint)==72 && sizeof(Params)==40 && sizeof(Ch)==2,"Win64 ABI");
#ifdef TESTCORE
#define API(lib,ret,name,...) extern ret name(__VA_ARGS__)
#elif defined(LOCALBUILD)
#define API(lib,ret,name,...) extern ret (*name)(__VA_ARGS__)
#else
#define API(lib,ret,name,...) __declspec(dllimport) ret name(__VA_ARGS__)
#endif
API(kernel32,H,GetModuleHandleW,Str);
API(kernel32,H,VirtualAlloc,H,W,DWORD,DWORD);
API(kernel32,int,VirtualFree,H,W,DWORD);
API(kernel32,void,ExitProcess,DWORD);
API(kernel32,H,CreateThread,H,W,DWORD (*)(H),H,DWORD,DWORD*);
API(kernel32,int,CloseHandle,H);
API(kernel32,DWORD,WaitForMultipleObjects,DWORD,H*,int,DWORD);
API(kernel32,int,lstrcmpiW,Str,Str);
API(kernel32,int,lstrlenW,Str);
API(kernel32,Ch*,lstrcpynW,Ch*,Str,int);
API(kernel32,int,MoveFileExW,Str,Str,DWORD);
API(kernel32,int,DeleteFileW,Str);
API(kernel32,DWORD,GetFileAttributesW,Str);
API(kernel32,DWORD,GetCurrentProcessId,void);
API(user32,int,SetProcessDPIAware,void);
API(user32,int,GetSystemMetrics,int);
API(user32,H,LoadCursorW,H,Str);
API(user32,H,LoadIconW,H,Str);
API(user32,S,RegisterClassW,const Class*);
API(user32,H,CreateWindowExW,DWORD,Str,Str,DWORD,int,int,int,int,H,H,H,H);
API(user32,int,ShowWindow,H,int);
API(user32,int,GetMessageW,Msg*,H,DWORD,DWORD);
API(user32,int,TranslateMessage,const Msg*);
API(user32,L,DispatchMessageW,const Msg*);
API(user32,L,DefWindowProcW,H,DWORD,W,L);
API(user32,int,PostMessageW,H,DWORD,W,L);
API(user32,void,PostQuitMessage,int);
API(user32,int,GetClientRect,H,Rect*);
API(user32,int,InvalidateRect,H,const Rect*,int);
API(user32,H,BeginPaint,H,Paint*);
API(user32,int,EndPaint,H,Paint*);
API(user32,int,FillRect,H,const Rect*,H);
API(user32,int,DrawTextW,H,Str,int,Rect*,DWORD);
API(user32,int,MessageBoxW,H,Str,Str,DWORD);
API(user32,H,SetCapture,H);
API(user32,int,ReleaseCapture,void);
API(user32,short,GetKeyState,int);
API(user32,W,SetTimer,H,W,DWORD,H);
API(user32,int,KillTimer,H,W);
API(user32,int,wsprintfW,Ch*,Str,...);
API(user32,H,CreatePopupMenu,void);
API(user32,int,AppendMenuW,H,DWORD,W,Str);
API(user32,int,TrackPopupMenu,H,DWORD,int,int,int,H,const Rect*);
API(user32,int,DestroyMenu,H);
API(user32,int,ClientToScreen,H,Point*);
API(user32,H,GetDC,H);
API(user32,int,ReleaseDC,H,H);
API(gdi32,int,GetDeviceCaps,H,int);
API(gdi32,H,CreateFontW,int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,Str);
API(gdi32,H,CreateSolidBrush,DWORD);
API(gdi32,H,SelectObject,H,H);
API(gdi32,int,DeleteObject,H);
API(gdi32,int,SetBkMode,H,int);
API(gdi32,DWORD,SetTextColor,H,DWORD);
API(gdi32,H,CreateCompatibleDC,H);
API(gdi32,H,CreateCompatibleBitmap,H,int,int);
API(gdi32,int,DeleteDC,H);
API(gdi32,int,BitBlt,H,int,int,int,int,H,int,int,DWORD);
API(gdi32,int,SetStretchBltMode,H,int);
API(gdi32,int,StretchDIBits,H,int,int,int,int,int,int,int,int,const void*,const DIB*,DWORD,DWORD);
API(comdlg32,int,GetOpenFileNameW,Dialog*);
API(comdlg32,int,GetSaveFileNameW,Dialog*);
API(shell32,void,DragAcceptFiles,H,int);
API(shell32,DWORD,DragQueryFileW,H,DWORD,Ch*,DWORD);
API(shell32,void,DragFinish,H);
API(gdiplus,int,GdiplusStartup,W*,GdiStartup*,H);
API(gdiplus,int,GdipCreateBitmapFromFileICM,Str,H*);
API(gdiplus,int,GdipGetImageWidth,H,DWORD*);
API(gdiplus,int,GdipGetImageHeight,H,DWORD*);
API(gdiplus,int,GdipGetPropertyItemSize,H,DWORD,DWORD*);
API(gdiplus,int,GdipGetPropertyItem,H,DWORD,DWORD,Property*);
API(gdiplus,int,GdipImageRotateFlip,H,int);
API(gdiplus,int,GdipBitmapLockBits,H,Rect*,DWORD,int,Bits*);
API(gdiplus,int,GdipBitmapUnlockBits,H,Bits*);
API(gdiplus,int,GdipCreateBitmapFromScan0,int,int,int,int,B*,H*);
API(gdiplus,int,GdipSaveImageToFile,H,Str,const Guid*,const Params*);
API(gdiplus,int,GdipDisposeImage,H);


