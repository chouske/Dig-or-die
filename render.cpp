#include <iostream>
#include "render.h"
#include "config.h"
#include "util.h"
#include "clientstate.h"
#include "button.h"
#include "player.h"
SDL_Window* window = nullptr;
TTF_Font* font = nullptr;
TTF_Font* smallerFont = nullptr;
SDL_Texture *titleTexture;
SDL_Texture *startTexture;
SDL_Texture *backTexture;
SDL_Texture *singleplayerTexture;
SDL_Texture *loadTex(const char *path){
    SDL_Surface *s = SDL_LoadBMP(path);
    SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
    SDL_DestroySurface(s);
    return t;
}
void loadFonts(){
    if (!TTF_Init()) {
        cerr << "TTF_Init failed: " << SDL_GetError() << "\n";
        return;
    }
    font = TTF_OpenFont("fonts/PRESSSTART.ttf", fontSize);
    if (!font) {
        cerr << "Failed to load font: " << SDL_GetError() << "\n";
    }
    smallerFont = TTF_OpenFont("fonts/PRESSSTART.ttf", smallerFontSize);
    if (!smallerFont) {
        cerr << "Failed to load font: " << SDL_GetError() << "\n";
    }
}
void loadTextures(){
    const char *keyFileNames[] = {"textures/arrows/upBlock.bmp", "textures/arrows/downBlock.bmp", "textures/arrows/leftBlock.Bmp", "textures/arrows/rightBlock.bmp"};
    for(int i = 0; i < NUM_KEYS; i++){
        keyTextures[keys[i]] = loadTex(keyFileNames[i]);
    }
    const char *base= "textures/players/player";
    const char *suffixes[] = {"_stand.bmp", "_fall.bmp", "_dig.bmp"};
    for(int i = 0; i < (NUM_AI_PLAYERS + 1); i++){
        for(int j = 0; j < 3; j++){
            string filename = base + to_string(i+1) + suffixes[j];
            player::playerTextures[i][j] = loadTex(filename.c_str());
        }
    }
    const char *blockFileNames[] = {"textures/blocks/empty.bmp", "textures/blocks/dirt.bmp", "textures/blocks/stone.bmp", "textures/blocks/iron.bmp", "textures/blocks/gold.bmp", "textures/blocks/bedrock.bmp", "textures/blocks/fence.bmp", "textures/blocks/legendary.bmp", "textures/blocks/lava.bmp", "textures/blocks/underground.bmp", "textures/blocks/gravel.bmp"} ;
    for(int i = 0; i < NUM_BLOCK_TYPES; i++){
        block::textures[i] = loadTex(blockFileNames[i]);
        SDL_SetTextureScaleMode(block::textures[i], SDL_SCALEMODE_NEAREST);
    }
    titleTexture = loadTex("textures/title.bmp");
    startTexture = loadTex("textures/start.bmp");
    backTexture= loadTex("textures/back.bmp");
    singleplayerTexture = loadTex("textures/singleplayer.bmp");
}
void rendererSetup(){
    window = SDL_CreateWindow("Dig or Die", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderLogicalPresentation(renderer, logicalWidth, logicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    loadFonts();
    loadTextures();
}
void rendererCleanup(){
    for(int i = 0; i < NUM_AI_PLAYERS + 1; i++){
        for(int j = 0; j < 3; j++){
            SDL_DestroyTexture(player::playerTextures[i][j]);
        }
    }
    for(int i = 0; i < NUM_BLOCK_TYPES; i++){
        SDL_DestroyTexture(block::textures[i]);
    }
    for(int i = 0; i < NUM_KEYS; i++){
        SDL_DestroyTexture(keyTextures[keys[i]]);  // Use keys[i], not i
    }
    buttonCleanup();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}
void drawPlayer(int pY){
    for(player &p : gs.players){
        p.render(renderer, cellSize, pY);
    }
}
void drawGrid(int pY){
    int downDistance = pY - PLAYER_START_Y;
    for(int row = downDistance; row < downDistance + GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            if(!inBounds(col, row, 0, GRID_X, 0, TOTAL_Y)){
                continue;
            }
            gs.blocks[row][col].render(renderer, (col * cellSize), ((row - downDistance) * cellSize), cellSize);
        }     
    }
}
void drawArrows(int pX, int pY){
    if((cs != GAME_MP) && (cs != GAME_SP)){
        return;
    }
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < NUM_KEYS; i++){
        int adjacentX = pX + xOffsets[i];
        int adjacentY = pY + yOffsets[i];
        if(!inBounds(adjacentX, adjacentY, 0, GRID_X, PLAYER_START_Y, TOTAL_Y)){
            continue;
        }
        if(gs.blocks[adjacentY][adjacentX].gettype() == BEDROCK){
            continue;
        }
        float screenX = (adjacentX * cellSize);
        float screenY = ((adjacentY - (pY- PLAYER_START_Y)) * cellSize);
        SDL_FRect rect = {screenX, screenY, cellSize, cellSize};
        SDL_RenderTexture(renderer, keyTextures[keys[i]], NULL, &rect);
    }
}
float drawSomeText(const string &text, TTF_Font *font, float TEXT_X, float TEXT_Y){
    if(text.empty()){
        return -1;
    }
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface* textSurface = TTF_RenderText_Solid(font, text.c_str(), text.size(), white);
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_FRect textRect = {TEXT_X, TEXT_Y, (float)textSurface->w, (float)textSurface->h};
    SDL_RenderTexture(renderer, textTexture, NULL, &textRect);
    float height = textSurface->h;
    SDL_DestroySurface(textSurface);
    SDL_DestroyTexture(textTexture);
    return height;
}
void drawMovingArrows(vector<flyingArrow> &flyingArrows){
    for(flyingArrow &a : flyingArrows){
        a.x += a.dx;
        a.y += a.dy;
        SDL_FRect rect = {a.x, a.y, cellSize, cellSize};
        SDL_RenderTexture(renderer, a.whichKey, NULL, &rect);
    }
};
void drawCountdown(int c){
    if(c != 0){
        drawSomeText(to_string(c).c_str(), font, logicalWidth/2.0f, logicalHeight/2.0f);
    }
}
void clearScreen(){
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}
void getWindowSize(int &width, int &height){
    SDL_GetWindowSize(window, &width, &height);
}
void getMouseCoordinates(float pixelX, float pixelY, float &pressX, float &pressY){
    SDL_RenderCoordinatesFromWindow(renderer, pixelX, pixelY, &pressX, &pressY);
}
void drawButtons(){
    for(button &b : buttons){
        b.render();
    }
}
void drawTimers(){
    if((cs != GAME_MP) && (cs != GAME_SP) && (cs != GAME_WINNER)){
        return;
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    Uint64 theTime;
    string timeText;
    if(gs.gameProgress == START)
    {
        timeText = "0:0:0";
    }
    else{
        if(gs.gameProgress == PLAYING){ 
            theTime = SDL_GetTicks();
        }
        else{//Winner
            theTime = finalTime;
        }
         Uint64 elapsed = theTime - startTime;
        Uint64 whatMinutes = elapsed/60000;
        Uint64 whatSeconds = (elapsed/1000)%60;
        Uint64 whatMilliseconds = elapsed%1000;
        timeText = to_string(whatMinutes) + ":" + to_string(whatSeconds) + ":" + to_string(whatMilliseconds);
    }
    
   
    if(gs.gameProgress != WINNER){
        //float height = drawSomeText(pointstext, font, 0, 0);
        drawSomeText(timeText, font, 0, 0);
    }
    else{
        string winnerText = "Player " + to_string(gs.winner) + " wins!";
        winTextHeight = drawSomeText(winnerText, font, (logicalWidth/16.0f), (logicalHeight/3.0f));
        //int winPointsHeight = drawSomeText(pointstext, font, (logicalWidth/3.0f), (logicalHeight/3.0f) + winTextHeight);
        winTimerHeight = drawSomeText(timeText, font, (logicalWidth/4.0f), (logicalHeight/3.0f)+(winTextHeight)*1.5);
    }
}
void renderPresent(){
    SDL_RenderPresent(renderer);
}
void drawJoinScreen(){
    if(cs != JOIN_GAME){
        return;
    }
    drawSomeText("Enter ip address", font, logicalWidth/64.0f, logicalHeight/6.0f);
    drawSomeText("of server", font, logicalWidth/6.0f, logicalHeight/5.0f);
    drawSomeText(typing, font, (logicalWidth/8.0f), (logicalHeight/3.0f));
}
void listenText(bool yn){
    if(yn){
        SDL_StartTextInput(window);
    }
    else{
        SDL_StopTextInput(window);
    }
}