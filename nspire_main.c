/* Ndless frontend: public LCD/key API and SDL millisecond timer. */
#include <libndls.h>
#include <SDL/SDL.h>
#include "racer.h"

int main(void){
    if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_NOPARACHUTE)<0){
        show_msgbox("RoRacer '93","SDL timer could not initialize.");
        return 1;
    }
    if(!lcd_init(SCR_320x240_565)){
        lcd_init(SCR_TYPE_INVALID);
        SDL_Quit();
        show_msgbox("RoRacer '93","RGB565 screen mode unavailable.");
        return 1;
    }
    game_init();
    uint32_t last=SDL_GetTicks(), window=last;
    unsigned frames=0;
    float fps=0;
    while(!isKeyPressed(KEY_NSPIRE_ESC)){
        uint32_t now=SDL_GetTicks();
        unsigned keys=0;
        if(isKeyPressed(KEY_NSPIRE_UP)) keys|=GAS;
        if(isKeyPressed(KEY_NSPIRE_DOWN)) keys|=BRAKE;
        if(isKeyPressed(KEY_NSPIRE_LEFT)) keys|=LEFT;
        if(isKeyPressed(KEY_NSPIRE_RIGHT)) keys|=RIGHT;
        if(isKeyPressed(KEY_NSPIRE_CTRL)) keys|=DRIFT;
        if(isKeyPressed(KEY_NSPIRE_1)) keys|=CAMERA;
        if(isKeyPressed(KEY_NSPIRE_2)) keys|=TRACK;
        if(isKeyPressed(KEY_NSPIRE_3)) keys|=RESTART;
        if(isKeyPressed(KEY_NSPIRE_4)) keys|=QUALITY;
        game_step(keys,(now-last)*0.001f);
        last=now;
        game_render(fps);
        lcd_blit(frame,SCR_320x240_565);
        frames++;
        uint32_t end=SDL_GetTicks();
        if(end-window>=500){fps=frames*1000.f/(end-window);window=end;frames=0;}
    }
    lcd_init(SCR_TYPE_INVALID);
    SDL_Quit();
    return 0;
}
