#define _POSIX_C_SOURCE 200809L
#include "racer.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static int ppm(const char *name){
 FILE *f=fopen(name,"wb");if(!f)return 1;
 fprintf(f,"P6\n%d %d\n255\n",W,H);
 for(int i=0;i<W*H;i++){unsigned c=frame[i];unsigned char rgb[]={((c>>11)&31)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};fwrite(rgb,1,3,f);}
 return fclose(f)!=0;
}
int main(int argc,char **argv){
 game_init();int count=argc>1?atoi(argv[1]):80;if(count<1)count=1;
 for(int t=0;t<3;t++){
  game_reset(t);double start=now();for(int i=0;i<count;i++){game_step(GAS|((i%180>120)?DRIFT|LEFT:0),1.f/30);game_render(0);}
  double fps=count/(now()-start);
  printf("track %d: %.1f host rendered frames/sec; %d raster triangles on final frame\n",t+1,fps,game_triangles());
  game_render((float)fps);char path[50];snprintf(path,sizeof path,"track%d.ppm",t+1);if(ppm(path))return 1;
  game_step(CAMERA,0);game_render((float)fps);snprintf(path,sizeof path,"bumper%d.ppm",t+1);if(ppm(path))return 1;
  game_step(0,0);game_step(CAMERA,0);
 }
 return 0;
}
