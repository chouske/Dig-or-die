#include <sstream>
#include "render.h"
#include "config.h"
#include "util.h"
SDL_Renderer* renderer = nullptr;
SDL_Window* window = nullptr;
TTF_Font* font = nullptr;
TTF_Font* smallerFont = nullptr;
SDL_Texture *titleTexture;
SDL_Texture *startTexture;
SDL_Texture *backTexture;
SDL_Texture *tutorialTexture;
float logicalHeight = GRID_Y * cellSize;
float logicalWidth = GRID_X * cellSize;
SDL_Texture *loadTex(const char *path){
    SDL_Surface *s = SDL_LoadBMP(path);
    SDL_Texture *t = SDL_CreateTextureFromSurface(renderer, s);
    SDL_DestroySurface(s);
    return t;
}
void loadFonts(){
    if (!TTF_Init()) {
        SDL_Log("TTF_Init failed: %s", SDL_GetError());
        return;
    }
    font = TTF_OpenFont("fonts/PRESSSTART.ttf", fontSize);
    if (!font) {
        SDL_Log("Failed to load font: %s", SDL_GetError());
    }
    smallerFont = TTF_OpenFont("fonts/PRESSSTART.ttf", smallerFontSize);
    if (!smallerFont) {
        SDL_Log("Failed to load font: %s", SDL_GetError());
    }
}
void loadTextures(unordered_map<SDL_Keycode, SDL_Texture*>& keyTextures, SDL_Keycode keys[]){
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
    tutorialTexture = loadTex("textures/tutorial.bmp");
}
void rendererSetup(unordered_map<SDL_Keycode, SDL_Texture*>& keyTextures, SDL_Keycode keys[]){
    window = SDL_CreateWindow("Dig or Die", INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderLogicalPresentation(renderer, logicalWidth, logicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    loadFonts();
    loadTextures(keyTextures, keys);
}
void rendererCleanup(){
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}
void drawPlayer(GameState &state, int pY){
    for(int i = 0; i < state.players.size(); i++){
        state.players[i].render(renderer, cellSize, pY);
    }
}
void drawGrid(GameState &state, int pY){
    int downDistance = pY - PLAYER_START_Y;
    for(int row = downDistance; row < downDistance + GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            if(!inBounds(col, row, 0, GRID_X, 0, TOTAL_Y)){
                continue;
            }
            state.blocks[row][col].render(renderer, (col * cellSize), ((row - downDistance) * cellSize), cellSize);
        }     
    }
}
void drawArrows(GameState &state, int pX, int pY, unordered_map<SDL_Keycode, SDL_Texture*>& keyTextures, SDL_Keycode keys[]){
    if(state.gameProgress != PLAYING){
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
        if(state.blocks[adjacentY][adjacentX].gettype() == BEDROCK){
            continue;
        }
        float screenX = (adjacentX * cellSize);
        float screenY = ((adjacentY - (pY- PLAYER_START_Y)) * cellSize);
        SDL_FRect rect = {screenX, screenY, cellSize, cellSize};
        SDL_RenderTexture(renderer, keyTextures[keys[i]], NULL, &rect);
    }
}
float drawSomeText(const string &text, TTF_Font *font, float TEXT_X, float TEXT_Y){
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface* textSurface = TTF_RenderText_Solid(font, text.c_str(), strlen(text.c_str()), white);
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_FRect textRect = {TEXT_X, TEXT_Y, (float)textSurface->w, (float)textSurface->h};
    SDL_RenderTexture(renderer, textTexture, NULL, &textRect);
    float height = textSurface->h;
    SDL_DestroySurface(textSurface);
    SDL_DestroyTexture(textTexture);
    return height;
}
void drawMovingArrows(vector<FlyingArrow> &flyingArrows){
    int xOffsets[4] = {0, 1, 0, -1};
    int yOffsets[4] = {-1, 0, 1, 0};
    for(int i = 0; i < flyingArrows.size(); i++){
        flyingArrows[i].x += flyingArrows[i].dx;
        flyingArrows[i].y += flyingArrows[i].dy;
        SDL_FRect rect = {flyingArrows[i].x, flyingArrows[i].y, cellSize, cellSize};
        SDL_RenderTexture(renderer, flyingArrows[i].whichKey, NULL, &rect);
    }
};
void drawCountdown(int c){
    if(c != -1){
        drawSomeText(to_string(c).c_str(), font, logicalWidth/2.0f, logicalHeight/2.0f);
    }
}
void drawStartGame(GameState &state, int playerID, int countdown){
    if((state.gameProgress != START) || (countdown != -1) || (playerID != 1)){
        return;
    }
    SDL_FRect lobbyRect = {lobbyButtonX, lobbyButtonY, lobbyButtonWidth, lobbyButtonHeight};
    SDL_RenderTexture(renderer, startTexture, NULL, &lobbyRect);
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
void drawHud(GameState &state){
    if(state.gameProgress == START){
        return;
    }
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    Uint64 currentTime;
    if(state.gameProgress == PLAYING){ 
        currentTime = SDL_GetTicks();
    }
    else{
        currentTime = finalTime;
    }
    Uint64 elapsed = currentTime - startTime;
    Uint64 whatMinutes = elapsed/60000;
    Uint64 whatSeconds = (elapsed/1000)%60;
    Uint64 whatMilliseconds = elapsed%1000;
    //float rightX = logicalWidth - GAP_X - (6*cellSize); 
    string timeText = to_string(whatMinutes) + ":" + to_string(whatSeconds) + ":" + to_string(whatMilliseconds);
    //string pointstext = "Points: " + to_string(state.myPlayer.points);
    if(state.gameProgress != WINNER){
        //float height = drawSomeText(pointstext, font, 0, 0);
        drawSomeText(timeText, font, 0, 0);
    }
    else{
        string winnerText = "Player " + to_string(state.winner) + " wins!";
        int winTextHeight = drawSomeText(winnerText, font, (logicalWidth/8.0f), (logicalHeight/3.0f));
        //int winPointsHeight = drawSomeText(pointstext, font, (logicalWidth/3.0f), (logicalHeight/3.0f) + winTextHeight);
        int winTimerHeight = drawSomeText(timeText, font, (logicalWidth/4.0f), (logicalHeight/3.0f)+(winTextHeight)*1.5);
        restartButtonWidth = logicalWidth / 4.0f;
        restartButtonHeight = logicalHeight / 16.0f;
        restartButtonX = (logicalWidth - restartButtonWidth) / 2;
        restartButtonY = (logicalHeight/3.0f) + (winTextHeight *1.5f) + (winTimerHeight * 4.0f);
        SDL_FRect restartRect = {restartButtonX, restartButtonY, restartButtonWidth, restartButtonHeight};
        SDL_RenderTexture(renderer, startTexture, NULL, &restartRect);
    }
}
void drawTitleScreen(GameState &state){
    if(state.gameProgress != START){
        return;
    }
    float titleWidth = 1.8f * logicalWidth / 2.0f;
    float titleHeight = 1.8f *logicalHeight / 8.0f;
    float titleX = (logicalWidth - titleWidth) / 2;
    float titleY = (logicalHeight / 2) - 200;
    SDL_FRect titleRect = {titleX, curTitleY, titleWidth, titleHeight};
    if(!state.tutorialMode){
        SDL_RenderTexture(renderer, titleTexture, NULL, &titleRect);
    }
    else{
        string helptext = "The goal of Dig or Die is to\nreach the bottom of the world\nSwipe the corresponding\ndirection of the block you want\nto travel to or press the\ncorresponding arrow key";
        istringstream stream(helptext);
        string line;
        int add = 0;
        while(getline(stream, line, '\n')){
            float res = drawSomeText(line, smallerFont, logicalWidth/40, (logicalHeight/4) + add);
            add += (smallerFontSize*2);
        }
    }
    if(curTitleY < titleY){
        curTitleY += titleY * 30 / 234;
        return;
    }
    if(startButtonTime == 0){
        startButtonTime = SDL_GetTicks();
    }
    
    if((SDL_GetTicks() - startButtonTime) < startButtonAppears){
        return;
    }
    //Now draw start button
    startButtonWidth = 2.8f * logicalWidth / 4.0f;
    startButtonHeight = 2.8f * logicalHeight / 16.0f;
    startButtonX = (logicalWidth - startButtonWidth) / 2;
    startButtonY = titleY + titleHeight + (logicalHeight / 7.0f);
    SDL_FRect startRect = {startButtonX, startButtonY, startButtonWidth, startButtonHeight};
    SDL_RenderTexture(renderer, startTexture, NULL, &startRect);
    tutorialButtonWidth = 1.0f * logicalWidth / 4.0f;
    tutorialButtonHeight = 1.0f * logicalHeight / 16.0f;
    tutorialButtonX = 0;
    tutorialButtonY = 0;
    
    if(!state.tutorialMode){
        SDL_FRect tutorialRect = {tutorialButtonX, tutorialButtonY, tutorialButtonWidth, tutorialButtonHeight};
        SDL_RenderTexture(renderer, tutorialTexture, NULL, &tutorialRect);
    }
    else{
        SDL_FRect tutorialRect = {tutorialButtonX, tutorialButtonY, tutorialButtonWidth, tutorialButtonHeight};
        SDL_RenderTexture(renderer, backTexture, NULL, &tutorialRect);
    }
}
void renderPresent(){
    SDL_RenderPresent(renderer);
}