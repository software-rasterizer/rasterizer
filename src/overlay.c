#include "overlay.h"


TTF_Font* font = nullptr;

void render_text(SDL_Renderer* renderer, const char* text, int x, int y) {
    if (font == nullptr) {
        font = TTF_OpenFont(FONT_PATH, 16);
    }

    SDL_Surface* surface = TTF_RenderText_Blended(font, text, sizeof(text), (SDL_Color){ 255, 255, 255, 255 });
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    const SDL_FRect destination = { (float) x, (float) y, (float) surface->w, (float) surface->h };
    SDL_RenderTexture(renderer, texture, nullptr, &destination);
    SDL_DestroySurface(surface);
    SDL_DestroyTexture(texture);
}
