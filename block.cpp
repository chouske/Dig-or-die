#include "block.h"
#include <cmath>
//SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
SDL_Texture* block::textures[9] = {};
block::block(){

}
int block::destroy(){
    int points = BLOCK_POINTS[type];
    settype(EMPTY);
    destroyed = true;
    return points;
}
void block::settype(BlockType t){
    type = t;
    texture = textures[type];
}
BlockType block::gettype() const{
    return type;
}
void block::render(SDL_Renderer *renderer, float x, float y, float size) const{
    SDL_FRect rect = {x, y, size, size};
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}