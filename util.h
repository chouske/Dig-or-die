#include <cstdlib> 
enum MoveResult {
    MOVE_BLOCKED,
    MOVE_SUCCESS_BLOCK,
    MOVE_SUCCESS_UNDERGROUND,
    MOVE_MULTI_HIT
};
inline bool inBounds(int x, int y, int minX, int maxX, int minY, int maxY) {
    return ((x >= minX) && (x < maxX) && (y >= minY) && (y < maxY));
}
inline int getRandom(int lower, int upper){
    return (rand() % (upper+1-lower)) + lower;
}