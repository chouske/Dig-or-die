#pragma once
#include <SDL3/SDL.h>

enum BlockType {
    EMPTY = 0,
    DIRT = 1,
    STONE = 2,
    IRON_ORE = 3,
    GOLD_ORE = 4,
    BEDROCK = 5
};

class block {
    public:
        block(BlockType t = EMPTY, SDL_Keycode k = SDLK_DOWN);
        bool destroy();
        void settype(BlockType t);
        BlockType gettype() const;
    private:
        BlockType type;
        SDL_Keycode key;
};