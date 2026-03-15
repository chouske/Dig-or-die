#include "block.h"
#include <cmath>
//SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
SDL_Texture* block::textures[9] = {};
block::block(){

}
int block::destroy(){
    int points = BLOCK_POINTS[type];
    if(type != FENCE){
        settype(UNDERGROUND);
        destroyed = true;
    }
    return points;
}
void block::settype(BlockType t){
    type = t;
    texture = textures[type];
    if((type != EMPTY) && (type != FENCE) && (type != LEGENDARY) && (type != LAVA)){
        angle = (rand()%4) * 90;
    }
    else{
        angle = 0;
    }
}
BlockType block::gettype() const{
    return type;
}
void block::render(SDL_Renderer *renderer, float x, float y, float size) const{
    SDL_FRect rect = {x, y, size, size};
    //SDL_RenderTexture(renderer, texture, NULL, &rect);
    SDL_RenderTextureRotated(renderer, texture, NULL, &rect, angle, NULL, SDL_FLIP_NONE);   
}