#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <unordered_map>
#include "block.h"
#include "player.h"
#include "config.h"
using namespace std;
SDL_Renderer* renderer = nullptr;
SDL_Window* window = nullptr;
MIX_Mixer* mixer = nullptr;
MIX_Track* track = nullptr;
SDL_Texture* playertextures[4];
SDL_Texture *titleTexture;
SDL_Texture *startTexture;
MIX_Audio* blockBreakSounds[] = {nullptr, nullptr};
MIX_Audio* blockHitSound;
TTF_Font* font = nullptr;
Uint64 startTime = 0; 
Uint64 finalTime = 0;
Uint64 startButtonTime = 0;
float startButtonWidth = 0;
float startButtonHeight = 0;
float startButtonX = 0;
float startButtonY = 0;
float curTitleY = 0;
bool fingerdown = false;
struct NodeState {
    int x, y;
    bool hasDown, hasLeft, hasRight;
};
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
const char* soundNames[] = {"Sounds/blockBreak1.wav", "Sounds/blockBreak2.wav"};
unordered_map<SDL_Keycode, SDL_Texture*> keyTextures;
enum progress {
    START,
    PLAYING,
    WINNER
};
struct FlyingArrow {
    float x, y, dx, dy;
    Uint64 startTime;   
    SDL_Texture *whichKey;
};
struct GameState{
    progress gameProgress = START;
    vector<vector<block>> blocks;
    vector<FlyingArrow> flyingArrows;
    player myPlayer;
    vector<player> aiPlayers;
    vector<vector<NodeState>> aiStacks;
};
bool inBounds(int x, int y, int minX, int maxX, int minY, int maxY) {
    return ((x >= minX) && (x < maxX) && (y >= minY) && (y < maxY));
}
int getRandom(int lower, int upper){
    return (rand() % (upper+1-lower)) + lower;
}
void drawPlayer(GameState &state, float GAP_X, float GAP_Y, float cellSize){
    state.myPlayer.render(renderer, GAP_X, GAP_Y, cellSize, state.myPlayer.y);
    for(auto &aiPlayer : state.aiPlayers) {
        if((aiPlayer.y - state.myPlayer.y) < STOP_RENDERING_AI){
            aiPlayer.render(renderer, GAP_X, GAP_Y, cellSize, state.myPlayer.y);
        }
    }
    
    //SDL_FRect rect = {GAP_X + (myPlayer->x* cellSize), GAP_Y + ((myPlayer->y-min(GRID_Y, (myPlayer->y- PLAYER_START_Y))) * cellSize), cellSize, cellSize};
    //SDL_RenderTexture(renderer, texture, NULL, &rect);
}
void drawGrid(GameState &state, float GAP_X, float GAP_Y, float cellSize){
    int TOTAL_Y = state.blocks.size();
    int downDistance = state.myPlayer.y - PLAYER_START_Y;
    for(int row = downDistance; row < downDistance + GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            if(!inBounds(col, row, 0, GRID_X, 0, TOTAL_Y)){
                continue;
            }
            state.blocks[row][col].render(renderer, GAP_X + (col * cellSize), GAP_Y + ((row - downDistance) * cellSize), cellSize);
        }     
    }
}
void drawArrows(GameState &state, float GAP_X, int GAP_Y, float cellSize){
    if(state.gameProgress == WINNER){
        return;
    }
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < NUM_KEYS; i++){
        int adjacentX = state.myPlayer.x + xOffsets[i];
        int adjacentY = state.myPlayer.y + yOffsets[i];
        if(!inBounds(adjacentX, adjacentY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
            continue;
        }
        if(state.blocks[adjacentY][adjacentX].gettype() == BEDROCK){
            continue;
        }
        float screenX = GAP_X + (adjacentX * cellSize);
        float screenY = GAP_Y + ((adjacentY - (state.myPlayer.y- PLAYER_START_Y)) * cellSize);
        SDL_FRect rect = {screenX, screenY, cellSize, cellSize};
        SDL_RenderTexture(renderer, keyTextures[keys[i]], NULL, &rect);
    }
}
void drawSomeText(const string &text, TTF_Font *font, float TEXT_X, float TEXT_Y){
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface* textSurface = TTF_RenderText_Solid(font, text.c_str(), strlen(text.c_str()), white);
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_FRect textRect = {TEXT_X, TEXT_Y, (float)textSurface->w, (float)textSurface->h};
    SDL_RenderTexture(renderer, textTexture, NULL, &textRect);
    SDL_DestroySurface(textSurface);
    SDL_DestroyTexture(textTexture);
}
void drawHud(GameState &state, float GAP_X, float GAP_Y, float cellSize, int windowWidth, int windowHeight){
    if(state.gameProgress == START){
        return;
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    string pointstext = "Points: " + to_string(state.myPlayer.points);
    drawSomeText(pointstext, font, GAP_X, GAP_Y);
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
    //float rightX = windowWidth - GAP_X - (6*cellSize); 
    string timeText = to_string(whatMinutes) + ":" + to_string(whatSeconds) + ":" + to_string(whatMilliseconds);
    if(state.gameProgress != WINNER){
        drawSomeText(timeText, font, GAP_X, GAP_Y + fontSize);

    }
    else{
        drawSomeText(timeText, font, windowWidth/3.0f, windowHeight/3.0f);
    }
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}
/*void drawButtons(SDL_Renderer *renderer, float GAP_X, float GAP_Y){
    SDL_FRect playButton = {GAP_X, GAP_Y, 200, 60};
    SDL_SetRenderDrawColor(renderer, 60, 180, 75, 255);
    SDL_RenderFillRect(renderer, &playButton);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_RenderDebugText(renderer, 150, 120, "PLAY");
}*/
void updateMovingArrows(GameState &state){
    Uint64 currentTime = SDL_GetTicks();
    for(int i = state.flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - state.flyingArrows[i].startTime) > 1000) {
            state.flyingArrows.erase(state.flyingArrows.begin() + i);
        }
    }
}
void drawMovingArrows(GameState &state, float cellSize){
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < state.flyingArrows.size(); i++){
        state.flyingArrows[i].x += state.flyingArrows[i].dx;
        state.flyingArrows[i].y += state.flyingArrows[i].dy;
        SDL_FRect rect = {state.flyingArrows[i].x, state.flyingArrows[i].y, cellSize, cellSize};
        SDL_RenderTexture(renderer, state.flyingArrows[i].whichKey, NULL, &rect);
    }
}
void drawTitleScreen(GameState &state, int windowWidth, int windowHeight, float GAP_X, float GAP_Y){
    if(state.gameProgress != START){
        return;
    }
    if(curTitleY == 0){
        curTitleY = GAP_Y;
    }
    float titleWidth = (windowWidth - (2 * GAP_X)) / 2.0f;
    float titleHeight = (windowHeight - (2 * GAP_Y)) / 8.0f;
    float titleX = (windowWidth - titleWidth) / 2;
    float titleY = (windowHeight - titleHeight) / 2;
    SDL_FRect titleRect = {titleX, curTitleY, titleWidth, titleHeight};
    SDL_RenderTexture(renderer, titleTexture, NULL, &titleRect);
    if(curTitleY < titleY){
        curTitleY += (titleY - GAP_Y) * 10 / 234;
        return;
    }
    if(startButtonTime == 0){
        startButtonTime = SDL_GetTicks();
    }
    
    if((SDL_GetTicks() - startButtonTime) < startButtonAppears){
        return;
    }
    //Now draw start button
    startButtonWidth = (windowWidth - (2 * GAP_X)) / 4.0f;
    startButtonHeight = (windowHeight - (2 * GAP_Y)) / 16.0f;
    startButtonX = (windowWidth - startButtonWidth) / 2;
    startButtonY = titleY + titleHeight + (windowWidth - (2 * GAP_X)) / 10.0f;
    SDL_FRect startRect = {startButtonX, startButtonY, startButtonWidth, startButtonHeight};
    SDL_RenderTexture(renderer, startTexture, NULL, &startRect);
}
void drawAll(GameState &state, int windowWidth, int windowHeight){
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    drawGrid(state, GAP_X, GAP_Y, cellSize);
    drawPlayer(state, GAP_X, GAP_Y, cellSize);
    drawArrows(state, GAP_X, GAP_Y, cellSize);
    drawHud(state, GAP_X, GAP_Y, cellSize, windowWidth, windowHeight);
    //drawButtons(renderer, GAP_X, GAP_Y);
    updateMovingArrows(state);
    drawMovingArrows(state, cellSize);
    drawTitleScreen(state, windowWidth, windowHeight, GAP_X, GAP_Y);
}
void generateBranch(vector<vector<block>>& blocks, int startX, int startY, int maxLength){//Start at start, maxdepth is not relative to start
    int movecounter = 0;
    int randnum = getRandom(0, 1);
    int PATH_X = startX;
    int PATH_Y = startY;
    if(randnum == 0){//Left
        while(movecounter < maxLength){
            if(PATH_X > 0){
                PATH_X--;
                movecounter++;
            }
            else{
                break;
            }
            if((getRandom(0, 99)) < chanceOfNormalBlock){
                blocks[PATH_Y][PATH_X].settype(BlockType(getRandom(1, 4)));
            }
            else{
                blocks[PATH_Y][PATH_X].settype(LEGENDARY);
            }
        }
    }
    else{//Right
        while(movecounter < maxLength){
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
                movecounter++;
            }
            else{
                break;
            }
            if((getRandom(0, 99)) < chanceOfNormalBlock){
                blocks[PATH_Y][PATH_X].settype(BlockType(getRandom(1, 4)));
            }
            else{
                blocks[PATH_Y][PATH_X].settype(LEGENDARY);
            }
        }
    }
    for(int i = 0; i < maxLength; i++){
        if((getRandom(0, 99)) < chanceOfNormalBlock){
            blocks[PATH_Y][PATH_X].settype(BlockType(getRandom(1, 4)));
        }
        else{
            blocks[PATH_Y][PATH_X].settype(LEGENDARY);
        }
        int randnum = getRandom(0, TOTAL_WEIGHT-1);
        if(randnum < WEIGHT_LEFT){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < WEIGHT_LEFT + WEIGHT_RIGHT){//Right
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
            }
        }
        else{
            PATH_Y++;
        }
    }
}
void generatePath(vector<vector<block>>& blocks, int startY, int maxDepth){//Start at start, maxdepth is not relative to start
    int PATH_X = getRandom(0, GRID_X-1); //Make random
    int PATH_Y = startY;
    while(PATH_Y <= maxDepth){
        if((getRandom(0, 99)) < chanceOfNormalBlock){
            blocks[PATH_Y][PATH_X].settype(BlockType(getRandom(1, 4)));
        }
        else{
            blocks[PATH_Y][PATH_X].settype(LEGENDARY);
        }
        if(getRandom(0, 9) == 0){
            generateBranch(blocks, PATH_X, PATH_Y, BRANCH_LENGTH);

        }
        int randnum = getRandom(0, TOTAL_WEIGHT-1);
        if(randnum < WEIGHT_LEFT){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < WEIGHT_LEFT + WEIGHT_RIGHT){//Right
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
            }
        }
        else{
            PATH_Y++;
        }
    }
}
void blockTypeSetup(vector<vector<block>>& blocks){
    int TOTAL_Y = blocks.size();
    int TOTAL_X = blocks[0].size();
    for(int row = 0; row < TOTAL_Y; row++){
        for(int col = 0; col < TOTAL_X; col++){
            if(row < (GROUND_START_Y-1)){
                blocks[row][col].settype(EMPTY);
            }
            else if(row == (GROUND_START_Y-1)){
                blocks[row][col].settype(FENCE);
            }
            else if(row < (TOTAL_Y-LAVA_HEIGHT)){
                blocks[row][col].settype(BEDROCK);
            }
            else{
                blocks[row][col].settype(LAVA);
            }
        }
    }
}
void loadtextures(){
    const char *keyFileNames[] = {"Textures/upBlock.bmp", "Textures/downBlock.bmp", "Textures/leftBlock.Bmp", "Textures/rightBlock.bmp"};
    for(int i = 0; i < NUM_KEYS; i++){
        SDL_Texture* keyicon = nullptr;
        SDL_Surface *keysurface = SDL_LoadBMP(keyFileNames[i]);
        keyicon = SDL_CreateTextureFromSurface(renderer, keysurface);
        keyTextures[keys[i]] = keyicon;
        SDL_DestroySurface(keysurface);
    }
    const char *playerFileNames[] = {"Textures/alien.bmp", "Textures/alien2.bmp", "Textures/alien3.bmp", "Textures/alien4.bmp"};
    for(int i = 0; i < 1+NUM_AI_PLAYERS; i++){
        SDL_Surface *surface = SDL_LoadBMP(playerFileNames[i]);
        playertextures[i] = SDL_CreateTextureFromSurface(renderer, surface);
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
void loadFont(){
    if (!TTF_Init()) {
        SDL_Log("TTF_Init failed: %s", SDL_GetError());
        return;
    }
    font = TTF_OpenFont("C:/Windows/Fonts/comic.ttf", fontSize);
    if (!font) {
        SDL_Log("Failed to load font: %s", SDL_GetError());
    }
}
void loadAll(){
    loadMusic();
    loadFont();
    loadtextures();
}
void updateAI(GameState &state){
    if(state.gameProgress != PLAYING){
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
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_EMPTY)){
                    stack.back().hasDown = true;
                    stack.push_back(NodeState{ aiPlayer.x, aiPlayer.y, false, false, false });
                    //SDL_Log("New Node: %d, %d\n", aiPlayer.x, aiPlayer.y);
                    if(wasType == LAVA){
                        state.gameProgress = WINNER;
                        finalTime = SDL_GetTicks();
                        return;
                    }
                }
            }
            else if(!stack.back().hasLeft && inBounds(x-1, y, 0, GRID_X, 0, TOTAL_Y) && (state.blocks[y][x-1].gettype() != BEDROCK) && ((prevNode.x != (x-1)) || (prevNode.y != (y)))){
                BlockType wasType = state.blocks[y][x-1].gettype();
                MoveResult res = aiPlayer.move(-1, 0, state.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_EMPTY)){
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
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_EMPTY)){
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
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_EMPTY)){
                    stack.pop_back(); 
                }
            }
        }
    }
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    window = SDL_CreateWindow("My Game", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);
    loadAll();
    bool running = true;
    SDL_Event event;
    srand(time(NULL));
    GameState state;
    state.blocks = vector<vector<block>>(TOTAL_Y, vector<block>(GRID_X));
    blockTypeSetup(state.blocks);
    state.myPlayer = player(false, PLAYER_START_X, PLAYER_START_Y, playertextures[0]);
    //stack.push_back(NodeState{PLAYER_START_X + 1, PLAYER_START_Y, false, false, false });
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        state.aiPlayers.push_back(player(true, PLAYER_START_X+1+i, PLAYER_START_Y, playertextures[i+1]));
        vector<NodeState> newStack;
        newStack.push_back(NodeState{PLAYER_START_X + 1 + i, PLAYER_START_Y, false, false, false});
        state.aiStacks.push_back(newStack);
    }
    for(int z = 0; z < NUM_PATHS_GUARANTEED; z++){
        generatePath(state.blocks, PLAYER_START_Y + 1, TOTAL_Y - LAVA_HEIGHT - 1);
    } 
    /*for(int z = 0; z < NUM_PATHS_FAKE; z++){
        generatePath(state.blocks, PLAYER_START_Y + 1, PLAYER_START_Y + 1 + 4);
    }*/
    for(int i = 3; i > 0; i--) {//Shuffle
        int j = getRandom(0, i);
        int temp = keys[i];
        keys[i] = keys[j];
        keys[j] = temp;
    }
    while (running) {
        int windowWidth, windowHeight;
        SDL_GetWindowSize(window, &windowWidth, &windowHeight);
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if(event.type == SDL_EVENT_FINGER_UP){
                fingerdown = false;
            }
            if(event.type == SDL_EVENT_FINGER_DOWN){
                int pressX = event.tfinger.x * windowWidth, pressY = event.tfinger.y * windowHeight;
                if((state.gameProgress == START) && (inBounds(pressX, pressY, startButtonX, startButtonX + startButtonWidth, startButtonY, startButtonY + startButtonHeight)) && ((SDL_GetTicks() - startButtonTime) >= startButtonAppears)){//Start playing the game
                    state.gameProgress = PLAYING;
                    startTime = SDL_GetTicks();
                }
            }
            if ((event.type == SDL_EVENT_KEY_DOWN) || (event.type == SDL_EVENT_FINGER_MOTION)){
                if (event.key.key == SDLK_ESCAPE) {
                        SDL_Log("Quit");
                        running = false;
                }
                bool moved = false;
                SDL_Keycode curkey; 
                if(event.type == SDL_EVENT_KEY_DOWN){
                    curkey = event.key.key;
                }
                else{//Finger motion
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
                }
                if((event.type == SDL_EVENT_KEY_DOWN) || (fingerdown == false)){
                    fingerdown = true;
                    int right = 0, down = 0;
                    if(state.gameProgress != PLAYING){
                        continue;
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
                        BlockType wasType = EMPTY;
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
                                state.gameProgress = WINNER;
                                finalTime = SDL_GetTicks();
                            }
                        }
                        else if(theMoveResult == MOVE_MULTI_HIT){
                            MIX_SetTrackAudio(track, blockHitSound);
                            MIX_PlayTrack(track, 0);
                            float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
                            float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
                            float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;                 
                            FlyingArrow newArrow;
                            newArrow.x = GAP_X + (targetX * cellSize);
                            newArrow.y = GAP_Y + ((targetY - min(GRID_Y, (state.myPlayer.y - PLAYER_START_Y))) * cellSize);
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
                            SDL_Log("Key pressed: %s", SDL_GetKeyName(curkey));
                            state.flyingArrows.push_back(newArrow);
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
                }              
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        updateAI(state);
        drawAll(state, windowWidth, windowHeight);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    for(int i = 0; i < 1+NUM_AI_PLAYERS; i++){
        SDL_DestroyTexture(playertextures[i]);
    }

    //SDL_DestroyTexture(uparrow);
    for(int i = 0; i < NUM_KEYS; i++){
    SDL_DestroyTexture(keyTextures[keys[i]]);  // Use keys[i], not i
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    MIX_Quit();
    SDL_Quit();
    return 0;
}