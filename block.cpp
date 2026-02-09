#include "block.h"
#include <cmath>
//SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
block::block(){

}
int block::destroy(){
    int points = BLOCK_POINTS[type];
    type = EMPTY;
    destroyed = true;
    return points;
}
void block::settype(BlockType t){
    type = t;
}
BlockType block::gettype() const{
    return type;
}
void block::render(SDL_Renderer *renderer, float x, float y, float size) const{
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
        case LEGENDARY:
            SDL_SetRenderDrawColor(renderer, 192, 175, 208, 255);
            break;
        case LAVA:
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            break;
    }
    SDL_FRect rect = {x, y, size, size};
    SDL_RenderFillRect(renderer, &rect);
}