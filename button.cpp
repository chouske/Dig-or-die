#include "button.h"
#include "render.h"
#include "config.h"
#include "util.h"
#include "clientstate.h"
#include "net.h"
#include "gamestate.h"
#include "sound.h"
int titleY = (logicalHeight / 2) - 200;
int titleHeight= 1.8f *logicalHeight / 8.0f;
float curTitleY = 0;
const int startButtonAppears = 750;
button::button(float x, float y, float width, float height, const char* filename, std::function<void(button&)> positionFunction, std::function<bool()> showFunction, std::function<void()> clickFunction){
    texture = loadTex(filename);
    update = positionFunction;
    click = clickFunction;
    shouldShow = showFunction;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
}
void buttonSetup(){
    //Title, plays logo noise
    buttons.push_back(button((logicalWidth - (1.8f * logicalWidth / 2.0f)) / 2, titleY, 1.8f * logicalWidth / 2.0f, titleHeight, "textures/title.bmp", [](button& b) { if (curTitleY < titleY) curTitleY += titleY * 30 / 234; b.y = curTitleY;}, [](){return (cs == MENU);}, []() {if(getRandom(0,1) == 1){playHitSound();}else{playBreakSound();}}));
    //Go to multiplayer
    buttons.push_back(button((logicalWidth - (2.8f * logicalWidth / 4.0f)) / 2, titleY + titleHeight + (logicalHeight / 7.0f), 2.8f * logicalWidth / 4.0f, 2.8f * logicalHeight / 16.0f, "textures/start.bmp", [](button& b) { if (startButtonTime == 0) startButtonTime = SDL_GetTicks(); if ((SDL_GetTicks() - startButtonTime) < startButtonAppears){b.active = false;}else{b.active=true;} },[](){return (cs == MENU);}, [](){setMode(JOIN_GAME);}));
    //Winner/restart
    float restartButtonWidth = logicalWidth / 4.0f;
    float restartButtonHeight = logicalHeight / 16.0f;
    float restartButtonX = (logicalWidth - restartButtonWidth) / 2;
    float restartButtonY = (logicalHeight/3.0f) + (winTextHeight *1.5f) + (winTimerHeight * 4.0f);
    buttons.push_back(button(restartButtonX, restartButtonY, restartButtonWidth, restartButtonHeight, "textures/back.bmp", [](button& b) {b.y = (logicalHeight/3.0f) + (winTextHeight * 1.5f) + (winTimerHeight * 4.0f);}, [](){return (cs == GAME_WINNER);}, []() {resetGame(gs); setMode(MENU);}));
    //Singleplayer
    float singleplayerButtonWidth = 1.0f * logicalWidth / 4.0f;
    float singleplayerButtonHeight = 1.0f * logicalHeight / 16.0f;
    float singleplayerButtonX = 0;
    float singleplayerButtonY = 0;
    buttons.push_back(button(singleplayerButtonX, singleplayerButtonY, singleplayerButtonWidth, singleplayerButtonHeight, "textures/singleplayer.bmp", [](button& b) {}, [](){return (cs == MENU);}, []() {setMode(WAITING_SP);}));
    //Start the game that is waiting, iether 
    float lobbyButtonWidth = logicalWidth / 4.0f;
    float lobbyButtonHeight = logicalHeight / 16.0f;
    float lobbyButtonX = (logicalWidth - lobbyButtonWidth) / 2;
    float lobbyButtonY = logicalHeight / 3.0f;
    buttons.push_back(button(lobbyButtonX, lobbyButtonY, lobbyButtonWidth, lobbyButtonHeight, "textures/start.bmp", [](button& b) {}, [](){return (((cs == WAITING_SP) || (cs == WAITING_MP)) && (playerID == 1));}, [](){if(cs == WAITING_MP){setMode(GAME_MP); vector<uint8_t> beginGame = {(uint8_t)CMSG_START}; sendPacket(client, beginGame, peer);}else{setMode(GAME_SP); countdown = 3; theTime = SDL_GetTicks();}}));
    //Join button
    buttons.push_back(button(lobbyButtonX, logicalHeight * 5.0f / 8.0f, lobbyButtonWidth, lobbyButtonHeight, "textures/start.bmp", [](button& b) {}, [](){return (cs == JOIN_GAME);}, [](){enetConnect(client, peer, typing); setMode(WAITING_MP);}));
}
void updateButtons(){
    for(button &b : buttons){
       b.update(b);
    }
    
}
void button::render(){
    if(!shouldShow() || !active) return;
    SDL_FRect buttonRect = {x, y, width, height};
    SDL_RenderTexture(renderer, texture, NULL, &buttonRect);
}
void resetButtons(){
    curTitleY = 0;
}
void checkClick(float cX, float cY){
    for(button &b : buttons){
        if(b.shouldShow() && b.active && inBounds(cX, cY, b.x, b.x+b.width, b.y, b.y+b.height)){
            b.click();
            hasmovedthistouch = true;
            return;
        }
    }
}
void buttonCleanup(){
    for(button &b : buttons){
        SDL_DestroyTexture(b.texture);
    }
}