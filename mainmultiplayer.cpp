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
using namespace std;
ENetHost *client;
ENetPeer *peer;
SDL_Renderer* renderer = nullptr;
SDL_Window* window = nullptr;
MIX_Mixer* mixer = nullptr;
MIX_Track* track = nullptr;
SDL_Texture *titleTexture;
SDL_Texture *startTexture;
SDL_Texture *backTexture;
SDL_Texture *tutorialTexture;
MIX_Audio* blockBreakSounds[] = {nullptr, nullptr};
MIX_Audio* blockHitSound;
TTF_Font* font = nullptr;
TTF_Font* smallerFont = nullptr;
Uint64 startTime = 0; 
Uint64 finalTime = 0;
Uint64 startButtonTime = 0;
float startButtonWidth = 0, startButtonHeight = 0, startButtonX = 0, startButtonY = 0;
float restartButtonWidth = 0, restartButtonHeight = 0, restartButtonX = 0, restartButtonY = 0;
float tutorialButtonWidth = 0, tutorialButtonHeight = 0, tutorialButtonX = 0, tutorialButtonY = 0;
float curTitleY;
bool hasmovedthistouch = false;
float cellSize = INITIAL_WINDOW_WIDTH / GRID_X;
float logicalHeight = GRID_Y * cellSize;
float logicalWidth = GRID_X * cellSize;
int playerID;
int countdown = -1;
bool worldRecieved = false;
float lobbyButtonWidth = 0, lobbyButtonHeight = 0, lobbyButtonX = 0, lobbyButtonY = 0;
player& me(GameState &state){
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
struct FlyingArrow {
    float x, y, dx, dy;
    Uint64 startTime;   
    SDL_Texture *whichKey;
};
vector<FlyingArrow> flyingArrows;
void drawPlayer(GameState &state){
    for(int i = 0; i < state.players.size(); i++){
        state.players[i].render(renderer, cellSize, me(state).y);
    }
}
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
void drawGrid(GameState &state){
    int TOTAL_Y = state.blocks.size();
    int downDistance = me(state).y - PLAYER_START_Y;
    for(int row = downDistance; row < downDistance + GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            if(!inBounds(col, row, 0, GRID_X, 0, TOTAL_Y)){
                continue;
            }
            state.blocks[row][col].render(renderer, (col * cellSize), ((row - downDistance) * cellSize), cellSize);
        }     
    }
}
void drawArrows(GameState &state){
    if(state.gameProgress != PLAYING){
        return;
    }
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < NUM_KEYS; i++){
        int adjacentX = me(state).x + xOffsets[i];
        int adjacentY = me(state).y + yOffsets[i];
        if(!inBounds(adjacentX, adjacentY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
            continue;
        }
        if(state.blocks[adjacentY][adjacentX].gettype() == BEDROCK){
            continue;
        }
        float screenX = (adjacentX * cellSize);
        float screenY = ((adjacentY - (me(state).y- PLAYER_START_Y)) * cellSize);
        SDL_FRect rect = {screenX, screenY, cellSize, cellSize};
        SDL_RenderTexture(renderer, keyTextures[keys[i]], NULL, &rect);
    }
}
float drawSomeText(const string &text, TTF_Font *font, float TEXT_X, float TEXT_Y){
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface* textSurface = TTF_RenderText_Solid(font, text.c_str(), strlen(text.c_str()), white);
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_FRect textRect = {TEXT_X, TEXT_Y, (float)textSurface->w, (float)textSurface->h};
    SDL_RenderTexture(renderer, textTexture, NULL, &textRect);
    float height = textSurface->h;
    SDL_DestroySurface(textSurface);
    SDL_DestroyTexture(textTexture);
    return height;
}
void drawCountdown(){
    if(countdown != -1){
        drawSomeText(to_string(countdown).c_str(), font, logicalWidth/2.0f, logicalHeight/2.0f);
    }
}
void drawStartGame(GameState &state){
    if((state.gameProgress == PLAYING) || (countdown != -1)){
        return;
    }
    lobbyButtonWidth = logicalWidth / 4.0f;
    lobbyButtonHeight = logicalHeight / 16.0f;
    lobbyButtonX = (logicalWidth - lobbyButtonWidth) / 2;
    lobbyButtonY = (logicalHeight/3.0f);
    SDL_FRect lobbyRect = {lobbyButtonX, lobbyButtonY, lobbyButtonWidth, lobbyButtonHeight};
    SDL_RenderTexture(renderer, startTexture, NULL, &lobbyRect);
}
void drawHud(GameState &state){
    if(state.gameProgress == START){
        return;
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    Uint64 currentTime;
    if(state.gameProgress == PLAYING){ 
        currentTime = SDL_GetTicks();
    }
    else{
        currentTime = finalTime;
    }
    Uint64 elapsed = currentTime - startTime;
    Uint64 whatMinutes = elapsed/60000;
    Uint64 whatSeconds = (elapsed/1000)%60;
    Uint64 whatMilliseconds = elapsed%1000;
    //float rightX = logicalWidth - GAP_X - (6*cellSize); 
    string timeText = to_string(whatMinutes) + ":" + to_string(whatSeconds) + ":" + to_string(whatMilliseconds);
    //string pointstext = "Points: " + to_string(state.myPlayer.points);
    if(state.gameProgress != WINNER){
        //float height = drawSomeText(pointstext, font, 0, 0);
        drawSomeText(timeText, font, 0, 0);
    }
    else{
        string winnerText = "Player " + to_string(state.winner) + " wins!";
        int winTextHeight = drawSomeText(winnerText, font, (logicalWidth/8.0f), (logicalHeight/3.0f));
        //int winPointsHeight = drawSomeText(pointstext, font, (logicalWidth/3.0f), (logicalHeight/3.0f) + winTextHeight);
        int winTimerHeight = drawSomeText(timeText, font, (logicalWidth/4.0f), (logicalHeight/3.0f)+(winTextHeight)*1.5);
        restartButtonWidth = logicalWidth / 4.0f;
        restartButtonHeight = logicalHeight / 16.0f;
        restartButtonX = (logicalWidth - restartButtonWidth) / 2;
        restartButtonY = (logicalHeight/3.0f) + (winTextHeight *1.5f) + (winTimerHeight * 4.0f);
        SDL_FRect restartRect = {restartButtonX, restartButtonY, restartButtonWidth, restartButtonHeight};
        SDL_RenderTexture(renderer, startTexture, NULL, &restartRect);
    }
}
void updateMovingArrows(GameState &state){
    Uint64 currentTime = SDL_GetTicks();
    for(int i = flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - flyingArrows[i].startTime) > 1000) {
            flyingArrows.erase(flyingArrows.begin() + i);
        }
    }
}
void drawMovingArrows(GameState &state){
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < flyingArrows.size(); i++){
        flyingArrows[i].x += flyingArrows[i].dx;
        flyingArrows[i].y += flyingArrows[i].dy;
        SDL_FRect rect = {flyingArrows[i].x, flyingArrows[i].y, cellSize, cellSize};
        SDL_RenderTexture(renderer, flyingArrows[i].whichKey, NULL, &rect);
    }
};
void drawTitleScreen(GameState &state){
    if(state.gameProgress != START){
        return;
    }
    float titleWidth = 1.8f * logicalWidth / 2.0f;
    float titleHeight = 1.8f *logicalHeight / 8.0f;
    float titleX = (logicalWidth - titleWidth) / 2;
    float titleY = (logicalHeight / 2) - 200;
    SDL_FRect titleRect = {titleX, curTitleY, titleWidth, titleHeight};
    if(!state.tutorialMode){
        SDL_RenderTexture(renderer, titleTexture, NULL, &titleRect);
    }
    else{
        string helptext = "The goal of Dig or Die is to\nreach the bottom of the world\nSwipe the corresponding\ndirection of the block you want\nto travel to or press the\ncorresponding arrow key";
        istringstream stream(helptext);
        string line;
        int add = 0;
        while(getline(stream, line, '\n')){
            float res = drawSomeText(line, smallerFont, logicalWidth/40, (logicalHeight/4) + add);
            add += (smallerFontSize*2);
        }
    }
    if(curTitleY < titleY){
        curTitleY += titleY * 30 / 234;
        return;
    }
    if(startButtonTime == 0){
        startButtonTime = SDL_GetTicks();
    }
    
    if((SDL_GetTicks() - startButtonTime) < startButtonAppears){
        return;
    }
    //Now draw start button
    startButtonWidth = 2.8f * logicalWidth / 4.0f;
    startButtonHeight = 2.8f * logicalHeight / 16.0f;
    startButtonX = (logicalWidth - startButtonWidth) / 2;
    startButtonY = titleY + titleHeight + (logicalHeight / 7.0f);
    SDL_FRect startRect = {startButtonX, startButtonY, startButtonWidth, startButtonHeight};
    SDL_RenderTexture(renderer, startTexture, NULL, &startRect);
    tutorialButtonWidth = 1.0f * logicalWidth / 4.0f;
    tutorialButtonHeight = 1.0f * logicalHeight / 16.0f;
    tutorialButtonX = 0;
    tutorialButtonY = 0;
    
    if(!state.tutorialMode){
        SDL_FRect tutorialRect = {tutorialButtonX, tutorialButtonY, tutorialButtonWidth, tutorialButtonHeight};
        SDL_RenderTexture(renderer, tutorialTexture, NULL, &tutorialRect);
    }
    else{
        SDL_FRect tutorialRect = {tutorialButtonX, tutorialButtonY, tutorialButtonWidth, tutorialButtonHeight};
        SDL_RenderTexture(renderer, backTexture, NULL, &tutorialRect);
    }
}
void drawAll(GameState &state, clientState cState){
    if(cState == MENU){
        drawTitleScreen(state);
    }
    else if(cState == GAME_MP){
        drawGrid(state);
        drawPlayer(state);
        //drawAI(state);
        drawArrows(state);
        drawHud(state);
        updateMovingArrows(state);
        drawMovingArrows(state);
        drawCountdown();
        drawStartGame(state);
    }
}
void loadtextures(){
    const char *keyFileNames[] = {"textures/arrows/upBlock.bmp", "textures/arrows/downBlock.bmp", "textures/arrows/leftBlock.Bmp", "textures/arrows/rightBlock.bmp"};
    for(int i = 0; i < NUM_KEYS; i++){
        SDL_Texture* keyicon = nullptr;
        SDL_Surface *keysurface = SDL_LoadBMP(keyFileNames[i]);
        keyicon = SDL_CreateTextureFromSurface(renderer, keysurface);
        keyTextures[keys[i]] = keyicon;
        SDL_DestroySurface(keysurface);
    }
    const char *base= "textures/players/player";
    const char *suffixes[] = {"_stand.bmp", "_fall.bmp", "_dig.bmp"};
    for(int i = 0; i < (NUM_AI_PLAYERS + 1); i++){
        for(int j = 0; j < 3; j++){
            string filename = base + to_string(i+1) + suffixes[j];
            SDL_Surface *surface = SDL_LoadBMP(filename.c_str());
            player::playerTextures[i][j] = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_DestroySurface(surface);
        }
    }
    const char *blockFileNames[] = {"textures/blocks/empty.bmp", "textures/blocks/dirt.bmp", "textures/blocks/stone.bmp", "textures/blocks/iron.bmp", "textures/blocks/gold.bmp", "textures/blocks/bedrock.bmp", "textures/blocks/fence.bmp", "textures/blocks/legendary.bmp", "textures/blocks/lava.bmp", "textures/blocks/underground.bmp", "textures/blocks/gravel.bmp"} ;
    for(int i = 0; i < NUM_BLOCK_TYPES; i++){
        SDL_Surface *surface = SDL_LoadBMP(blockFileNames[i]);
        block::textures[i] = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_SetTextureScaleMode(block::textures[i], SDL_SCALEMODE_NEAREST);
        SDL_DestroySurface(surface);
    }
    SDL_Surface *titleSurface = SDL_LoadBMP("Textures/title.bmp");
    if(!titleSurface){
        SDL_Log("Failed to load title: %s", SDL_GetError());
    }
    titleTexture = SDL_CreateTextureFromSurface(renderer, titleSurface);
    if(!titleTexture){
        SDL_Log("Failed to create title texture: %s", SDL_GetError());
    }
    SDL_DestroySurface(titleSurface);
    SDL_Surface *startSurface = SDL_LoadBMP("Textures/start.bmp");
    if(!startSurface){
        SDL_Log("Failed to load start: %s", SDL_GetError());
    }
    startTexture = SDL_CreateTextureFromSurface(renderer, startSurface);
    if(!startTexture){
        SDL_Log("Failed to create title texture: %s", SDL_GetError());
    }
    SDL_DestroySurface(startSurface);
    SDL_Surface *backSurface = SDL_LoadBMP("Textures/back.bmp");
    if(!backSurface){
        SDL_Log("Failed to load start: %s", SDL_GetError());
    }
    backTexture = SDL_CreateTextureFromSurface(renderer, backSurface);
    if(!backTexture){
        SDL_Log("Failed to create backtexture: %s", SDL_GetError());
    }
    SDL_DestroySurface(backSurface);
    SDL_Surface *tutorialSurface = SDL_LoadBMP("Textures/tutorial.bmp");
    if(!tutorialSurface){
        SDL_Log("Failed to load tutorial: %s", SDL_GetError());
    }
    tutorialTexture = SDL_CreateTextureFromSurface(renderer, tutorialSurface);
    if(!tutorialTexture){
        SDL_Log("Failed to create tutorialtexture: %s", SDL_GetError());
    }
    SDL_DestroySurface(backSurface);
}
void loadMusic(){
    if (!MIX_Init()) {
    SDL_Log("Couldn't initialize SDL_mixer: %s", SDL_GetError());
    }
    mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!mixer) {
        SDL_Log("Couldn't create mixer: %s", SDL_GetError());
    }
    blockBreakSounds[0] = MIX_LoadAudio(mixer, "Sounds/blockBreak1.wav", false);
    blockBreakSounds[1] = MIX_LoadAudio(mixer, "Sounds/blockBreak2.wav", false);
    blockHitSound = MIX_LoadAudio(mixer, "Sounds/blockHit.mp3", false);
    track = MIX_CreateTrack(mixer);
}
void loadFonts(){
    if (!TTF_Init()) {
        SDL_Log("TTF_Init failed: %s", SDL_GetError());
        return;
    }
    font = TTF_OpenFont("fonts/PRESSSTART.ttf", fontSize);
    if (!font) {
        SDL_Log("Failed to load font: %s", SDL_GetError());
    }
    smallerFont = TTF_OpenFont("fonts/PRESSSTART.ttf", smallerFontSize);
    if (!smallerFont) {
        SDL_Log("Failed to load font: %s", SDL_GetError());
    }
}
void loadAll(){
    loadMusic();
    loadFonts();
    loadtextures();
}
void updatePlayers(GameState &state){\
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
void spawnFlyingArrow(GameState &state, int targetX, int targetY, SDL_Keycode curkey){           
    FlyingArrow newArrow;
    int downDistance = me(state).y - PLAYER_START_Y;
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
void handleFingerDown(GameState &state, SDL_Event event){
    float pressX, pressY;
    int windowX, windowY;
    SDL_GetWindowSize(window, &windowX, &windowY);
    float pixelX = event.tfinger.x * windowX;
    float pixelY = event.tfinger.y * windowY;
    SDL_RenderCoordinatesFromWindow(renderer, pixelX, pixelY, &pressX, &pressY);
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
    else if((cState == GAME_MP) && (playerID == 1) && inBounds(pressX, pressY, lobbyButtonX, lobbyButtonX + lobbyButtonWidth, lobbyButtonY, lobbyButtonY + lobbyButtonHeight)){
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
        //resetGame(state);
    }*/
}
void handleRecieve(ENetEvent &netEvent, GameState &state){
    MsgType msg = (MsgType)netEvent.packet->data[0];
    switch(msg){
        case MSG_PLAYER_ID://First ever packet
            {
                playerID = netEvent.packet->data[1];
                setMode(GAME_MP);
                break;
            }
        case MSG_STATE:
            {
                int oldHowMany = state.players.size();
                int howManyPlayers = netEvent.packet->data[1];
                worldRecieved = true;
                int row = 0;
                int col = 0;
                for(int i = 0; i < howManyPlayers; i++){
                    player p(false, netEvent.packet->data[(3*i)+2], netEvent.packet->data[(3*i)+3], i+1);
                    if(oldHowMany == howManyPlayers){//Don't do comparisons/updates if players are still joining and the match hasnt even begun yet
                        int oldX = state.players[i].x, oldY = state.players[i].y;
                        if(p.x != oldX || p.y != oldY){
                            p.lastanimmove = SDL_GetTicks();
                            if(state.blocks[p.y][p.x].gettype() != UNDERGROUND){
                                p.lastmove = SDL_GetTicks();
                            }
                        }
                    }
                    if(i < state.players.size()){
                        state.players[i] = p;
                    }
                    else{
                        state.players.push_back(p);
                    }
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
                state.winner = (progress)netEvent.packet->data[(netEvent.packet->dataLength) - 1];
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
            }
    }
    
}
int main(int argc, char* argv[]) {
    ENetEvent netEvent;
    enetSetup(client);
    SDL_Init(SDL_INIT_VIDEO);
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    window = SDL_CreateWindow("Dig or Die", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderLogicalPresentation(renderer, logicalWidth, logicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    loadAll();
    for(int i = 3; i > 0; i--) {//Shuffle
        int j = getRandom(0, i);
        int temp = keys[i];
        keys[i] = keys[j];
        keys[j] = temp;
    }
    bool running = true;
    SDL_Event event;
    srand(time(NULL));
    //GameState state;
    //resetGame(state);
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
    GameState state;
    resetGame(state);
    setMode(MENU);
    while (running) { 
        while (enet_host_service(client, &netEvent, 0) > 0) {
            switch (netEvent.type) {
                case ENET_EVENT_TYPE_CONNECT: break;
                case ENET_EVENT_TYPE_RECEIVE: 
                    {
                        handleRecieve(netEvent, state);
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
                handleFingerDown(state, event);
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
                        for(int i = 3; i > 0; i--) {//Shuffle
                            int j = getRandom(0, i);
                            int temp = keys[i];
                            keys[i] = keys[j];
                            keys[j] = temp;
                        }
                        bool validMove = false;
                        int targetX = me(state).x + right;
                        int targetY = me(state).y + down;
                        if(inBounds(targetX, targetY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
                            BlockType t = state.blocks[targetY][targetX].gettype();
                            validMove = ((t != BEDROCK) && (t != EMPTY));
                        }
                        if(validMove){
                            if((rand() % 100) < chanceOfMultiBlock){//Multiple hits
                                MIX_SetTrackAudio(track, blockHitSound);
                                MIX_PlayTrack(track, 0);
                                spawnFlyingArrow(state, me(state).x + right, me(state).y + down, curkey);
                            }
                            else{
                                MIX_SetTrackAudio(track, blockBreakSounds[getRandom(0,1)]);
                                MIX_PlayTrack(track, 0);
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
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        updatePlayers(state);
        drawAll(state, cState);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    for(int i = 0; i < NUM_AI_PLAYERS + 1; i++){
        for(int j = 0; j < 2; j++){
            SDL_DestroyTexture(player::playerTextures[i][j]);
        }
    }
    for(int i = 0; i < 1+NUM_BLOCK_TYPES; i++){
        SDL_DestroyTexture(block::textures[i]);
    }
    for(int i = 0; i < NUM_KEYS; i++){
    SDL_DestroyTexture(keyTextures[keys[i]]);  // Use keys[i], not i
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    MIX_Quit();
    SDL_Quit();
    enet_host_destroy(client);
    atexit (enet_deinitialize);
    return 0;
}