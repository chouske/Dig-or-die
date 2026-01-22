#include <SDL3/SDL.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
using namespace std;
enum BlockType {
        EMPTY = 0,
        DIRT = 1,
        STONE = 2,
        IRON_ORE = 3,
        GOLD_ORE = 4
};
void drawGrid(int windowWidth, int windowHeight, SDL_Renderer* renderer, const vector<vector<BlockType>>& blocks){
    int GRID_Y = blocks.size();
    int GRID_X = blocks[0].size();
    float cellSize = min((float)windowWidth / GRID_X, (float)windowHeight / GRID_Y);
    float GAP_X = (windowWidth - (cellSize * GRID_X)) / 2;
    float GAP_Y = (windowHeight - (cellSize * GRID_Y)) / 2;
    for(int row = 0; row < GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            switch(blocks[row][col]) {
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
            }
            SDL_FRect rect = {GAP_X + (col * cellSize), GAP_Y + (row * cellSize), cellSize, cellSize};
            SDL_RenderFillRect(renderer, &rect);
        }     
    }
}
void fillBlockVector(vector<vector<BlockType>>& blocks){
    int GRID_Y = blocks.size();
    int GRID_X = blocks[0].size();
    for(int row = 0; row < GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            if(row < 3){
                blocks[row][col] = EMPTY;
            }
            else{
                blocks[row][col] = BlockType(1 + rand() % 4);
            }
        }
    }
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("My Game", 1280, 720, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    bool running = true;
    SDL_Event event;
    const int GRID_X = 18;
    const int GRID_Y = 32;
    int PLAYER_X = 4;
    int PLAYER_Y = 2;
    srand(time(NULL));
    //BlockType blocks[GRID_Y][GRID_X];
    vector<vector<BlockType>> blocks(GRID_Y, vector<BlockType>(GRID_X));
    fillBlockVector(blocks);
    while (running) {
        int windowWidth, windowHeight;
        SDL_GetWindowSize(window, &windowWidth, &windowHeight);
        //SDL_Log("Window Width: %d\n Window Height: %d\n", windowWidth, windowHeight);
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) {
                        SDL_Log("Quit");
                        running = false;
                }
                if(event.key.key == SDLK_DOWN) {
                        PLAYER_Y++;
                        blocks[PLAYER_Y][PLAYER_X] = EMPTY;
                }
                if((event.key.key == SDLK_LEFT) && (PLAYER_X > 0)) {
                        PLAYER_X--;
                        blocks[PLAYER_Y][PLAYER_X] = EMPTY;
                }
                if((event.key.key == SDLK_RIGHT) && (PLAYER_X < (GRID_X-1))) {
                        PLAYER_X++;
                        blocks[PLAYER_Y][PLAYER_X] = EMPTY;
                }
            }
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        drawGrid(windowWidth, windowHeight, renderer, blocks);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}