#include "player.h"
#include "config.h"
#include <algorithm>
using namespace std;
player::player(int startX, int startY, SDL_Texture *t){
    x = startX;
    y = startY;
    points = 0;
    texture = t;
}
void player::render(SDL_Renderer *renderer, float GAP_X, float GAP_Y, float cellSize){
    SDL_FRect rect = {GAP_X + (x* cellSize), GAP_Y + ((y-min(GRID_Y, (y - PLAYER_START_Y))) * cellSize), cellSize, cellSize};
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}
void player::move(int right, int down){
    x += right;
    y += down;
}

