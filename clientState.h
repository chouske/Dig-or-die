#pragma once
#include <string>
#include "util.h"
#include "render.h"
#include "button.h"
#include "ai.h"
inline ENetHost *client;
inline ENetPeer *peer;
inline bool hasmovedthistouch = false;
inline clientstate cs = MENU;
inline Uint64 theTime = -1;
inline bool timerDone = false;
inline int playerID = -1;
inline int countdown = 0;
inline bool worldRecieved = false;
inline string typing = "";
inline GameState gs;
inline SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
extern void resetAI();
inline void setMode(clientstate cState){
    if(cState == MENU){
        listenText(false);
        resetButtons();
        startButtonTime = 0;
        worldRecieved = false;
        countdown = 0;
        playerID = -1;
        theTime = -1;
        timerDone = false;
    }
    else if(cState == WAITING_MP){
        listenText(false);
    }
    else if(cState == JOIN_GAME){
        listenText(true);
    }
    else if(cState == WAITING_SP){
        worldRecieved = true;
        playerID = 1;
        resetAI();
    }
    else if(cState == GAME_WINNER){
        finalTime = SDL_GetTicks(); 
    }
    cs = cState;
}   
