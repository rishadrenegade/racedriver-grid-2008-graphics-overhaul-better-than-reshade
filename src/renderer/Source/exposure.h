// Final 22. Soft, full mode. All optical controls are fixed at build time.
// Game gamma is applied once by GRID in its own display profile.
static void readEye(Wrap*w){
 w->mode=5;
 w->profile=2;
 w->paintTrim=40;
 w->sunReach=105;
 w->rise=280;
 // Panel fade off. Stock HUD shader is excluded in depth.h.
 w->reach=4000;
 w->grassRange=400;
 w->clearHud=1;
 w->span=65;
 w->edgeFix=1;
 w->solarGold=100;
 w->resLevel=2;
 // Legacy SkyFallback is deliberately ignored. Never guess a source position.
 w->sunWarmth=40;
 w->skySoft=100;
 w->power=210;
 w->ao=0;
 w->foliage=100;
 w->normalBoost=1;
 w->surfaceLight=100;
 w->textureRelief=95;
 w->glints=135;
  // Graphics-only. Never substitute the vehicle vertex shader.
 w->lens=155;
 w->rays=138;
 w->glow=110;
 w->sparks=125;
 w->relief=80;
 w->spill=110;
 w->contact=0;
 w->mist=85;
 w->grass=118;
 w->windows=1;
 w->guard=1;
 w->detail=1;
 w->depthFX=1;
 U amount=100;
 if(amount!=w->strength){w->validEye=0;w->eyeError=0;}
 w->strength=amount;
 w->colour=30;
 w->sunMs=810;
 w->shadeMs=1280;
 w->lift=87;
 w->flash=155;
 w->nightScale=30;
 w->bias=63;
}
static void releaseEye(Wrap*w){
 DROP(w->meters[0]);DROP(w->meters[1]);DROP(w->eyeShader);
 w->validEye=w->eyeDraw=w->eyeIndex=w->eyeError=0;
}
static int prepareEye(Wrap*w){
 if(!w->eyeShader&&!shader(w,7))return 0;
 for(U i=0;i<2;i++)
  if(!w->meters[i]&&(BAD(((F8)VT(w->inner,23))(w->inner,2,1,1,1,113,0,(Word)&w->meters[i],0))||!w->meters[i]))return 0;
 return 1;
}
// Stable at different frame rates. SunMs and ShadeMs are time constants.
static float stepFraction(U dt,U timeMs){
 float x=(float)dt/timeMs;
 return 1.f-1.f/(1.f+x+.5f*x*x+.1666667f*x*x*x);
}
static int drawEye(Wrap*w,Ptr bb,View*full,U now){
 Ptr d=w->inner,out=0;
 U dt=now-w->eyeTick,next=w->eyeIndex^1;
 w->eyeTick=now;
 if(dt>500)w->validEye=0;
 if(dt>110)dt=110;
 if(dt==0)dt=1;
 float parms[12]={stepFraction(dt,w->sunMs),stepFraction(dt,w->shadeMs),
                 w->validEye?1.f:0.f,.01f*w->lift,
                 w->strength*.01f,w->flash*(w->profile==1?.0125f:w->profile==2?.005f:.01f),w->sky==1?w->nightScale*.01f:1.f,
                 ((float)w->bias-50.f)*.01f,
                 (float)dt/w->rise,stepFraction(dt,100),0,0};
 View v={0,0,2,1,0,1};
 Vtx tri[3]={{-.5f,-.5f,0,1,0,0},{3.5f,-.5f,0,1,2,0},{-.5f,1.5f,0,1,0,2}};
 U states[][2]={{1,3},{2,3},{5,1},{6,1},{7,0},{11,0}};
 for(U i=0;i<6;i++)if(BAD(C3(d,69,7,states[i][0],states[i][1])))return 0;
 if(BAD(C2(w->meters[next],18,0,&out))||!out)return 0;
 // On the initial frame sample the resolved scene instead of undefined history.
 int ok=!BAD(C2(d,65,7,w->validEye?w->meters[w->eyeIndex]:w->texture))&&
        !BAD(C2(d,37,0,out))&&!BAD(C1(d,47,&v))&&
        !BAD(C1(d,107,w->eyeShader))&&!BAD(C3(d,109,8,parms,3))&&
        !BAD(C4(d,83,4,1,tri,sizeof(Vtx)));
 DROP(out);
 if(BAD(C2(d,37,0,bb))||BAD(C1(d,47,full)))return -1;
 if(!ok||BAD(C2(d,65,7,w->meters[next])))return 0;
 w->eyeIndex=next;w->validEye=1;
 return 1;
}
