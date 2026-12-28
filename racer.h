#ifndef RACER_H
#define RACER_H
#include <stdint.h>
#define W 320
#define H 240
enum { GAS=1,BRAKE=2,LEFT=4,RIGHT=8,DRIFT=16,CAMERA=32,TRACK=64,RESTART=128,QUALITY=256 };
extern uint16_t frame[W*H];
void game_init(void);
void game_reset(int track);
void game_step(unsigned keys,float seconds);
void game_render(float fps);
int game_triangles(void);
int game_track(void);
int game_finished(void);
float game_lane(void);
#endif
