// Preserve the stock material shader. Change only the parameters used
// in a matched car draw and put the exact original register values back.
static void polish(Wrap*w,U kind){
 if(!litMode(w->mode)||!kind)return;
 float p[4];Ptr d=w->inner;
 // SpecularValues.y and MetallicSpecularValues.y belong to
 // different registers on the glow paint variant. Keep exponent,
 // glass, emission intensity and all nighttime draws at v21 settings.
 float trim=((kind==1||kind==3)&&dayLight(w))?.01f*w->paintTrim:0.f;
 // The glow permutation has a distinct constant layout.
 w->sr=kind==3?26:23;w->mr=kind==3?27:26;
 if(kind!=2&&kind!=4&&!BAD(C3(d,110,18,w->glass,1))){
  for(int i=0;i<4;i++)p[i]=w->glass[i];
  if(p[0]>=0&&p[0]<.5f&&p[1]>.5f&&p[1]<=1&&p[2]>=1&&p[2]<=10){
   p[0]=.72f*p[0]+.28f*.18f;p[1]=.58f*p[1]+.42f*.83f;p[2]=.56f*p[2]+.44f*4.85f;
   if(!BAD(C3(d,109,18,p,1)))w->polished|=8;
  }
 }
 if((kind==2||kind==4)&&!w->windows)return;
 if(kind==2||kind==4){
  if(!BAD(C3(d,110,17,w->glass,2))){
   float g[8];for(int i=0;i<8;i++)g[i]=w->glass[i];
   // c17 is the environment tint. c18.yz are the two Fresnel endpoints.
   // Preserve alpha, dust and any unusual or non-normalized material.
   // The supplied lamp lenses can have a black EnvironmentColour. Scale
   // alone leaves the result at zero. Give low values a neutral floor.
   float base=kind==4?.17f:.235f;
   for(int j=0;j<3;j++)if(g[j]>=0&&g[j]<6){
    float x=g[j];
    float amt=x<base?(base-x)/base:0.f;
    float above=x>.70f?x-.70f:0.f;
    float soft=x-above+above/(1.f+above*3.4f);
    g[j]=soft*(kind==4?.93f:.985f)+base*amt*amt;
   }
   if(g[5]>=0&&g[5]<=1&&g[6]>=0&&g[6]<=1){
    int inv=g[5]>g[6];float floor=kind==4?.115f:.14f,top=kind==4?.64f:.76f;
    g[5]=.48f*g[5]+.52f*(inv?top:floor);
    g[6]=.48f*g[6]+.52f*(inv?floor:top);
   }
   if(!BAD(C3(d,109,17,g,2))){w->polished|=1;if(kind==4)w->windowSeen=1;else w->glassSeen=1;}
  }
 }
 if(!BAD(C3(d,110,w->sr,w->spec,1))){
  for(int i=0;i<4;i++)p[i]=w->spec[i];
  if(p[0]>1&&p[0]<500)p[0]*=kind==2?1.36f:kind==4?1.23f:1.06f;
  if(p[1]>0&&p[1]<128)p[1]*=kind==2?1.13f:kind==4?.83f:.94f*(1.f-trim);
  if(!BAD(C3(d,109,w->sr,p,1)))w->polished|=2;
 }
 if(kind!=2&&kind!=4&&!BAD(C3(d,110,w->mr,w->metal,1))){
  for(int i=0;i<4;i++)p[i]=w->metal[i];
  if(p[0]>0&&p[0]<=32)p[0]=.65f*p[0]+.35f*14.f;
  if(p[1]>0&&p[1]<32)p[1]*=1.16f*(1.f-.60f*trim);
  if(!BAD(C3(d,109,w->mr,p,1)))w->polished|=4;
 }
}
static void unpolish(Wrap*w){
 if(w->polished&1)C3(w->inner,109,17,w->glass,2);
 if(w->polished&2)C3(w->inner,109,w->sr,w->spec,1);
 if(w->polished&4)C3(w->inner,109,w->mr,w->metal,1);
 if(w->polished&8)C3(w->inner,109,18,w->glass,1);
 w->polished=0;
}
// Replay particle draws into a native alpha texture. GRID's smoke pixels
// already carry the intersection fade against the particle depth input.
static void smokeDraw(Wrap*w,int call,Word*a){
 Ptr d=w->inner,rt[4]={0},ds=0,out=0,ps=0;
 View vp;U rect[4];
 U rw=w->width,rh=w->height;
 if(w->smokeError||!rw||!rh||w->mode<5||w->mode==8||w->disabled||w->failed)return;
 U states[]={7,14,15,19,20,27,52,168,171,174,194,206};
 U desired[]={0,0,0,2,6,1,0,8,1,0,0,0},prev[12],i=0;
 if(BAD(C1(d,48,&vp))||vp.x||vp.y||!vp.width||!vp.height||
  (vp.width!=w->width&&vp.width*2!=w->width&&vp.width*4!=w->width)||(vp.height!=w->height&&vp.height*2!=w->height&&vp.height*4!=w->height))return;
 if(BAD(C1(d,108,&ps))||ps!=w->bound->original)goto done;
 if(BAD(C1(d,76,rect))||BAD(C2(d,38,0,&rt[0]))||!rt[0])goto done;
 for(U k=1;k<4;k++)C2(d,38,k,rt+k);
 C1(d,40,&ds);
 for(U k=0;k<12;k++)if(BAD(C2(d,58,states[k],prev+k)))goto done;
 if(!w->smoke&&(BAD(((F8)VT(d,23))(d,rw,rh,1,1,21,0,(Word)&w->smoke,0))||!w->smoke)){w->smokeError=1;goto done;}
 if(BAD(C2(w->smoke,18,0,&out))||!out)goto done;
 View sm={0,0,rw,rh,0,1};
 if(BAD(C1(d,39,0)))goto done;
 for(U k=1;k<4;k++)if(rt[k]&&BAD(C2(d,37,k,0)))goto restore;
 if(BAD(C2(d,37,0,out))||BAD(C1(d,47,&sm)))goto restore;
 for(;i<12;i++)if(prev[i]!=desired[i]&&BAD(C2(d,57,states[i],desired[i])))goto restore;
 if(!w->smoked&&BAD(((F6)VT(d,43))(d,0,0,1,0,0,0)))goto restore;
 if(w->bound->soft&&w->mode!=6&&w->mode!=7)C1(d,107,w->bound->soft);
 Word hr;
 if(call==82)hr=((F6)VT(d,82))(d,a[0],a[1],a[2],a[3],a[4],a[5]);
 else if(call==81)hr=C3(d,81,a[0],a[1],a[2]);
 else if(call==83)hr=C4(d,83,a[0],a[1],a[2],a[3]);
 else hr=((F8)VT(d,84))(d,a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
 C1(d,107,ps);
 if(!BAD(hr))w->smoked=1;
restore:
 while(i){--i;if(prev[i]!=desired[i])C2(d,57,states[i],prev[i]);}
 C2(d,37,0,rt[0]);
 for(U k=1;k<4;k++)if(rt[k])C2(d,37,k,rt[k]);
 C1(d,39,ds);C1(d,47,&vp);C1(d,75,rect);
done:
 for(U k=0;k<4;k++){DROP(rt[k]);}
 DROP(out);DROP(ds);DROP(ps);
}
