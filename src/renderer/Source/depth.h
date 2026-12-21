// Recognize only the supplied build's depth consumers. Never change the
// game's shader file or the runtime's objects. The alternate particle
// shaders are local to this device and used only for matching draws.
#include "signatures.h"
#include "mask.h"
#include "surface.h"
#include "plants.h"
// Light model slots in matching leaf, billboard, bark and ground-cover PSs.
// Leave the native shadow and coverage values (W) intact.
static void illuminateLeaf(Wrap*w,U kind){
 if(!w->foliage||!litMode(w->mode))return;
 float t=.01f*w->foliage*(w->sky==1?.36f:1.f);
 static const float adjust[3][9]={
  {.095f,.09f,.045f, .19f,.24f,.035f, -.080f,-.036f,.032f},
  {.073f,.055f,.038f, -.032f,-.031f,-.022f, -.104f,-.087f,-.046f},
  {.081f,.071f,.016f, .115f,.16f,.013f, -.082f,-.056f,.016f}
 };
 if(kind<1||kind>3||BAD(C3(w->inner,110,50,w->leafBase,3)))return;
 float c[12];
 for(U i=0;i<12;i++){
  c[i]=w->leafBase[i];
  if(i%4==3)continue;
  if(!(c[i]>=0.f&&c[i]<=8.f))return;
  c[i]*=1.f+t*adjust[kind-1][i-i/4];
 }
 if(dayLight(w))golden(c,.0065f*w->sunWarmth,0);
 if(!BAD(C3(w->inner,109,50,c,3))){w->leafChange=1;w->leafSeen=1;}
}

