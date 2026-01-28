#pragma once
#include <SDL3/SDL.h>

enum BlockType {
    EMPTY = 0,
    DIRT = 1,
    STONE = 2,
    IRON_ORE = 3,
    GOLD_ORE = 4,
    BEDROCK = 5,
    FENCE = 6
};
class block {
    public:
        block();
        bool destroy();
        void settype(BlockType t);
        BlockType gettype() const;
        void setkey(SDL_Keycode k, SDL_Texture* t);
        SDL_Keycode getkey() const;
        void render(SDL_Renderer *renderer, float x, float y, float size, int playerRow, int playerCol, int currentRow, int currentCol) const;
    private:
        BlockType type;
        SDL_Keycode key = SDLK_UNKNOWN;
        SDL_Texture *arrowtexture;
        bool destroyed = false;
};