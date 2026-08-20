#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "display.h"
#include "objloader.h"
#include "rasterizer.h"
#include "types.h"

#define WIDTH 1024
#define HEIGHT 512


int main(int argc, char** argv) {
    // initialize SDL
    SDL_Init(SDL_INIT_VIDEO);

    // create window to render to
    SDL_Window* win = SDL_CreateWindow("Rasterizer", WIDTH, HEIGHT, 0);
    if (win == nullptr) {
        fprintf(stderr, "Error initializing window %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(win, nullptr); // create renderer for new window
    if (renderer == nullptr) {
        fprintf(stderr, "Error initializing renderer %s", SDL_GetError());
        SDL_DestroyWindow(win); // destroy window
        SDL_Quit();
        return 1;
    }

    SDL_Texture* screenTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, RASTERIZER_WIDTH, RASTERIZER_HEIGHT);
    Display* display = getDisplay();

    printf("Loading mesh\n");
    ObjMesh loaded_mesh = parse_obj_file("./objects/diablo3_pose.obj");
    printf("loaded: %zu %zu %zu %zu\n", loaded_mesh.pos_count, loaded_mesh.tex_count, loaded_mesh.norm_count, loaded_mesh.tri_count);

    // identity transofmr, no rotations and origin at 0,0,0
    Transform transform = {
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f }
    };
    render(&loaded_mesh, transform, display);
    printf("Mesh loaded\n");

    bool quit = false;
    SDL_Event event;
    float rotation = 0;

    while (!quit) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                quit = true;
            }
        }

        // clear window
        SDL_RenderClear(renderer);

        transform.rot = (Vec3){ 0.0f, rotation, 0.0f };
        render(&loaded_mesh, transform, display);
        rotation += 0.01f;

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

    free_mesh(&loaded_mesh);

    return 0;
}
