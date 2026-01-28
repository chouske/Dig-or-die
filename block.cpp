#include "block.h"
#include <cmath>
//SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
block::block(){
}
bool block::destroy(){
    if(type == EMPTY){
        return false;
    }
    type = EMPTY;
    destroyed = true;
    return true;
}
void block::settype(BlockType t){
    type = t;
}
BlockType block::gettype() const{
    return type;
}
void block::setkey(SDL_Keycode k, SDL_Texture* t){
    key = k;
    arrowtexture = t;
}
SDL_Keycode block::getkey() const{
    return key;
}
void block::render(SDL_Renderer *renderer, float x, float y, float size, int playerRow, int playerCol, int currentRow, int currentCol) const{
    switch(type) {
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
        case FENCE:
            SDL_SetRenderDrawColor(renderer, 255, 192, 203, 255);
            break;
    }
    int rowDist = abs(currentRow - playerRow);
    int colDist = abs(currentCol - playerCol);
    int maxDist = 2;
    SDL_FRect rect = {x, y, size, size};
    SDL_RenderFillRect(renderer, &rect);
    if((((type != EMPTY) && (type != BEDROCK)) || destroyed) && (rowDist <= maxDist && colDist <= maxDist)){
        SDL_RenderTexture(renderer, arrowtexture, NULL, &rect);
    }
}