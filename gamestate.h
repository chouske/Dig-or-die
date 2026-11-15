#pragma once
#include <vector>
#include "block.h"
#include "player.h"
using namespace std;
enum progress {
    START = 0,
    PLAYING = 1,
    WINNER = 2
};
struct GameState{
    progress gameProgress = START;
    vector<vector<block>> blocks;
    vector<player> players;
    bool tutorialMode = false;
    int winner = 0;
}; 
void resetGame(GameState &state);
void addPlayer(GameState &state);
void removePlayer(GameState &state, int theID);