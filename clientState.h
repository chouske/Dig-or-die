#pragma once
#include <string>
#include "util.h"
#include "render.h"
#include "button.h"
#include "ai.h"
inline ENetHost *client;
inline ENetPeer *peer;
inline bool hasmovedthistouch = false;
inline clientState cs = MENU;
inline Uint64 theTime = -1;
inline bool timerDone = false;
inline int playerID = -1;
inline int countdown = 0;
inline bool worldRecieved = false;
inline string typing = "";
inline GameState gs;
extern void aiSetup();
inline void setMode(clientState cState){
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
    else if(cState == GAME_SP){
        worldRecieved = true;
        playerID = 1;
        aiSetup();
    }
    else if(cState == GAME_WINNER){
        finalTime = SDL_GetTicks(); 
    }
    cs = cState;
}   
