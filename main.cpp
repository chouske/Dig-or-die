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
#include "block.h"
#include "player.h"
#include "config.h"
using namespace std;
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
int whoWon;
float cellSize = INITIAL_WINDOW_WIDTH / GRID_X;
float logicalHeight = GRID_Y * cellSize;
float logicalWidth = GRID_X * cellSize;
struct NodeState {
    int x, y;
    bool hasDown, hasLeft, hasRight;
};
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
const char* soundNames[] = {"sounds/blockBreak1.wav", "sounds/blockBreak2.wav"};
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
    bool tutorialMode = false;
};
BlockType generateBlock(){
    int randnum = getRandom(0, TOTAL_BLOCK_WEIGHT-1);
    if(randnum < BLOCK_WEIGHTS[0]){//Dirt
        return DIRT;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1])){//Stone
        return STONE;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2])){//Iron
        return IRON;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2] + BLOCK_WEIGHTS[3])){//Gold
        return GOLD;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2] + BLOCK_WEIGHTS[3] + BLOCK_WEIGHTS[4])){//Gravel
        return GRAVEL;
    }
    else{//Legendary
        return LEGENDARY;
    }
}
void drawPlayer(GameState &state){
    state.myPlayer.render(renderer, cellSize, state.myPlayer.y);
}
void drawAI(GameState &state){
    if(state.tutorialMode){
        return;
    }
    for(auto &aiPlayer : state.aiPlayers) {
        if((aiPlayer.y - state.myPlayer.y) < STOP_RENDERING_AI){
            aiPlayer.render(renderer, cellSize, state.myPlayer.y);
        }
    }
}
void drawGrid(GameState &state){
    int TOTAL_Y = state.blocks.size();
    int downDistance = state.myPlayer.y - PLAYER_START_Y;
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
        int adjacentX = state.myPlayer.x + xOffsets[i];
        int adjacentY = state.myPlayer.y + yOffsets[i];
        if(!inBounds(adjacentX, adjacentY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
            continue;
        }
        if(state.blocks[adjacentY][adjacentX].gettype() == BEDROCK){
            continue;
        }
        float screenX = (adjacentX * cellSize);
        float screenY = ((adjacentY - (state.myPlayer.y- PLAYER_START_Y)) * cellSize);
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
        string winnerText = "Player " + to_string(whoWon) + " wins!";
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
    for(int i = state.flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - state.flyingArrows[i].startTime) > 1000) {
            state.flyingArrows.erase(state.flyingArrows.begin() + i);
        }
    }
}
void drawMovingArrows(GameState &state){
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < state.flyingArrows.size(); i++){
        state.flyingArrows[i].x += state.flyingArrows[i].dx;
        state.flyingArrows[i].y += state.flyingArrows[i].dy;
        SDL_FRect rect = {state.flyingArrows[i].x, state.flyingArrows[i].y, cellSize, cellSize};
        SDL_RenderTexture(renderer, state.flyingArrows[i].whichKey, NULL, &rect);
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
        string helptext = "The goal of Dig or Die is to\nreach the bottom of the world\nSwipe the corresponding\ndirection of the block you want\nto travel to or press the\ncorresponding key(AWSD)";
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
void drawAll(GameState &state){
    drawGrid(state);
    drawPlayer(state);
    drawAI(state);
    drawArrows(state);
    drawHud(state);
    updateMovingArrows(state);
    drawMovingArrows(state);
    drawTitleScreen(state);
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
            BlockType type = generateBlock();
            blocks[PATH_Y][PATH_X].settype(type);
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
            BlockType type = generateBlock();
            blocks[PATH_Y][PATH_X].settype(type);
        }
    }
    for(int i = 0; i < maxLength; i++){
        BlockType type = generateBlock();
        blocks[PATH_Y][PATH_X].settype(type);
        int randnum = getRandom(0, TOTAL_DIRECTION_WEIGHT-1);
        if(randnum < DIRECTION_WEIGHTS[0]){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < (DIRECTION_WEIGHTS[0] + DIRECTION_WEIGHTS[1])){//Right
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
            }
        }
        else{
            if(PATH_Y < (TOTAL_Y - LAVA_HEIGHT - 1)){
                PATH_Y++;
            }
        }
    }
}
void generatePath(vector<vector<block>>& blocks, int startY, int maxDepth){//Start at start, maxdepth is not relative to start
    int PATH_X = getRandom(0, GRID_X-1); //Make random
    int PATH_Y = startY;
    while(PATH_Y <= maxDepth){
        BlockType type = generateBlock();
        blocks[PATH_Y][PATH_X].settype(type);
        if(getRandom(0, 9) == 0){
            generateBranch(blocks, PATH_X, PATH_Y, BRANCH_LENGTH);

        }
        int randnum = getRandom(0, TOTAL_DIRECTION_WEIGHT-1);
        if(randnum < DIRECTION_WEIGHTS[0]){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < (DIRECTION_WEIGHTS[0] + DIRECTION_WEIGHTS[1])){//Right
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
            else if(row == GROUND_START_Y){
                blocks[row][col].settype(DIRT);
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
    state.myPlayer.update(state.blocks);
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        state.aiPlayers[i].update(state.blocks);
    }
}
void updateAI(GameState &state){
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
}
void updateAll(GameState &state){
    updatePlayers(state);
    updateAI(state);
}
void spawnFlyingArrow(GameState &state, int targetX, int targetY, SDL_Keycode curkey){           
    FlyingArrow newArrow;
    int downDistance = state.myPlayer.y - PLAYER_START_Y;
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
    state.flyingArrows.push_back(newArrow);
}
void handleMove(GameState &state, SDL_Keycode curkey){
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
            MIX_SetTrackAudio(track, blockHitSound);
            MIX_PlayTrack(track, 0);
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
}
void resetGame(GameState &state){
    state.gameProgress = START;
    state.flyingArrows.clear();
    state.blocks.assign(TOTAL_Y, vector<block>(GRID_X));
    blockTypeSetup(state.blocks);
    state.myPlayer = player(false, PLAYER_START_X, PLAYER_START_Y, 1);
    state.aiPlayers.clear();
    state.aiStacks.clear();
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        state.aiPlayers.push_back(player(true, PLAYER_START_X+1+i, PLAYER_START_Y, i+2));
        vector<NodeState> newStack;
        newStack.push_back(NodeState{PLAYER_START_X + 1 + i, PLAYER_START_Y, false, false, false});
        state.aiStacks.push_back(newStack);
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
}
void handleFingerDown(GameState &state, SDL_Event event){
    float pressX, pressY;
    int windowX, windowY;
    SDL_GetWindowSize(window, &windowX, &windowY);
    float pixelX = event.tfinger.x * windowX;
    float pixelY = event.tfinger.y * windowY;
    SDL_RenderCoordinatesFromWindow(renderer, pixelX, pixelY, &pressX, &pressY);
    if((state.gameProgress == START) && inBounds(pressX, pressY, startButtonX, startButtonX + startButtonWidth, startButtonY, startButtonY + startButtonHeight) && ((SDL_GetTicks() - startButtonTime) >= startButtonAppears)){//Start playing the game
        state.gameProgress = PLAYING;
        startTime = SDL_GetTicks();
        hasmovedthistouch = true;
    }
    else if((state.gameProgress == WINNER) && inBounds(pressX, pressY, restartButtonX, restartButtonX + restartButtonWidth, restartButtonY, restartButtonY + restartButtonHeight)){
        resetGame(state);
        if(state.tutorialMode){
            state.tutorialMode = false;
        }
    }
    else if((state.gameProgress == START) && inBounds(pressX, pressY, tutorialButtonX, tutorialButtonX + tutorialButtonWidth, tutorialButtonY, tutorialButtonY + tutorialButtonHeight) && (state.tutorialMode == false)){
        state.tutorialMode = true;
        startTime = SDL_GetTicks();
    }
    else if((state.gameProgress == START) && inBounds(pressX, pressY, tutorialButtonX, tutorialButtonX + tutorialButtonWidth, tutorialButtonY, tutorialButtonY + tutorialButtonHeight) && (state.tutorialMode == true)){
        state.tutorialMode = false;
        resetGame(state);
    }
}
int main(int argc, char* argv[]) {
    /*string s = "hellolle";
    int total = s.length();
    for(int start = 0; start < (s.length()-1); start++){
        for(int end = (start+1); end < s.length(); end++){
            SDL_Log("start: %d end: %d\n", start, end);
            bool ispal = true;
            int len = end-start+1;
            for(int i = start; i < (start+(len/2)); i++){
                SDL_Log("%d\n", i);
                int j = end - (i - start); // mirror index
                if(s[i] != s[end-i]){
                    ispal = false;
                }
            }
            if(ispal == true){
                total = total + 1;
            }
        }
    }
    SDL_Log("total: %d\n", total);*/
    SDL_Init(SDL_INIT_VIDEO);
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    window = SDL_CreateWindow("Dig or Die", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderLogicalPresentation(renderer, logicalWidth, logicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    loadAll();
    bool running = true;
    SDL_Event event;
    srand(time(NULL));
    GameState state;
    resetGame(state);
    /*for(int z = 0; z < NUM_PATHS_FAKE; z++){
        generatePath(state.blocks, PLAYER_START_Y + 1, PLAYER_START_Y + 1 + 4);
    }*/
    while (running) { 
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
            if ((event.type == SDL_EVENT_KEY_DOWN) || (event.type == SDL_EVENT_FINGER_MOTION)){
                SDL_Keycode curkey; 
                if(event.type == SDL_EVENT_KEY_DOWN){
                    curkey = event.key.key;
                    if (curkey == SDLK_ESCAPE) {
                        SDL_Log("Quit");
                        running = false;
                    }
                    handleMove(state, curkey);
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
                        handleMove(state, curkey);
                    }
                }
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        updateAll(state);
        drawAll(state);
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
    return 0;
}