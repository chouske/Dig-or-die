#pragma once
#include <SDL3/SDL.h>

enum BlockType {
    EMPTY = 0,
    DIRT = 1,
    STONE = 2,
    IRON_ORE = 3,
    GOLD_ORE = 4,
    BEDROCK = 5,
    FENCE = 6,
    LEGENDARY = 7,
    LAVA = 8
};
const int BLOCK_POINTS[] = {0, 1, 1, 2, 3, 0, 0, 10, 0};
class block {
    public:
        block();
        int destroy();
        void settype(BlockType t);
        BlockType gettype() const;
        void render(SDL_Renderer *renderer, float x, float y, float size) const;
    private:
        BlockType type;
        SDL_Keycode key = SDLK_UNKNOWN;
        bool destroyed = false;
};