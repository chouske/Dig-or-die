#pragma once
#include <vector>
#include "block.h"
#include "gamestate.h"
using namespace std;
void blockTypeSetup(vector<vector<block>>& blocks);
void generatePath(vector<vector<block>>& blocks, int startY, int maxDepth);
BlockType generateBlock();
void generateBranch(vector<vector<block>>& blocks, int startX, int startY, int maxLength);
moveResult handleMove(GameState &state, int playerID, int dir);