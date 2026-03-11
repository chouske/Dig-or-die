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
void block::settype(BlockType t, SDL_Texture *tt){
    type = t;
    texture = tt;
}
BlockType block::gettype() const{
    return type;
}
void block::render(SDL_Renderer *renderer, float x, float y, float size) const{
    SDL_FRect rect = {x, y, size, size};
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}