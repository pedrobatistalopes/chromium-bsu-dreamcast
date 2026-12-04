#include <chromium-bsu-config.h>
#include "Input.h"
#include "Vmu.h"
#include "MapleAxes.h"
#include "MainSDL.h"
#include "Global.h"
#include "HeroAircraft.h"
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <cmath>
#include <cstdio>
namespace dc {
static void key(MainSDL& toolkit,SDL_Keycode code,bool down=true){
    SDL_Event e={};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.keysym.sym=code;toolkit.process(&e);
}
void pollMaple(MainSDL& toolkit){
    vmuPollDisplay();
    static uint32_t previous=0;static int previousDirection=0,repeat=0;
    static bool connected=false;static float x=0,y=0;
    maple_device_t* dev=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);
    cont_state_t* pad=dev?static_cast<cont_state_t*>(maple_dev_status(dev)):nullptr;
    if(bool(pad)!=connected){connected=bool(pad);std::printf("[maple] controller %s\n",connected?"connected":"disconnected");}
    uint32_t buttons=pad?pad->buttons:0,pressed=buttons&~previous;
    Global* game=Global::getInstance();
    const bool combat=game->gameMode==Global::Game;
    if(combat){
        previousDirection=0;repeat=0;
        if(!pad)x=y=0;
        game->hero->fireGun(!game->game_pause && (buttons&CONT_A));
        if(!game->game_pause){
            float tx=pad?controllerAxis(pad->joyx):0,ty=pad?controllerAxis(pad->joyy):0;
            if(buttons&CONT_DPAD_LEFT)tx=-16;
            if(buttons&CONT_DPAD_RIGHT)tx=16;
            if(buttons&CONT_DPAD_UP)ty=-16;
            if(buttons&CONT_DPAD_DOWN)ty=16;
            x=.8f*x+.2f*tx;y=.8f*y+.2f*ty;
            game->hero->moveEvent(int(x),int(y));
        }else x=y=0;
        if(pressed&CONT_B)key(toolkit,SDLK_RETURN);
        if(pressed&CONT_X)key(toolkit,SDLK_QUOTE);
        if(pressed&CONT_Y)key(toolkit,SDLK_n);
        if(pressed&CONT_START)key(toolkit,SDLK_p);
    }else{
        game->hero->fireGun(false);x=y=0;
        int direction=0;
        if((buttons&CONT_DPAD_UP)||(pad&&pad->joyy<-70))direction=1;
        else if((buttons&CONT_DPAD_DOWN)||(pad&&pad->joyy>70))direction=2;
        else if((buttons&CONT_DPAD_LEFT)||(pad&&pad->joyx<-70))direction=3;
        else if((buttons&CONT_DPAD_RIGHT)||(pad&&pad->joyx>70))direction=4;
        if(direction && (direction!=previousDirection || ++repeat>=10)){
            const SDL_Keycode arrows[]={0,SDLK_UP,SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT};key(toolkit,arrows[direction]);repeat=0;
        }
        if(direction!=previousDirection)repeat=0;
        previousDirection=direction;
        if(pressed&(CONT_A|CONT_START))key(toolkit,SDLK_RETURN);
        if(pressed&CONT_B)key(toolkit,SDLK_ESCAPE);
        if(pressed&CONT_X)key(toolkit,SDLK_LEFT);
        if(pressed&CONT_Y)key(toolkit,SDLK_RIGHT);
    }
    if(!pad){game->hero->fireGun(false);x=y=0;}
    previous=buttons;
}
}
