#include <SDL3/SDL.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include "block.h"
using namespace std;
const int PLAYER_START_Y = 28;
const int PLAYER_START_X = 4;
const int GROUND_START_Y = PLAYER_START_Y+1;
const int GRID_X = 18;
const int GRID_Y = 32;
const int TOTAL_X = GRID_X;
const int TOTAL_Y = GRID_Y * 2;
void drawPlayer(SDL_Renderer* renderer, SDL_Texture* texture, int GAP_X, int GAP_Y, int GRID_Y, int PLAYER_X, int PLAYER_Y, float cellSize){
    //SDL_FRect rect = {0, 0, cellSize, cellSize};
    SDL_FRect rect = {GAP_X + (PLAYER_X * cellSize), GAP_Y + ((PLAYER_Y-min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize), cellSize, cellSize};
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}
void drawGrid(SDL_Renderer* renderer, const vector<vector<block>>& blocks, int PLAYER_Y, int GRID_X, int GRID_Y, int GAP_X, int GAP_Y, float cellSize){
    int TOTAL_Y = blocks.size();
    
    for(int row = min(GRID_Y, (0 + PLAYER_Y - PLAYER_START_Y)); row < (GRID_Y + PLAYER_Y - PLAYER_START_Y); row++){
        for(int col = 0; col < GRID_X; col++){
            if((row >= TOTAL_Y) || (col >= GRID_X)){
                continue;
            }
            switch(blocks[row][col].gettype()) {
                case EMPTY:
                    SDL_SetRenderDrawColor(renderer, 135, 206, 235, 255);
                    break;
                case DIRT:
                    SDL_SetRenderDrawColor(renderer, 139, 69, 19, 255);
                    break;
                case STONE:
                    SDL_SetRenderDrawColor(renderer, 128, 128, 128, 255);
                    break;
                case IRON_ORE:
                    SDL_SetRenderDrawColor(renderer, 192, 192, 192, 255);
                    break;
                case GOLD_ORE:
                    SDL_SetRenderDrawColor(renderer, 255, 215, 0, 255);
                    break;
                case BEDROCK:
                    SDL_SetRenderDrawColor(renderer, 32, 32, 32, 255);
                    break;
            }
            SDL_FRect rect = {GAP_X + (col * cellSize), GAP_Y + ((row-min(GRID_Y, (PLAYER_Y - PLAYER_START_Y))) * cellSize), cellSize, cellSize};
            SDL_RenderFillRect(renderer, &rect);
        }     
    }
}
void drawAll(SDL_Renderer* renderer, SDL_Texture* texture, const vector<vector<block>>& blocks, int windowWidth, int windowHeight, int PLAYER_X, int PLAYER_Y, int GRID_Y){
    int GRID_X = blocks[0].size();
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    drawGrid(renderer, blocks, PLAYER_Y, GRID_X, GRID_Y, GAP_X, GAP_Y, cellSize);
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
void fillBlockVector(vector<vector<block>>& blocks){
    int TOTAL_Y = blocks.size();
    int TOTAL_X = blocks[0].size();
    for(int row = 0; row < TOTAL_Y; row++){
        for(int col = 0; col < TOTAL_X; col++){
            if(row < GROUND_START_Y){
                blocks[row][col].settype(EMPTY);
            }
            else{
                //blocks[row][col] = BlockType(1 + (rand() % 5));
                blocks[row][col].settype(BEDROCK);
            }
        }
    }
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("My Game", 1280, 720, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);
    SDL_Texture* mytexture = nullptr;
    SDL_Surface *surface = SDL_LoadBMP("alien.bmp");
    mytexture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    bool running = true;
    SDL_Event event;
    int PLAYER_X = PLAYER_START_X;
    int PLAYER_Y = PLAYER_START_Y; 
    srand(time(NULL));
    //vector<vector<BlockType>> blocks(TOTAL_Y, vector<BlockType>(GRID_X));
    vector<vector<block>> blocks(TOTAL_Y, vector<block>(GRID_X));
    //vector<vector<SDL_Keycode>> directoins(TOTAL_Y, vector<BlockType>(GRID_X));
    fillBlockVector(blocks);
    for(int z = 0; z < 2; z++){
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
                if((event.key.key == SDLK_DOWN) && (PLAYER_Y < (TOTAL_Y - 1)) && (blocks[PLAYER_Y+1][PLAYER_X].gettype() != BEDROCK)) {
                        PLAYER_Y++;
                        blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                if((event.key.key == SDLK_LEFT) && (PLAYER_X > 0) && (blocks[PLAYER_Y][PLAYER_X-1].gettype() != BEDROCK)) {
                        PLAYER_X--;
                        blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                if((event.key.key == SDLK_RIGHT) && (PLAYER_X < (TOTAL_X-1)) && (blocks[PLAYER_Y][PLAYER_X+1].gettype() != BEDROCK)) {
                        PLAYER_X++;
                        blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                if((event.key.key == SDLK_UP) && (PLAYER_Y > PLAYER_START_Y) && (blocks[PLAYER_Y-1][PLAYER_X].gettype() != BEDROCK)) {
                        PLAYER_Y--;
                        blocks[PLAYER_Y][PLAYER_X].destroy();
                }
                
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        //drawGrid(PLAYER_Y, GRID_Y, windowWidth, windowHeight, renderer, blocks);
        //drawPlayer(renderer, mytexture);
        drawAll(renderer, mytexture, blocks, windowWidth, windowHeight, PLAYER_X, PLAYER_Y, GRID_Y);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_DestroyTexture(mytexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}