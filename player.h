#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <vector>
#include "block.h"
#include "config.h"
#include "util.h"
enum Action{ ACT_STAND = 0, ACT_FALL = 1, ACT_DIG = 2 };
class player {
    public:
        static SDL_Texture* playerTextures[4][3];
        enum Direction {
            LEFT = 0,
            RIGHT = 1
        };
        Uint64 lastmove = 0;
        Uint64 lastanimmove = 0;
        Direction dir = LEFT;
        player();
        player(bool isAi, int startX, int startY, int playerno);
        const void render(SDL_Renderer *renderer, float cellSize, int cameraY);
        MoveResult move(int right, int down, std::vector<std::vector<block>>& blocks);
        void update(std::vector<std::vector<block>>& blocks);
        int x, y, points;
        int whatPlayer;
        bool ai;
        Action currentAct = ACT_STAND;
        float shrink = 1;
};
