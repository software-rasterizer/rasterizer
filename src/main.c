#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "rasterizer.h"

#define WIDTH 1024
#define HEIGHT 512


// test function
void renderRectangle(float x, float y, float width, float height, SDL_Renderer *renderer) {
    SDL_FRect testRectangle = {x, y, width, height};
    SDL_RenderFillRect(renderer, &testRectangle);
}


int main(int argc, char **argv) {
    // initialize SDL
    SDL_Init(SDL_INIT_VIDEO);

    // create window to render to
    SDL_Window *win = SDL_CreateWindow("Rasterizer", WIDTH, HEIGHT, 0);
    if (win == nullptr) {
        fprintf(stderr, "Error initializing window %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(win, nullptr); // create renderer for new window
    if (renderer == nullptr) {
        fprintf(stderr, "Error initializing renderer %s", SDL_GetError());
        SDL_DestroyWindow(win); // destroy window
        SDL_Quit();
        return 1;
    }

    SDL_Texture* screenTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, RASTERIZER_WIDTH, RASTERIZER_HEIGHT);
    Display* display = getDisplay();

    // TODO: remove this once actual content
    for (int i = 0; i < RASTERIZER_HEIGHT; i++) {
        for (int j = 0; j < RASTERIZER_WIDTH; j++) {
            switch (i / 8 % 3) {
                case 0:
                    display->display[i][j] = 0xFF0000FF;
                    break;
                case 1:
                    display->display[i][j] = 0x00FF00FF;
                    break;
                case 2:
                    display->display[i][j] = 0x0000FFFF;
                    break;
                default:
                    printf("%d\n", j % 3);
                    display->display[i][j] = 0xFF00FFFF;
                    break;
            }

        }
    }

    bool quit = false;
    SDL_Event event;


    while (!quit) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                quit = true;
            }
        }

        // clear window
        SDL_RenderClear(renderer);

        SDL_UpdateTexture(screenTexture, nullptr, display, RASTERIZER_WIDTH * 4);
        SDL_RenderTexture(renderer, screenTexture, nullptr, nullptr);

        // render current frame
        SDL_RenderPresent(renderer);
        SDL_Delay(16);  // 16ms => 60fps
    }

    // cleanup window and renderer and quit SDL
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();

    return 0;
}
