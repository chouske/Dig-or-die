#pragma once
#include <SDL3/SDL.h>

class player {
    public:
        player(int startX, int startY, SDL_Texture *t);
        void render(SDL_Renderer *renderer, float GAP_X, float GAP_Y, float cellSize);
        void move(int right, int down);
        int x, y, points;
        SDL_Texture *texture;
};