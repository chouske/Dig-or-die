#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "gamestate.h"
inline float logicalHeight = GRID_Y * cellSize;
inline float logicalWidth = GRID_X * cellSize;
inline float lobbyButtonWidth = logicalWidth / 4.0f;
inline float lobbyButtonHeight = logicalHeight / 16.0f;
inline float lobbyButtonX = (logicalWidth - lobbyButtonWidth) / 2;
inline float lobbyButtonY = logicalHeight / 3.0f;
inline float startButtonWidth = 0;
inline float startButtonHeight = 0;
inline float startButtonX = 0;
inline float startButtonY = 0;
inline float restartButtonWidth = 0;
inline float restartButtonHeight = 0;
inline float restartButtonX = 0;
inline float restartButtonY = 0;
inline float tutorialButtonWidth = 0;
inline float tutorialButtonHeight = 0;
inline float tutorialButtonX = 0;
inline float tutorialButtonY = 0;
inline Uint64 startTime = 0;
inline Uint64 finalTime = 0;
inline Uint64 startButtonTime = 0;
inline float curTitleY = 0;
void rendererSetup(unordered_map<SDL_Keycode, SDL_Texture*>& keyTextures, SDL_Keycode keys[]);
void rendererCleanup();
void drawPlayer(GameState &state, int pY);
void drawGrid(GameState &state, int pY);
void drawArrows(GameState &state, int pX, int pY, unordered_map<SDL_Keycode, SDL_Texture*>& keyTextures, SDL_Keycode keys[]);
float drawSomeText(const string &text, TTF_Font *font, float TEXT_X, float TEXT_Y);
void drawMovingArrows(vector<FlyingArrow> &flyingArrows);
void drawCountdown(int c);
void drawStartGame(GameState &state, int playerID, int countdown);
void clearScreen();
void getWindowSize(int &width, int &height);
void getMouseCoordinates(float pixelX, float pixelY, float &pressX, float &pressY);
void drawHud(GameState &state);
void drawTitleScreen(GameState &state);
void renderPresent();