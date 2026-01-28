#include <SDL3/SDL.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include "block.h"
using namespace std;
const int PLAYER_START_Y = 28;
const int PLAYER_START_X = 4;
const int GROUND_START_Y = PLAYER_START_Y+1;
const int GRID_X = 18;
const int GRID_Y = 32;
const int TOTAL_X = GRID_X;
const int TOTAL_Y = GRID_Y * 2;
SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_Q, SDLK_E, SDLK_Z, SDLK_C};
const int NUM_KEYS = sizeof(keys) / sizeof(keys[0]);
const char* keyFileNames[] = {"upBlock.bmp", "downBlock.bmp", "leftBlock.Bmp", "rightBlock.bmp", "upLeftBlock.bmp", "upRightBlock.bmp", "downLeftBlock.bmp", "downRightBlock.bmp"};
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
            blocks[row][col].render(renderer, GAP_X + (col * cellSize), GAP_Y + ((row-min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize), cellSize, PLAYER_Y, PLAYER_X, row, col);
        }     
    }
}
void drawAll(SDL_Renderer* renderer, SDL_Texture* texture, const vector<vector<block>>& blocks, int windowWidth, int windowHeight, int PLAYER_X, int PLAYER_Y, int GRID_Y){
    int GRID_X = blocks[0].size();
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    drawGrid(renderer, blocks, PLAYER_Y, PLAYER_X, GRID_X, GRID_Y, GAP_X, GAP_Y, cellSize);
    drawPlayer(renderer, texture, GAP_X, GAP_Y, GRID_Y, PLAYER_X, PLAYER_Y, cellSize);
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
        blocks[PATH_Y][PATH_X].settype(BlockType(1 + (rand() % 4)));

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
void blockKeySetup(vector<vector<block>>& blocks){
    int TOTAL_Y = blocks.size();
    int TOTAL_X = blocks[0].size();
    for(int row = 0; row < TOTAL_Y; row++){
        for(int col = 0; col < TOTAL_X; col++){
            int randint;
            SDL_Keycode proposed;
            while(true){
                randint = rand() % NUM_KEYS;
                proposed = keys[randint];
                //Two away
                if(row > 1){
                    if(blocks[row-2][col].getkey() == proposed){
                        continue;
                    }
                }
                if(col > 1){
                    if(blocks[row][col-2].getkey() == proposed){
                        continue;
                    }
                }
                //Diagonals
                if((row > 0) && (col > 0)){
                    if(blocks[row-1][col-1].getkey() == proposed){
                        continue;
                    }
                }
                if((row > 0) && (col < (TOTAL_X-1))){
                    if(blocks[row-1][col+1].getkey() == proposed){
                        continue;
                    }
                }
                break;
            }
            blocks[row][col].setkey(proposed, keyTextures[randint]);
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
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("My Game", 1280, 720, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);
    SDL_Texture* playertexture = nullptr;
    SDL_Surface *surface = SDL_LoadBMP("alien.bmp");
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
    blockKeySetup(blocks);
    for(int z = 0; z < 4; z++){
        generatePath(blocks);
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
                SDL_Keycode curkey = event.key.key;
                //Top, Left, Right, Down
                if((PLAYER_Y > PLAYER_START_Y) && (blocks[PLAYER_Y-1][PLAYER_X].getkey() == curkey) && blocks[PLAYER_Y][PLAYER_X].gettype() != BEDROCK){
                    PLAYER_Y--;
                    blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                else if((PLAYER_X > 0) && (blocks[PLAYER_Y][PLAYER_X-1].getkey() == curkey) && blocks[PLAYER_Y][PLAYER_X-1].gettype() != BEDROCK){
                    PLAYER_X--;
                    blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                else if((PLAYER_X < (TOTAL_X - 1)) && (blocks[PLAYER_Y][PLAYER_X+1].getkey() == curkey) && blocks[PLAYER_Y][PLAYER_X+1].gettype() != BEDROCK){
                    PLAYER_X++;
                    blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                else if((PLAYER_Y < (TOTAL_Y - 1)) && (blocks[PLAYER_Y+1][PLAYER_X].getkey() == curkey) && blocks[PLAYER_Y+1][PLAYER_X].gettype() != BEDROCK){
                    PLAYER_Y++;
                    blocks[PLAYER_Y][PLAYER_X].destroy();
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
    SDL_Quit();
    return 0;
}