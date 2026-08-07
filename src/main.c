#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "display.h"
#include "rasterizer.h"

#define WIDTH 1024
#define HEIGHT 512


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

    SDL_Texture *screenTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, RASTERIZER_WIDTH, RASTERIZER_HEIGHT);
    Display *display = getDisplay();

    Point2D p1 = { 200, 200 };
    Point2D p2 = { 200, 400 };
    Point2D p3 = { 400, 400 };
    render_triangle(p1, p2, p3, display);

    Point2D p4 = { 200, 200 };
    Point2D p5 = { 400, 200 };
    Point2D p6 = { 400, 400 };
    render_triangle(p4, p5, p6, display);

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
        SDL_Delay(16); // 16ms => 60fps
    }

    // cleanup window and renderer and quit SDL
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();

    return 0;
}