// Match only the stock volume pass. Its xy axes reach +/-1 at the
// clipping box. Use a rounded fourth-power envelope in local coordinates
// to ease the outer fringe into the unshadowed surface. No prior frames.
static Ptr featherShader(Wrap*w,U start,U words){
 U *c=w->scratch;
 static const U tail[]={0x04000004,0x80270800,0x80000000,0x80550000,0xa0ff0002,
                       0x02000001,0x80280800,0xa0ff0002,0x0000ffff};
 static const U ops[]={
  0x03000005,0x80030003,0x80990001,0x80990001, // r3.xy = r1.yz squared
  0x0400005a,0x80040003,0x80440003,0x80440003,0xa0000003, // dp2add
  0x04000004,0x80140003,0x80aa0003,0xa0550003,0xa0aa0003, // t=sat(1.45-1.50*r)
  0x04000004,0x80080003,0x80aa0003,0xa0000001,0xa0550001, // 3-2*t
  0x03000005,0x80040003,0x80aa0003,0x80aa0003,
  0x03000005,0x80040003,0x80aa0003,0x80ff0003,
  0x03000005,0x80010000,0x80000000,0x80aa0003 // weight *= smoothstep
 };
 U n=sizeof(ops)/sizeof(*ops);
 if(words-start!=164||words+6+n>2048||c[start]!=0x05000051)return 0;
 for(U i=0;i<9;i++)if(c[words-9+i]!=tail[i])return 0;
 for(U i=words;i>words-9;--i)c[i-1+n]=c[i-1];
 for(U i=0;i<n;i++)c[words-9+i]=ops[i];
 for(U i=words+n;i>start;--i)c[i-1+6]=c[i-1];
 c[start]=0x05000051;c[start+1]=0xa00f0003;c[start+2]=c[start+5]=0;
 c[start+3]=floatBits(-1.5f);c[start+4]=floatBits(1.45f);
 Ptr alt=0;
 if(BAD(C2(w->inner,106,c,&alt)))return 0;
 return alt;
}
static void learnShader(Wrap*w,Ptr ps){
 U size=0;
 if(!ps||w->count>=256||BAD(C2(ps,4,0,&size))||size<12||size>8192||(size&3))return;
 for(U j=0;j<w->count;j++)if(w->slot[j].original==ps)return;
 U *code=w->scratch;
 if(BAD(C2(ps,4,code,&size))||size>8192||size<12||code[0]!=0xffff0300u)return;
 U start=1,words=size/4;
 while(start<words&&(code[start]&65535)==65534)start+=1+((code[start]>>16)&32767);
 if(start>=words||code[words-1]!=65535)return;
 U hash=2166136261u;
 for(U i=start;i<words;i++)hash=(hash^code[i])*16777619u;
 for(U j=0;j<sizeof(sigs)/sizeof(*sigs);j++){
  const Signature*s=&sigs[j];
  if(words-start!=s->words||hash!=s->hash)continue;
  Binding*b=&w->slot[w->count++];
  b->signature=s;b->original=ps;C0(ps,1);
  if(j==0)b->feather=featherShader(w,start,words);
  if(s->fade&&start+s->fade<words&&code[start]==0x05000051&&code[start+s->fade]==0x40200000){
   // Widen the existing depth-intersection ramp from 1/2.5 to 1/1.25.
   code[start+s->fade]=0x3fa00000;
   if(BAD(C2(w->inner,106,code,&b->soft)))b->soft=0;
  }
  return;
 }
 for(U j=0;j<sizeof(plants)/sizeof(plants[0]);j++){
  if(plants[j].words==words-start&&plants[j].hash==hash){
   Binding*b=&w->slot[w->count++];b->plant=plants[j].kind;b->original=ps;C0(ps,1);return;
  }
 }
 U sky=identify(words-start,hash);
 if(sky==1||sky==2){
  Binding*b=&w->slot[w->count++];b->original=ps;C0(ps,1);b->sky=sky;b->mainSky=hash==0x31d0a5c8u&&words-start==46;return;
 }
 if(words-start==7&&hash==0x8cc53a99u)return; // Leave the stock HUD flat-colour program alone.
 Ptr raised=raisedNormals(w,start,words,hash);
 U oldCount=w->count;
 makeMaskPS(w,ps,start,words,hash);
 U flags=0;
 for(U j=0;j<sizeof(sunPrograms)/sizeof(*sunPrograms);j++)
  if(hash==sunPrograms[j].hash&&words-start==sunPrograms[j].words){flags=sunPrograms[j].flags;break;}
 if(raised||flags){
  w->slot[oldCount].sunFlags=flags;
  if(oldCount==w->count){w->slot[oldCount].original=ps;C0(ps,1);w->count++;}
  w->slot[oldCount].raised=raised;
 }
}
static Word WIN doCreatePixelShader(Wrap*w,Word src,Ptr *out){
 Word hr=C2(w->inner,106,src,out);
 if(!BAD(hr)&&out)learnShader(w,*out);
 return hr;
}
static Word WIN doSetPixelShader(Wrap*w,Ptr ps){
 Word hr=C1(w->inner,107,ps);
 if(!BAD(hr)){
  w->bound=0;
  if(ps)for(U i=0;i<w->count;i++)if(w->slot[i].original==ps){w->bound=&w->slot[i];break;}
 }
 return hr;
}
static void sampleDepth(Wrap*w,const Signature*s){
 Ptr tex=0;Desc desc;
 if(w->quality>=s->quality||!w->width||BAD(C2(w->inner,64,s->stage,&tex))||!tex)return;
 // IDirect3DTexture9, non-MSAA floating point RT at the expected aspect.
 if(C0(tex,10)!=3||BAD(C2(tex,17,0,&desc))||!(desc.usage&1)||
    (desc.format!=113&&desc.format!=116)||desc.samples||tex==w->texture)goto done;
 U scale=s->quality==1?2:1;
 if(desc.width*scale!=w->width||desc.height*scale!=w->height)goto done;
 DROP(w->geometry);w->geometry=tex;tex=0;w->quality=s->quality;
 w->invX=1.f/desc.width;w->invY=1.f/desc.height;
done:
 DROP(tex);
}
static float positive(float f){return f<0?-f:f;}
static Ptr beforeDraw(Wrap*w,Word prim,Word count){
 Binding*b=w->bound;Ptr current=0;
 if(w->mode<5||w->failed||w->disabled)return 0;
 if(w->carVS)tryPose(w,1);
 if(!b)return 0;
 (void)prim;(void)count;
 if(b->plant){
  if(BAD(C1(w->inner,108,&current))||!current)return 0;
  int same=current==b->original;DROP(current);
  if(!same){w->bound=0;return 0;}
  illuminateLeaf(w,b->plant);return 0;
 }
 if(b->mask||b->sky||b->car||b->finish||b->raised||b->sunFlags){
  int day=b->sunFlags&&litMode(w->mode);
  int normals=b->raised&&w->normalBoost&&litMode(w->mode);
  if(!(day||normals||b->sky||b->car||b->finish)||BAD(C1(w->inner,108,&current))||!current)return 0;
  int same=current==b->original;DROP(current);
  if(!same){w->bound=0;return 0;}
  if(b->sky){
   if(fullView(w)&&w->skyFrame!=1){
    w->skyFrame=b->sky;
    if(b->sky==2)return drawSky(w,b);
   }
   return 0;
  }
  if(day)daySurface(w,b);
  if(b->car)tryPose(w,0);
  polish(w,b->finish);
  if(normals&&!BAD(C1(w->inner,107,b->raised))){w->normalSeen=1;return b->original;}
  return 0;
 }
 const Signature*s=b->signature;
 // Restrict the hot-core sprite program to the known two-input unlit
 // program when GRID has actually selected additive blending.
 if(s==sigs+20&&w->sparkPS&&w->sparks&&litMode(w->mode)){
  U blend=0,dst=0;
  if(!BAD(C2(w->inner,58,27,&blend))&&blend&&!BAD(C2(w->inner,58,20,&dst))&&dst==2){
   if(!BAD(C1(w->inner,108,&current))&&current){
    int exact=current==b->original;DROP(current);current=0;
    if(exact&&!BAD(C1(w->inner,107,w->sparkPS))){w->sparkDraw=w->hotFrame=1;return b->original;}
   }
  }
 }
 int feather=s==sigs&&b->feather&&w->edgeFix&&!w->edgeBypass&&litMode(w->mode);
 int particle=b->soft&&(w->mode==5||w->mode==8||w->mode==10||w->mode==11||w->mode>=12);
 int lamp=s==sigs+4||s==sigs+5||s==sigs+6;
 int proj=s->proj>=0&&!w->tanY;
 if(!lamp&&!particle&&!feather&&((w->quality>=s->quality&&!proj)||w->mode==8))return 0;
 if(BAD(C1(w->inner,108,&current))||!current)return 0;
 int match=current==b->original;DROP(current);
 if(!match){w->bound=0;return 0;}
 if(lamp)w->nightFrame=1;
 if(w->mode!=8)sampleDepth(w,s);
 if(proj){
  float t[4]={0};
  if(!BAD(C3(w->inner,110,s->proj,t,1))){
   float x=positive(t[0]),y=positive(t[1]);
   if(y>.23f&&y<1.35f&&w->height&&positive(x/y-(float)w->width/w->height)<.065f)w->tanY=y;
  }
 }
 if(feather&&!BAD(C1(w->inner,107,b->feather))){
  if(!w->edgeSeen)w->reported=0;
  w->edgeSeen=1;return b->original;
 }
 if(particle&&!BAD(C1(w->inner,107,b->soft))){w->particleSeen=1;return b->original;}
 return 0;
}
static Word afterDraw(Wrap*w,Ptr restore,Word hr){
 endDay(w);
 if(w->leafChange){C3(w->inner,109,50,w->leafBase,3);w->leafChange=0;}
 if(w->polished)unpolish(w);
 if(restore)C1(w->inner,107,restore);
 return hr;
}
static void recordDrawPass(Wrap*w,int call,Word*a){
 Binding*b=w->bound;
 if(b->mask)recordSurface(w,call,a);
 else if(b->signature&&b->signature>=sigs+9){w->particleFrame=1;if(w->guard==1)smokeDraw(w,call,a);}
}
static Word WIN doDrawPrimitive(Wrap*w,Word a,Word b,Word c){
 Ptr old=beforeDraw(w,a,c);SurfaceState ss={0};beginSurface(w,&ss);Word result=afterDraw(w,old,C3(w->inner,81,a,b,c));
 if(!BAD(result)&&w->bound){Word argv[]={a,b,c};recordDrawPass(w,81,argv);}
 endSurface(w,&ss);
 return result;
}
static Word WIN doDrawIndexedPrimitive(Wrap*w,Word a,Word b,Word c,Word d,Word e,Word f){
 Ptr old=beforeDraw(w,a,f);SurfaceState ss={0};beginSurface(w,&ss);Word result=afterDraw(w,old,((F6)VT(w->inner,82))(w->inner,a,b,c,d,e,f));
 if(!BAD(result)&&w->bound){Word argv[]={a,b,c,d,e,f};recordDrawPass(w,82,argv);}
 endSurface(w,&ss);
 return result;
}
static Word WIN doDrawPrimitiveUP(Wrap*w,Word a,Word b,Word c,Word d){
 Ptr old=beforeDraw(w,a,b);SurfaceState ss={0};beginSurface(w,&ss);Word result=afterDraw(w,old,C4(w->inner,83,a,b,c,d));
 if(!BAD(result)&&w->bound){Word argv[]={a,b,c,d};recordDrawPass(w,83,argv);}
 endSurface(w,&ss);
 return result;
}
static Word WIN doDrawIndexedPrimitiveUP(Wrap*w,Word a,Word b,Word c,Word d,Word e,Word f,Word g,Word h){
 Ptr old=beforeDraw(w,a,d);SurfaceState ss={0};beginSurface(w,&ss);Word result=afterDraw(w,old,((F8)VT(w->inner,84))(w->inner,a,b,c,d,e,f,g,h));
 if(!BAD(result)&&w->bound){Word argv[]={a,b,c,d,e,f,g,h};recordDrawPass(w,84,argv);}
 endSurface(w,&ss);
 return result;
}
static void endFrame(Wrap*w){
 w->vectorSeen=w->matrixSeen=w->directionSeen=w->sunlit=w->skyDrawn=0;
 w->lampTagged=0;w->sunOK=w->hotFrame=0;w->particleFrame=w->nightFrame=w->skyFrame=w->smoked=w->pose=w->probes=w->tagged=0;w->mapOK=0;DROP(w->geometry);w->quality=0;w->tanY=0;
}
static void releaseBindings(Wrap*w){
 DROP(w->skyVS);DROP(w->roadVS[0]);DROP(w->roadVS[1]);
 w->grassBound=0;
 for(int i=0;i<4;i++){DROP(w->grassVS[i]);w->grassType[i]=0;}
 for(U i=0;i<w->count;i++){DROP(w->slot[i].feather);DROP(w->slot[i].mask);DROP(w->slot[i].soft);DROP(w->slot[i].original);DROP(w->slot[i].raised);w->slot[i]=(Binding){0};}
 for(U i=0;i<w->numVS;i++){DROP(w->vs[i]);}
 w->numVS=0;w->carVS=0;w->count=0;w->bound=0;
}
static void digits(char*s,U v){
 s[0]='0'+(v/10)%10;s[1]='0'+v%10;
}
// Report the nearest tracked vehicle in front of the camera, in decimetres.
static void triplet(char*s,float a){
 s[0]=a<0?'-':'+';
 U n=(U)(mag(a)*10.f+.5f);
 if(n>999)n=999;
 s[1]='0'+n/100;digits(s+2,n);
}
static void reportMode(Wrap*w,int use){
 if(w->mode<5){
  if(w->reported!=1)status(w->mode==1?"Active. Light.":w->mode==3?"Active. Natural.":w->mode==4?"Active. Vivid Plus.":"Active. Vivid.");
  w->reported=1;return;
 }
 if(use)w->sawDepth=1;
 int state=10+use+2*w->smoked+4*w->depthError+8*w->glassSeen+16*w->lit+32*w->glowError+128*w->mapOK+256*w->illumDraw+512*w->pose+32768*w->illumError+65536*w->sky+16777216*w->eyeDraw+33554432*w->eyeError;
 state+=(w->sunOK&&w->sun[1]<=0)*1073741824;
 state+=w->skyDrawn*2097152+w->sunlit*4194304+w->vectorSeen*8388608;
 state+=w->leafSeen*524288+w->normalSeen*16384+w->grassDraw*1024+w->sparkDraw*2048+w->windowSeen*4096+w->sunOK*8192;
 if(w->reported==state&&w->quality==w->lastQuality)return;
 w->lastQuality=w->quality;
 U now=GetTickCount();
 if(w->reported>2&&now-w->lastStatus<1500)return;
 w->lastStatus=now;w->reported=state;
 char counts[]=" Cars 00. Backbuffer MS type 00.";
 digits(counts+6,w->pose);digits(counts+sizeof(counts)-4,w->backSamples);
 char nearest[]=" Near XYZ dm +000 +000 +000 F x10 +000 +000 +000.";
 float best=1e6;int found=0;
 for(U i=0;i<w->pose;i++){
  float*f=w->fleet[i];float q=scalar3(f+12,f+12);
  if(f[14]<=0||q>=best)continue;
  best=q;found=1;
  for(U j=0;j<3;j++){
   triplet(nearest+13+5*j,f[12+j]);
   triplet(nearest+34+5*j,f[4+j]);
  }
 }
 char stats[]=" Frame 0000x0000. SSR limit 0000. Max RT cube 0000. Max 4x1 RT width 0000.";
 U sizes[5]={w->width,w->height,w->reach,w->maxCube,w->wideWidth};
 U offsets[5]={7,12,28,46,69};
 for(U k=0;k<5;k++)for(int j=3;j>=0;j--){stats[offsets[k]+j]+=sizes[k]%10;sizes[k]/=10;}
 const char*line[]={"GRID 22 LOCKED ",stats,w->quality==1?" Half depth source. ":w->quality>1?" Native depth source. ":" No matched depth. ",bridgeState==1?"DX9 bridge loaded. ":bridgeState==-1?"Bridge failed. Windows D3D9. ":"Windows D3D9. ","HUD stock. ",
 !w->span?"Lamp streaks off. ":w->stripError?"Lamp streak error. ":w->stripSeen?"Native lamp streak pass. ":"Lamp streak pending. ",!w->edgeFix||w->edgeBypass?"Stock contact. ":w->edgeSeen?"Contact fade. ":"Contact pending. ",
 w->fieldStep==1?"Native glare. ":w->fieldStep==2?"Half glare. ":"Quarter glare. ",w->sky==1?"Night.":w->sky==2?"Day sky.":"No sky ID.",
 " Game headlights only.",w->paintTrim?" Day paint trim on.":" Original paint.",counts,
 w->depthError?" Depth shader unavailable.":use?" Depth active.":" No depth.",
 w->illumError?" GI shader failed.":w->depthFX&&w->illumDraw&&w->mode!=11?" SSGI drawn.":"",
 (!w->depthFX||w->noDepth)?" Depth overlays off.":w->mapOK&&use?" Material SSR active.":" SSR idle.",
 w->compact&1?" Compact lens.":"",w->compact&2?" Compact SSR.":"",w->afSeen?" AF bound.":"",w->normalSeen?" Normal relief.":"",w->leafSeen?" Foliage lit.":"",
 w->guard==2?" Strict guard.":!w->guard?" Guard off.":w->smoked?" Smoke mask drawn.":w->smokeError?" Smoke mask failed.":" No smoke mask.",
 w->glassSeen?" Lamp glass.":"",w->windowSeen?" Windows.":"",
 w->grassDraw?" Grass seen.":"",w->sparkDraw?" Additive pass seen.":"",
 w->sky==1?" Sun off.":w->sunOK?(w->sun[1]<=0?" Sun above.":" Sun in frame."):w->vectorSeen?" Sun clipped.":" No sun vector.",
 w->sunlit?" Warm direct.":"",w->skyDrawn?" Sky filtered.":w->skyError?" Sky shader failed.":"",
 w->profile==1?" Max.":w->profile==2?" Soft.":" Strong.",w->ao?" AO enabled.":" AO off.",
 w->lit?" Glare on.":w->glowError?" Glare failed.":"",w->eyeError?" Meter unavailable.":w->eyeDraw?" Adaptation active.":" Adaptation off.",found?nearest:""};
 char text[1024];U n=0;
 for(U i=0;i<sizeof(line)/sizeof(line[0]);i++)for(U j=0;line[i][j]&&n<1023;j++)text[n++]=line[i][j];
 text[n]=0;status(text);
}
