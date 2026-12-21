// GRID Light. 32-bit Direct3D 9 forwarding objects. Only draws in GRID.
// Windows x86 interface pointers, handles, DWORDs and float arguments use one slot.
typedef unsigned int U;
typedef __UINTPTR_TYPE__ Word;
typedef __INTPTR_TYPE__ HR;
typedef void *Ptr;
typedef __WCHAR_TYPE__ W;
#ifdef SIM
#define WIN
#else
#define WIN __attribute__((stdcall))
_Static_assert(sizeof(Word)==4 && sizeof(W)==2,"Build for Windows x86");
#endif
#define VT(p,n) ((*(Ptr**)(p))[n])
#include "calls.h"
#include "grade.h"
#define C0(p,i) ((F0)VT(p,i))(p)
#define C1(p,i,a) ((F1)VT(p,i))(p,(Word)(a))
#define C2(p,i,a,b) ((F2)VT(p,i))(p,(Word)(a),(Word)(b))
#define C3(p,i,a,b,c) ((F3)VT(p,i))(p,(Word)(a),(Word)(b),(Word)(c))
#define C4(p,i,a,b,c,d) ((F4)VT(p,i))(p,(Word)(a),(Word)(b),(Word)(c),(Word)(d))
#define C5(p,i,a,b,c,d,e) ((F5)VT(p,i))(p,(Word)(a),(Word)(b),(Word)(c),(Word)(d),(Word)(e))
#define BAD(v) ((int)(v)<0)
#define DROP(p) do {if(p){C0(p,2);p=0;}}while(0)
extern U WIN GetModuleFileNameW(Ptr,W*,U);
extern U WIN GetSystemDirectoryW(W*,U);
extern Ptr WIN LoadLibraryExW(const W*,Ptr,U);
extern Ptr WIN GetProcAddress(Ptr,const char*);
extern Ptr WIN GetProcessHeap(void);
extern Ptr WIN HeapAlloc(Ptr,U,Word);
extern int WIN HeapFree(Ptr,U,Ptr);
extern U WIN GetTickCount(void);
extern U WIN GetPrivateProfileIntW(const W*,const W*,int,const W*);
extern Ptr WIN CreateFileW(const W*,U,U,Ptr,U,U,Ptr);
extern int WIN WriteFile(Ptr,const void*,U,U*,Ptr);
extern int WIN CloseHandle(Ptr);
static W errorFile[600],statusFile[600];
static Ptr realModule,compilerModule,ourModule;
static int forGrid;
typedef struct { U words,hash,stage,quality; int proj; U fade; } Signature;
typedef struct { Ptr original,soft,mask,raised,feather; U lamp,car,sky,mainSky,sunFlags,finish,scratchSampler,plant; const Signature*signature; } Binding;
typedef struct Wrap {
 Ptr *vt;
 Ptr inner;
 int refs;
 int type;
 struct Wrap *owner;
 Ptr shader,texture;
 U width,height,format,mode,shaderMode;
 int failed,reported,first;
 Binding slot[256],*bound;
 U maxCube,wideWidth,reach,grassRange,lastQuality,rise;
 U guard,particleFrame,detail,afSeen,depthFX;
 U count,quality,lastStatus,scratch[2048];
 Ptr geometry,depthShader,bright,extract,compose,ping,cloud,spread;
 int glowError,lit;
 Ptr map,mapSurface,ms;
 U samples,msQuality,tagged,mapOK,mapError,restoreLight;
 float oldLight[4];
 Ptr eyeShader,meters[2];
 U eyeIndex,eyeTick,validEye,eyeDraw,eyeError;
 U strength,sunMs,shadeMs,lift,flash,nightScale,bias;
 Ptr illum;
 U illumError,illumDraw,pose,probes;
 float poseTan,fleet[32][16];
 Ptr vs[48],carVS,smoke;
 U colour,nightFrame;
 U numVS,sky,skyTick,skyFrame,smoked,smokeError,glassSeen,polished;
 U skySoft,sunWarmth,power,ao,profile,noDepth;
 U compact,leafChange,leafSeen,foliage;float leafBase[12];
 U edgeFix,edgeBypass,edgeSeen,solarGold,resLevel,fieldStep,requested;
 U clearHud,span,lampTagged,stripError,stripSeen;
 Ptr strip[2],stripPS[3];
 U normalBoost,normalSeen,surfaceLight,glints,textureRelief;
 U lens,rays,glow,sparks,relief,spill,contact,mist,grass,windows;
 U sunOK,hotFrame,grassDraw,sparkDraw,windowSeen,sparkError;
 float sun[4],dayVP[16],dayDir[4],dayBase[8],skyBase[4];
 Ptr skyPS,skyVS,roadVS[2];
 U sunReach;
 U backSamples,idleSince,paintTrim;
 U vectorSeen,matrixSeen,directionSeen,dayChanged,skyChanged,skyDrawn,sunlit,skyError;
 Ptr grassVS[4],grassBound,sparkPS;
 U grassType[4],grassReg;
 U sr,mr;float glass[8],spec[4],metal[4];
 float tanY,invX,invY;
 int disabled,particleSeen,depthError,sawDepth;
} Wrap;
typedef struct { U format,type,usage,pool,samples,quality,width,height; } Desc;
typedef struct { U x,y,width,height; float minZ,maxZ; } View;
typedef struct { float x,y,z,w,u,v; } Vtx;
static U len(const char *s){U n=0;while(s[n])n++;return n;}
static void append(W *buf,U off,const W *p){while(*p)buf[off++]=*p++;buf[off]=0;}
static int gridProcess(void){
 W path[600];U n=GetModuleFileNameW(0,path,550);
 if(n<9||n>=550||path[n-9]!='\\')return 0;
 for(U i=0;i<8;i++)if((path[n-8+i]|32)!=("grid.exe"[i]|32))return 0;
 n=GetModuleFileNameW(ourModule,path,550);
 if(!n||n>=550)return 0;
 while(n&&path[n-1]!='\\')n--;
 if(!n)return 0;
 for(U i=0;i<n;i++)errorFile[i]=statusFile[i]=path[i];
 append(errorFile,n,L"GRIDLight17-compiler.log");
 append(statusFile,n,L"GRIDLight17.log");
 return 1;
}
static void status(const char *msg){
 if(!forGrid)return;
 Ptr f=CreateFileW(statusFile,0x40000000,3,0,2,0x80,0);
 if(f!=(Ptr)-1 && f){U n;WriteFile(f,msg,len(msg),&n,0);CloseHandle(f);}
}
static Ptr systemFile(const W *file){
 W path[600];U n=GetSystemDirectoryW(path,550);
 if(!n||n>=550)return 0;
 append(path,n,file);
 return LoadLibraryExW(path,0,0x800);
}
// Optional chaining into the local x86 dgVoodoo2 runtime. The standard
// renderer always resolves Windows D3D9 unless a previous install selected
// the bridge. No search path changes, process patching or downloaded code.
static int bridgeState;
static Ptr communityRenderer(void){
 W path[600];
 if(!gridProcess())return 0;
 U n=GetModuleFileNameW(ourModule,path,550);
 if(!n||n>=550)return 0;
 while(n&&path[n-1]!='\\')--n;
 if(!n)return 0;
 append(path,n,L"GRID17Bridge.ini");
 if(GetPrivateProfileIntW(L"Community",L"Enabled",0,path)!=1)return 0;
 bridgeState=-1;
 append(path,n,L"GRID17_DG.dll");
 Ptr runtime=LoadLibraryExW(path,0,0x900);
 if(!runtime||runtime==ourModule||!GetProcAddress(runtime,"Direct3DCreate9"))return 0;
 bridgeState=1;
 return runtime;
}
static Ptr d3(const char *name){
 if(!realModule)realModule=communityRenderer();
 if(!realModule)realModule=systemFile(L"\\d3d9.dll");
 if(!realModule||realModule==ourModule)return 0;
 return GetProcAddress(realModule,name);
}
int WIN LightEntry(Ptr h,U why,Ptr reserved){
 (void)reserved;if(why==1)ourModule=h;return 1;
}
typedef int(WIN *Compile)(const void*,Word,const char*,const Ptr,Ptr,const char*,const char*,U,U,Ptr*,Ptr*);
static int traceMode(U mode){return mode==5||mode==7||mode==10||mode==13||mode==14;}
static int shader(Wrap*,int);
#include "pose.h"
#include "depth.h"
static int shader(Wrap *w,int extra){
 if(!compilerModule)compilerModule=systemFile(L"\\d3dcompiler_47.dll");
 Compile compile=compilerModule?(Compile)GetProcAddress(compilerModule,"D3DCompile"):0;
 if(!compile){status("Bypassed. Windows D3DCompiler_47 could not be loaded.");return 0;}
 const char *defines[8]={extra==13?"SKYDAY":extra==12?"LAMPOUT":extra==11?"LAMPSPAN":extra==10?"LAMPSEED":extra==9?"SPARK":extra==7?"METER":extra>=5?"DEPTH":extra==4?"SPREAD":extra==3?"COMPOSE":extra==2?"EXTRACT":extra?"DEPTH":"LIGHT","1",0,0,0,0};
 if(extra==5){defines[2]="ILLUMINATE";defines[3]="1";}
 if(extra==1&&traceMode(w->mode)){defines[2]="TRACE";defines[3]="1";}
 Ptr code=0,errors=0;
 int hr=compile(shaderText,sizeof(shaderText)-1,"GRIDLight",(extra||w->mode==1)?(Ptr)defines:0,0,"main","ps_3_0",0x8000,0,&code,&errors);
 // Retry the two larger passes if a legacy compiler hits its slot limit.
 if((hr<0||!code)&&(extra==3||(extra==1&&traceMode(w->mode)))){
  DROP(errors);DROP(code);
  U k=extra==3?2:4;defines[k]="COMPACT";defines[k+1]="1";
  hr=compile(shaderText,sizeof(shaderText)-1,"GRIDLight",defines,0,"main","ps_3_0",0x8000,0,&code,&errors);
  if(hr>=0&&code)w->compact|=extra==3?1:2;
 }
 if(hr<0||!code){
  const char *msg=errors?(const char*)C0(errors,3):"Bypassed. Shader compile failed.";
  status(msg);
  if(forGrid){
   Ptr f=CreateFileW(errorFile,0x40000000,3,0,2,0x80,0);
   if(f!=(Ptr)-1&&f){
    const char *pass=extra?defines[0]:"GRADE";U n;
    WriteFile(f,pass,len(pass),&n,0);WriteFile(f,"\r\n",2,&n,0);WriteFile(f,msg,len(msg),&n,0);CloseHandle(f);
   }
  }
  DROP(errors);DROP(code);return 0;
 }
 DROP(errors);
 Ptr *dest=extra==13?&w->skyPS:extra>=10?&w->stripPS[extra-10]:extra==9?&w->sparkPS:extra==7?&w->eyeShader:extra==5?&w->illum:extra==4?&w->spread:extra==3?&w->compose:extra==2?&w->extract:extra?&w->depthShader:&w->shader;
 Word result=C2(w->inner,106,C0(code,3),dest);
 DROP(code);
 if(BAD(result)||!*dest){status("Bypassed. Pixel shader creation failed.");return 0;}
 if(!extra)w->shaderMode=w->mode;
 return 1;
}
#include "exposure.h"
static int setLinear(Ptr d,U slot);
#include "streaks.h"
static void freeGlow(Wrap*w);
static void clear(Wrap*w){
 for(U i=0;i<3;i++){DROP(w->stripPS[i]);}
 DROP(w->skyPS);w->skyError=w->skyDrawn=w->sunlit=0;w->edgeSeen=0;w->compact=0;releaseEye(w);DROP(w->sparkPS);w->sparkError=w->windowSeen=w->grassDraw=w->sparkDraw=w->sunOK=0;
 DROP(w->smoke);w->sky=w->smokeError=w->glassSeen=0;w->carVS=0;DROP(w->illum);w->illumDraw=w->illumError=0;releaseMap(w);freeGlow(w);DROP(w->spread);DROP(w->extract);DROP(w->compose);w->lit=w->glowError=0;
 endFrame(w);DROP(w->depthShader);w->depthError=0;w->bound=0;w->particleSeen=w->sawDepth=0;
 DROP(w->texture);DROP(w->shader);w->shaderMode=0;
 w->failed=w->reported=0;w->first=1;w->idleSince=0;
}
static void freeGlow(Wrap*w){
 releaseStrips(w);DROP(w->bright);DROP(w->ping);DROP(w->cloud);
}
static void freeFields(Wrap*w){
 DROP(w->bright);DROP(w->ping);DROP(w->cloud);w->fieldStep=0;
}
static int makeField(Wrap*w,Ptr *target,U format){
 if(*target)return 1;
 Ptr d=w->inner;
 return !BAD(((F8)VT(d,23))(d,(w->width+w->fieldStep-1)/w->fieldStep,(w->height+w->fieldStep-1)/w->fieldStep,1,1,format,0,(Word)target,0))&&*target;
}
static int prepareFields(Wrap*w,U fmt){
 U step=4u>>w->resLevel;
 if(w->requested!=step){freeFields(w);w->requested=step;w->reported=0;}
 if(w->bright&&w->ping&&w->cloud)return 1;
 // Keep a lower allocation if a larger field cannot be made. Don't retry
 // every frame. A device reset permits another attempt.
 for(;step<=4;step*=2){
  w->fieldStep=step;
  if(makeField(w,&w->bright,fmt)&&makeField(w,&w->ping,fmt)&&makeField(w,&w->cloud,fmt))return 1;
  freeFields(w);
 }
 return 0;
}
static int setLinear(Ptr d,U slot){
 static const U states[][2]={{1,3},{2,3},{5,2},{6,2},{7,0},{11,0}};
 for(U i=0;i<6;i++)if(BAD(C3(d,69,slot,states[i][0],states[i][1])))return 0;
 return 1;
}
static int drawBright(Wrap*w,Ptr bb,View*full,float*values){
 Ptr d=w->inner;
 U div=w->fieldStep,x=(w->width+div-1)/div,y=(w->height+div-1)/div;
 View v={0,0,x,y,0,1};
 Vtx t[3]={{-.5f,-.5f,0,1,0,0},{2.f*x-.5f,-.5f,0,1,2,0},{-.5f,2.f*y-.5f,0,1,0,2}};
 Ptr targets[3]={w->bright,w->ping,w->cloud};
 int ok=setLinear(d,1)&&setLinear(d,2)&&setLinear(d,3);
 for(U i=0;i<3&&ok;i++){
  Ptr out=0;
  // Keep the physical radius in screen pixels as resolution changes.
  float offset[8]={i==1?4.f/w->width:0.f,i==2?4.f/w->height:0.f,div==1?1.f:0.f,0,0,0,0,0};
  float extractArgs[8];
  for(U j=0;j<8;j++)extractArgs[j]=values[j];
  extractArgs[2]=div==1?1.f:div==2?.5f:0.f;
  ok=!BAD(C2(targets[i],18,0,&out))&&out&&
     !BAD(C2(d,37,0,out))&&!BAD(C1(d,47,&v))&&
     !BAD(C2(d,65,2,i?targets[i-1]:0))&&
     !BAD(C1(d,107,i?w->spread:w->extract))&&
     !BAD(C3(d,109,0,i?offset:extractArgs,2))&&!BAD(C4(d,83,4,1,t,sizeof(Vtx)));
  DROP(out);
 }
 if(BAD(C2(d,37,0,bb))||BAD(C1(d,47,full)))return -1;
 if(!ok||BAD(C2(d,65,1,w->ping))||BAD(C2(d,65,2,w->bright))||BAD(C2(d,65,3,w->cloud)))return 0;
 return 1;
}
// Reclaim the auxiliary MSAA material surface, smoke and streak scratch
// textures between scenes. Do not release any game resource or change AA.
// Wait through transient missing draws, and leave the color grade active.
static void trimIdle(Wrap *w,U now){
 if(w->geometry||w->pose||w->probes||w->skyFrame||w->nightFrame||w->particleFrame||
    w->matrixSeen||w->smoked||w->tagged||w->lampTagged||w->sunOK){
  w->idleSince=0;return;
 }
 if(!w->idleSince){w->idleSince=now;return;}
 if(now-w->idleSince<525)return;
 if(w->ms||w->mapSurface||w->map)releaseMap(w);
 if(w->strip[0]||w->strip[1])releaseStrips(w);
 DROP(w->smoke);
}
static void grade(Wrap *w){
 Ptr d=w->inner,bb=0,surface=0,state=0,rt[4]={0,0,0,0},depth=0;
 U now=GetTickCount();trimIdle(w,now);
 if(w->first){
  readEye(w);
  w->first=0;
 }
 if(w->skyFrame){w->sky=w->skyFrame;w->skyTick=now;}
 else if(w->nightFrame&&w->sky!=2){w->sky=1;w->skyTick=now;}
 else if(now-w->skyTick>700)w->sky=0;
 if(!w->mode||w->failed)return;
 Desc info;View oldView;
 if(BAD(C4(d,18,0,0,0,&bb))||!bb)return;
 if(BAD(C1(bb,12,&info))||info.width==0||info.height==0)goto done;
 w->backSamples=info.samples;
 if(w->texture&&(info.width!=w->width||info.height!=w->height||info.format!=w->format)){DROP(w->smoke);w->smoked=0;DROP(w->texture);freeGlow(w);releaseMap(w);}
 if(!w->shader&&!shader(w,0)){w->failed=1;goto done;}
 if(!w->texture){
  w->width=info.width;w->height=info.height;w->format=info.format;
  if(BAD(((F8)VT(d,23))(d,w->width,w->height,1,1,info.format,0,(Word)&w->texture,0))||!w->texture){
   status("Bypassed. Cannot allocate a back-buffer-sized texture.");w->failed=1;goto done;
  }
 }
 if(BAD(C2(w->texture,18,0,&surface))||!surface)goto done;
 if(BAD(C5(d,34,bb,0,surface,0,0))){
  status("Bypassed. Back-buffer resolve failed. Check the MSAA setting.");w->failed=1;goto done;
 }
 int use=w->mode>=5&&w->mode!=8&&w->geometry&&!w->depthError;
 w->mapOK=use&&traceMode(w->mode)&&w->tagged&&w->map&&!w->mapError&&
  (!w->ms||!BAD(C5(d,34,w->ms,0,w->mapSurface,0,0)));
 if(use&&!w->depthShader&&!shader(w,1)){use=0;w->depthError=1;}
 int lights=(w->mode==5||w->mode==10||w->mode==11||w->mode>=12);
 w->illumDraw=0;
 if(lights&&use&&!w->illum&&!w->illumError&&!shader(w,5))w->illumError=1;
 w->lit=0;
 if(lights&&!w->glowError){
  if((!w->extract&&!shader(w,2))||(!w->compose&&!shader(w,3))||(!w->spread&&!shader(w,4)))w->glowError=1;
  if(!w->glowError&&!prepareFields(w,info.format)){
   freeGlow(w);w->glowError=1;
  }
 }
 w->eyeDraw=0;
 int adapt=lights&&(use||w->sky||w->pose||w->particleFrame||w->carVS||w->tagged||w->grassDraw||w->sunOK)&&w->strength&&!w->glowError&&!w->eyeError;
 if(adapt&&!prepareEye(w)){releaseEye(w);w->eyeError=1;adapt=0;}
 if(!adapt)w->validEye=0;
 if(BAD(C2(d,59,1,&state))||!state||BAD(C0(state,4)))goto done;
 if(BAD(C1(d,48,&oldView))||BAD(C2(d,38,0,&rt[0]))||!rt[0])goto done;
 for(U i=1;i<4;i++)C2(d,38,i,&rt[i]);
 C1(d,40,&depth);
 if(BAD(C0(d,41)))goto done;
 int ok=0;
 #define SET(call) do { if(BAD(call))goto restore; }while(0)
 SET(C1(d,39,0));
 for(U i=1;i<4;i++)if(rt[i])SET(C2(d,37,i,0));
 SET(C2(d,37,0,bb));
 View target={0,0,w->width,w->height,0,1};
 SET(C1(d,47,&target));
 // Depth, fill, alpha test, culling, blend, fog, stencil, lighting, clipping,
 // multisample mask, color channels, scissor, sRGB write and separate alpha.
 static const U rs[][2]={{7,0},{8,3},{14,0},{15,0},{22,1},{27,0},{28,0},{52,0},{137,0},{152,0},{162,0xffffffff},{168,15},{174,0},{194,0},{206,0}};
 for(U i=0;i<sizeof(rs)/sizeof(rs[0]);i++)SET(C2(d,57,rs[i][0],rs[i][1]));
 static const U sam[][2]={{1,3},{2,3},{5,2},{6,2},{7,0},{11,0}};
 for(U i=0;i<sizeof(sam)/sizeof(sam[0]);i++)SET(C3(d,69,0,sam[i][0],sam[i][1]));
 SET(C1(d,92,0));SET(C1(d,89,0x104));SET(C2(d,102,0,1));
 SET(C2(d,65,0,w->texture));
 // First draw the normal color frame without any scene-depth input.
 float width=(float)w->width,height=(float)w->height;
 float values[8]={1.f/width,1.f/height,.58f,1.f,.46f,.080f,0,0};
 if(w->mode==3){values[2]=.35f;values[3]=.69f;values[4]=.32f;values[5]=.052f;}
 if(w->mode>=4){values[2]=.72f;values[3]=1.115f;values[5]=.095f;}
 if(lights||use){
  // Reuse the existing full-resolution material map. Without it, the
  // per-draw paint correction still works and the screen grade stays stock.
  int masked=lights&&w->paintTrim&&w->sky==2&&w->mapOK&&w->map&&
      !(w->particleFrame&&w->guard&&(w->guard==2||!w->smoked));
  int fog=masked&&w->smoked&&w->smoke;
  if(lights){
   if(BAD(C2(d,65,5,masked?w->map:w->texture))||!setLinear(d,5)||
      BAD(C2(d,65,6,fog?w->smoke:w->texture))||!setLinear(d,6))masked=0;
  }
  float optionSet[4]={lights?(float)w->clearHud:0.f,use?(w->quality==1?1.f:2.f):0.f,
    masked?.01f*w->paintTrim:0.f,fog?1.f:0.f};
  SET(C3(d,109,16,optionSet,1));
 }
 if(lights){
  values[2]=.005f*w->colour;values[3]=1.035f;values[4]=.16f;values[5]=.006f;values[7]=w->sky==1?1.f:0.f;
  resolveDay(w);
  int solar=w->sunOK&&w->sky!=1;
  float power=w->profile==1?1.62f:w->profile==2?.53f:1.f;
  float knobs[20]={solar?w->sun[0]:.5f,solar?w->sun[1]:.5f,solar?w->sun[2]:0.f,w->sky==2?1.f:0.f,
      .01f*w->lens,.01f*w->rays,.01f*w->glow,(w->hotFrame?.01f:.0024f)*w->sparks,
      .01f*w->relief,.01f*w->spill,.01f*w->contact,.01f*w->mist,
      w->sky==1?1.f:0.f,solar?w->sun[3]:0.f,.01f*w->power*power,
      0.f,
      w->surfaceLight*.01f,w->glints*.01f,w->textureRelief*.01f,w->solarGold*.01f};
  SET(C3(d,109,11,knobs,5));
 }
 if(lights&&!w->glowError){
  if(w->sky==2&&w->skySoft&&!w->skyPS&&!w->skyError&&!shader(w,13))w->skyError=1;
  if(w->sparks&&!w->sparkPS&&!w->sparkError&&!shader(w,9))w->sparkError=1;
  if(adapt){
   // Depth only vetoes nearby obstructions. The position is always
   // derived from frame matrices, even if depth is missing.
   SET(C2(d,65,4,use?w->geometry:w->texture));
   SET(C3(d,69,4,5,1));SET(C3(d,69,4,6,1));SET(C3(d,69,4,7,0));
   int metered=drawEye(w,bb,&target,now);
   SET(C2(d,65,4,0));
   if(metered<0)goto restore;
   if(metered)w->eyeDraw=1;
   else {w->eyeError=1;w->validEye=0;}
  }
  if(!w->eyeDraw){
   float neutral[4]={0,0,0,0};
   SET(C3(d,109,9,neutral,1));SET(C2(d,65,7,w->texture));
  }
  int result=drawBright(w,bb,&target,values);
  if(result<0)goto restore;
  if(result&&!BAD(C1(d,107,w->compose))){w->lit=1;values[6]=w->mode==11?.54f:1.f;}
  else w->glowError=1;
 }
 if(!w->lit)SET(C1(d,107,w->shader));
 SET(C3(d,109,0,values,2));
 Vtx tri[3]={{-.5f,-.5f,0,1,0,0},{2*width-.5f,-.5f,0,1,2,0},{-.5f,2*height-.5f,0,1,0,2}};
 SET(C4(d,83,4,1,tri,sizeof(Vtx)));
 ok=1;
 if(use){
  // Color is already present. Draw only the bounded contribution,
  // using the same resolved scene and the game's depth texture.
  SET(C1(d,107,w->depthShader));
  SET(C2(d,65,4,w->geometry));
  static const U zs[][2]={{1,3},{2,3},{5,1},{6,1},{7,0},{11,0}};
  for(U i=0;i<sizeof(zs)/sizeof(zs[0]);i++)SET(C3(d,69,4,zs[i][0],zs[i][1]));
  SET(C2(d,57,168,7)); // RGB only
  SET(C2(d,57,19,5));SET(C2(d,57,20,6));SET(C2(d,57,171,1));SET(C2(d,57,27,1));
  if(traceMode(w->mode)){
   SET(C2(d,65,5,w->mapOK?w->map:w->texture));
   if(!setLinear(d,5))goto restore;
  }
  SET(C2(d,65,6,w->smoked?w->smoke:w->texture));
  if(!setLinear(d,6))goto restore;
  float coverage[4]={w->smoked?1.f:0.f,(float)w->guard,(float)w->particleFrame,(float)(w->depthFX&&!w->noDepth)};
  SET(C3(d,109,7,coverage,1));
  float y=w->tanY?w->tanY:w->pose?w->poseTan:.56f;
  float fx[8]={y*width/height,y,w->quality==1?1.f:0.f,lights?(w->mode==11?0.f:1.f):0.f,
               w->mode==7?0.f:.0047f*w->ao,w->mapOK?(w->mode==10?.52f:1.f):0.f,(float)w->reach,(float)w->reach};
  values[6]=w->invX;values[7]=w->invY;
  SET(C3(d,109,0,values,2));
  SET(C3(d,109,2,fx,2));
  if(w->depthFX&&!w->noDepth)SET(C4(d,83,4,1,tri,sizeof(Vtx)));
  ok=2;
  if(lights&&!BAD(C2(d,57,19,2))&&!BAD(C2(d,57,20,2))){
   if(w->depthFX&&!w->noDepth&&w->illum&&!w->illumError){
    if(!BAD(C1(d,107,w->illum))&&!BAD(C4(d,83,4,1,tri,sizeof(Vtx))))w->illumDraw=1;
    else w->illumError=1;
   }
   int strips=drawStrips(w,bb,&target,tri);
   if(strips<=0){w->stripError=1;w->reported=0;if(strips<0)goto restore;}
  }
 }
restore:
 if(lights){C2(d,65,5,0);C2(d,65,6,0);C2(d,65,1,0);C2(d,65,7,0);C2(d,65,2,0);C2(d,65,3,0);}
 if(use){C2(d,65,6,0);C2(d,65,4,0);if(traceMode(w->mode))C2(d,65,5,0);}
 C2(d,65,0,0);C2(d,37,0,rt[0]);
 for(U i=1;i<4;i++)if(rt[i])C2(d,37,i,rt[i]);
 C1(d,39,depth);C0(state,5);C1(d,47,&oldView);
 C0(d,42);
 if(ok==1&&use){w->depthError=1;w->reported=0;status("Color drawn. Overlay failed. Keeping Vivid Plus.");}
 else if(!ok){status("Bypassed. Direct3D could not draw the grade.");w->failed=1;}
 else reportMode(w,use);
done:
 DROP(surface);DROP(bb);DROP(state);DROP(depth);for(U i=0;i<4;i++)DROP(rt[i]);
}
// Construct normal forwarding interfaces. The runtime's vtables are read-only here.
static Wrap *wrap(int type, Ptr inner, Wrap* owner);
static Word WIN doAddRef(Wrap*w){return __sync_add_and_fetch(&w->refs,1);}
static Word WIN doRelease(Wrap*w){
 int n=__sync_sub_and_fetch(&w->refs,1);
 if(!n){
  if(w->type==1){clear(w);releaseBindings(w);}
  DROP(w->inner);
  if(w->owner)doRelease(w->owner);
  HeapFree(GetProcessHeap(),0,w);
 }
 return n;
}
static Word WIN doQueryInterface(Wrap*w,const U*iid,Ptr*out){
 static const U ids[][4]={{0,0,0xc0,0x46000000},{0x81bdcbca,0x426d64d4,0x01ad8dae,0x5c27f447},
 {0xd0223b96,0x43fdBF7a,0x3ba4bd92,0xebb9820d},{0x794950f2,0x458aadfc,0xa1105e90,0x3b500b0b}};
 if(!out||!iid)return 0x80004003u;
 for(int i=0;i<2;i++){
  const U *id=ids[i?w->type+1:0];
  if(id[0]==iid[0]&&id[1]==iid[1]&&id[2]==iid[2]&&id[3]==iid[3]){*out=w;doAddRef(w);return 0;}
 }
 return C2(w->inner,0,iid,out);
}
static Word WIN doGetDirect3D(Wrap*w,Ptr*out){if(!out)return 0x8876086c;doAddRef(w->owner);*out=w->owner;return 0;}
static Word WIN doGetDevice(Wrap*w,Ptr*out){return doGetDirect3D(w,out);}
// Measure successful game allocations only. Never resize a resource outside
// its caller's viewport, resolve and depth-stencil contract.
static Word WIN doCreateTexture(Wrap*w,Word width,Word height,Word levels,Word usage,Word fmt,Word pool,Word out,Word handle){
 Word hr=((F8)VT(w->inner,23))(w->inner,width,height,levels,usage,fmt,pool,out,handle);
 if(!BAD(hr)&&(usage&1)&&width==4*height&&width>w->wideWidth&&width<10000){w->wideWidth=width;w->reported=0;}
 return hr;
}
static Word WIN doCreateCubeTexture(Wrap*w,Word edge,Word levels,Word usage,Word fmt,Word pool,Word out,Word handle){
 Word hr=((F7)VT(w->inner,25))(w->inner,edge,levels,usage,fmt,pool,out,handle);
 if(!BAD(hr)&&(usage&1)&&edge>w->maxCube&&edge<10000){w->maxCube=edge;w->reported=0;}
 return hr;
}
static Word WIN doReset(Wrap*w,Word settings){w->maxCube=w->wideWidth=0;clear(w);return C1(w->inner,16,settings);}
static Word WIN doPresent(Wrap*w,Word a,Word b,Word c,Word d){
 grade(w);endFrame(w);return C4(w->inner,17,a,b,c,d);
}
static Word WIN doChainPresent(Wrap*w,Word a,Word b,Word c,Word d,Word e){
 grade(w->owner);endFrame(w->owner);return C5(w->inner,3,a,b,c,d,e);
}
static Word WIN doGetSwapChain(Wrap*w,Word ix,Ptr*out){
 Word hr=C2(w->inner,14,ix,out);
 if(!ix&&!BAD(hr)&&out&&*out)*out=wrap(2,*out,w);
 return hr;
}
static Word WIN doCreateDevice(Wrap*w,Word a,Word b,Word c,Word flags,Word cfg,Ptr *out){
 Word hr=((F6)VT(w->inner,16))(w->inner,a,b,c,flags,cfg,(Word)out);
 if(!BAD(hr)&&out&&*out){
  *out=wrap(1,*out,w);status("Device created. Waiting for the first frame.");
 }
 return hr;
}
#include "forward.h"
static Wrap *wrap(int type,Ptr inner,Wrap *owner){
 Wrap *w=HeapAlloc(GetProcessHeap(),8,sizeof(*w));
 if(!w)return (Wrap*)inner;
 w->inner=inner;w->vt=type==0?vtable0:type==1?vtable1:vtable2;
 w->refs=1;w->type=type;w->owner=owner;w->first=1;w->profile=2;
 if(owner)doAddRef(owner);
 return w;
}
Ptr WIN Direct3DCreate9(U sdk){
 typedef Ptr(WIN *Create)(U);
 Create create=(Create)d3("Direct3DCreate9");
 if(!create)return 0;
 Ptr real=create(sdk);
 if(!real||!gridProcess())return real;
 forGrid=1;status("GRID Light loaded. Waiting for a Direct3D 9 device.");
 return wrap(0,real,0);
}
Word WIN Direct3DCreate9Ex(U sdk,Ptr *out){
 typedef Word(WIN *Ex)(U,Ptr*);
 Ex create=(Ex)d3("Direct3DCreate9Ex");
 return create?create(sdk,out):0x8876086a;
}
#define PERF0(name,def) Word WIN name(void){typedef Word(WIN *PF)(void);PF fn=(PF)d3(#name);return fn?fn():def;}
#define PERF2(name) Word WIN name(Word a,Word b){typedef Word(WIN *PF)(Word,Word);PF fn=(PF)d3(#name);return fn?fn(a,b):0;}
PERF0(D3DPERF_EndEvent,(Word)-1)
PERF0(D3DPERF_GetStatus,0)
PERF0(D3DPERF_QueryRepeatFrame,0)
PERF2(D3DPERF_BeginEvent)
PERF2(D3DPERF_SetMarker)
PERF2(D3DPERF_SetRegion)
void WIN D3DPERF_SetOptions(U opt){typedef void(WIN *PF)(U);PF fn=(PF)d3("D3DPERF_SetOptions");if(fn)fn(opt);}
