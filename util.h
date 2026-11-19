#pragma once
#include <enet/enet.h>
#include <cstdlib> 
#include <vector>
using namespace std;
enum MoveResult {
    MOVE_BLOCKED,
    MOVE_SUCCESS_BLOCK,
    MOVE_SUCCESS_UNDERGROUND,
    MOVE_MULTI_HIT
};
struct FlyingArrow {
    float x, y, dx, dy;
    Uint64 startTime;   
    SDL_Texture *whichKey;
};
enum clientState{
    MENU,
    JOIN_GAME,
    WAITING_SP,
    WAITING_MP,
    GAME_MP,
    GAME_SP,
    GAME_WINNER
};
inline bool inBounds(int x, int y, int minX, int maxX, int minY, int maxY) {
    return ((x >= minX) && (x < maxX) && (y >= minY) && (y < maxY));
}
//Upper and lower inclusive
inline int getRandom(int lower, int upper){
    return (rand() % (upper+1-lower)) + lower;
}