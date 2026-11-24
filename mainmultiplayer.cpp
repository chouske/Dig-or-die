#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <sstream>
#include <enet/enet.h>
#include "block.h"
#include "player.h"
#include "config.h"
#include "gamestate.h"
#include "world.h"
#include "render.h"
#include "sound.h"
#include "net.h"
#include "clientstate.h"
#include "button.h"
#include "util.h"
#include "ai.h"
using namespace std;
player& me(){
    if(worldRecieved){
        return gs.players[playerID-1];
    }
    return gs.players[0];
}
vector<flyingArrow> flyingArrows;
void updateMovingArrows(){
    Uint64 currentTime = SDL_GetTicks();
    for(int i = flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - flyingArrows[i].startTime) > 1000) {
            flyingArrows.erase(flyingArrows.begin() + i);
        }
    }
}
void drawAll(){
    drawGrid(me().y);
    drawPlayer(me().y);
    drawTimers();
    drawMovingArrows(flyingArrows);
    drawCountdown(countdown);
    drawArrows(me().x, me().y);
    drawButtons();
    drawJoinScreen(); 
}
void updatePlayers(){
    for(int i = 0; i < gs.players.size(); i++){
        gs.players[i].update(gs.blocks);
    }
}
void spawnFlyingArrow(int targetX, int targetY, SDL_Keycode curkey){           
    flyingArrow newArrow;
    int downDistance = me().y - PLAYER_START_Y;
    newArrow.x = (targetX * cellSize);
    newArrow.y = ((targetY - downDistance) * cellSize);   
    newArrow.startTime = SDL_GetTicks();
    newArrow.whichKey = keyTextures[curkey];
    int dx, dy;
    while(true){
        dx = (getRandom(-10, 10)) / 10.0f * ARROW_MOVE_SPEED;
        dy = (getRandom(-10, 10)) / 10.0f * ARROW_MOVE_SPEED;
        if((dx > (ARROW_MOVE_SPEED/10)) || (dy > (ARROW_MOVE_SPEED/10))){
            break;
        }
    }
    newArrow.dx = dx;
    newArrow.dy = dy;
    flyingArrows.push_back(newArrow);
}
void handleFingerDown(SDL_Event event){
    float pressX, pressY;
    int windowX, windowY;
    getWindowSize(windowX, windowY);
    float pixelX = event.tfinger.x * windowX;
    float pixelY = event.tfinger.y * windowY;
    getMouseCoordinates(pixelX, pixelY, pressX, pressY);
    checkClick(pressX, pressY);
}
void handleRecieve(ENetEvent &netEvent){
    MsgType msg = (MsgType)netEvent.packet->data[0];
    switch(msg){ 
        case MSG_PLAYER_ID://An id is assigned
            {
                playerID = netEvent.packet->data[1];
                SDL_Log("New player ID: %u\n", playerID);
                break;
            }
        case MSG_STATE://Changes to the world or a new player joins
            {
                int oldHowMany = gs.players.size();
                int howManyPlayers = netEvent.packet->data[1];
                worldRecieved = true;
                int row = 0;
                int col = 0;
                for(int i = 0; i < howManyPlayers; i++){
                    //player p(false, netEvent.packet->data[(3*i)+2], netEvent.packet->data[(3*i)+3], i+1);
                    int x   = netEvent.packet->data[(3*i)+2];
                    int y   = netEvent.packet->data[(3*i)+3];
                    int dir = netEvent.packet->data[(3*i)+4];
                    if(i >= (int)gs.players.size()){//Only add a new player, but later is the case where the player exists, so modify them instead to save work/runtime
                        gs.players.push_back(player(false, x, y, i+1));
                    }
                    player &p = gs.players[i];
                    if((oldHowMany == howManyPlayers) && (p.x != x || p.y != y)){//Don't do comparisons/updates if players are still joining and the match hasnt even begun yet
                        p.lastanimmove = SDL_GetTicks();
                        if(gs.blocks[y][x].gettype() != UNDERGROUND){
                            p.lastmove = SDL_GetTicks();
                        }
                        
                    }
                    p.x = x;
                    p.y = y;
                    p.dir = (player::Direction)dir;
                }      
                gs.players.resize(howManyPlayers);          
                for(int i = 2 + (gs.players.size() * 3); i < (netEvent.packet->dataLength-2); i++){
                    BlockType t = (BlockType)netEvent.packet->data[i];
                    if(gs.blocks[row][col].gettype() != t) gs.blocks[row][col].settype(t);
                    col++;
                    if(col == TOTAL_X){
                        col = 0;
                        row++;
                    }
                }
                gs.gameProgress = (progress)netEvent.packet->data[(netEvent.packet->dataLength) - 2];
                gs.winner = (int)netEvent.packet->data[(netEvent.packet->dataLength) - 1];
                if(gs.gameProgress == WINNER){
                    SDL_Log("WINNER");
                    setMode(GAME_WINNER);
                }
                break;
            }
        case MSG_BEGIN:
            {
                setMode(GAME_MP);
                gs.gameProgress = PLAYING;
                startTime = SDL_GetTicks();
                countdown = 0;
                break;
            }
        case MSG_COUNTDOWN:
            {
                countdown = netEvent.packet->data[1];
                break;
            }
    }
    
}
void shuffleKeys(){
    for(int i = 3; i > 0; i--) {//Shuffle
        int j = getRandom(0, i);
        int temp = keys[i];
        keys[i] = keys[j];
        keys[j] = temp;
    }
}
int main(int argc, char* argv[]) {
    ENetEvent netEvent;
    enetSetup(client);
    SDL_Init(SDL_INIT_VIDEO);
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    rendererSetup();
    soundSetup();
    buttonSetup();
    shuffleKeys();
    bool running = true;
    int countTimes[] = {3000, 2000, 1000}; 
    SDL_Event event;
    srand(time(NULL));
    resetGame(gs);
    setMode(MENU);
    while (running) { 
        while (enet_host_service(client, &netEvent, 0) > 0) {//No issue with singleplayer, will not do anything if never connected to anyone
            switch (netEvent.type) {
                case ENET_EVENT_TYPE_RECEIVE: //Recieve data from server
                    {
                        handleRecieve(netEvent);
                        enet_packet_destroy(netEvent.packet); 
                        break;
                    }
                case ENET_EVENT_TYPE_DISCONNECT: //Lost connection with server
                    {
                        if(gs.gameProgress != WINNER){
                            resetGame(gs);//Will actually be ran twice due to back to main menu button if it's a multiplayer game, but no issue
                            setMode(MENU);
                        }
                        break;
                    }
                default: break;
            }
        }
        while (SDL_PollEvent(&event)) {//Client events  
            if(event.type == SDL_EVENT_TEXT_INPUT){
                typing += event.text.text;
            }
            if(event.type == SDL_EVENT_KEY_DOWN){
                if((event.key.key == SDLK_BACKSPACE) && (!typing.empty())){
                    typing.pop_back();
                }
            }
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            else if(event.type == SDL_EVENT_FINGER_UP){
                hasmovedthistouch = false;
            }
            else if(event.type == SDL_EVENT_FINGER_DOWN){
                handleFingerDown(event);
            }
            else if ((gs.gameProgress == PLAYING) && ((event.type == SDL_EVENT_KEY_DOWN) || (event.type == SDL_EVENT_FINGER_MOTION))){
                    SDL_Keycode curkey; 
                    if(event.type == SDL_EVENT_KEY_DOWN){
                    curkey = event.key.key;
                    if (curkey == SDLK_ESCAPE) {
                        running = false;
                    }
                    int dir = -1;
                    int right = 0, down = 0;
                    if((curkey == SDLK_W) || (curkey == keys[0])){ 
                        dir = MOVE_UP;
                        down--;
                    }
                    else if((curkey == SDLK_D)  || (curkey == keys[1])){
                         dir = MOVE_RIGHT;
                         right++;
                    }
                    else if((curkey == SDLK_S)  || (curkey == keys[2])){
                        dir = MOVE_DOWN;
                        down++;
                    }
                    else if((curkey == SDLK_A) || (curkey == keys[3])){
                         dir = MOVE_LEFT;
                         right--;
                    }
                    if(dir != -1){ 
                        vector<uint8_t> moveRequest = {(uint8_t)CMSG_MOVE, (uint8_t)playerID, (uint8_t)dir};
                        shuffleKeys();
                        bool validMove = false;
                        int targetX = me().x + right;
                        int targetY = me().y + down;
                        BlockType t;
                        if(inBounds(targetX, targetY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
                            t = gs.blocks[targetY][targetX].gettype();
                            validMove = ((t != BEDROCK) && (t != EMPTY));
                        }
                        if(validMove){
                            if(getRandom(0, 99) < chanceOfMultiBlock){//Multiple hits
                                if(t != UNDERGROUND){
                                    playHitSound();
                                }
                                spawnFlyingArrow(me().x + right, me().y + down, curkey);
                            }
                            else{
                                if(t != UNDERGROUND){
                                    playBreakSound();
                                }
                                if(cs == GAME_MP){
                                    sendPacket(client, moveRequest, peer);
                                }
                                else{//singleplayer
                                    handleMove(gs, playerID, dir);
                                    if(gs.gameProgress == WINNER){
                                        setMode(GAME_WINNER);
                                        SDL_Log("WINNER");
                                    }
                                }
                            }
                        }
                        
                    }
                }
                else{//Finger move
                    float dx = event.tfinger.dx;
                    float dy = event.tfinger.dy;
                    if(abs(dx) > abs(dy)){//Left or right
                        if(dx > 0){
                            curkey = SDLK_RIGHT;
                        }
                        else{
                            curkey = SDLK_LEFT;
                        }
                    }
                    else{
                        if(dy > 0){
                            curkey = SDLK_DOWN;
                        }
                        else{
                            curkey = SDLK_UP;
                        }
                    }
                    if(hasmovedthistouch == false){
                        //handleMove(gs, curkey);
                    }
                }
            }
        }
        if(!timerDone && (theTime != -1) &&((SDL_GetTicks() - theTime) > countTimes[countdown-1])){   
            if(--countdown != 0){
                SDL_Log("count\n");
            } 
            else{
                SDL_Log("start\n");
                timerDone = true;
                startTime = SDL_GetTicks();   
                gs.gameProgress = PLAYING;
            }
        }
        clearScreen();
        updatePlayers();
        if(gs.gameProgress != WINNER){
            updateAI();
            if(gs.gameProgress == WINNER){
                setMode(GAME_WINNER);
                SDL_Log("WINNER");
            }
        }
        updateMovingArrows();
        updateButtons();
        drawAll();
        renderPresent();
        SDL_Delay(16);
    }
    rendererCleanup();
    buttonCleanup();
    MIX_Quit();
    SDL_Quit();
    enet_host_destroy(client);
    atexit (enet_deinitialize);
    return 0;
}