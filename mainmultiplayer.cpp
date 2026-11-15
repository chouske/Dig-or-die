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
using namespace std;
ENetHost *client;
ENetPeer *peer;
bool hasmovedthistouch = false;
int playerID;
int countdown = -1;
bool worldRecieved = false;
static GameState state;
player& me(){
    if(worldRecieved){
        return state.players[playerID-1];
    }
    return state.players[0];
}
enum clientState{
    MENU,
    GAME_MP
};
clientState cState = MENU;
void setMode(clientState cs){
    if(cs == MENU){
        startButtonTime = 0;
        curTitleY = START_TITLE_Y;
        worldRecieved = false;
        countdown = -1;
    }
    cState = cs;
}   
/*
    startTime = 0;
    finalTime = 0;
    curTitleY = START_TITLE_Y;*/

struct NodeState {
    int x, y;
    bool hasDown, hasLeft, hasRight;
};
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
const char* soundNames[] = {"sounds/blockBreak1.wav", "sounds/blockBreak2.wav"};
unordered_map<SDL_Keycode, SDL_Texture*> keyTextures;
vector<FlyingArrow> flyingArrows;
/*void drawAI(GameState &state){
    if(state.tutorialMode){
        return;
    }
    for(auto &aiPlayer : state.aiPlayers) {
        if((aiPlayer.y - state.myPlayer.y) < STOP_RENDERING_AI){
            aiPlayer.render(renderer, cellSize, state.myPlayer.y);
        }
    }
}*/
void updateMovingArrows(){
    Uint64 currentTime = SDL_GetTicks();
    for(int i = flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - flyingArrows[i].startTime) > 1000) {
            flyingArrows.erase(flyingArrows.begin() + i);
        }
    }
}
void drawAll(clientState cState){
    if(cState == MENU){
        drawTitleScreen(state);
    }
    else if(cState == GAME_MP){
        drawGrid(state, me().y);
        drawPlayer(state, me().y);
        //drawAI();
        drawArrows(state, me().x, me().y, keyTextures, keys);
        drawHud(state);
        updateMovingArrows();
        drawMovingArrows(flyingArrows);
        drawCountdown(countdown);
        drawStartGame(state, playerID, countdown);
    }
}
void updatePlayers(){
    for(int i = 0; i < state.players.size(); i++){
        state.players[i].update(state.blocks);
    }
    /*for(int i = 0; i < NUM_AI_PLAYERS; i++){
        state.aiPlayers[i].update(state.blocks);
    }*/
}
/*void updateAI(GameState &state){
    if((state.gameProgress != PLAYING) || state.tutorialMode){
        return;
    }
    static Uint64 lastUpdate = 0;
    Uint64 curTime = SDL_GetTicks();
    if((curTime - lastUpdate) >= AI_WAIT_MS){
        lastUpdate = curTime;
        for(int i = 0; i < state.aiPlayers.size(); i++){
            vector<NodeState> &stack = state.aiStacks[i];
            player &aiPlayer = state.aiPlayers[i];
            int x = aiPlayer.x, y = aiPlayer.y;
            NodeState &prevNode = (stack.size() >= 2) ? stack[stack.size()-2] : stack.back();
            if(!stack.back().hasDown && inBounds(x, y+1, 0, GRID_X, 0, TOTAL_Y) && (state.blocks[y+1][x].gettype() != BEDROCK) && ((prevNode.x != (x)) || (prevNode.y != (y+1)))) {
                BlockType wasType = state.blocks[y+1][x].gettype();
                MoveResult res = aiPlayer.move(0, 1, state.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
                    stack.back().hasDown = true;
                    stack.push_back(NodeState{ aiPlayer.x, aiPlayer.y, false, false, false });
                    //SDL_Log("New Node: %d, %d\n", aiPlayer.x, aiPlayer.y);
                    if(wasType == LAVA){
                        whoWon = i+2;
                        state.gameProgress = WINNER;
                        finalTime = SDL_GetTicks();
                        return;
                    }
                }
            }
            else if(!stack.back().hasLeft && inBounds(x-1, y, 0, GRID_X, 0, TOTAL_Y) && (state.blocks[y][x-1].gettype() != BEDROCK) && ((prevNode.x != (x-1)) || (prevNode.y != (y)))){
                BlockType wasType = state.blocks[y][x-1].gettype();
                MoveResult res = aiPlayer.move(-1, 0, state.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
                    stack.back().hasLeft = true;
                    stack.push_back(NodeState{ aiPlayer.x, aiPlayer.y, false, false, false });
                    //SDL_Log("New Node: %d, %d\n", aiPlayer.x, aiPlayer.y);
                    if(wasType == LAVA){
                        state.gameProgress = WINNER;
                        finalTime = SDL_GetTicks();
                        return;
                    }
                }
            }
            else if(!stack.back().hasRight && inBounds(x+1, y, 0, GRID_X, 0, TOTAL_Y) && (state.blocks[y][x+1].gettype() != BEDROCK) && ((prevNode.x != (x+1)) || (prevNode.y != (y)))){
                BlockType wasType = state.blocks[y][x+1].gettype();
                MoveResult res = aiPlayer.move(1, 0, state.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
                    stack.back().hasRight = true;
                    stack.push_back(NodeState{ aiPlayer.x, aiPlayer.y, false, false, false });
                    //SDL_Log("New Node: %d, %d\n", aiPlayer.x, aiPlayer.y);
                    if(wasType == LAVA){
                        state.gameProgress = WINNER;
                        finalTime = SDL_GetTicks();
                        return;
                    }
                }
            }
            else{//Dead end, remove one instead
                int oldX = stack[stack.size() - 2].x;
                int oldY = stack[stack.size() - 2].y;
                MoveResult res = aiPlayer.move(oldX - x, oldY - y, state.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
                    stack.pop_back(); 
                }
            }
        }
    }
}*/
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
/*void handleMove(GameState &state, SDL_Keycode curkey){
    bool moved = false;
    int right = 0, down = 0;
    if((state.gameProgress != PLAYING)){
        return;
    }
    if((curkey == keys[0]) || (curkey == SDLK_W)){//Up
        down--;
        moved = true;
    }
    else if((curkey == keys[3]) || (curkey == SDLK_A)){//Left
        right--;
        moved = true;
    }
    else if((curkey == keys[1]) || (curkey == SDLK_D)){//Right
        right++;
        moved = true;
    }
    else if((curkey == keys[2]) || (curkey == SDLK_S)){//Down
        down++;
        moved = true;
    }      
    if(moved){
        int targetX = state.myPlayer.x + right;
        int targetY = state.myPlayer.y + down;
        BlockType wasType = UNDERGROUND;
        if(inBounds(targetX, targetY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)) {
            wasType= state.blocks[targetY][targetX].gettype();
        }
        MoveResult theMoveResult = state.myPlayer.move(right, down, state.blocks);
        SDL_Log("Player x: %d y: %d\n", state.myPlayer.x, state.myPlayer.y);
        int destX = state.myPlayer.x;
        int destY = state.myPlayer.y;
        if(theMoveResult == MOVE_SUCCESS_BLOCK){//Destroyed a block in one hit
            MIX_SetTrackAudio(track, blockBreakSounds[getRandom(0,1)]);
            MIX_PlayTrack(track, 0);
            if(wasType == LAVA){
                whoWon = 1; //Actual player won!
                state.gameProgress = WINNER;
                finalTime = SDL_GetTicks();
            }
        }
        else if(theMoveResult == MOVE_MULTI_HIT){

            spawnFlyingArrow(state, targetX, targetY, curkey);
            SDL_Log("Key pressed: %s", SDL_GetKeyName(curkey));
        }
        if(theMoveResult != MOVE_BLOCKED){
            for(int i = 3; i > 0; i--) {
                int j = getRandom(0, i);
                int temp = keys[i];
                keys[i] = keys[j];
                keys[j] = temp;
            }
        }
    }
    hasmovedthistouch = true;
}*/
/*void resetGame(GameState &state){
    state.gameProgress = START;
    flyingArrows.clear();
    state.blocks.assign(TOTAL_Y, vector<block>(GRID_X));
    blockTypeSetup(state.blocks);
    state.myPlayer = player(false, PLAYER_START_X, PLAYER_START_Y, 1);
    //state.aiPlayers.clear();
    //state.aiStacks.clear();
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        //state.aiPlayers.push_back(player(true, PLAYER_START_X+1+i, PLAYER_START_Y, i+2));
        vector<NodeState> newStack;
        newStack.push_back(NodeState{PLAYER_START_X + 1 + i, PLAYER_START_Y, false, false, false});
        //state.aiStacks.push_back(newStack);
    }
    for(int z = 0; z < NUM_PATHS_GUARANTEED; z++){
        generatePath(state.blocks, PLAYER_START_Y + 2, TOTAL_Y - LAVA_HEIGHT - 1);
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
void enetSetup(ENetHost *&client){
    if (enet_initialize () != 0)
    {
        fprintf (stderr, "An error occurred while initializing ENet.\n");
        exit(EXIT_FAILURE);
    }
    client = enet_host_create(NULL, 1, 2, 0, 0);
    if (client == NULL)
    {
        fprintf (stderr, "An error occurred while trying to create an ENet client host.\n");
        exit (EXIT_FAILURE);
    }
}
void enetConnect(ENetHost *&client, ENetPeer *&peer){
    ENetEvent netEvent;
    ENetAddress address;
    enet_address_set_host(&address, "127.0.0.1");
    address.port = 1234;
    peer = enet_host_connect (client, &address, 2, 0);    
    if (peer == NULL)
    {
        fprintf (stderr, "No available peers for initiating an ENet connection.\n");
        exit (EXIT_FAILURE);
    }
    if (enet_host_service (client, &netEvent, 5000) > 0 &&
        netEvent.type == ENET_EVENT_TYPE_CONNECT)
    {
        puts ("Connection to server succeeded.");
    }
    else
    {
        enet_peer_reset (peer);
        puts ("Connection to server failed.");
    }
}
void handleFingerDown(SDL_Event event){
    float pressX, pressY;
    int windowX, windowY;
    getWindowSize(windowX, windowY);
    float pixelX = event.tfinger.x * windowX;
    float pixelY = event.tfinger.y * windowY;
    getMouseCoordinates(pixelX, pixelY, pressX, pressY);
    if((cState == MENU) && inBounds(pressX, pressY, startButtonX, startButtonX + startButtonWidth, startButtonY, startButtonY + startButtonHeight) && ((SDL_GetTicks() - startButtonTime) >= startButtonAppears)){//Start playing the game
        enetConnect(client, peer);
        hasmovedthistouch = true;
    }
    else if((state.gameProgress == WINNER) && inBounds(pressX, pressY, restartButtonX, restartButtonX + restartButtonWidth, restartButtonY, restartButtonY + restartButtonHeight)){
        resetGame(state);
        setMode(MENU);
        //if(state.tutorialMode){
        //    state.tutorialMode = false;
        //}
    }
    else if((cState == GAME_MP) && (playerID == 1) && (countdown == -1) && (state.gameProgress == START) && inBounds(pressX, pressY, lobbyButtonX, lobbyButtonX + lobbyButtonWidth, lobbyButtonY, lobbyButtonY + lobbyButtonHeight)){
        SDL_Log("START!");
        vector<uint8_t> beginGame = {(uint8_t)CMSG_START};
        sendPacket(client, beginGame, peer);
    }
    /*else if((state.gameProgress == START) && inBounds(pressX, pressY, tutorialButtonX, tutorialButtonX + tutorialButtonWidth, tutorialButtonY, tutorialButtonY + tutorialButtonHeight) && (state.tutorialMode == false)){
        state.tutorialMode = true;
        startTime = SDL_GetTicks();
    }
    else if((state.gameProgress == START) && inBounds(pressX, pressY, tutorialButtonX, tutorialButtonX + tutorialButtonWidth, tutorialButtonY, tutorialButtonY + tutorialButtonHeight) && (state.tutorialMode == true)){
        state.tutorialMode = false;
        //resetGame();
    }*/
}
void handleRecieve(ENetEvent &netEvent){
    MsgType msg = (MsgType)netEvent.packet->data[0];
    switch(msg){
        case MSG_PLAYER_ID://An id is assigned
            {
                playerID = netEvent.packet->data[1];
                setMode(GAME_MP);
                break;
            }
        case MSG_STATE://Changes to the world or a new player joins
            {
                int oldHowMany = state.players.size();
                int howManyPlayers = netEvent.packet->data[1];
                worldRecieved = true;
                int row = 0;
                int col = 0;
                for(int i = 0; i < howManyPlayers; i++){
                    //player p(false, netEvent.packet->data[(3*i)+2], netEvent.packet->data[(3*i)+3], i+1);
                    int x   = netEvent.packet->data[(3*i)+2];
                    int y   = netEvent.packet->data[(3*i)+3];
                    int dir = netEvent.packet->data[(3*i)+4];
                    if(i >= (int)state.players.size()){//Only add a new player, but later is the case where the player exists, so modify them instead to save work/runtime
                        state.players.push_back(player(false, x, y, i+1));
                    }
                    player &p = state.players[i];
                    if((oldHowMany == howManyPlayers) && (p.x != x || p.y != y)){//Don't do comparisons/updates if players are still joining and the match hasnt even begun yet
                        p.lastanimmove = SDL_GetTicks();
                        if(state.blocks[y][x].gettype() != UNDERGROUND){
                            p.lastmove = SDL_GetTicks();
                        }
                        
                    }
                    p.x = x;
                    p.y = y;
                    p.dir = (player::Direction)dir;
                }      
                state.players.resize(howManyPlayers);          
                for(int i = 2 + (state.players.size() * 3); i < (netEvent.packet->dataLength-2); i++){
                    BlockType t = (BlockType)netEvent.packet->data[i];
                    if(state.blocks[row][col].gettype() != t) state.blocks[row][col].settype(t);
                    col++;
                    if(col == TOTAL_X){
                        col = 0;
                        row++;
                    }
                }
                state.gameProgress = (progress)netEvent.packet->data[(netEvent.packet->dataLength) - 2];
                state.winner = (int)netEvent.packet->data[(netEvent.packet->dataLength) - 1];
                if(state.gameProgress == WINNER){
                    finalTime = SDL_GetTicks(); 
                    SDL_Log("WINNER");
                }
                break;
            }
        case MSG_BEGIN:
            {
                state.gameProgress = PLAYING;
                startTime = SDL_GetTicks();
                countdown = -1;
                break;
            }
        case MSG_COUNTDOWN:
            {
                countdown = netEvent.packet->data[1] + 1;
                break;
            }
    }
    
}
void shuffle(){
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
    shuffle();
    bool running = true;
    SDL_Event event;
    srand(time(NULL));
    //GameState state;
    //resetGame();
    vector<uint8_t> gameMsg;
    /*int playerCt = 4;
    gameMsg.push_back(playerCt);//Player count
    for(int i = 0; i < playerCt; i++){
        gameMsg.push_back((uint8_t)state.myPlayer.x);
        gameMsg.push_back((uint8_t)state.myPlayer.y);
        gameMsg.push_back((uint8_t)state.myPlayer.currentAct);
        gameMsg.push_back((uint8_t)state.myPlayer.dir);
    }
    for(int row = 0; row < TOTAL_Y; row++){
        for(int col = 0; col < TOTAL_X; col++){
            gameMsg.push_back((uint8_t)state.blocks[row][col].gettype());
        }
    }
    sendPacket(client, peer, gameMsg);*/
    resetGame(state);
    setMode(MENU);
    while (running) { 
        while (enet_host_service(client, &netEvent, 0) > 0) {
            switch (netEvent.type) {
                case ENET_EVENT_TYPE_CONNECT: break;
                case ENET_EVENT_TYPE_RECEIVE: 
                    {
                        handleRecieve(netEvent);
                        enet_packet_destroy(netEvent.packet); 
                        break;
                    }
                case ENET_EVENT_TYPE_DISCONNECT: 
                    {
                        peer = nullptr;
                        if(state.gameProgress != WINNER){
                            resetGame(state);
                            setMode(MENU);
                        }
                        break;
                    }
            }
        }
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if(event.type == SDL_EVENT_FINGER_UP){
                hasmovedthistouch = false;
            }
            if(event.type == SDL_EVENT_FINGER_DOWN){
                handleFingerDown(event);
            }
            if ((state.gameProgress == PLAYING) && ((event.type == SDL_EVENT_KEY_DOWN) || (event.type == SDL_EVENT_FINGER_MOTION))){
                SDL_Keycode curkey; 
                    if(event.type == SDL_EVENT_KEY_DOWN){
                    curkey = event.key.key;
                    if (curkey == SDLK_ESCAPE) {
                        SDL_Log("Quit");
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
                        shuffle();
                        bool validMove = false;
                        int targetX = me().x + right;
                        int targetY = me().y + down;
                        BlockType t;
                        if(inBounds(targetX, targetY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
                            t = state.blocks[targetY][targetX].gettype();
                            validMove = ((t != BEDROCK) && (t != EMPTY));
                        }
                        if(validMove){
                            if((rand() % 100) < chanceOfMultiBlock){//Multiple hits
                                if(t != UNDERGROUND){
                                    playHitSound();
                                }
                                spawnFlyingArrow(me().x + right, me().y + down, curkey);
                            }
                            else{
                                if(t != UNDERGROUND){
                                    playBreakSound();
                                }
                                sendPacket(client, moveRequest, peer);
                            }
                        }
                        
                    }
                    //handleMove(state, curkey);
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
                        //handleMove(state, curkey);
                    }
                }
            }
        }
        clearScreen();
        updatePlayers();
        drawAll(cState);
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