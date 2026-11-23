#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <functional>
#include "util.h"
class button {
public:
    float x, y, width, height;
    SDL_Texture* texture;
    std::function<void(button&)> update;
    std::function<void()> click;
    std::function<bool()> shouldShow;
    button(float x, float y, float width, float height, const char* filename, std::function<void(button&)> positionFunction, std::function<bool()> showFunction, std::function<void()> clickFunction);
    bool active = true;
    void render();
};
inline vector<button> buttons;
void buttonSetup();
void updateButtons();
void resetButtons();
void checkClick(float cX, float cY);
void buttonCleanup();