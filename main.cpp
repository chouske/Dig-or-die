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
SDL_Texture* playertexture = nullptr;
MIX_Audio* blockBreakSounds[] = {nullptr, nullptr};
MIX_Audio* blockHitSound;
TTF_Font* font = nullptr;
Uint64 startTime = 0; 
Uint64 finalTime = 0;
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
const char* soundNames[] = {"Sounds/blockBreak1.wav", "Sounds/blockBreak2.wav"};
player* myPlayer = nullptr;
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
    GameState() 
        : blocks(TOTAL_Y, vector<block>(GRID_X))
    {}
};
void drawPlayer(GameState& state, SDL_Texture* texture, float GAP_X, float GAP_Y, float cellSize){
    myPlayer->render(renderer, GAP_X, GAP_Y, cellSize);
    //SDL_FRect rect = {GAP_X + (myPlayer->x* cellSize), GAP_Y + ((myPlayer->y-min(GRID_Y, (myPlayer->y- PLAYER_START_Y))) * cellSize), cellSize, cellSize};
    //SDL_RenderTexture(renderer, texture, NULL, &rect);
}
void drawGrid(GameState& state, float GAP_X, float GAP_Y, float cellSize){
    int TOTAL_Y = state.blocks.size();
    
    for(int row = min(GRID_Y, (0 + myPlayer->y - PLAYER_START_Y)); row < (GRID_Y + myPlayer->y - PLAYER_START_Y); row++){
        for(int col = 0; col < GRID_X; col++){
            if((row >= TOTAL_Y) || (col >= GRID_X)){
                continue;
            }
            state.blocks[row][col].render(renderer, GAP_X + (col * cellSize), GAP_Y + ((row-min(GRID_Y, (myPlayer->y- PLAYER_START_Y))) * cellSize), cellSize);
        }     
    }
}
void drawArrows(GameState& state, float GAP_X, int GAP_Y, float cellSize){
    if(state.gameProgress == WINNER){
        return;
    }
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < NUM_KEYS; i++){
        int adjacentX = myPlayer->x + xOffsets[i];
        int adjacentY = myPlayer->y + yOffsets[i];
        if((adjacentX < 0)|| (adjacentX >= GRID_X) || (adjacentY < PLAYER_START_Y) || (adjacentY >= TOTAL_Y) || (state.blocks[adjacentY][adjacentX].gettype() == BEDROCK)){
            continue;
        }
        float screenX = GAP_X + (adjacentX * cellSize);
        float screenY = GAP_Y + ((adjacentY - min(GRID_Y, (myPlayer->y- PLAYER_START_Y))) * cellSize);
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
void drawHud(GameState& state, float GAP_X, float GAP_Y, float cellSize, int windowWidth, int windowHeight){
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    string pointstext = "Points: " + to_string(myPlayer->points);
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
    float rightX = windowWidth - GAP_X - (6*cellSize); 
    string timeText = to_string(whatMinutes) + ":" + to_string(whatSeconds) + ":" + to_string(whatMilliseconds);
    if(state.gameProgress != WINNER){
        drawSomeText(timeText, font, GAP_X, GAP_Y + fontSize);

    }
    else{
        drawSomeText(timeText, font, windowWidth/2.0f, windowHeight/2.0f);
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
void updateMovingArrows(GameState& state){
    Uint64 currentTime = SDL_GetTicks();
    for(int i = state.flyingArrows.size() - 1; i >= 0; i--){
        if((currentTime - state.flyingArrows[i].startTime) > 1000) {
            state.flyingArrows.erase(state.flyingArrows.begin() + i);
        }
    }
}
void drawMovingArrows(GameState& state, float cellSize){
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < state.flyingArrows.size(); i++){
        state.flyingArrows[i].x += state.flyingArrows[i].dx;
        state.flyingArrows[i].y += state.flyingArrows[i].dy;
        SDL_FRect rect = {state.flyingArrows[i].x, state.flyingArrows[i].y, cellSize, cellSize};
        SDL_RenderTexture(renderer, state.flyingArrows[i].whichKey, NULL, &rect);
    }
}
void drawAll(GameState& state, int windowWidth, int windowHeight){
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    drawGrid(state, GAP_X, GAP_Y, cellSize);
    drawPlayer(state, playertexture, GAP_X, GAP_Y, cellSize);
    drawArrows(state, GAP_X, GAP_Y, cellSize);
    if(state.gameProgress != START){
        drawHud(state, GAP_X, GAP_Y, cellSize, windowWidth, windowHeight);
    }
    //drawButtons(renderer, GAP_X, GAP_Y);
    updateMovingArrows(state);
    drawMovingArrows(state, cellSize);
}
void generatePath(vector<vector<block>>& blocks){
    int PATH_X = rand()%GRID_X; //Make random
    int PATH_Y = PLAYER_START_Y + 1;
    blocks[PATH_Y][PATH_X].settype(BlockType(1 + (rand() % 4)));
    while(true){
        int randnum = rand() % 12;
        if(randnum < 3){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < 6){//Right
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
            }
        }
        else if(randnum < 9){
            PATH_Y++;
        }
        else if(randnum < 11){
            if(PATH_Y > GROUND_START_Y){
                PATH_Y--;
            }
        }
        if(!(PATH_Y < (TOTAL_Y-1-LAVA_HEIGHT))){
            break;
        }
        if((rand() % 100) < 95){
            blocks[PATH_Y][PATH_X].settype(BlockType(1 + (rand() % 4)));
        }
        else{
            blocks[PATH_Y][PATH_X].settype(LEGENDARY);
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
            else if(row < (TOTAL_Y-1-LAVA_HEIGHT)){
                blocks[row][col].settype(BEDROCK);
            }
            else{
                blocks[row][col].settype(LAVA);
            }
        }
    }
}
void loadtextures(SDL_Renderer* renderer){
    const char *keyFileNames[] = {"Textures/upBlock.bmp", "Textures/downBlock.bmp", "Textures/leftBlock.Bmp", "Textures/rightBlock.bmp"};
    for(int i = 0; i < NUM_KEYS; i++){
        SDL_Texture* keyicon = nullptr;
        SDL_Surface *keysurface = SDL_LoadBMP(keyFileNames[i]);
        keyicon = SDL_CreateTextureFromSurface(renderer, keysurface);
        keyTextures[keys[i]] = keyicon;
        SDL_DestroySurface(keysurface);
    }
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
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    loadAll();
    window = SDL_CreateWindow("My Game", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);
    playertexture = nullptr;
    SDL_Surface *surface = SDL_LoadBMP("Textures/alien.bmp");
    playertexture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    bool running = true;
    SDL_Event event;
    srand(time(NULL));
    GameState state;
    loadtextures(renderer);
    blockTypeSetup(state.blocks);
    myPlayer = new player(PLAYER_START_X, PLAYER_START_Y, playertexture);
    for(int z = 0; z < 4; z++){
        generatePath(state.blocks);
    } 
    for(int i = 3; i > 0; i--) {//Shuffle
        int j = rand() % (i + 1);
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
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) {
                        SDL_Log("Quit");
                        running = false;
                }
                bool moved = false;
                SDL_Keycode curkey = event.key.key;
                int right = 0, down = 0;
                if(state.gameProgress == WINNER){
                    continue;
                }
                if((curkey == keys[0]) && (myPlayer->y > PLAYER_START_Y)  && state.blocks[myPlayer->y-1][myPlayer->x].gettype() != BEDROCK){//Up
                    down--;
                    moved = true;
                }
                else if((curkey == keys[3]) && (myPlayer->x > 0)  && state.blocks[myPlayer->y][myPlayer->x-1].gettype() != BEDROCK){//Left
                    right--;
                    moved = true;
                }
                else if((curkey == keys[1]) && (myPlayer->x < (TOTAL_X - 1))  && state.blocks[myPlayer->y][myPlayer->x+1].gettype() != BEDROCK){//Right
                    right++;
                    moved = true;
                }
                else if((curkey == keys[2]) && (myPlayer->y < (TOTAL_Y - 1))  && state.blocks[myPlayer->y+1][myPlayer->x].gettype() != BEDROCK){//Down
                    down++;
                    moved = true;
                }      
                if(moved){
                    if(state.gameProgress == START){
                        state.gameProgress = PLAYING;
                        startTime = SDL_GetTicks();
                    }
                    int targetX = myPlayer->x + right;
                    int targetY = myPlayer->y + down;
                    block toDestroy = state.blocks[targetY][targetX];
                    if(toDestroy.gettype() == EMPTY){//Move to air, always only one hit
                        myPlayer->move(right, down);
                    }
                    else if((rand() % 100) < chanceOfMultiBlock){//Multiple hits
                        MIX_SetTrackAudio(track, blockHitSound);
                        MIX_PlayTrack(track, 0);
                        float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
                        float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
                        float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;                 
                        FlyingArrow newArrow;
                        newArrow.x = GAP_X + (targetX * cellSize);
                        newArrow.y = GAP_Y + ((targetY - min(GRID_Y, (myPlayer->y - PLAYER_START_Y))) * cellSize);
                        newArrow.startTime = SDL_GetTicks();
                        newArrow.whichKey = keyTextures[curkey];
                        int dx, dy;
                        while(true){
                            dx = ((rand()%21) - 10) / 10.0f * ARROW_MOVE_SPEED;
                            dy = ((rand()%21) - 10) / 10.0f * ARROW_MOVE_SPEED;
                            if((dx > (ARROW_MOVE_SPEED/10)) || (dy > (ARROW_MOVE_SPEED/10))){
                                break;
                            }
                        }
                        newArrow.dx = dx;
                        newArrow.dy = dy;
                        SDL_Log("Key pressed: %s", SDL_GetKeyName(curkey));
                        state.flyingArrows.push_back(newArrow);
                    }
                    else{//one hit block
                        myPlayer->move(right, down);
                        MIX_SetTrackAudio(track, blockBreakSounds[rand()%2]);
                        MIX_PlayTrack(track, 0);
                        if(toDestroy.gettype() == LAVA){
                            state.gameProgress = WINNER;
                            finalTime = SDL_GetTicks();
                        }
                        myPlayer->points += state.blocks[myPlayer->y][myPlayer->x].destroy();
                    }
                    for(int i = 3; i > 0; i--) {
                        int j = rand() % (i + 1);
                        int temp = keys[i];
                        keys[i] = keys[j];
                        keys[j] = temp;
                    }
                }                         
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        drawAll(state, windowWidth, windowHeight);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    delete myPlayer;
    SDL_DestroyTexture(playertexture);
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