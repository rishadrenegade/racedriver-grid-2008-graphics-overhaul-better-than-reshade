#include <assert.h>
#include <stdio.h>
#include <string.h>
#define SIM
#include "../src/renderer/Source/light.c"
static unsigned drops;

static Word dropped(Ptr v){assert(v);drops++;return 0;}
U GetPrivateProfileIntW(const W*s,const W*k,int val,const W*file){return val;}
int main(void){
 Wrap obj={0};Wrap*w=&obj;
 readEye(w);

 for(int i=0;i<4;i++){
  readEye(w);
  assert(w->profile==2&&w->mode==5&&w->resLevel==2&&w->solarGold==100&&w->power==210);
  assert(w->lens==155&&w->glints==135&&w->edgeFix==1&&w->span==65&&w->reach==4000);
  assert(w->grassRange==400&&w->rise==280&&w->sunWarmth==40&&w->skySoft==100);
  assert(w->sunReach==105&&w->paintTrim==40);
  assert(w->clearHud==1&&w->flash==155&&w->sunMs==810&&w->shadeMs==1280);
  w->profile=w->span=w->rise=w->sunWarmth=w->paintTrim=w->mode=0;
 }
 Ptr tab[]={0,0,(Ptr)dropped},*api=tab;
 w->map=w->ms=w->mapSurface=w->smoke=w->strip[0]=w->strip[1]=&api;
 w->geometry=w->texture=w->ping=&api;
 trimIdle(w,100);trimIdle(w,1000);assert(!drops);
 w->geometry=0;trimIdle(w,1001);trimIdle(w,1525);assert(!drops);
 w->tagged=1;trimIdle(w,1526);assert(!drops);w->tagged=0;
 trimIdle(w,1700);trimIdle(w,2225);assert(drops==6);
 trimIdle(w,4400);assert(drops==6&&w->texture&&w->ping&&!w->strip[1]&&!w->map&&!w->ms&&!w->mapSurface&&!w->smoke);
 w->ms=&api;w->idleSince=0;trimIdle(w,0xfffffff0);trimIdle(w,540);assert(drops==7);
 puts("Locked constants, reset, idle release, live scene guards and tick wrap passed.");
}
