static float mag(float v){return v<0?-v:v;}
static float scalar3(float*a,float*b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static float invNorm(float q){
 // bounded Newton iteration, used only for validated projection rows
 float x=q<1?1.f:q<4?.5f:q<16?.25f:.125f;
 for(int i=0;i<6;i++)x=x*(1.5f-.5f*q*x*x);
 return x;
}
#include "signals.h"
#include "dayIDs.h"
static int litMode(U mode){return mode==5||mode==10||mode==11||mode==12||mode==13||mode==14;}
#include "day.h"
static U identify(U words,U hash){
 for(U i=0;i<sizeof(signals)/sizeof(signals[0]);i++)
  if(signals[i].words==words&&signals[i].hash==hash)return signals[i].kind;
 return 0;
}
typedef struct {U min,aniso,bias,filtered,mip,stage;} FilterState;
typedef struct {FilterState f[2];U cover;float side[4],fade[4];} SurfaceState;
static void filterMap(Wrap*w,FilterState*s,U stage,int body){
 Ptr d=w->inner;s->stage=stage;
 if(BAD(C3(d,68,stage,6,&s->min))||(s->min!=2&&s->min!=3)||
    BAD(C3(d,68,stage,7,&s->mip))||!s->mip||BAD(C3(d,68,stage,10,&s->aniso))||
    BAD(C3(d,68,stage,8,&s->bias)))return;
 s->filtered=1;
 if(!BAD(C3(d,69,stage,10,16))&&!BAD(C3(d,69,stage,6,3))){
  union{U u;float f;}b;b.u=s->bias;
  if(body&&b.f>=0.f&&b.f<=1.f){b.f=stage?-.25f:-.125f;C3(d,69,stage,8,b.u);}
  if(s->mip==1)C3(d,69,stage,7,2);
  w->afSeen=1;
 }
}
static void beginSurface(Wrap*w,SurfaceState*s){
 Ptr d=w->inner,cur=0;
 if(!litMode(w->mode)||w->disabled||w->failed)return;
 // Keep grass depth and colour draws aligned. Only the lateral billboard
 // vector is widened. No writes to grass.grs or any vertex buffer.
 if(w->grassBound&&w->grass>100&&!BAD(C1(d,93,&cur))&&cur){
  if(cur==w->grassBound&&!BAD(C3(d,95,16,s->side,1))){
   float len=scalar3(s->side,s->side);
   if(len>.00001f&&len<64.f){
    float v[4]={0,0,0,s->side[3]};
    for(int j=0;j<3;j++)v[j]=s->side[j]*(.01f*w->grass);
    if(!BAD(C3(d,94,16,v,1))){s->cover=1;w->grassDraw=1;}
   }
   U r=w->grassReg;
   if(!BAD(C3(d,95,r,s->fade,1))){
    float *f=s->fade;
    if(f[0]>1.f&&f[1]>f[0]&&f[1]<1000.f&&mag(f[1]-f[0]-f[2])<.1f){
     float scale=w->grassRange?.01f*w->grassRange:2.60f;
     float v[4]={f[0]*scale,f[1]*scale,f[2]*scale,f[3]};
     if(!BAD(C3(d,94,r,v,1)))s->cover|=2;
    }
   }
  }
  DROP(cur);cur=0;
 }
 Binding*b=w->bound;
 if(!w->detail||!b||(!b->mask&&!b->plant&&!b->sky))return;
 filterMap(w,s->f,0,b->car);
 if(b->scratchSampler)filterMap(w,s->f+1,b->scratchSampler,1);
}
static void endSurface(Wrap*w,SurfaceState*s){
 Ptr d=w->inner;
 if(s->cover&1)C3(d,94,16,s->side,1);
 if(s->cover&2)C3(d,94,w->grassReg,s->fade,1);

 for(int i=1;i>=0;i--){
  FilterState*t=s->f+i;U st=t->stage;if(!t->filtered)continue;
  C3(d,69,st,8,t->bias);C3(d,69,st,7,t->mip);C3(d,69,st,6,t->min);C3(d,69,st,10,t->aniso);
 }
}
static Word WIN doCreateVertexShader(Wrap*w,Word code,Ptr*out){
 Word result=C2(w->inner,91,code,out);
 if(BAD(result)||!out||!*out||w->numVS>=48)return result;
 U bytes=0,*v=w->scratch;
 if(BAD(C2(*out,4,0,&bytes))||bytes>8192||bytes<12||(bytes&3))return result;
 if(BAD(C2(*out,4,v,&bytes))||v[0]!=0xfffe0300||bytes>8192)return result;
 U j=1,h=2166136261u;
 while(j<bytes/4&&(v[j]&65535)==65534)j+=1+((v[j]>>16)&32767);
 if(j>=bytes/4)return result;
 for(U i=j;i<bytes/4;i++)h=(h^v[i])*16777619u;
 U size=bytes/4-j;
 // Two verified road families use c8..11 for the same world-to-clip matrix.
 int road=size==102&&h==0x2fd8e94du?0:size==84&&h==0xbf443302u?1:-1;
 if(road>=0&&!w->roadVS[road]){C0(*out,1);w->roadVS[road]=*out;}
 if(size==SKY_VS_WORDS&&h==SKY_VS_HASH&&!w->skyVS){C0(*out,1);w->skyVS=*out;}
 if((size==206&&h==0xdc20d2c0u)||(size==301&&h==0x0ebb203eu)){
  for(int k=0;k<4;k++){
   if(w->grassVS[k]==*out)break;
   if(!w->grassVS[k]){C0(*out,1);w->grassVS[k]=*out;w->grassType[k]=size==206?19:21;break;}
  }
 }
 if(identify(bytes/4-j,h)==3){C0(*out,1);w->vs[w->numVS++]=*out;}
 return result;
}
static Word WIN doSetVertexShader(Wrap*w,Ptr vs){
 Word result=C1(w->inner,92,vs);
 if(!BAD(result)){
  w->grassBound=0;
  for(int i=0;vs&&i<4;i++)if(w->grassVS[i]==vs){w->grassBound=vs;w->grassReg=w->grassType[i];break;}
  w->carVS=0;
  for(U i=0;i<w->numVS;i++)if(vs==w->vs[i]){w->carVS=vs;break;}
 }
 return result;
}
// Car velocity passes provide the rigid inverse vehicle transform in c0..3.
// The paint palette is a secondary source. No camera-derived lamp is used.
static void tryPose(Wrap*w,int motion){
 if(!w->width||!w->height||w->disabled||w->failed||!litMode(w->mode) )return;
 float vp[16]={0},m[16]={0};View viewport;
 if(BAD(C1(w->inner,48,&viewport))||viewport.x||viewport.y||viewport.width!=w->width||viewport.height!=w->height)return;
 if(motion){
  Ptr current=0;
  if(BAD(C1(w->inner,93,&current))||!current)return;
  int correct=current==w->carVS;DROP(current);if(!correct)return;
 }
 if(BAD(C3(w->inner,95,motion?4:0,vp,4))||BAD(C3(w->inner,95,motion?0:12,m,motion?4:3)))return;
 float X[]={vp[0],vp[4],vp[8]},Y[]={vp[1],vp[5],vp[9]},Z[]={vp[3],vp[7],vp[11]};
 float xx=scalar3(X,X),yy=scalar3(Y,Y),zz=scalar3(Z,Z);
 if(!(zz>.97f&&zz<1.03f&&yy>.50f&&yy<28.f&&xx>.12f&&xx<18.f))return;
 float tx=invNorm(xx),ty=invNorm(yy);
 if(mag(tx/ty-(float)w->width/w->height)>.06f||mag(scalar3(X,Z))>.04f||mag(scalar3(Y,Z))>.04f)return;
 // The validated car velocity pass also carries a current view, including
 // camera modes that omit the body or main sky from the color pass.
 if(!w->matrixSeen&&(motion||(w->bound&&w->bound->car))){
  for(int k=0;k<16;k++)w->dayVP[k]=vp[k];
  w->matrixSeen=1;
 }
 // Matched full-size paint draws use c22 for the world-space sunlight.
 // Orient it toward the sky, then project the direction with w=0.
 if(!motion&&!w->vectorSeen&&w->bound&&w->bound->finish&&w->bound->car){
  float L[4];
  if(!BAD(C3(w->inner,110,22,L,1))&&validSun(L)){
   locateSun(w,X,Y,Z,L);
   if(!w->directionSeen){
    for(U i=0;i<4;i++)w->dayDir[i]=L[i];
    w->directionSeen=1;
   }
  }
 }
 float t[]={m[3],m[7],m[11]},f[]={m[2],m[6],m[10]},u[]={m[1],m[5],m[9]};
 if(motion){
  if(!(mag(m[15]-1)<.02f&&mag(m[3])+mag(m[7])+mag(m[11])<.02f))return;
  for(int i=0;i<3;i++)t[i]=-scalar3(m+i*4,m+12);
 }
 float x=(scalar3(X,t)+vp[12])*tx,y=(scalar3(Y,t)+vp[13])*ty,z=scalar3(Z,t)+vp[15];
 float fx=scalar3(X,f)*tx,fy=scalar3(Y,f)*ty,fz=scalar3(Z,f);
 float ux=scalar3(X,u)*tx,uy=scalar3(Y,u)*ty,uz=scalar3(Z,u);
 if(!(z>-52&&z<124&&mag(x)<140&&mag(y)<65&&mag(scalar3(f,f)-1)<.09f&&
   mag(scalar3(u,u)-1)<.09f&&mag(scalar3(u,f))<.055f&&uy>.30f))return;
 // Group repeated parts by the vehicle origin. Prefer the rigid transform.
 U k=0;
 for(;k<w->pose;k++){
  float*a=w->fleet[k];
  float dx=x-a[12],dy=y-a[13],dz=z-a[14];
  if(dx*dx+dy*dy+dz*dz<2.4f){
   if(a[15]>=motion)return;
   break;
  }
 }
 if(k==32)return;
 if(k==w->pose)w->pose++;
 w->poseTan=ty;
 float*v=w->fleet[k];
 v[0]=x+2.05f*fx+.57f*ux;v[1]=y+2.05f*fy+.57f*uy;v[2]=z+2.05f*fz+.57f*uz;
 v[4]=fx;v[5]=fy;v[6]=fz;
 v[8]=uy*fz-uz*fy;v[9]=uz*fx-ux*fz;v[10]=ux*fy-uy*fx;
 v[12]=x;v[13]=y;v[14]=z;v[15]=motion;
}
