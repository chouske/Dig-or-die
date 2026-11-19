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
#include "clientState.h"
#include "button.h"
#include "util.h"
using namespace std;
player& me(){
    if(worldRecieved){
        return gs.players[playerID-1];
    }
    return gs.players[0];
}
struct Nodegs {
    int x, y;
    bool hasDown, hasLeft, hasRight;
};
vector<vector<Nodegs>> aiStacks;
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
unordered_map<SDL_Keycode, SDL_Texture*> keyTextures;
vector<FlyingArrow> flyingArrows;
void aiSetup(){
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        addPlayer(gs);
    }
    aiStacks.assign(NUM_AI_PLAYERS + 1, vector<Nodegs>());   // slot 0 unused, so indexes match players
    for(int i = 1; i <= NUM_AI_PLAYERS; i++){
        aiStacks[i].push_back(Nodegs{gs.players[i].x, gs.players[i].y, false, false, false});
    }
}
void updateMovingArrows(){
    Uint64 currentTime = SDL_GetTicks();
    for(int i = flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - flyingArrows[i].startTime) > 1000) {
            flyingArrows.erase(flyingArrows.begin() + i);
        }
    }
}
void drawAll(clientState cState){
    drawGrid(gs, me().y);
    drawPlayer(gs, me().y);
    drawTimers(gs);
    drawMovingArrows(flyingArrows);
    drawCountdown(countdown);
    drawArrows(gs, me().x, me().y, keyTextures, keys);
    drawButtons();
    drawJoinScreen(); 
}
void updatePlayers(){
    for(int i = 0; i < gs.players.size(); i++){
        gs.players[i].update(gs.blocks);
    }
}
void tryAiMove(int i, int dX, int dY){
    player &aiPlayer = gs.players[i];
    vector<Nodegs> &stack = aiStacks[i];
    int x = aiPlayer.x, y = aiPlayer.y;
    BlockType wasType = gs.blocks[dY + y][dX + x].gettype();
    if(getRandom(0, 99) >= chanceOfMultiBlock){
        MoveResult res = aiPlayer.move(dX, dY, gs.blocks);
        if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
            if(dY == 1){
                stack.back().hasDown = true;
            }
            else if(dX == -1){
                stack.back().hasLeft = true;
            }
            else if(dX == 1){
                stack.back().hasRight = true;
            }
            stack.push_back(Nodegs{ aiPlayer.x, aiPlayer.y, false, false, false });
            //SDL_Log("New Node: %d, %d\n", aiPlayer.x, aiPlayer.y);
            if(wasType == LAVA){
                gs.gameProgress = WINNER;
                finalTime = SDL_GetTicks();
                gs.winner = i+1;
                return;
            }
        }
    }
}
void updateAI(){
    if((gs.gameProgress != PLAYING) || (cs!= GAME_SP)){
        return;
    }
    static Uint64 lastUpdate = 0;
    Uint64 curTime = SDL_GetTicks();
    if((curTime - lastUpdate) >= AI_WAIT_MS){
        lastUpdate = curTime;
        for(int i = 1; i < (NUM_AI_PLAYERS + 1); i++){
            vector<Nodegs> &stack = aiStacks[i];
            player &aiPlayer = gs.players[i];
            int x = aiPlayer.x, y = aiPlayer.y;
            Nodegs &prevNode = (stack.size() >= 2) ? stack[stack.size()-2] : stack.back();
            if(!stack.back().hasDown && inBounds(x, y+1, 0, GRID_X, 0, TOTAL_Y) && (gs.blocks[y+1][x].gettype() != BEDROCK) && ((prevNode.x != (x)) || (prevNode.y != (y+1)))) {
                tryAiMove(i, 0, 1);
            }
            else if(!stack.back().hasLeft && inBounds(x-1, y, 0, GRID_X, 0, TOTAL_Y) && (gs.blocks[y][x-1].gettype() != BEDROCK) && ((prevNode.x != (x-1)) || (prevNode.y != (y)))){
                tryAiMove(i, -1, 0);
            }
            else if(!stack.back().hasRight && inBounds(x+1, y, 0, GRID_X, 0, TOTAL_Y) && (gs.blocks[y][x+1].gettype() != BEDROCK) && ((prevNode.x != (x+1)) || (prevNode.y != (y)))){
                tryAiMove(i, 1, 0);
            }
            else{//Dead end, remove one instead
                int oldX = stack[stack.size() - 2].x;
                int oldY = stack[stack.size() - 2].y;
                MoveResult res = aiPlayer.move(oldX - x, oldY - y, gs.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
                    stack.pop_back(); 
                }
            }
        }
    }
}
void spawnFlyingArrow(int targetX, int targetY, SDL_Keycode curkey){           
    FlyingArrow newArrow;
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
/*void resetGame(Gamegs &gs){
    gs.gameProgress = START;
    flyingArrows.clear();
    gs.blocks.assign(TOTAL_Y, vector<block>(GRID_X));
    blockTypeSetup(gs.blocks);
    gs.myPlayer = player(false, PLAYER_START_X, PLAYER_START_Y, 1);
    //gs.aiPlayers.clear();
    //gs.aiStacks.clear();
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        //gs.aiPlayers.push_back(player(true, PLAYER_START_X+1+i, PLAYER_START_Y, i+2));
        vector<Nodegs> newStack;
        newStack.push_back(Nodegs{PLAYER_START_X + 1 + i, PLAYER_START_Y, false, false, false});
        //gs.aiStacks.push_back(newStack);
    }
    for(int z = 0; z < NUM_PATHS_GUARANTEED; z++){
        generatePath(gs.blocks, PLAYER_START_Y + 2, TOTAL_Y - LAVA_HEIGHT - 1);
    }
    for(int i = 3; i > 0; i--) {//Shuffle
        int j = getRandom(0, i);
        int temp = keys[i];
        keys[i] = keys[j];
        keys[j] = temp;
    }
    startTime = 0;
    finalTime = 0;
    startButtonTime = 0;
    curTitleY = START_TITLE_Y;
}*/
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
                setMode(JOIN_GAME);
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
    rendererSetup(keyTextures, keys);
    soundSetup();
    buttonSetup();
    shuffleKeys();
    bool running = true;
    int countTimes[] = {3000, 2000, 1000}; 
    SDL_Event event;
    srand(time(NULL));
    vector<uint8_t> gameMsg;
    resetGame(gs);
    setMode(MENU);
    while (running) { 
        while (enet_host_service(client, &netEvent, 0) > 0) {//No issue with singleplayer, will not do anything if never connected to anyone
            switch (netEvent.type) {
                case ENET_EVENT_TYPE_RECEIVE: 
                    {
                        handleRecieve(netEvent);
                        enet_packet_destroy(netEvent.packet); 
                        break;
                    }
                case ENET_EVENT_TYPE_DISCONNECT: 
                    {
                        peer = nullptr;
                        if(gs.gameProgress != WINNER){
                            resetGame(gs);
                            setMode(MENU);
                        }
                        break;
                    }
                default: break;
            }
        }
        while (SDL_PollEvent(&event)) {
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
        updateAI();
        updateMovingArrows();
        updateButtons();
        drawAll(cs);
        renderPresent();
        SDL_Delay(16);
    }
    for(int i = 0; i < NUM_AI_PLAYERS + 1; i++){
        for(int j = 0; j < 3; j++){
            SDL_DestroyTexture(player::playerTextures[i][j]);
        }
    }
    for(int i = 0; i < NUM_BLOCK_TYPES; i++){
        SDL_DestroyTexture(block::textures[i]);
    }
    for(int i = 0; i < NUM_KEYS; i++){
        SDL_DestroyTexture(keyTextures[keys[i]]);  // Use keys[i], not i
    }
    rendererCleanup();
    MIX_Quit();
    SDL_Quit();
    enet_host_destroy(client);
    atexit (enet_deinitialize);
    return 0;
}