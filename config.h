#pragma once
const int PLAYER_START_Y = 30;
const int PLAYER_START_X = 4;
const int GROUND_START_Y = PLAYER_START_Y+1;
const int GRID_X = 20;
const int GRID_Y = 32;
const int TOTAL_X = GRID_X;
const int TOTAL_Y = GRID_Y * 2;
const int INITIAL_WINDOW_WIDTH = 390;
const int INITIAL_WINDOW_HEIGHT = 844;
const int LAVA_HEIGHT = 4;
const int ARROW_MOVE_SPEED = 30;
const int chanceOfMultiBlock = 20;
const int fontSize = 24;
const int NUM_KEYS = 4;
const int STOP_RENDERING_AI = GRID_Y - PLAYER_START_Y;
const int NUM_AI_PLAYERS = 3; //Max 3
const int NUM_PATHS_GUARANTEED = 3; //Suggested 3 for now
const int FAKE_PATH_LENGTH = 4; //Paths not branches
const int WEIGHT_LEFT = 3;
const int WEIGHT_RIGHT = 3;
const int WEIGHT_DOWN = 3;
const int TOTAL_WEIGHT = WEIGHT_LEFT + WEIGHT_RIGHT + WEIGHT_DOWN;
const int BRANCH_LENGTH = 3;
const int AI_WAIT_MS = 1000;
const int startButtonAppears = 1000;
const int chanceOfNormalBlock = 95;
enum MoveResult {
    MOVE_BLOCKED,
    MOVE_SUCCESS_BLOCK,
    MOVE_SUCCESS_EMPTY,
    MOVE_MULTI_HIT
};