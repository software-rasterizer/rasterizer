#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

#define WIDTH 1024
#define HEIGHT 512


int main(int argc, char *argv[]) {
    // initialize SDL
    SDL_Init(SDL_INIT_VIDEO);

    // create window to render to
    SDL_Window* win = SDL_CreateWindow("Rasterizer", WIDTH, HEIGHT, 0);
    if (win == nullptr) {
        fprintf(stderr, "Error initializing window %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(win, NULL);  // create renderer for new window
    if (renderer == nullptr) {
        fprintf(stderr, "Error initializing renderer %s", SDL_GetError());
        SDL_DestroyWindow(win);  // destroy window
        SDL_Quit();
        return 1;
    }

    bool quit = false;
    SDL_Event event;

    while (!quit) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                quit = true;
            }
        }
    }

    return 0;
}
