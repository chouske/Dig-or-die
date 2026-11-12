#include <cstdlib>
#include "world.h"
#include "block.h"
#include "config.h"
#include "util.h"
void blockTypeSetup(vector<vector<block>>& blocks){
    int TOTAL_Y = blocks.size();
    int TOTAL_X = blocks[0].size();
    for(int row = 0; row < TOTAL_Y; row++){
        for(int col = 0; col < TOTAL_X; col++){
            if(row < (GROUND_START_Y-1)){
                blocks[row][col].settype(EMPTY);
            }
            else if(row == (GROUND_START_Y-1)){
                blocks[row][col].settype(FENCE);
            }
            else if(row == GROUND_START_Y){
                blocks[row][col].settype(DIRT);
            }
            else if(row < (TOTAL_Y-LAVA_HEIGHT)){
                blocks[row][col].settype(BEDROCK);
            }
            else{
                blocks[row][col].settype(LAVA);
            }
        }
    }
}
void generatePath(vector<vector<block>>& blocks, int startY, int maxDepth){//Start at start, maxdepth is not relative to start
    int PATH_X = getRandom(0, GRID_X-1); //Make random
    int PATH_Y = startY;
    while(PATH_Y <= maxDepth){
        BlockType type = generateBlock();
        blocks[PATH_Y][PATH_X].settype(type);
        if(getRandom(0, 9) == 0){
            generateBranch(blocks, PATH_X, PATH_Y, BRANCH_LENGTH);

        }
        int randnum = getRandom(0, TOTAL_DIRECTION_WEIGHT-1);
        if(randnum < DIRECTION_WEIGHTS[0]){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < (DIRECTION_WEIGHTS[0] + DIRECTION_WEIGHTS[1])){//Right
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
            }
        }
        else{
            PATH_Y++;
        }
    }
}
BlockType generateBlock(){
    int randnum = getRandom(0, TOTAL_BLOCK_WEIGHT-1);
    if(randnum < BLOCK_WEIGHTS[0]){//Dirt
        return DIRT;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1])){//Stone
        return STONE;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2])){//Iron
        return IRON;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2] + BLOCK_WEIGHTS[3])){//Gold
        return GOLD;
    }
    if(randnum < (BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2] + BLOCK_WEIGHTS[3] + BLOCK_WEIGHTS[4])){//Gravel
        return GRAVEL;
    }
    else{//Legendary
        return LEGENDARY;
    }
}
void generateBranch(vector<vector<block>>& blocks, int startX, int startY, int maxLength){//Start at start, maxdepth is not relative to start
    int movecounter = 0;
    int randnum = getRandom(0, 1);
    int PATH_X = startX;
    int PATH_Y = startY;
    if(randnum == 0){//Left
        while(movecounter < maxLength){
            if(PATH_X > 0){
                PATH_X--;
                movecounter++;
            }
            else{
                break;
            }
            BlockType type = generateBlock();
            blocks[PATH_Y][PATH_X].settype(type);
        }
    }
    else{//Right
        while(movecounter < maxLength){
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
                movecounter++;
            }
            else{
                break;
            }
            BlockType type = generateBlock();
            blocks[PATH_Y][PATH_X].settype(type);
        }
    }
    for(int i = 0; i < maxLength; i++){
        BlockType type = generateBlock();
        blocks[PATH_Y][PATH_X].settype(type);
        int randnum = getRandom(0, TOTAL_DIRECTION_WEIGHT-1);
        if(randnum < DIRECTION_WEIGHTS[0]){//Left
            if(PATH_X > 0){
                PATH_X--;
            }
        }
        else if(randnum < (DIRECTION_WEIGHTS[0] + DIRECTION_WEIGHTS[1])){//Right
            if(PATH_X < (GRID_X-1)){
                PATH_X++;
            }
        }
        else{
            if(PATH_Y < (TOTAL_Y - LAVA_HEIGHT - 1)){
                PATH_Y++;
            }
        }
    }
}
void handleMove(GameState &state, int playerID, SDL_Keycode curkey){
    bool moved = false;
    int right = 0, down = 0;
    if((state.gameProgress != PLAYING)){
        return;
    }
    if(curkey == SDLK_W){//Up
        down--;
        moved = true;
    }
    else if(curkey == SDLK_A){//Left
        right--;
        moved = true;
    }
    else if(curkey == SDLK_D){//Right
        right++;
        moved = true;
    }
    else if(curkey == SDLK_S){//Down
        down++;
        moved = true;
    }      
    if(moved){
        int targetX = state.players[playerID-1].x + right;
        int targetY = state.players[playerID-1].y + down;
        BlockType wasType = UNDERGROUND;
        if(inBounds(targetX, targetY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)) {
            wasType= state.blocks[targetY][targetX].gettype();
        }
        MoveResult theMoveResult = state.players[playerID-1].move(right, down, state.blocks);
        int destX = state.players[playerID-1].x;
        int destY = state.players[playerID-1].y;
        if(theMoveResult == MOVE_SUCCESS_BLOCK){//Destroyed a block in one hit
            //MIX_SetTrackAudio(track, blockBreakSounds[getRandom(0,1)]);
            //MIX_PlayTrack(track, 0);
            if(wasType == LAVA){
                //whoWon = 1; //Actual player won!
                state.gameProgress = WINNER;
                state.winner = playerID;
                //finalTime = SDL_GetTicks();
            }
        }
        else if(theMoveResult == MOVE_MULTI_HIT){
            //spawnFlyingArrow(state, targetX, targetY, curkey);
            //SDL_Log("Key pressed: %s", SDL_GetKeyName(curkey));
        }
        /*if(theMoveResult != MOVE_BLOCKED){
            for(int i = 3; i > 0; i--) {
                int j = getRandom(0, i);
                int temp = keys[i];
                keys[i] = keys[j];
                keys[j] = temp;
            }
        }*/
    }
    //hasmovedthistouch = true;
}