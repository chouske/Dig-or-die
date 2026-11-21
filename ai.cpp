#include "ai.h"
#include <vector>
struct Nodegs {
    int x, y;
    bool hasDown, hasLeft, hasRight;
};
vector<vector<Nodegs>> aiStacks;
void tryAIMove(int i, int dX, int dY){
    player &aiPlayer = gs.players[i];
    vector<Nodegs> &stack = aiStacks[i];
    int x = aiPlayer.x, y = aiPlayer.y;
    BlockType wasType = gs.blocks[dY + y][dX + x].gettype();
    if(getRandom(0, 99) >= chanceOfMultiBlock){
        MoveResult res = aiPlayer.move(dX, dY, gs.blocks);
        if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
            if(dY == 1){
                stack.back().hasDown = true;
            }
            else if(dX == -1){
                stack.back().hasLeft = true;
            }
            else if(dX == 1){
                stack.back().hasRight = true;
            }
            stack.push_back(Nodegs{ aiPlayer.x, aiPlayer.y, false, false, false });
            //SDL_Log("New Node: %d, %d\n", aiPlayer.x, aiPlayer.y);
            if(wasType == LAVA){
                gs.gameProgress = WINNER;
                finalTime = SDL_GetTicks();
                gs.winner = i+1;
                return;
            }
        }
    }
}
void updateAI(){
    if((gs.gameProgress != PLAYING) || (cs != GAME_SP)){
        return;
    }
    static Uint64 lastUpdate = 0;
    Uint64 curTime = SDL_GetTicks();
    if((curTime - lastUpdate) >= AI_WAIT_MS){
        lastUpdate = curTime;
        for(int i = 1; i < (NUM_AI_PLAYERS + 1); i++){
            vector<Nodegs> &stack = aiStacks[i];
            player &aiPlayer = gs.players[i];
            int x = aiPlayer.x, y = aiPlayer.y;
            Nodegs &prevNode = (stack.size() >= 2) ? stack[stack.size()-2] : stack.back();
            if(!stack.back().hasDown && inBounds(x, y+1, 0, GRID_X, 0, TOTAL_Y) && (gs.blocks[y+1][x].gettype() != BEDROCK) && ((prevNode.x != (x)) || (prevNode.y != (y+1)))) {
                tryAIMove(i, 0, 1);
            }
            else if(!stack.back().hasLeft && inBounds(x-1, y, 0, GRID_X, 0, TOTAL_Y) && (gs.blocks[y][x-1].gettype() != BEDROCK) && ((prevNode.x != (x-1)) || (prevNode.y != (y)))){
                tryAIMove(i, -1, 0);
            }
            else if(!stack.back().hasRight && inBounds(x+1, y, 0, GRID_X, 0, TOTAL_Y) && (gs.blocks[y][x+1].gettype() != BEDROCK) && ((prevNode.x != (x+1)) || (prevNode.y != (y)))){
                tryAIMove(i, 1, 0);
            }
            else{//Dead end, remove one instead
                int oldX = stack[stack.size() - 2].x;
                int oldY = stack[stack.size() - 2].y;
                MoveResult res = aiPlayer.move(oldX - x, oldY - y, gs.blocks);
                if((res == MOVE_SUCCESS_BLOCK) || (res == MOVE_SUCCESS_UNDERGROUND)){
                    stack.pop_back(); 
                }
            }
        }
    }
}
void resetAI(){
    aiStacks.clear();
    for(int i = 0; i < NUM_AI_PLAYERS; i++){
        addPlayer(gs);
    }
    aiStacks.assign(NUM_AI_PLAYERS + 1, vector<Nodegs>());   // slot 0 unused, so indexes match players
    for(int i = 1; i <= NUM_AI_PLAYERS; i++){
        aiStacks[i].push_back(Nodegs{gs.players[i].x, gs.players[i].y, false, false, false});
    }
}