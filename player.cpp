#include "player.h"
#include <algorithm>
using namespace std;
SDL_Texture* player::playerTextures[4][2] = {};
player::player() {
    x = 0;
    y = 0;
    points = 0;
    currentTexture = nullptr;
}
player::player(bool isAi, int startX, int startY, int playerno){
    x = startX;
    y = startY;
    points = 0;
    ai = isAi;
    whatPlayer = playerno;
    currentTexture = playerTextures[whatPlayer-1][0];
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
    SDL_FlipMode flip = SDL_FLIP_NONE;
    if(dir == RIGHT){
        flip = SDL_FLIP_HORIZONTAL;
    }
    SDL_RenderTextureRotated(renderer, currentTexture, NULL, &rect, 0, NULL, flip);   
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
void player::update(vector<vector<block>>& blocks) {
    if(inBounds(x, y+1, 0, GRID_X, 0, TOTAL_Y) && (blocks[y+1][x].gettype() == UNDERGROUND)) {
        currentTexture = playerTextures[whatPlayer-1][1];
    } else {
        currentTexture = playerTextures[whatPlayer-1][0];
    }
}

