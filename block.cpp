#include "block.h"
#include "util.h"
#include "config.h"
extern SDL_Texture *titleTexture;
extern SDL_Texture *tutorialTexture;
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
    if (type < 0 || type >= NUM_BLOCK_TYPES || textures[type] == titleTexture || textures[type] == tutorialTexture) {
    SDL_Log("ANOMALY block::render type=%d tex=%p title=%p tut=%p x=%.1f y=%.1f",
            (int)type, (void*)textures[type], (void*)titleTexture, (void*)tutorialTexture, x, y);
}
    SDL_RenderTextureRotated(renderer, textures[type], NULL, &rect, angle, NULL, SDL_FLIP_NONE);   
}