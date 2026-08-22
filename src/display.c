#include "display.h"

#include <intrin.h>

// globals
struct {
    Display display;
} g;

// returns pointer to display
Display* getDisplay() {
    return &g.display;
}

void put_pixel(const Pixel p, Display* display) {
    if (p.pos.x >= RASTERIZER_WIDTH || p.pos.x < 0) {
        return;
    }
    if (p.pos.y >= RASTERIZER_HEIGHT || p.pos.y < 0) {
        return;
    }

    const uint32_t color = p.color.r << 24 | p.color.g << 16 | p.color.b << 8 | p.color.a;
    display->display[p.pos.y][p.pos.x] = color;
}


void clear_display(Display* display) {
    memset(display->display, 0, sizeof display->display);
}
