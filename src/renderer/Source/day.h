// Focus 20. The centre can be above the windscreen. Use its projected
// azimuth and attenuate over a bounded upper angular range. No sky search.
static int fullView(Wrap*w){
 View v;
 return w->width&&w->height&&!BAD(C1(w->inner,48,&v))&&!v.x&&!v.y&&v.width==w->width&&v.height==w->height;
}
static int validSun(float*l){
 float ll=scalar3(l,l);
 return ll>.8f&&ll<1.2f&&mag(l[1])>.025f;
}
static void locateSun(Wrap*w,float*X,float*Y,float*Z,float*L){
 float sign=L[1]<0.f?-1.f:1.f,z=scalar3(Z,L)*sign;
 w->vectorSeen=1;w->sunOK=0;w->sun[3]=0;
 if(!(z>.1f))return;
 float u=.5f+.5f*scalar3(X,L)*sign/z,v=.5f-.5f*scalar3(Y,L)*sign/z;
 if(!(u>0.f&&u<1.f&&v<1.f))return;
 // Projected source remains outside the image when above the lens.
 // The height limit is measured in view heights past the upper edge.
 if(w->sunReach&&v<.065f){
  float t=1.f+v/(.0225f*w->sunReach);
  if(t>1.f)t=1.f;
  if(t>0.f)w->sun[3]=t*t*(3.f-2.f*t);
 }
 if(v>0.f||w->sun[3]>0.f){
  w->sun[0]=u;w->sun[1]=v;w->sun[2]=1;w->sunOK=1;
 }
}
// The daytime sky VS stores viewProjection in c8..11. Combine it with
// the track's c22 even in cockpit views without exterior paint draws.
static void captureVP(Wrap*w,int road){
 Ptr vs=0,d=w->inner;
 if(w->matrixSeen||BAD(C1(d,93,&vs))||!vs)return;
 int right=road?(vs==w->roadVS[0]||vs==w->roadVS[1]):vs==w->skyVS;
 DROP(vs);
 if(!right||BAD(C3(d,95,8,w->dayVP,4)))return;
 float *m=w->dayVP;
 float X[]={m[0],m[4],m[8]},Y[]={m[1],m[5],m[9]},Z[]={m[3],m[7],m[11]};
 float x=scalar3(X,X),y=scalar3(Y,Y),z=scalar3(Z,Z);
 if(!(z>.97f&&z<1.03f&&y>.50f&&y<28.f&&x>.12f&&x<18.f))return;
 if(!(mag(invNorm(x)/invNorm(y)-(float)w->width/w->height)<.06f&&
    mag(scalar3(X,Z))<.04f&&mag(scalar3(Y,Z))<.04f&&mag(scalar3(X,Y))<.04f))return;
 w->matrixSeen=1;
}
static void resolveDay(Wrap*w){
 if(w->sky==1){w->sunOK=0;return;}
 if(w->matrixSeen&&w->directionSeen){
  float *m=w->dayVP;
  float X[]={m[0],m[4],m[8]},Y[]={m[1],m[5],m[9]},Z[]={m[3],m[7],m[11]};
  locateSun(w,X,Y,Z,w->dayDir);
 }
}
static int dayLight(Wrap*w){
 return (w->skyFrame?w->skyFrame:w->sky)==2;
}
// Warm only light sources used by the native diffuse and specular terms.
// Protect already amber light. Alpha holds a shadow parameter in c50.
static int golden(float*c,float t,int gloss){
 if(!(t>0&&c[0]>.025f&&c[0]<=12&&c[1]>.015f&&c[1]<=12&&c[2]>.01f&&c[2]<=12))return 0;
 float ratio=c[2]/c[0];
 if(ratio<.55f||ratio>1.45f)return 0;
 if(ratio<.87f)t*=(ratio-.55f)*3.125f;
 c[0]*=1.f+(gloss?.155f:.128f)*t;
 c[1]*=1.f+(gloss?.047f:.041f)*t;
 c[2]*=1.f-(gloss?.199f:.142f)*t;
 return 1;
}
static void daySurface(Wrap*w,Binding*b){
 Ptr d=w->inner;float v[4];
 if((!w->directionSeen||(!w->matrixSeen&&(b->sunFlags&4)&&(w->roadVS[0]||w->roadVS[1])))&&fullView(w)){
  if(!w->directionSeen&&!BAD(C3(d,110,22,w->dayDir,1))&&validSun(w->dayDir))w->directionSeen=1;
  if((b->sunFlags&4)&&(w->roadVS[0]||w->roadVS[1]))captureVP(w,1);
 }
 if(!dayLight(w))return;
 // Only the verified car body programs have b->car. c50.w belongs
 // to the game's shadow path and is preserved bit for bit.
 float trim=b->car?.01f*w->paintTrim:0.f;
 if(!w->sunWarmth&&!trim)return;
 for(U j=0;j<2;j++){
  U bit=1u<<j,r=j?48:50;
  float *old=w->dayBase+4*j;
  if(!(b->sunFlags&bit)||BAD(C3(d,110,r,old,1)))continue;
  for(int k=0;k<4;k++)v[k]=old[k];
  int changed=golden(v,.01f*w->sunWarmth,j);
  if(!j&&trim>0&&v[0]>0&&v[0]<=16&&v[1]>0&&v[1]<=16&&v[2]>0&&v[2]<=16){
   float scale=1.f-.2f*trim;
   for(int k=0;k<3;k++)v[k]*=scale;
   changed=1;
  }
  if(changed&&!BAD(C3(d,109,r,v,1))){
   w->dayChanged|=bit;w->sunlit=1;
  }
 }
}
static Ptr drawSky(Wrap*w,Binding*b){
 if(!litMode(w->mode)||!b->mainSky)return 0;
 captureVP(w,0);
 if(!w->skySoft||!w->skyPS)return 0;
 Ptr tex=0,d=w->inner;Desc desc;
 if(BAD(C2(d,64,0,&tex))||!tex)return 0;
 int ok=C0(tex,10)==3&&!BAD(C2(tex,17,0,&desc))&&!(desc.usage&1)&&
    desc.width>=512&&desc.height>=64&&desc.width>=2*desc.height&&desc.width<=16384;
 DROP(tex);
 if(!ok||BAD(C3(d,110,63,w->skyBase,1)))return 0;
 float q[4]={1.f/desc.width,1.f/desc.height,.01f*w->skySoft,0};
 if(BAD(C3(d,109,63,q,1)))return 0;
 w->skyChanged=1;
 if(BAD(C1(d,107,w->skyPS)))return 0;
 w->skyDrawn=1;return b->original;
}
static void endDay(Wrap*w){
 if(w->dayChanged&1)C3(w->inner,109,50,w->dayBase,1);
 if(w->dayChanged&2)C3(w->inner,109,48,w->dayBase+4,1);
 if(w->skyChanged)C3(w->inner,109,63,w->skyBase,1);
 w->dayChanged=w->skyChanged=0;
}
