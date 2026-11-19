#include "gamestate.h"
#include "world.h"
void resetGame(GameState &state){
    state.gameProgress = START;
    //flyingArrows.clear();
    state.players.clear();
    state.blocks.assign(TOTAL_Y, vector<block>(GRID_X));
    blockTypeSetup(state.blocks);
    state.players.push_back(player(false, PLAYER_START_X, PLAYER_START_Y, 1));
    for(int z = 0; z < NUM_PATHS_GUARANTEED; z++){
        generatePath(state.blocks, PLAYER_START_Y + 2, TOTAL_Y - LAVA_HEIGHT - 1);
    }
}
void addPlayer(GameState &state){
    int playerno = state.players.size() + 1;
    state.players.push_back(player(false, PLAYER_START_X + playerno-1, PLAYER_START_Y, playerno));
    playerno++;
}
void removePlayer(GameState &state, int theID){
    for(int i = theID; i < state.players.size(); i++){
        state.players[i].whatPlayer--;
    }
    state.players.erase(state.players.begin() + (theID - 1));
}