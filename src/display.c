#include "display.h"

// globals
struct {
    Display display;
} g;

// returns pointer to display
Display* getDisplay() {
    return &g.display;
}

void put_pixel(const Pixel p, Display* display) {
    if (p.x > RASTERIZER_WIDTH || p.x < 0) {
        return;
    }
    if (p.y > RASTERIZER_HEIGHT || p.y < 0) {
        return;
    }

    const uint32_t color = p.r << 24 | p.g << 16 | p.b << 8 | p.a;
    display->display[p.y][p.x] = color;
}
