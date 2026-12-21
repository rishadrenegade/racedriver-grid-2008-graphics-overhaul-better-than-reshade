// Record the native blend factor with a depth-tested duplicate draw.
// The original scene is drawn normally. Use a distinct target, never
// write to the game's depth/stencil buffer, and restore the draw state.
#include "materials.h"
// Local variants for the exact PS 3.0 programs seen in the supplied files.
#include "normals.h"
static U floatBits(float f){union {float f;U bits;} v;v.f=f;return v.bits;}
static Ptr raisedNormals(Wrap*w,U start,U words,U hash){
 U*c=w->scratch;
 for(U j=0;j<sizeof(normalPrograms)/sizeof(*normalPrograms);j++){
  if(hash!=normalPrograms[j].hash||words-start!=normalPrograms[j].words)continue;
  U i=start+normalPrograms[j].at,reg=normalPrograms[j].reg,scalar=normalPrograms[j].scalar;
  if(words+10>2048||i<start+3||i+5>=words||c[i-3]!=0x02000006||c[i-2]!=reg||c[i-1]!=scalar||c[i+3]!=scalar)return 0;
  // Scale reconstructed tangent Z before the existing world transform
  // and normalize. Never alter texture coordinates, input data or coverage.
  for(U k=words;k>i;k--)c[k+9]=c[k-1];
  for(U k=i;k>start;k--)c[k+5]=c[k-1];
  c[start]=0x05000051;c[start+1]=0xa00f00d1;
  c[start+2]=floatBits(normalPrograms[j].factor);c[start+3]=c[start+4]=c[start+5]=0;
  c[i+6]=0x03000005;c[i+7]=reg;c[i+8]=scalar;c[i+9]=0xa00000d1;
  Ptr alt=0;if(BAD(C2(w->inner,106,c,&alt)))alt=0;
  for(U k=start;k<i;k++)c[k]=c[k+6];
  for(U k=i;k<words;k++)c[k]=c[k+10];
  return alt;
 }
 return 0;
}
// G = perceptual roughness, B = how much fine relief to retain.
// The red channel always comes from the game's reflection factor.
static void finishFor(U j,float*r,float*b){
 *r=.44f;*b=.09f;
 if(j==1||j==7||j==8||j==9||j==16||j==19||j==25){*r=.095f;*b=0.f;}
 else if(j==0||(j>=10&&j<=13)){*r=.21f;*b=.035f;}
 else if(j==14||j==27){*r=.18f;*b=.04f;}
 else if(j==15||j==18){*r=.82f;*b=0.f;}
 else if(j==17||j==20){*r=.29f;*b=.02f;}
 else if(j>=31&&j<=38){*r=j>=35?.55f:.68f;*b=j>=35?.64f:.95f;}
 else if(j>=41&&j<=42){*r=.48f;*b=.48f;}
 else if(j==43){*r=.13f;*b=0.f;}
}
static void makeMaskPS(Wrap*w,Ptr ps,U start,U words,U hash){
 for(U j=0;j<sizeof(reflective)/sizeof(*reflective);j++){
  const ReflectSig*r=&reflective[j];
  if(r->size!=words-start||r->hash!=hash)continue;
  U i=start+r->cut,*c=w->scratch;
  if(i+18>=2048||i>=words-1)return;
  float rough,relief;finishFor(j,&rough,&relief);
  // These matched programs use neither c210 nor r31. Build a local
  // register payload, preserving the original color write mask.
  for(U k=i;k>start;k--)c[k+5]=c[k-1];
  c[start]=0x05000051;c[start+1]=0xa00f00d2;c[start+2]=0;
  c[start+3]=floatBits(rough);c[start+4]=floatBits(relief);
  // Use the previously unwritten alpha channel to identify car lamps.
  U lamp=(j==7||j==8||j==4||j==5);
  c[start+5]=lamp?0x3f800000:0;
  i+=6;
  c[i++]=r->scale?0x03000005:0x02000001;
  c[i++]=0x8011001f;c[i++]=r->term;if(r->scale)c[i++]=r->scale;
  c[i++]=0x02000001;c[i++]=0x800e001f;c[i++]=0xa0e400d2;
  c[i++]=0x02000001;c[i++]=r->write|0x80000;c[i++]=0x80e4001f;c[i]=0xffff;
  Ptr alt=0;
  if(BAD(C2(w->inner,106,c,&alt)))alt=0;
  if(alt||j==0||j==9||j==7||j==8||(j>=10&&j<=13)){
   Binding*b=&w->slot[w->count++];b->original=ps;C0(ps,1);b->mask=alt;b->lamp=lamp;b->car=(j==0||(j>=10&&j<=13));b->finish=j==9?4:(j==7||j==8)?2:j==13?3:(j>=10&&j<=12)?1:0;
   b->scratchSampler=(j==6||j==12||j==13)?3:0;
  }
  return;
 }
}
static void releaseMap(Wrap*w){
 DROP(w->ms);DROP(w->mapSurface);DROP(w->map);
 w->tagged=w->mapOK=w->mapError=0;
}
static int initMap(Wrap*w,Desc*desc){
 Ptr d=w->inner;
 if(w->mapError||!desc->width||!desc->height)return 0;
 if(w->map){
  if(w->samples==desc->samples&&w->msQuality==desc->quality)return 1;
  if(w->tagged)return 0;
  releaseMap(w);
 }
 w->samples=desc->samples;w->msQuality=desc->quality;
 if(BAD(((F8)VT(d,23))(d,desc->width,desc->height,1,1,21,0,(Word)&w->map,0))||!w->map||
   BAD(C2(w->map,18,0,&w->mapSurface))||!w->mapSurface)goto fail;
 if(desc->samples&&(BAD(((F8)VT(d,28))(d,desc->width,desc->height,21,desc->samples,desc->quality,0,(Word)&w->ms,0))||!w->ms))goto fail;
 return 1;
fail:
 releaseMap(w);w->mapError=1;return 0;
}
static void recordSurface(Wrap*w,int call,Word*a){
 Ptr d=w->inner,rt=0,other=0,ps=0,z=0;
 Binding*b=w->bound;

 if(!b||!b->mask||w->disabled||w->failed||!w->width||!traceMode(w->mode)||w->mapError||w->depthError)return;
 U state[]={14,23,27,15,28,168,194,59,174}; // stencil write mask is state 59
 U val[9],i=0,zenabled=0;
 U rect[4];View vp;Desc desc;
 if(BAD(C1(d,76,rect)))return;
 if(BAD(C1(d,108,&ps))||ps!=b->original)goto done;
 if(BAD(C2(d,38,0,&rt))||!rt||BAD(C1(rt,12,&desc))||desc.width!=w->width||desc.height!=w->height)goto done;
 if(BAD(C1(d,48,&vp))||vp.x||vp.y||vp.width!=w->width||vp.height!=w->height)goto done;
 for(U k=1;k<4;k++){C2(d,38,k,&other);if(other)goto done;}
 if(BAD(C1(d,40,&z))||!z||BAD(C2(d,58,7,&zenabled))||!zenabled)goto done;
 for(U k=0;k<9;k++)if(BAD(C2(d,58,state[k],val+k)))goto done;
 if(!(val[5]&7)||!initMap(w,&desc))goto done;
 Ptr dst=w->ms?w->ms:w->mapSurface;
 if(BAD(C2(d,37,0,dst)))goto done;
 U next[]={0,val[0]?3:val[1],0,0,0,15,0,0,val[8]};
 if(!w->tagged){
  if(BAD(C2(d,57,174,0)))goto restore;
  Word cleared=((F6)VT(d,43))(d,0,0,1,0,0,0);
  C2(d,57,174,val[8]);
  if(BAD(cleared)){w->mapError=1;goto restore;}
 }
 if(BAD(C1(d,47,&vp))||BAD(C1(d,75,rect)))goto restore;
 for(;i<9;i++)if(next[i]!=val[i]&&BAD(C2(d,57,state[i],next[i])))goto restore;
 if(!BAD(C1(d,107,b->mask))){
  Word hr;
  if(call==82)hr=((F6)VT(d,82))(d,a[0],a[1],a[2],a[3],a[4],a[5]);
  else if(call==81)hr=C3(d,81,a[0],a[1],a[2]);
  else if(call==83)hr=C4(d,83,a[0],a[1],a[2],a[3]);
  else hr=((F8)VT(d,84))(d,a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
  C1(d,107,ps);
  if(!BAD(hr)){w->tagged=1;w->lampTagged|=b->lamp;}
 }
restore:
 while(i){--i;if(next[i]!=val[i])C2(d,57,state[i],val[i]);}
 C2(d,37,0,rt);C1(d,47,&vp);C1(d,75,rect);
done:
 DROP(other);DROP(z);DROP(rt);DROP(ps);
}
