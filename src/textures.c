#include "textures.h"

#include <math.h>

#include "tga.h"

#include <stdlib.h>

// load texture from TGA file
bool load_tex(const char* path, Texture* out) {
    tga_image img;
    if (!load_tga(path, &img)) {
        return 1;
    }

    // flip image if upside-down
    if (!img.vflip) {
        flip_tga_vertically(&img);
    }

    // only support RGB and RGBA
    if (img.channels < 3) {
        return 1;
    }

    out->w = img.width;
    out->h = img.height;
    out->pixels = malloc(img.width * img.height * sizeof(uint32_t)); // 4 * wh

    // empty tex
    if (out->pixels == nullptr) {
        free_tga(&img);
        return 0;
    }


    for (int y = 0; y < out->h; y++) {
        for (int x = 0; x < out->w; x++) {
            const uint8_t* pixel = &img.data[(y * img.width + x) * img.channels]; // 3 pixels at once for rgb
            const uint8_t r = pixel[0];
            const uint8_t g = pixel[1];
            const uint8_t b = pixel[2];

            out->pixels[y * img.width + x] = r << 24 | g << 16 | b << 8 | (img.channels == 4 ? pixel[3] : 255);
        }
    }

    free_tga(&img);

    return 0;
}

void free_texture(const Texture* in) {
    free(in->pixels);
}

uint32_t tex_sample(const Texture* tex, double u, double v) {
    // u,v are [0,1]

    if (tex->h == 0 || tex->w == 0) {
        // return fallback red
        return 0xff0000ff;
    }

    u = fmax(0.0, fmin(u, 1.0));
    v = 1.0 - fmax(0.0, fmin(v, 1.0));

    const uint16_t x = (uint16_t) round((tex->w-1) * u);
    const uint16_t y = (uint16_t) round((tex->h-1) * v);

    return tex->pixels[y * tex->w + x];
}
