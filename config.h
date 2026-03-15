#pragma once
const int GRID_X = 10;
const int GRID_Y = 16;
const int PLAYER_START_Y = GRID_Y-2;
const int GROUND_START_Y = PLAYER_START_Y+1;
const int PLAYER_START_X = 4;
const int TOTAL_X = GRID_X;
const int TOTAL_Y = GRID_Y * 4;
const int INITIAL_WINDOW_WIDTH = 390;
const int INITIAL_WINDOW_HEIGHT = 844;
const int LAVA_HEIGHT = 4;
const int ARROW_MOVE_SPEED = 30;
const int chanceOfMultiBlock = 20;
const int fontSize = 48;
const int NUM_KEYS = 4;
const int STOP_RENDERING_AI = GRID_Y - PLAYER_START_Y;
const int NUM_AI_PLAYERS = 3; //Max 3
const int NUM_PATHS_GUARANTEED = 3; //Suggested 3 for now
const int FAKE_PATH_LENGTH = 4; //Paths not branches
const int DIRECTION_WEIGHTS[] = {1, 1, 1};
//const int WEIGHT_LEFT = 3;
//const int WEIGHT_RIGHT = 3;
//const int WEIGHT_DOWN = 3;
const int TOTAL_DIRECTION_WEIGHT = DIRECTION_WEIGHTS[0] + DIRECTION_WEIGHTS[1] + DIRECTION_WEIGHTS[2];//Left, right, down
const int BLOCK_WEIGHTS[] = {2, 57, 10, 8, 2, 1};
const int TOTAL_BLOCK_WEIGHT = BLOCK_WEIGHTS[0] + BLOCK_WEIGHTS[1] + BLOCK_WEIGHTS[2] + BLOCK_WEIGHTS[3] + BLOCK_WEIGHTS[4];
const int BRANCH_LENGTH = 3;
const int AI_WAIT_MS = 250;
const int startButtonAppears = 1000;
const int NUM_BLOCK_TYPES = 11;
enum MoveResult {
    MOVE_BLOCKED,
    MOVE_SUCCESS_BLOCK,
    MOVE_SUCCESS_UNDERGROUND,
    MOVE_MULTI_HIT
};

