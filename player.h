#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include "block.h"
#include "config.h"
#include "util.h"
class player {
    public:
        static SDL_Texture* playerTextures[4][2];
        enum Direction {
            LEFT,
            RIGHT
        };
        Direction dir = LEFT;
        player();
        player(bool isAi, int startX, int startY, int playerno);
        void render(SDL_Renderer *renderer, float cellSize, int cameraY);
        MoveResult move(int right, int down, std::vector<std::vector<block>>& blocks);
        void update(std::vector<std::vector<block>>& blocks);
        int x, y, points;
        int whatPlayer;
        bool ai;
        SDL_Texture *currentTexture;
};
