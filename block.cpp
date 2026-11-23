#include "block.h"
#include "util.h"
//SDL_Keycode keys[] = {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT};
SDL_Texture* block::textures[11] = {};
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
    if((type != EMPTY) && (type != FENCE) && (type != LEGENDARY) && (type != LAVA)){
        angle = (getRandom(0,3)) * 90;
    }
    else{
        angle = 0;
    }
}
BlockType block::gettype() const{
    return type;
}
const void block::render(SDL_Renderer *renderer, float x, float y, float size) const{
    SDL_FRect rect = {x, y, size, size};
    //SDL_RenderTexture(renderer, texture, NULL, &rect);
    SDL_RenderTextureRotated(renderer, textures[type], NULL, &rect, angle, NULL, SDL_FLIP_NONE);   
}