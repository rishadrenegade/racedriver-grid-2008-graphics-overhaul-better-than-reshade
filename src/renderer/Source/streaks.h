// Full-size, per-pixel lamp visibility. Each radix-four step extends
// the covered interval fourfold without downsampling or temporal reuse.
static void releaseStrips(Wrap*w){
 DROP(w->strip[0]);DROP(w->strip[1]);w->stripError=0;w->stripSeen=0;
}
static int drawStrips(Wrap*w,Ptr bb,View*full,Vtx*screen){
 if(!w->span||!w->lampTagged||!w->mapOK||!w->lit||w->stripError)return 1;
 if(w->particleFrame&&w->guard&&(w->guard==2||!w->smoked))return 1;
 Ptr d=w->inner,out=0;
 for(U i=0;i<3;i++)if(!w->stripPS[i]&&!shader(w,10+i))return 0;
 for(U i=0;i<2;i++)if(!w->strip[i]&&
   (BAD(((F8)VT(d,23))(d,w->width,w->height,1,1,21,0,(Word)&w->strip[i],0))||!w->strip[i])){
    DROP(w->strip[0]);DROP(w->strip[1]);return 0;
   }
 float c[8]={1.f/w->height,w->sky==1?1.f:0.f,w->smoked?1.f:0.f,w->span*.01f,0,0,0,0};
 int ok=!BAD(C2(d,65,0,w->texture))&&!BAD(C2(d,57,27,0))&&!BAD(C2(d,57,168,15))&&setLinear(d,2);
 U next=0;
 for(U step=0;step<w->width&&ok;step=step?step*4:1){
  c[4]=(float)step/w->width;
  ok=!BAD(C2(d,65,2,0))&&!BAD(C2(w->strip[next],18,0,&out))&&out&&
     !BAD(C2(d,37,0,out))&&!BAD(C1(d,47,full))&&!BAD(C3(d,109,0,c,2))&&
     !BAD(C2(d,65,2,step?w->strip[next^1]:0))&&!BAD(C1(d,107,w->stripPS[step?1:0]))&&
     !BAD(C4(d,83,4,1,screen,sizeof(Vtx)));
  DROP(out);next^=1;
 }
 if(BAD(C2(d,37,0,bb))||BAD(C1(d,47,full)))return -1;
 if(!ok||BAD(C2(d,57,168,7))||BAD(C2(d,57,27,1))||BAD(C2(d,57,171,1))||
    BAD(C2(d,57,19,10))||BAD(C2(d,57,20,2))||BAD(C2(d,65,2,w->strip[next^1]))||
    BAD(C1(d,107,w->stripPS[2]))||BAD(C4(d,83,4,1,screen,sizeof(Vtx))))return 0;
 if(!w->stripSeen)w->reported=0;
 w->stripSeen=1;
 return 1;
}
