#include <SDL3/SDL.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
void HSVtoRGB(float h, float s, float v, int& r, int& g, int& b) {
    float c = v * s;
    float x = c * (1 - fabs(fmod(h / 60.0, 2) - 1));
    float m = v - c;
    
    float r1, g1, b1;
    if (h < 60) { r1 = c; g1 = x; b1 = 0; }
    else if (h < 120) { r1 = x; g1 = c; b1 = 0; }
    else if (h < 180) { r1 = 0; g1 = c; b1 = x; }
    else if (h < 240) { r1 = 0; g1 = x; b1 = c; }
    else if (h < 300) { r1 = x; g1 = 0; b1 = c; }
    else { r1 = c; g1 = 0; b1 = x; }
    
    r = (r1 + m) * 255;
    g = (g1 + m) * 255;
    b = (b1 + m) * 255;
}
int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Dig or die", 800, 600, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    bool running = true;
    SDL_Event event;
    float hue = 0;
    int r, g, b;
    float X_LOCATION = 0;
    enum BlockType {
        EMPTY = 0,
        DIRT = 1,
        STONE = 2,
        IRON_ORE = 3,
        GOLD_ORE = 4
    };
    const int GRID_X = 10;
    const int GRID_Y = 10;
    srand(time(NULL));

    BlockType blocks[GRID_Y][GRID_X];
    for(int row = 0; row < GRID_Y; row++){
        for(int col = 0; col < GRID_X; col++){
            blocks[row][col] = BlockType(rand() % 5);
        }
    }
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) {
                        SDL_Log("Quit");
                        running = false;
                    }
            }
        }
        const bool* keystate = SDL_GetKeyboardState(NULL);
        
        if (keystate[SDL_SCANCODE_RIGHT]) {
            X_LOCATION += 1;  // Adjust speed here
        }
        if (keystate[SDL_SCANCODE_LEFT]) {
            X_LOCATION -= 1;
        }    
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        HSVtoRGB(hue, 1.0f, 1.0f, r, g, b);
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_FRect rect = {350 + X_LOCATION, 250, 100, 100};
        SDL_RenderFillRect(renderer, &rect);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
        hue += 1;
        if(hue == 361){
            hue = 0;
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}