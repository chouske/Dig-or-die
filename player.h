#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "block.h"
#include "config.h"
class player {
    public:
        enum Direction {
            LEFT,
            RIGHT
        };
        Direction dir = LEFT;
        player();
        player(bool isAi, int startX, int startY, SDL_Texture *t);
        void render(SDL_Renderer *renderer, float cellSize, int cameraY);
        MoveResult move(int right, int down, std::vector<std::vector<block>>& blocks);
        int x, y, points;
        bool ai;
        SDL_Texture *texture;
};