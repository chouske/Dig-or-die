#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <chrono>
#include <unordered_map>
#include "block.h"
using namespace std;
using namespace chrono;
MIX_Mixer* mixer = nullptr;
MIX_Track* track = nullptr;
MIX_Audio* blockBreakSound[] = {nullptr, nullptr};
const int PLAYER_START_Y = 28;
const int PLAYER_START_X = 4;
const int GROUND_START_Y = PLAYER_START_Y+1;
const int GRID_X = 18;
const int GRID_Y = 32;
const int TOTAL_X = GRID_X;
const int TOTAL_Y = GRID_Y * 2;
const int INITIAL_WINDOW_WIDTH = 390;
const int INITIAL_WINDOW_HEIGHT = 844;
const int LAVA_HEIGHT = 4;
const int ARROW_MOVE_SPEED = 30;
float renderScaleX = 1.0f;
float renderScaleY = 1.0f;
system_clock::time_point startTime;
milliseconds finalMilliseconds;
seconds finalSeconds;
minutes finalMinutes;
int points = 0;
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
const int NUM_KEYS = sizeof(keys) / sizeof(keys[0]);
const char* soundNames[] = {"Sounds/blockBreak1.wav", "Sounds/blockBreak2.wav"};
unordered_map<SDL_Keycode, SDL_Texture*> keyTextures;
enum gameState {
    START,
    PLAYING,
    WINNER
};
struct FlyingArrow {
    float x, y, dx, dy;
    Uint32 startTime;   
    SDL_Texture *whichKey;
};
gameState state = START;
void drawPlayer(SDL_Renderer* renderer, SDL_Texture* texture, float GAP_X, float GAP_Y, int GRID_Y, int PLAYER_X, int PLAYER_Y, float cellSize){
    //SDL_FRect rect = {0, 0, cellSize, cellSize};
    SDL_FRect rect = {GAP_X + (PLAYER_X * cellSize), GAP_Y + ((PLAYER_Y-min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize), cellSize, cellSize};
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}
void drawGrid(SDL_Renderer* renderer, const vector<vector<block>>& blocks, int PLAYER_Y, int PLAYER_X, int GRID_X, int GRID_Y, float GAP_X, float GAP_Y, float cellSize){
    int TOTAL_Y = blocks.size();
    
    for(int row = min(GRID_Y, (0 + PLAYER_Y - PLAYER_START_Y)); row < (GRID_Y + PLAYER_Y - PLAYER_START_Y); row++){
        for(int col = 0; col < GRID_X; col++){
            if((row >= TOTAL_Y) || (col >= GRID_X)){
                continue;
            }
            blocks[row][col].render(renderer, GAP_X + (col * cellSize), GAP_Y + ((row-min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize), cellSize);
        }     
    }
}
void drawArrows(SDL_Renderer *renderer, float GAP_X, int GAP_Y, int PLAYER_X, int PLAYER_Y, float cellSize, const vector<vector<block>>& blocks){
    if(state == WINNER){
        return;
    }
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < NUM_KEYS; i++){
        int adjacentX = PLAYER_X + xOffsets[i];
        int adjacentY = PLAYER_Y + yOffsets[i];
        if((adjacentX < 0)|| (adjacentX >= GRID_X) || (adjacentY < PLAYER_START_Y) || (adjacentY >= TOTAL_Y) || (blocks[adjacentY][adjacentX].gettype() == BEDROCK)){
            continue;
        }
        float screenX = GAP_X + (adjacentX * cellSize);
        float screenY = GAP_Y + ((adjacentY - min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize);
        SDL_FRect rect = {screenX, screenY, cellSize, cellSize};
        SDL_RenderTexture(renderer, keyTextures[keys[i]], NULL, &rect);
    }
}
void drawText(SDL_Renderer *renderer, float GAP_X, float cellSize, int windowWidth, int windowHeight){
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    float TEXT_SCALE = 2.0f; 
    if((float)windowWidth / GRID_X < (float)windowHeight / GRID_Y){
    // Calculate scale relative to the transition point
    float transitionWidth = (float)windowHeight * GRID_X / GRID_Y;  // 405 for 720px height
    float scaleMultiplier = windowWidth / transitionWidth;
    TEXT_SCALE = 2.0f * scaleMultiplier;
    }
    SDL_SetRenderScale(renderer, TEXT_SCALE, TEXT_SCALE);
    string pointstext = "Points: " + to_string(points);
    SDL_RenderDebugText(renderer, GAP_X / TEXT_SCALE, 0, pointstext.c_str());
    auto currentTime = system_clock::now();
    auto elapsed = currentTime - startTime;
    auto whatMinutes = duration_cast<minutes>(elapsed);
    auto whatSeconds = duration_cast<seconds>(elapsed);
    auto whatMilliseconds = duration_cast<milliseconds>(elapsed);
    float rightX = windowWidth - GAP_X - (6*cellSize); 
    string timeText;
    if(state != WINNER){
        timeText = to_string(whatMinutes.count()) + ":" + to_string(whatSeconds.count() % 60) + ":" + to_string(whatMilliseconds.count() % 1000);
        SDL_RenderDebugText(renderer, (rightX / TEXT_SCALE), 0, timeText.c_str());
    }
    else{
        timeText = to_string(finalMinutes.count()) + ":" + to_string(finalSeconds.count() % 60) + ":" + to_string(finalMilliseconds.count() % 1000);
        SDL_RenderDebugText(renderer, windowWidth/(2.0f * TEXT_SCALE), windowHeight/(2.0f * TEXT_SCALE), timeText.c_str());
    }
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}
void drawButtons(SDL_Renderer *renderer, float GAP_X, float GAP_Y){
    SDL_FRect playButton = {GAP_X, GAP_Y, 200, 60};
    SDL_SetRenderDrawColor(renderer, 60, 180, 75, 255);
    SDL_RenderFillRect(renderer, &playButton);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_RenderDebugText(renderer, 150, 120, "PLAY");
}
void drawMovingArrows(SDL_Renderer *renderer, vector<FlyingArrow> &arrows, float cellSize){
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < arrows.size(); i++){
        arrows[i].x += arrows[i].dx;
        arrows[i].y += arrows[i].dy;
        SDL_FRect rect = {arrows[i].x, arrows[i].y, cellSize, cellSize};
        SDL_RenderTexture(renderer, arrows[i].whichKey, NULL, &rect);
    }
}
void drawAll(SDL_Renderer* renderer, SDL_Texture* playertexture, const vector<vector<block>>& blocks, int windowWidth, int windowHeight, int PLAYER_X, int PLAYER_Y, int GRID_Y, vector<FlyingArrow> &arrows){
    int GRID_X = blocks[0].size();
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    drawGrid(renderer, blocks, PLAYER_Y, PLAYER_X, GRID_X, GRID_Y, GAP_X, GAP_Y, cellSize);
    drawPlayer(renderer, playertexture, GAP_X, GAP_Y, GRID_Y, PLAYER_X, PLAYER_Y, cellSize);
    drawArrows(renderer, GAP_X, GAP_Y, PLAYER_X, PLAYER_Y, cellSize, blocks);
    drawText(renderer, GAP_X, cellSize, windowWidth, windowHeight);
    //drawButtons(renderer, GAP_X, GAP_Y);
    drawMovingArrows(renderer, arrows, cellSize);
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
    blockBreakSound[0] = MIX_LoadAudio(mixer, "Sounds/blockBreak1.wav", false);
    blockBreakSound[1] = MIX_LoadAudio(mixer, "Sounds/blockBreak2.wav", false);
    if (!blockBreakSound) {
        SDL_Log("Couldn't load blockBreak.wav: %s", SDL_GetError());
    }
    track = MIX_CreateTrack(mixer);
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    loadMusic();
    SDL_Window* window = SDL_CreateWindow("My Game", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);
    SDL_Texture* playertexture = nullptr;
    SDL_Surface *surface = SDL_LoadBMP("Textures/alien.bmp");
    playertexture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    bool running = true;
    SDL_Event event;
    int PLAYER_X = PLAYER_START_X;
    int PLAYER_Y = PLAYER_START_Y; 
    srand(time(NULL));
    vector<vector<block>> blocks(TOTAL_Y, vector<block>(GRID_X));
    vector<FlyingArrow> flyingArrows;
    loadtextures(renderer);
    blockTypeSetup(blocks);
    for(int z = 0; z < 4; z++){
        generatePath(blocks);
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
        renderScaleX = (float)windowWidth / INITIAL_WINDOW_WIDTH;
        renderScaleY = (float)windowHeight / INITIAL_WINDOW_HEIGHT;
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
                int targetX = PLAYER_X;
                int targetY = PLAYER_Y;
                if(state == WINNER){
                    continue;
                }
                if((curkey == keys[0]) && (PLAYER_Y > PLAYER_START_Y)  && blocks[PLAYER_Y-1][PLAYER_X].gettype() != BEDROCK){//Up
                    targetY--;
                    moved = true;
                }
                else if((curkey == keys[3]) && (PLAYER_X > 0)  && blocks[PLAYER_Y][PLAYER_X-1].gettype() != BEDROCK){//Left
                    targetX--;
                    moved = true;
                }
                else if((curkey == keys[1]) && (PLAYER_X < (TOTAL_X - 1))  && blocks[PLAYER_Y][PLAYER_X+1].gettype() != BEDROCK){//Right
                    targetX++;
                    moved = true;
                }
                else if((curkey == keys[2]) && (PLAYER_Y < (TOTAL_Y - 1))  && blocks[PLAYER_Y+1][PLAYER_X].gettype() != BEDROCK){//Down
                    targetY++;
                    moved = true;
                }      
                if(moved){
                    if(state == START){
                        state = PLAYING;
                        startTime = system_clock::now();
                    }
                    block toDestroy = blocks[targetY][targetX];
                    if(toDestroy.gettype() == EMPTY){//Move to air, always only one hit
                        PLAYER_X = targetX;
                        PLAYER_Y = targetY;
                    }
                    else if((rand() % 100) < 80){//80% chance we have a one hit break block
                        PLAYER_X = targetX;
                        PLAYER_Y = targetY;
                        MIX_SetTrackAudio(track, blockBreakSound[rand()%2]);
                        MIX_PlayTrack(track, 0);
                        if(toDestroy.gettype() == LAVA){
                            state = WINNER;
                            auto currentTime = system_clock::now();
                            auto elapsed = currentTime - startTime;
                            finalMinutes = duration_cast<minutes>(elapsed);
                            finalSeconds = duration_cast<seconds>(elapsed);
                            finalMilliseconds = duration_cast<milliseconds>(elapsed);
                        }
                        points += blocks[PLAYER_Y][PLAYER_X].destroy();
                    }
                    else{//Multiple hits
                        float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
                        float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
                        float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;                 
                        FlyingArrow newArrow;
                        newArrow.x = GAP_X + (targetX * cellSize);
                        newArrow.y = GAP_Y + ((targetY - min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize);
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
                        flyingArrows.push_back(newArrow);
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
        drawAll(renderer, playertexture, blocks, windowWidth, windowHeight, PLAYER_X, PLAYER_Y, GRID_Y, flyingArrows);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_DestroyTexture(playertexture);
    //SDL_DestroyTexture(uparrow);
    for(int i = 0; i < 4; i++){
        SDL_DestroyTexture(keyTextures[i]);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    MIX_Quit();
    SDL_Quit();
    return 0;
}