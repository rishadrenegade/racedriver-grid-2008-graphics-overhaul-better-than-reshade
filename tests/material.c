#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#define SIM
#include "../src/renderer/Source/light.c"
U GetPrivateProfileIntW(const W*s,const W*k,int v,const W*file){return v;}
typedef float Data[64][4];
static Data regs, initial;
static Word get(Ptr dev,Word offset,Word output,Word count){
 assert(offset+count<=64);
 memcpy((void*)output,regs[offset],16*count);return 0;
}
static Word set(Ptr dev,Word offset,Word input,Word count){
 assert(offset+count<=64);
 memcpy(regs[offset],(void*)input,16*count);return 0;
}
static void sample(int sky,int kind,int car,U trim, Data out){
 static Ptr table[119],*api=table;
 table[110]=(Ptr)get;table[109]=(Ptr)set;
 Wrap instance={0},*w=&instance;
 readEye(w);assert(w->paintTrim==40);w->mode=5;w->sky=sky;w->directionSeen=w->matrixSeen=1;w->paintTrim=trim;w->inner=&api;
 Binding paint={0}; paint.car=car;paint.sunFlags=1;paint.finish=kind;
 daySurface(w,&paint);polish(w,paint.finish);memcpy(out,regs,sizeof(regs));
 endDay(w);unpolish(w);assert(!memcmp(regs,initial,sizeof(regs)));
}
int main(){
 for(int r=0;r<64;r++){regs[r][0]=20;regs[r][1]=1;regs[r][2]=3;regs[r][3]=.75f;}
 regs[18][0]=.1f;regs[18][1]=.85f;regs[50][0]=regs[50][2]=1;
 memcpy(initial,regs,sizeof(regs));
 for(int sky=0;sky<3;sky++)
 for(int k=0;k<6;k++){
  int kind=k==5?0:k,car=k==1||k==3||k==5;
  Data a,b;
  sample(sky,kind,car,0,a);sample(sky,kind,car,40,b);
  if(sky!=2||!car)assert(!memcmp(a,b,sizeof(a)));
  else{
   int sr=kind==3?26:23,mr=kind==3?27:26;
   assert(fabs(b[50][0]/a[50][0]-.92f)<1e-5);
   assert(a[50][3]==b[50][3]);
   if(kind){
    assert(fabs(b[sr][1]/a[sr][1]-.60f)<1e-5);
    assert(fabs(b[mr][1]/a[mr][1]-.76f)<1e-5);
    if(kind==3)assert(!memcmp(a[23],b[23],16));
   }
  }
 }
 for(U j=0;j<sizeof(reflective)/sizeof(*reflective);j++){
  float g,b;finishFor(j,&g,&b);
  float dg=fabs(roundf(g*255)/255-.21),db=fabs(roundf(b*255)/255-.035)*1.8;
  float diff=fmaxf(dg,db);
  assert(j==0||(j>=10&&j<=13)?diff<=.003f:diff>.022f);
 }
 puts("Paint constants, night, unknown sky, non-car, lamps, windows, glow and all register restores passed.");
 puts("Material signatures distinguish all 5 body families from every other defined finish.");
}
