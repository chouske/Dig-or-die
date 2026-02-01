#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include "block.h"
using namespace std;
static MIX_Mixer* mixer = nullptr;
static MIX_Track* track = nullptr;
static MIX_Audio* blockBreakSound[] = {nullptr, nullptr};
const int PLAYER_START_Y = 28;
const int PLAYER_START_X = 4;
const int GROUND_START_Y = PLAYER_START_Y+1;
const int GRID_X = 18;
const int GRID_Y = 32;
const int TOTAL_X = GRID_X;
const int TOTAL_Y = GRID_Y * 2;
int points = 0;
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
int shuffledKeys[4] = {0, 1, 2, 3}; //Up, right, down, left
const int NUM_KEYS = sizeof(keys) / sizeof(keys[0]);
const char* keyFileNames[] = {"Textures/upBlock.bmp", "Textures/downBlock.bmp", "Textures/leftBlock.Bmp", "Textures/rightBlock.bmp"};
const char* soundNames[] = {"Sounds/blockBreak1.wav", "Sounds/blockBreak2.wav"};
SDL_Texture* keyTextures[NUM_KEYS];
void drawPlayer(SDL_Renderer* renderer, SDL_Texture* texture, int GAP_X, int GAP_Y, int GRID_Y, int PLAYER_X, int PLAYER_Y, float cellSize){
    //SDL_FRect rect = {0, 0, cellSize, cellSize};
    SDL_FRect rect = {GAP_X + (PLAYER_X * cellSize), GAP_Y + ((PLAYER_Y-min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize), cellSize, cellSize};
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}
void drawGrid(SDL_Renderer* renderer, const vector<vector<block>>& blocks, int PLAYER_Y, int PLAYER_X, int GRID_X, int GRID_Y, int GAP_X, int GAP_Y, float cellSize){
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
void drawArrows(SDL_Renderer *renderer, int GAP_X, int GAP_Y, int PLAYER_X, int PLAYER_Y, float cellSize, const vector<vector<block>>& blocks){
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
        SDL_RenderTexture(renderer, keyTextures[shuffledKeys[i]], NULL, &rect);
    }
}
void drawText(SDL_Renderer *renderer, float GAP_X){
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    float TEXT_SCALE = 2.0f;
    SDL_SetRenderScale(renderer, TEXT_SCALE, TEXT_SCALE);
    string pointstext = "Points: " + to_string(points);
    SDL_RenderDebugText(renderer, GAP_X / 2.0f, 0, pointstext.c_str());
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}
void drawAll(SDL_Renderer* renderer, SDL_Texture* playertexture, const vector<vector<block>>& blocks, int windowWidth, int windowHeight, int PLAYER_X, int PLAYER_Y, int GRID_Y){
    int GRID_X = blocks[0].size();
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    drawGrid(renderer, blocks, PLAYER_Y, PLAYER_X, GRID_X, GRID_Y, GAP_X, GAP_Y, cellSize);
    drawPlayer(renderer, playertexture, GAP_X, GAP_Y, GRID_Y, PLAYER_X, PLAYER_Y, cellSize);
    drawArrows(renderer, GAP_X, GAP_Y, PLAYER_X, PLAYER_Y, cellSize, blocks);
    drawText(renderer, GAP_X);
}
void generatePath(vector<vector<block>>& blocks){
    int PATH_X = rand()%GRID_X; //Make random
    int PATH_Y = PLAYER_START_Y + 1;
    blocks[PATH_Y][PATH_X].settype(BlockType(1 + (rand() % 4)));
    while(PATH_Y != (TOTAL_Y-1)){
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
            else{
                blocks[row][col].settype(BEDROCK);
            }
        }
    }
}
void loadtextures(SDL_Renderer* renderer){
    for(int i = 0; i < NUM_KEYS; i++){
        SDL_Texture* keyicon = nullptr;
        SDL_Surface *keysurface = SDL_LoadBMP(keyFileNames[i]);
        keyicon = SDL_CreateTextureFromSurface(renderer, keysurface);
        keyTextures[i] = keyicon;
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
    SDL_Window* window = SDL_CreateWindow("My Game", 1280, 720, SDL_WINDOW_RESIZABLE);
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
    loadtextures(renderer);
    blockTypeSetup(blocks);
    for(int z = 0; z < 4; z++){
        generatePath(blocks);
    }
    for(int i = 3; i > 0; i--) {//Shuffle
        int j = rand() % (i + 1);
        int temp = shuffledKeys[i];
        shuffledKeys[i] = shuffledKeys[j];
        shuffledKeys[j] = temp;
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
                int targetX = PLAYER_X;
                int targetY = PLAYER_Y;
                if((curkey == keys[shuffledKeys[0]]) && (PLAYER_Y > PLAYER_START_Y)  && blocks[PLAYER_Y-1][PLAYER_X].gettype() != BEDROCK){//Up
                    targetY--;
                    moved = true;
                }
                else if((curkey == keys[shuffledKeys[3]]) && (PLAYER_X > 0)  && blocks[PLAYER_Y][PLAYER_X-1].gettype() != BEDROCK){//Left
                    targetX--;
                    moved = true;
                }
                else if((curkey == keys[shuffledKeys[1]]) && (PLAYER_X < (TOTAL_X - 1))  && blocks[PLAYER_Y][PLAYER_X+1].gettype() != BEDROCK){//Right
                    targetX++;
                    moved = true;
                }
                else if((curkey == keys[shuffledKeys[2]]) && (PLAYER_Y < (TOTAL_Y - 1))  && blocks[PLAYER_Y+1][PLAYER_X].gettype() != BEDROCK){//Down
                    targetY++;
                    moved = true;
                }      
                if(moved){
                    if((rand() % 100) < 80){
                        PLAYER_X = targetX;
                        PLAYER_Y = targetY;
                        points += blocks[PLAYER_Y][PLAYER_X].destroy();
                        MIX_SetTrackAudio(track, blockBreakSound[rand()%2]);
                        MIX_PlayTrack(track, 0);
                    }
                    for(int i = 3; i > 0; i--) {
                        int j = rand() % (i + 1);
                        int temp = shuffledKeys[i];
                        shuffledKeys[i] = shuffledKeys[j];
                        shuffledKeys[j] = temp;
                    }
                }                         
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        drawAll(renderer, playertexture, blocks, windowWidth, windowHeight, PLAYER_X, PLAYER_Y, GRID_Y);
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