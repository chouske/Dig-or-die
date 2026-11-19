#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "gamestate.h"
inline float logicalHeight = GRID_Y * cellSize;
inline float logicalWidth = GRID_X * cellSize;
inline float startButtonWidth = 0;
inline float startButtonHeight = 0;
inline float startButtonX = 0;
inline float startButtonY = 0;
inline Uint64 startTime = 0;
inline Uint64 finalTime = 0;
inline Uint64 startButtonTime = 0;
inline float winTextHeight;
inline float winTimerHeight;
inline SDL_Renderer* renderer = nullptr;;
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
void drawTimers(GameState &state);
void drawJoinScreen();
void renderPresent();
void listenText(bool yn);
void drawButtons();
SDL_Texture *loadTex(const char *path);