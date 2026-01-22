#include "block.h"
block::block(BlockType t, SDL_Keycode k){
    type = t;
    key = k;
}
bool block::destroy(){
    if(type == EMPTY){
        return false;
    }
    type = EMPTY;
    return true;
}
void block::settype(BlockType t){
    type = t;
}
BlockType block::gettype() const{
    return type;
}