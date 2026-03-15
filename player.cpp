#include "player.h"
#include <algorithm>
using namespace std;
player::player() {
    x = 0;
    y = 0;
    points = 0;
    texture = nullptr;
}
player::player(bool isAi, int startX, int startY, SDL_Texture *t){
    x = startX;
    y = startY;
    points = 0;
    ai = isAi;
    texture = t;
}
void player::render(SDL_Renderer *renderer, float cellSize, int cameraY){
    SDL_FRect rect;
    if(ai == false){
        rect = {(x * cellSize), ((y-(y - PLAYER_START_Y)) * cellSize), cellSize, cellSize};
        //SDL_RenderTexture(renderer, texture, NULL, &rect);
    }
    else{
        rect = {(x * cellSize), ((y-(cameraY - PLAYER_START_Y)) * cellSize), cellSize, cellSize};
        //SDL_RenderTexture(renderer, texture, NULL, &rect);
    }
    if(dir == LEFT){
        SDL_RenderTextureRotated(renderer, texture, NULL, &rect, 0, NULL, SDL_FLIP_NONE);   
    }
    else{
        SDL_RenderTextureRotated(renderer, texture, NULL, &rect, 0, NULL, SDL_FLIP_HORIZONTAL);   
    }
}
MoveResult player::move(int right, int down, vector<vector<block>>& blocks){
    int newX = x + right;
    int newY = y + down;
    if(right > 0){
        dir = RIGHT;
    }
    if(right < 0){
        dir = LEFT;
    }
    if((newX < 0) || (newX >= GRID_X) || (newY < PLAYER_START_Y) || (newY >= TOTAL_Y)) {
        return MOVE_BLOCKED;  
    }
    if(blocks[newY][newX].gettype() == BEDROCK) {
        return MOVE_BLOCKED;
    }
    if((blocks[newY][newX].gettype() == UNDERGROUND) || (blocks[newY][newX].gettype() == FENCE) ) {
        x = newX;
        y = newY;
        return MOVE_SUCCESS_UNDERGROUND;
    }
    if((rand() % 100) < chanceOfMultiBlock){//Multiple hits
        return MOVE_MULTI_HIT;
    }
    else{//one hit block
        x = newX;
        y = newY;
        points += blocks[newY][newX].destroy();
        return MOVE_SUCCESS_BLOCK;
    }
}

