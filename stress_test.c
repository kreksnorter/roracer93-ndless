/* Render multiple checkpoints under sanitizers, finish all three tracks,
   verify track/reset/camera inputs, and exercise both renderer modes. */
#include "racer.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 game_init();
 for(int t=0;t<3;t++){
  game_reset(t);assert(game_track()==t);
  for(int i=0;i<20000&&!game_finished();i++){
   float lateral=game_lane();
   unsigned steer=lateral>1.1f?LEFT:lateral<-1.1f?RIGHT:0;
   game_step(GAS|steer|((i%450==20)?CAMERA:0)|((i%600==40)?QUALITY:0),.04f);
   if(i%23==0){game_render(25);assert(game_triangles()>0);}
  }
  assert(game_finished());game_render(25);
  game_step(RESTART,0);assert(!game_finished());
  game_step(TRACK,0);assert(game_track()==(t+1)%3);
  printf("Track %d: finished three laps, rendered checkpoints, reset and track switch OK\n",t+1);
 }
 return 0;
}
